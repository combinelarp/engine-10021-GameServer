#include "Setting/MultiLanTipSetting.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

#include "Log/Logger.h"

MultiLanTipSetting::TipMap MultiLanTipSetting::s_tips;

static const char* kDefaultLanguage = "en_US";

// Split a tab separated line.  Values may contain spaces; the file uses tabs
// exclusively as separators.
std::map<std::string, std::string> MultiLanTipSetting::parseLine(const std::string& line)
{
    std::map<std::string, std::string> out;
    std::vector<std::string> cols;
    std::string cur;
    for (char c : line)
    {
        if (c == '\t')
        {
            cols.push_back(cur);
            cur.clear();
        }
        else if (c != '\r')
        {
            cur.push_back(c);
        }
    }
    cols.push_back(cur);

    // First line is the header ("TipType", "TipTemplateId", ...).
    static const char* header = "TipType";
    if (!cols.empty() && cols[0] == header)
        return out;

    if (cols.size() < 3)
        return out;

    // Skip the second (description) row: it has a non-numeric TipType.
    char* end = nullptr;
    long tipId = std::strtol(cols[0].c_str(), &end, 10);
    if (!end || *end != '\0')
        return out;

    out["__id"] = cols[0];
    return out;
}

bool MultiLanTipSetting::loadSetting(const std::string& dir)
{
    s_tips.clear();

    DIR* dp = opendir(dir.c_str());
    if (!dp)
    {
        LogWarn("MultiLanTipSetting: cannot open %s", dir.c_str());
        return false;
    }

    std::vector<std::string> files;
    struct dirent* de;
    while ((de = readdir(dp)) != nullptr)
    {
        std::string name = de->d_name;
        if (name.size() > 4 && name.substr(name.size() - 4) == ".csv")
            files.push_back(name);
    }
    closedir(dp);

    std::sort(files.begin(), files.end());

    for (const std::string& name : files)
    {
        std::string path = dir + "/" + name;
        std::ifstream in(path.c_str());
        if (!in.is_open())
            continue;

        std::string headerLine;
        std::string descLine;
        if (!std::getline(in, headerLine))
            continue;
        std::getline(in, descLine);

        // Build the column index -> language map from the header.
        std::vector<std::string> headers;
        {
            std::string cur;
            for (char c : headerLine)
            {
                if (c == '\t')
                {
                    headers.push_back(cur);
                    cur.clear();
                }
                else if (c != '\r')
                    cur.push_back(c);
            }
            headers.push_back(cur);
        }

        int idCol = -1;
        for (size_t i = 0; i < headers.size(); ++i)
        {
            if (headers[i] == "TipType")
            {
                idCol = (int)i;
                break;
            }
        }
        if (idCol < 0)
            continue;

        std::string line;
        while (std::getline(in, line))
        {
            std::vector<std::string> cols;
            std::string cur;
            for (char c : line)
            {
                if (c == '\t')
                {
                    cols.push_back(cur);
                    cur.clear();
                }
                else if (c != '\r')
                    cur.push_back(c);
            }
            cols.push_back(cur);

            if ((int)cols.size() <= idCol)
                continue;

            char* end = nullptr;
            long tipId = std::strtol(cols[idCol].c_str(), &end, 10);
            if (!end || *end != '\0')
                continue;

            std::map<std::string, std::string>& entry = s_tips[(int)tipId];
            for (size_t i = 0; i < headers.size() && i < cols.size(); ++i)
            {
                if ((int)i == idCol)
                    continue;
                if (headers[i].empty())
                    continue;
                entry[headers[i]] = cols[i];
            }
        }
    }

    LogInfo("MultiLanTipSetting: loaded %zu game tips from %s", s_tips.size(), dir.c_str());
    return true;
}

void MultiLanTipSetting::unloadSetting()
{
    s_tips.clear();
}

std::string MultiLanTipSetting::getMessage(const String& lanType, int tipType, const char* args)
{
    auto it = s_tips.find(tipType);
    if (it == s_tips.end())
    {
        // Not an error in this implementation: many scripts use ids that are
        // supplied by the backend.  Return an empty string like the engine.
        return "";
    }

    auto lit = it->second.find(lanType.c_str());
    if (lit == it->second.end())
        lit = it->second.find(kDefaultLanguage);
    if (lit == it->second.end() && !it->second.empty())
        lit = it->second.begin();

    std::string msg = (lit != it->second.end()) ? lit->second : "";
    return formatMessage(lanType, msg, args);
}

std::string MultiLanTipSetting::formatMessage(const String& lanType, std::string msg, const char* args)
{
    if (!args)
        return msg;

    std::vector<std::string> argList;
    {
        std::string cur;
        for (const char* p = args; *p; ++p)
        {
            if (*p == '\t')
            {
                argList.push_back(cur);
                cur.clear();
            }
            else
                cur.push_back(*p);
        }
        argList.push_back(cur);
    }

    unsigned int index = 1;
    while (index <= argList.size())
    {
        std::string pattern = "%" + std::to_string(index) + "s";
        std::string::size_type pos = msg.find(pattern);
        if (pos == std::string::npos)
            break;

        std::string argString = getArgString(lanType, argList[index - 1]);
        msg.replace(pos, pattern.size(), argString);
        ++index;
    }

    return msg;
}

std::string MultiLanTipSetting::getArgString(const String& lanType, const std::string& arg)
{
    if (arg.size() < 3)
        return arg;

    std::string value = arg;
    while (true)
    {
        std::string::size_type pos1 = value.find('#');
        if (pos1 == std::string::npos || pos1 + 2 >= value.size())
            return value;

        std::string::size_type pos2 = value.find('#', pos1 + 2);
        if (pos2 == std::string::npos || pos2 <= pos1 + 1)
            return value;

        std::string sub = value.substr(pos1 + 1, pos2 - pos1 - 1);
        char* end = nullptr;
        long tipId = std::strtol(sub.c_str(), &end, 10);
        if (!end || *end != '\0' || tipId < 0)
            return value;

        std::string replacement;
        auto it = s_tips.find((int)tipId);
        if (it != s_tips.end())
        {
            auto lit = it->second.find(lanType.c_str());
            if (lit == it->second.end())
                lit = it->second.find(kDefaultLanguage);
            if (lit != it->second.end())
                replacement = lit->second;
        }

        if (replacement.empty())
            return value;

        value.replace(pos1, pos2 - pos1 + 1, replacement);
    }
}
