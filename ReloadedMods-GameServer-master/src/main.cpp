#include "TypeDef.h"
#include "Object/Singleton.h"
#include "Server.h"
#include "ServerConfig.h"
#include "ConfigIO.h"
#include "Log/Logger.h"
#include "MapConfigLoader.h"
#include "Lua/LuaEngine.h"
#include "Lua/ScriptManager.h"
#include "Lua/LuaStubs.h"
#include "DB/SqliteDB.h"
#include "Setting/MultiLanTipSetting.h"
#include "Network/MobileProtocol.h"
#include "World/World.h"

#include "json.hpp"
#include <unistd.h>
#include <cstring>
#include <curl/curl.h>

using json = nlohmann::json;

static bool ReadBlockPos(lua_State* L, int idx, int& x, int& y, int& z) {
    if (!lua_istable(L, idx)) return false;
    lua_getfield(L, idx, "x"); x = (int)lua_tonumber(L, -1); lua_pop(L, 1);
    lua_getfield(L, idx, "y"); y = (int)lua_tonumber(L, -1); lua_pop(L, 1);
    lua_getfield(L, idx, "z"); z = (int)lua_tonumber(L, -1); lua_pop(L, 1);
    return true;
}

// Spawn a creature/NPC/vehicle for the mobile client and return its entity id.
// baseIdx points at the position table (arg 2 with ':', arg 1 otherwise).
static int LuaSpawnEntity(lua_State* L, int createType, int baseIdx,
                          int paramArg, int yawArg, int nameArg)
{
    int x = 0, y = 0, z = 0;
    if (!ReadBlockPos(L, baseIdx, x, y, z))
    {
        lua_pushinteger(L, 0);
        return 1;
    }
    const float yaw = (float)luaL_optnumber(L, yawArg, 0.0);
    const int param = (paramArg > 0 && lua_isnumber(L, paramArg))
        ? (int)lua_tointeger(L, paramArg) : 0;
    const char* name = (nameArg > 0) ? luaL_optstring(L, nameArg, "") : "";

    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
    const int id = mp
        ? mp->addEntity(createType, (float)x, (float)y, (float)z, yaw, param, name ? name : "")
        : 0;
    lua_pushinteger(L, id);
    return 1;
}

static void ApplyJson(ServerConfig& cfg, const json& j)
{
    cfg.ip = j.value("ip", cfg.ip);
    cfg.port = j.value("port", cfg.port);
    cfg.maxPlayers = j.value("maxPlayers", cfg.maxPlayers);
    cfg.onlineMode = j.value("onlineMode", cfg.onlineMode);
    cfg.mapFolder = j.value("mapFolder", cfg.mapFolder);
    cfg.spawnPosX = j.value("spawnPosX", cfg.spawnPosX);
    cfg.spawnPosY = j.value("spawnPosY", cfg.spawnPosY);
    cfg.spawnPosZ = j.value("spawnPosZ", cfg.spawnPosZ);
    cfg.luaGameFolder = j.value("luaGameFolder", cfg.luaGameFolder);
    cfg.legacyPacketRemap = j.value("legacyPacketRemap", cfg.legacyPacketRemap);
    cfg.bcubesServer = j.value("BCubesServer", cfg.bcubesServer);
}

int main(int argc, char** argv)
{
    // libcurl must be initialized once before any easy handle is used, even
    // from a worker thread, or curl_easy_perform crashes.
    curl_global_init(CURL_GLOBAL_DEFAULT);

    ServerConfig cfg;

    try {
        if (argc >= 2) {
            json j = json::parse(argv[1]);
            ApplyJson(cfg, j);
            LogInfo("Config loaded from argv JSON");
        }
        else {
            if (!LoadConfig(cfg, "config.json")) {
                LogWarn("config.json not found, creating default");

                json def;
                def["ip"] = cfg.ip;
                def["port"] = cfg.port;
                def["maxPlayers"] = cfg.maxPlayers;
                def["mapFolder"] = cfg.mapFolder;
                def["luaGameFolder"] = cfg.luaGameFolder;

                SaveConfig(cfg, "config.json");
            }

            LogInfo("Config loaded from config.json");
        }
    }
    catch (const std::exception& e) {
        LogError("Failed to load config JSON: %s", e.what());
        return 1;
    }

    // Load spawn position from map config.yml
    int sx = cfg.spawnPosX, sy = cfg.spawnPosY, sz = cfg.spawnPosZ;
    if (loadSpawnPosFromConfigYml(cfg.mapFolder, sx, sy, sz)) {
        cfg.spawnPosX = sx;
        cfg.spawnPosY = sy;
        cfg.spawnPosZ = sz;
        LogInfo("Spawn position loaded from config.yml: [%d, %d, %d]", cfg.spawnPosX, cfg.spawnPosY, cfg.spawnPosZ);
    }

    LogDebug("IP=%s, Port=%d, Max Players=%d, Map Path=%s, Online Mode=%s",
         cfg.ip.c_str(), cfg.port, cfg.maxPlayers, cfg.mapFolder.c_str(), cfg.onlineMode ? "true" : "false");

    Server server(
        &cfg
    );

    if (!server.start()) {
        LogError("Server failed to start");
        return 1;
    }

    LogInfo("Server started");

    SqliteDB::getInstance()->init("gameData/game.db");

    // HostApi.broadCastMsgByType sends a tip id; the 1.2.4 client cannot
    // localise it, so the server has to resolve the text itself.
    MultiLanTipSetting::loadSetting("Media/Setting/GameTip");

    // Load Lua scripts (Common lib + configurable game folder).
    ScriptManager::getInstance()->loadScripts("Script/Common", cfg.luaGameFolder.c_str());

    // Trigger GameInit event so scripts initialize match/config and spawn pos.
    {
        lua_State* L = LuaEngine::getInstance()->getLuaState();
        std::string configPath = cfg.mapFolder + "/config.yml";

        lua_newtable(L);
        const char* worldMethods[] = {
            "setTimeStopped", "setWorldTime", "resetMap", "setBlockToAir", "setBlock",
            "getBlockId", "getEntity", "removeEntity", "spawnItemInWorld", "addRankNpc",
            "addMerchant", "addMerchantNpc", "addVehicle", "addCreature", "addCreatureWithName",
            "addCreatureWithPlayer", "addActorNpcWithJsonResult", "addSessionNpc",
            "addSimpleEffect", "changePlayerActor", "restorePlayerActor",
            "addGoodsGroupToShop", "addGoodsToShop", "addRespawnGoodsToShop", "resetSignText", NULL
        };
        for (int i = 0; worldMethods[i]; i++) {
            if (strcmp(worldMethods[i], "setBlock") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int x = 0, y = 0, z = 0;
                    int posIdx = lua_istable(L, 2) ? 2 : 1; // skip self when called with ':'
                    if (!ReadBlockPos(L, posIdx, x, y, z)) return 0;
                    int id = (int)luaL_optinteger(L, posIdx + 1, 0);
                    int meta = (int)luaL_optinteger(L, posIdx + 2, 0);
                    // Keep the server world in sync for collision/gameplay.
                    if (Server::Instance()->getWorld())
                        Server::Instance()->getWorld()->setBlock(Vector3i{x, y, z}, id, meta);
                    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
                    if (mp) mp->addScriptedBlock(x, y, z, id, meta);
                    return 0;
                }, 0);
            } else if (strcmp(worldMethods[i], "addMerchant") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int x = 0, y = 0, z = 0;
                    int posIdx = lua_istable(L, 2) ? 2 : 1; // skip self when called with ':'
                    ReadBlockPos(L, posIdx, x, y, z);
                    float yaw = (float)luaL_optnumber(L, posIdx + 1, 0.0);
                    const char* name = luaL_optstring(L, posIdx + 2, "");
                    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
                    int mid = mp ? mp->addMerchant((float)x, (float)y, (float)z, yaw, name ? name : "") : 0;
                    lua_pushinteger(L, (lua_Integer)mid);
                    return 1;
                }, 0);
            } else if (strcmp(worldMethods[i], "addMerchantNpc") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int x = 0, y = 0, z = 0;
                    int posIdx = lua_istable(L, 2) ? 2 : 1; // skip self when called with ':'
                    ReadBlockPos(L, posIdx, x, y, z);
                    float yaw = (float)luaL_optnumber(L, posIdx + 1, 0.0);
                    const char* name = luaL_optstring(L, posIdx + 2, "");
                    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
                    int mid = mp ? mp->addMerchant((float)x, (float)y, (float)z, yaw, name ? name : "") : 0;
                    lua_pushinteger(L, (lua_Integer)mid);
                    return 1;
                }, 0);
            } else if (strcmp(worldMethods[i], "addGoodsGroupToShop") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int arg = lua_istable(L, 1) ? 2 : 1;
                    int category = (int)luaL_optinteger(L, arg, 0);
                    const char* icon = luaL_optstring(L, arg + 1, "");
                    const char* name = luaL_optstring(L, arg + 2, "");
                    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
                    if (mp) mp->addGoodsGroup(category, icon ? icon : "", name ? name : "");
                    return 0;
                }, 0);
            } else if (strcmp(worldMethods[i], "addGoodsToShop") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int arg = lua_istable(L, 1) ? 2 : 1;
                    int category = (int)luaL_optinteger(L, arg, 0);
                    // goods is a table at arg+1
                    MobileProtocol::Good good;
                    if (lua_istable(L, arg + 1)) {
                        lua_getfield(L, arg + 1, "itemId"); if (lua_isnumber(L, -1)) good.itemId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "itemMeta"); if (lua_isnumber(L, -1)) good.itemMeta = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "itemNum"); if (lua_isnumber(L, -1)) good.itemNum = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "coinId"); if (lua_isnumber(L, -1)) good.coinId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "blockymodsPrice"); if (lua_isnumber(L, -1)) good.blockymodsPrice = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "blockmanPrice"); if (lua_isnumber(L, -1)) good.blockmanPrice = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "limit"); if (lua_isnumber(L, -1)) good.limit = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "desc"); if (lua_isstring(L, -1)) good.desc = lua_tostring(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg + 1, "icon"); if (lua_isstring(L, -1)) good.icon = lua_tostring(L, -1); lua_pop(L, 1);
                    }
                    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
                    if (mp) mp->addGoods(category, good);
                    return 0;
                }, 0);
            } else if (strcmp(worldMethods[i], "addRespawnGoodsToShop") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int arg = lua_istable(L, 1) ? 2 : 1;
                    MobileProtocol::RespawnGood good;
                    if (lua_istable(L, arg)) {
                        lua_getfield(L, arg, "uniqueId"); if (lua_isnumber(L, -1)) good.uniqueId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg, "index"); if (lua_isnumber(L, -1)) good.index = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg, "time"); if (lua_isnumber(L, -1)) good.time = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg, "coinId"); if (lua_isnumber(L, -1)) good.coinId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg, "blockymodsPrice"); if (lua_isnumber(L, -1)) good.blockymodsPrice = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg, "blockmanPrice"); if (lua_isnumber(L, -1)) good.blockmanPrice = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                        lua_getfield(L, arg, "times"); if (lua_isnumber(L, -1)) good.times = (int)lua_tointeger(L, -1); lua_pop(L, 1);
                    }
                    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
                    if (mp) mp->addRespawnGoods(good);
                    return 0;
                }, 0);
            } else if (strcmp(worldMethods[i], "addRankNpc") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    return LuaSpawnEntity(L, 12 /* RANK_NPC */, idx, 0, idx + 1, idx + 2);
                }, 0);
            } else if (strcmp(worldMethods[i], "addVehicle") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    return LuaSpawnEntity(L, 5 /* VEHICLE */, idx, idx + 1, idx + 2, 0);
                }, 0);
            } else if (strcmp(worldMethods[i], "addCreature") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    return LuaSpawnEntity(L, 16 /* CREATURE */, idx, idx + 1, idx + 2, 0);
                }, 0);
            } else if (strcmp(worldMethods[i], "addCreatureWithName") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    return LuaSpawnEntity(L, 16 /* CREATURE */, idx, idx + 1, idx + 2, idx + 4);
                }, 0);
            } else if (strcmp(worldMethods[i], "addCreatureWithPlayer") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    // (pos, userId, id, yaw, actor, name)
                    return LuaSpawnEntity(L, 16 /* CREATURE */, idx, idx + 2, idx + 3, idx + 5);
                }, 0);
            } else if (strcmp(worldMethods[i], "addActorNpcWithJsonResult") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    return LuaSpawnEntity(L, 14 /* ACTOR_NPC */, idx, 0, idx + 1, 0);
                }, 0);
            } else if (strcmp(worldMethods[i], "addSessionNpc") == 0) {
                lua_pushcclosure(L, [](lua_State* L) -> int {
                    int idx = lua_istable(L, 2) ? 2 : 1;
                    // (pos, yaw, type, name, actor, ...)
                    return LuaSpawnEntity(L, 15 /* SESSION_NPC */, idx, idx + 2, idx + 1, idx + 3);
                }, 0);
            } else {
                lua_pushcclosure(L, [](lua_State*) -> int { return 0; }, 0);
            }
            lua_setfield(L, -2, worldMethods[i]);
        }
        lua_setglobal(L, "_serverworld_stub");

        lua_newtable(L);
        lua_pushstring(L, "http://localhost");
        lua_setfield(L, -2, "rankAddr");
        lua_pushstring(L, "http://localhost");
        lua_setfield(L, -2, "rewardAddr");
        lua_pushstring(L, "http://localhost");
        lua_setfield(L, -2, "propAddr");
        lua_pushstring(L, "http://localhost");
        lua_setfield(L, -2, "blockymodsRewardAddr");
        lua_pushinteger(L, cfg.maxPlayers);
        lua_setfield(L, -2, "maxPlayers");
        lua_setglobal(L, "_cfg_stub");

        lua_newtable(L);
        lua_pushinteger(L, cfg.spawnPosX);
        lua_setfield(L, -2, "x");
        lua_pushinteger(L, cfg.spawnPosY);
        lua_setfield(L, -2, "y");
        lua_pushinteger(L, cfg.spawnPosZ);
        lua_setfield(L, -2, "z");
        lua_setglobal(L, "initPos");

        if (luaEventBegin(L, "GameInitEvent")) {
            lua_pushstring(L, configPath.c_str());
            lua_pushstring(L, "v1");
            lua_getglobal(L, "_serverworld_stub");
            lua_getglobal(L, "_cfg_stub");
            lua_getglobal(L, "initPos");
            luaEventEnd(L, 5);
        }

        lua_getglobal(L, "initPos");
        if (lua_istable(L, -1)) {
            lua_getfield(L, -1, "x");
            if (lua_isnumber(L, -1)) cfg.spawnPosX = (int)lua_tointeger(L, -1);
            lua_pop(L, 1);
            lua_getfield(L, -1, "y");
            if (lua_isnumber(L, -1)) cfg.spawnPosY = (int)lua_tointeger(L, -1);
            lua_pop(L, 1);
            lua_getfield(L, -1, "z");
            if (lua_isnumber(L, -1)) cfg.spawnPosZ = (int)lua_tointeger(L, -1);
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
        LogInfo("Spawn position after GameInit: [%d, %d, %d]", cfg.spawnPosX, cfg.spawnPosY, cfg.spawnPosZ);
    }

    while (true) {
        server.tick();
        usleep(1000 * 5);
    }

    return 0;
}