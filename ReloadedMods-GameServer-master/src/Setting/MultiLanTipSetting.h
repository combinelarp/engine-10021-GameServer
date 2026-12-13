#pragma once

#include <map>
#include <set>
#include <string>
#include "TypeDef.h"

// Minimal reimplementation of the 2018 BlockmanGO multi-language game tip
// table.  The table is loaded from Media/Setting/GameTip/*.csv (tab separated)
// where column "TipType" is the numeric message id and the remaining language
// columns hold the localised text.
class MultiLanTipSetting
{
public:
    typedef std::map<int, std::map<std::string, std::string> > TipMap;

    // Load every *.csv file from dir.  Later files overwrite earlier ids,
    // matching the engine behaviour.
    static bool loadSetting(const std::string& dir);
    static void unloadSetting();

    // Get a localised message. args is a tab separated list; "%1s", "%2s"...
    // placeholders are replaced.  If args contains "#66#" the template with
    // id 66 is substituted first.
    static std::string getMessage(const String& lanType, int tipType, const char* args);

    static const TipMap& getTips() { return s_tips; }

private:
    static std::map<std::string, std::string> parseLine(const std::string& line);
    static std::string formatMessage(const String& lanType, std::string msg, const char* args);
    static std::string getArgString(const String& lanType, const std::string& arg);

    static TipMap s_tips;
};
