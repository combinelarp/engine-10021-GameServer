#pragma once

struct ServerConfig {
    String ip = "0.0.0.0";
    int port = 19130;
    int maxPlayers = 20;
    int onlineMode = 0;
    String mapFolder = "map/m1000";
    String luaGameFolder = "Script/g1001_g1030/JailBreak/src";
    int spawnPosX = 14;
    int spawnPosY = 63;
    int spawnPosZ = 14;

    // C++ client packet numbering: -1 = auto (legacy below engine 10039),
    // 0 = always use the current enum, 1 = always use the pre-2018 numbering.
    int legacyPacketRemap = -1;

    // Base URL of the BCubes/gcubes money service, e.g. "localhost:8099".
    String bcubesServer = "";

    // Base URL of the db-data service, e.g. "localhost:8100".
    String dbDataServer = "";
};