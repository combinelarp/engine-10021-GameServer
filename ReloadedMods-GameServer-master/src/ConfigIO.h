#pragma once
#include "ServerConfig.h"
#include "json.hpp"
#include <fstream>
#include <iostream>

using json = nlohmann::json;

inline void SaveConfig(const ServerConfig& cfg, const char* path)
{
    json j;
    j["ip"] = cfg.ip;
    j["port"] = cfg.port;
    j["maxPlayers"] = cfg.maxPlayers;
    j["onlineMode"] = cfg.onlineMode;
    j["mapFolder"] = cfg.mapFolder;
    j["luaGameFolder"] = cfg.luaGameFolder;
    j["legacyPacketRemap"] = cfg.legacyPacketRemap;
    j["BCubesServer"] = cfg.bcubesServer;
    j["DBDataServer"] = cfg.dbDataServer;

    std::ofstream out(path);
    out << j.dump(4);
}

inline bool LoadConfig(ServerConfig& cfg, const char* path)
{
    std::ifstream in(path);
    if (!in.is_open())
        return false;

    json j;
    in >> j;

    cfg.ip = j.value("ip", cfg.ip);
    cfg.port = j.value("port", cfg.port);
    cfg.maxPlayers = j.value("maxPlayers", cfg.maxPlayers);
    cfg.onlineMode = j.value("onlineMode", cfg.onlineMode);
    cfg.mapFolder = j.value("mapFolder", cfg.mapFolder);
    cfg.luaGameFolder = j.value("luaGameFolder", cfg.luaGameFolder);
    cfg.legacyPacketRemap = j.value("legacyPacketRemap", cfg.legacyPacketRemap);
    cfg.bcubesServer = j.value("BCubesServer", cfg.bcubesServer);
    cfg.dbDataServer = j.value("DBDataServer", cfg.dbDataServer);

    return true;
}