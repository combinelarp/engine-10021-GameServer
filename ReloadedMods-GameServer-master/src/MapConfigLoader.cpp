#include "MapConfigLoader.h"
#include "Log/Logger.h"
#include <fstream>
#include <sstream>
#include <string>
#include <regex>

static bool tryLoadConfig(const std::string& path, std::string& content) {
    std::ifstream in(path);
    if (!in.is_open()) return false;
    std::stringstream buf;
    buf << in.rdbuf();
    content = buf.str();
    LogInfo("Loaded config.yml from: %s", path.c_str());
    return true;
}

bool loadSpawnPosFromConfigYml(const String& mapFolder, int& x, int& y, int& z)
{
    std::string content;
    bool loaded = false;

    // Try several possible paths
    std::vector<std::string> paths;
    paths.push_back(mapFolder + "/config.yml");
    paths.push_back("map/" + mapFolder + "/config.yml");
    paths.push_back("maps/" + mapFolder + "/config.yml");
    // If mapFolder already contains "map/" or "maps/", also try stripping
    if (mapFolder.find("map/") == 0) {
        paths.push_back(mapFolder.substr(4) + "/config.yml");
    }
    if (mapFolder.find("maps/") == 0) {
        paths.push_back(mapFolder.substr(5) + "/config.yml");
    }

    for (const auto& p : paths) {
        if (tryLoadConfig(p, content)) {
            loaded = true;
            break;
        }
    }

    if (!loaded) {
        LogWarn("Could not find config.yml (tried multiple paths for mapFolder=%s)", mapFolder.c_str());
        return false;
    }

    // Priority: initPos > signPos > bornLoc
    std::regex re_initPos(R"(initPos\s*:\s*\[\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*\])");
    std::smatch m;
    if (std::regex_search(content, m, re_initPos)) {
        x = (int)std::stod(m[1].str());
        y = (int)std::stod(m[2].str());
        z = (int)std::stod(m[3].str());
        return true;
    }

    std::regex re_signPos(R"(signPos\s*:\s*\[\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*\])");
    if (std::regex_search(content, m, re_signPos)) {
        x = (int)std::stod(m[1].str());
        y = (int)std::stod(m[2].str());
        z = (int)std::stod(m[3].str());
        return true;
    }

    std::regex re_bornLoc(R"(bornLoc\s*:\s*\[\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*,\s*(-?[0-9.]+)\s*\])");
    if (std::regex_search(content, m, re_bornLoc)) {
        x = (int)std::stod(m[1].str());
        y = (int)std::stod(m[2].str());
        z = (int)std::stod(m[3].str());
        return true;
    }

    LogWarn("config.yml found but no initPos/signPos/bornLoc found");
    return false;
}