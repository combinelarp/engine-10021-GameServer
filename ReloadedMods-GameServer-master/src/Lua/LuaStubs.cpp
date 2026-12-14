#include "LuaStubs.h"
#include "Log/Logger.h"
#include "Network/ServerNetwork.h"
#include "Network/MobileProtocol.h"
#include "Server.h"
#include "Network/protocol/S2CPackets.h"
#include "Chat/ChatComponent.h"
#include "Entity/Entity.h"
#include "DB/SqliteDB.h"
#include "Setting/MultiLanTipSetting.h"

#include <cstdio>
#include <cstdlib>
#include <string>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

// A no-op C function that returns nothing (0 results).
static int lua_nop(lua_State* L) { return 0; }

// The 1.2.4 client has no RequestResult/GameTipNotification handlers.  System
// tips are delivered through ChatMessageNotification instead; the outbound
// protocol shim maps its 2018 id (39) down to the client's id (37).
static void sendTipNotification(ui64 rakssId, const String& msg, i32 keepTime = 5)
{
    auto notification = std::make_shared<ChatComponentNotification>(msg, keepTime, ChatComponentNotification::Type::NATURE);
    if (rakssId == 0)
        Server::Instance()->getNetwork()->getSender()->sendNotification(notification);
    else
        Server::Instance()->getNetwork()->getSender()->sendNotification(rakssId, notification);
}

// HostApi message sending functions
// sendCommonTip(rakssId, msg) - shows a common tip to player
static int sendCommonTip(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isstring(L, 2)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    const char* msg = lua_tostring(L, 2);
    sendTipNotification(rakssId, String(msg));
    return 0;
}

// sendCommonTipByType(rakssId, type, msg)
static int sendCommonTipByType(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isstring(L, 3)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    const char* msg = lua_tostring(L, 3);
    sendTipNotification(rakssId, String(msg));
    return 0;
}

// broadcastMsg(targetId, type, time, msg) - broadcasts notification to players
// BMGO: creates ChatComponentNotification(msg, time, chatType) and sends notification
// sendGameStatus(rakssId, status) - sends game status to client
static int sendGameStatus(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    i32 status = (i32)lua_tointeger(L, 2);
    auto packet = std::make_shared<S2CPacketGameStatus>();
    packet->m_status = status;
    if (rakssId == 0) {
        for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
            Server::Instance()->getNetwork()->sendPacket(packet, peer->getRakssid(), true);
        }
    } else {
        Server::Instance()->getNetwork()->sendPacket(packet, rakssId, true);
    }
    return 0;
}

static int sendSelectRoleData(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isstring(L, 2)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    const char* result = lua_tostring(L, 2);
    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
    if (mp)
        mp->sendSelectRoleData(rakssId, std::string(result ? result : ""));
    return 0;
}

static int broadcastMsg(lua_State* L) {
    if (!lua_isstring(L, 4)) return 0;
    const char* msg = lua_tostring(L, 4);
    i32 type = 0;  // default NATURE
    i32 time = 5;  // default 5 seconds
    ui64 targetId = 0;
    
    if (lua_isnumber(L, 1)) {
        targetId = (ui64)lua_tointeger(L, 1);
    }
    if (lua_isnumber(L, 2)) {
        type = (i32)lua_tointeger(L, 2);
    }
    if (lua_isnumber(L, 3)) {
        time = (i32)lua_tointeger(L, 3);
    }

    auto chatNotification = std::make_shared<ChatComponentNotification>(String(msg), time, static_cast<ChatComponentNotification::Type>(type));

    if (targetId == 0) {
        Server::Instance()->getNetwork()->getSender()->sendNotification(chatNotification);
    } else {
        Server::Instance()->getNetwork()->getSender()->sendNotification(targetId, chatNotification);
    }
    return 0;
}

// broadcastMsgByType(targetId, type, time, msgType, args) - BMGO style with ResultCode
// In Lua, called as: HostApi.broadCastMsgByType(rakssid, chatType, time, msg, args)
// where msg can be a number (message ID) or a string (message text)
static int broadcastMsgByType(lua_State* L) {
    // Arg 1: targetId (rakssid)
    // Arg 2: chat type (notification type)
    // Arg 3: time (duration in seconds)
    // Arg 4: msg - can be number (message ID) or string (message text)
    // Arg 5: args - optional string for request result
    
    ui64 targetId = 0;
    i32 chatType = 0;
    i32 time = 5;
    
    if (lua_isnumber(L, 1)) {
        targetId = (ui64)lua_tointeger(L, 1);
    }
    if (lua_isnumber(L, 2)) {
        chatType = (i32)lua_tointeger(L, 2);
    }
    if (lua_isnumber(L, 3)) {
        time = (i32)lua_tointeger(L, 3);
    }

    // Check if arg 4 is a number (message ID) or a string (message text)
    if (lua_isnumber(L, 4)) {
        // Message is a number (message ID) - send GameTipNotification like BMGO
        i32 msgType = (i32)lua_tointeger(L, 4);
        const char* args = "";
        if (lua_isstring(L, 5)) {
            args = lua_tostring(L, 5);
        }
        // The 1.2.4 client cannot localise via GameTipNotification (141), so
        // localise the id server-side and deliver plain system notifications.
        auto sendLocalized = [&](ui64 rakssId, const String& language) {
            std::string text = MultiLanTipSetting::getMessage(language, msgType, args);
            if (text.empty())
                text = args;
            auto chatNotification = std::make_shared<ChatComponentNotification>(String(text.c_str()), time, static_cast<ChatComponentNotification::Type>(chatType));
            Server::Instance()->getNetwork()->getSender()->sendNotification(rakssId, chatNotification);
        };

        if (targetId == 0) {
            for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
                sendLocalized(peer->getRakssid(), peer->getLanguage());
            }
        } else {
            String language = "en";
            auto peer = Server::Instance()->getNetwork()->findPlayerByRakssid(targetId);
            if (peer) language = peer->getLanguage();
            sendLocalized(targetId, language);
        }
    } else if (lua_isstring(L, 4)) {
        // Message is a string - send as chat notification
        const char* msg = lua_tostring(L, 4);
        auto chatNotification = std::make_shared<ChatComponentNotification>(String(msg), time, static_cast<ChatComponentNotification::Type>(chatType));
        if (targetId == 0) {
            Server::Instance()->getNetwork()->getSender()->sendNotification(chatNotification);
        } else {
            Server::Instance()->getNetwork()->getSender()->sendNotification(targetId, chatNotification);
        }
    }
    return 0;
}

// resetPos(rakssId, x, y, z) - teleport player
static int resetPos(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    LogInfo("[Lua] resetPos called sid=%llu (%.1f,%.1f,%.1f)", (unsigned long long)rakssId, (float)lua_tonumber(L,2), (float)lua_tonumber(L,3), (float)lua_tonumber(L,4));
    float x = (float)lua_tonumber(L, 2);
    float y = (float)lua_tonumber(L, 3);
    float z = (float)lua_tonumber(L, 4);
    auto cp = Server::Instance()->getNetwork()->findPlayerByRakssid(rakssId);
    if (cp && cp->getEntityPlayer()) {
        cp->teleportPlayer(cp->getEntityPlayer()->entityId, Vec3(x, y, z));
    }
    // Mobile peers receive positions through the MobileProtocol, not RakNet.
    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
    if (mp)
        mp->teleportPlayer(rakssId, x, y, z);
    return 0;
}

// sendGameover(rakssId, msgType, code)
static int sendGameover(lua_State* L) {
    ui64 rakssId = 0;
    int msgType = 0;
    int code = 0;
    if (lua_isnumber(L, 1)) rakssId = (ui64)lua_tointeger(L, 1);
    if (lua_isnumber(L, 2)) msgType = (int)lua_tointeger(L, 2);
    if (lua_isnumber(L, 3)) code = (int)lua_tointeger(L, 3);

    String language = "en";
    auto peer = Server::Instance()->getNetwork()->findPlayerByRakssid(rakssId);
    if (peer) language = peer->getLanguage();
    String message(MultiLanTipSetting::getMessage(language, msgType, "").c_str());

    Server::Instance()->getNetwork()->getSender()->sendGameover(rakssId, message, code);
    return 0;
}

// sendSettlement(rakssId, gameType, result)
static int sendSettlement(lua_State* L) {
    if (!lua_isnumber(L, 1)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    String gameType = lua_isstring(L, 2) ? String(lua_tostring(L, 2)) : String("");
    String result = lua_isstring(L, 3) ? String(lua_tostring(L, 3)) : String("");
    Server::Instance()->getNetwork()->getSender()->sendSettlement(rakssId, gameType, result);
    return 0;
}

// sendKillMsg(rakssId, data)
static int sendKillMsg(lua_State* L) {
    ui64 rakssId = 0;
    const char* data = "";
    if (lua_isnumber(L, 1)) rakssId = (ui64)lua_tointeger(L, 1);
    if (lua_isstring(L, 2)) data = lua_tostring(L, 2);
    auto notification = std::make_shared<ChatComponentNotification>(String(data), 5, ChatComponentNotification::Type::NATURE);
    if (rakssId == 0) {
        Server::Instance()->getNetwork()->getSender()->sendNotification(notification);
    } else {
        Server::Instance()->getNetwork()->getSender()->sendNotification(rakssId, notification);
    }
    return 0;
}

// sendStartGame(curPlayers)
static int sendStartGame(lua_State* L) {
    int curPlayers = 0;
    if (lua_isnumber(L, 1)) curPlayers = (int)lua_tointeger(L, 1);
    auto packet = std::make_shared<S2CPacketGameStatus>();
    packet->m_status = 2; // started
    for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
        Server::Instance()->getNetwork()->sendPacket(packet, peer->getRakssid(), true);
    }
    return 0;
}

// sendPlaySound(rakssId, soundType)
static int sendPlaySound(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    uint soundType = (uint)lua_tointeger(L, 2);
    if (rakssId == 0) {
        for (auto& [sid, peer] : Server::Instance()->getNetwork()->getPlayers()) {
            Server::Instance()->getNetwork()->getSender()->sendPlaySoundByType(peer->getRakssid(), soundType);
        }
    } else {
        Server::Instance()->getNetwork()->getSender()->sendPlaySoundByType(rakssId, soundType);
    }
    return 0;
}

// resetPosWithYaw(rakssId, x, y, z, yaw)
static int resetPosWithYaw(lua_State* L) {
    if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4)) return 0;
    ui64 rakssId = (ui64)lua_tointeger(L, 1);
    float x = (float)lua_tonumber(L, 2);
    float y = (float)lua_tonumber(L, 3);
    float z = (float)lua_tonumber(L, 4);
    float yaw = 0.f;
    if (lua_isnumber(L, 5)) yaw = (float)lua_tonumber(L, 5);
    auto cp = Server::Instance()->getNetwork()->findPlayerByRakssid(rakssId);
    if (cp && cp->getEntityPlayer()) {
        cp->teleportPlayer(cp->getEntityPlayer()->entityId, Vec3(x, y, z));
    }
    auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
    if (mp)
        mp->teleportPlayer(rakssId, x, y, z, yaw);
    return 0;
}


static void ensureSqliteInit() {
    SqliteDB::getInstance()->init("gameData/game.db");
}

// The game type under which script data is stored. Scripts call
// startDBService(gameType) or startDBServiceByGameType(gameType), and some read
// back with getDBDataByGameType(gameType, ...). Save and load must use the same
// type, or the row is written under one key and read from another.
static std::string g_dbGameType = "default";

static void setDbGameType(lua_State* L, int idx) {
    if (lua_isstring(L, idx)) {
        const char* t = lua_tostring(L, idx);
        std::string s = t ? t : "";
        g_dbGameType = s.empty() ? "default" : s;
    } else {
        g_dbGameType = "default";
    }
}

// Accept a number or a numeric string for user id / sub key.
static bool luaToInt64(lua_State* L, int idx, long long& out) {
    int t = lua_type(L, idx);
    if (t == LUA_TNUMBER) { out = (long long)lua_tointeger(L, idx); return true; }
    if (t == LUA_TSTRING) {
        const char* s = lua_tostring(L, idx);
        if (!s || !*s) return false;
        char* end = nullptr;
        long long v = strtoll(s, &end, 10);
        if (end == s) return false;
        out = v;
        return true;
    }
    return false;
}

static void jsonEscapeAppend(const char* s, size_t len, std::string& out) {
    static const char* hex = "0123456789abcdef";
    out += '"';
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = (unsigned char)s[i];
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out += hex[c >> 4];
                    out += hex[c & 0x0f];
                } else {
                    out += (char)c;
                }
        }
    }
    out += '"';
}

static std::string luaNumberToString(lua_Number n) {
    char buf[64];
    long long i = (long long)n;
    if ((lua_Number)i == n)
        snprintf(buf, sizeof(buf), "%lld", i);
    else
        snprintf(buf, sizeof(buf), "%.17g", (double)n);
    return std::string(buf);
}

// Lua 5.1 has no lua_absindex / lua_rawlen.
static int absIndex(lua_State* L, int idx) {
    return (idx > 0 || idx <= LUA_REGISTRYINDEX) ? idx : lua_gettop(L) + idx + 1;
}

// Encode a Lua string, number, boolean or table (nested) as JSON so saving a
// table never writes an empty value.
static bool luaValueToJson(lua_State* L, int idx, std::string& out, int depth) {
    idx = absIndex(L, idx);
    if (depth > 32) return false;
    switch (lua_type(L, idx)) {
        case LUA_TNIL:
            out += "null";
            return true;
        case LUA_TBOOLEAN:
            out += lua_toboolean(L, idx) ? "true" : "false";
            return true;
        case LUA_TNUMBER:
            out += luaNumberToString(lua_tonumber(L, idx));
            return true;
        case LUA_TSTRING: {
            size_t len = 0;
            const char* s = lua_tolstring(L, idx, &len);
            jsonEscapeAppend(s ? s : "", s ? len : 0, out);
            return true;
        }
        case LUA_TTABLE:
            break;
        default:
            return false;
    }

    // A table is an array when its integer keys run 1..n without gaps.
    bool isArray = true;
    lua_Integer maxIndex = 0;
    lua_pushnil(L);
    while (lua_next(L, idx) != 0) {
        if (lua_type(L, -2) == LUA_TNUMBER) {
            lua_Number k = lua_tonumber(L, -2);
            lua_Integer ik = (lua_Integer)k;
            if ((lua_Number)ik != k || ik < 1)
                isArray = false;
            else if (ik > maxIndex)
                maxIndex = ik;
        } else {
            isArray = false;
        }
        lua_pop(L, 1);
    }
    lua_Integer len = (lua_Integer)lua_objlen(L, idx);
    if (isArray && len != maxIndex)
        isArray = false;

    if (isArray) {
        out += '[';
        for (lua_Integer i = 1; i <= len; ++i) {
            if (i > 1) out += ',';
            lua_rawgeti(L, idx, i);
            if (!luaValueToJson(L, -1, out, depth + 1)) {
                lua_pop(L, 1);
                return false;
            }
            lua_pop(L, 1);
        }
        out += ']';
        return true;
    }

    out += '{';
    bool first = true;
    lua_pushnil(L);
    while (lua_next(L, idx) != 0) {
        if (!first) out += ',';
        first = false;
        if (lua_type(L, -2) == LUA_TSTRING) {
            size_t klen = 0;
            const char* k = lua_tolstring(L, -2, &klen);
            jsonEscapeAppend(k ? k : "", k ? klen : 0, out);
        } else if (lua_type(L, -2) == LUA_TNUMBER) {
            std::string key = luaNumberToString(lua_tonumber(L, -2));
            jsonEscapeAppend(key.c_str(), key.size(), out);
        } else {
            lua_pop(L, 2);
            return false;
        }
        out += ':';
        if (!luaValueToJson(L, -1, out, depth + 1)) {
            lua_pop(L, 2);
            return false;
        }
        lua_pop(L, 1);
    }
    out += '}';
    return true;
}

static int startDBService(lua_State* L) {
    ensureSqliteInit();
    if (lua_gettop(L) >= 1) setDbGameType(L, 1);
    else g_dbGameType = "default";
    return 0;
}

static int startDBServiceByGameType(lua_State* L) {
    ensureSqliteInit();
    setDbGameType(L, 1);
    return 0;
}

static int setServerGameType(lua_State* L) {
    setDbGameType(L, 1);
    return 0;
}

static int setDBData(lua_State* L) {
    long long userId = 0;
    long long subKey = 0;
    if (!luaToInt64(L, 1, userId) || !luaToInt64(L, 2, subKey)) {
        LogError("[Lua setDBData] bad user id / sub key (arg1=%s arg2=%s)",
                 luaL_typename(L, 1), luaL_typename(L, 2));
        return 0;
    }

    std::string data;
    switch (lua_type(L, 3)) {
        case LUA_TSTRING: {
            size_t len = 0;
            const char* s = lua_tolstring(L, 3, &len);
            data.assign(s ? s : "", s ? len : 0);
            break;
        }
        case LUA_TNUMBER:
            data = luaNumberToString(lua_tonumber(L, 3));
            break;
        case LUA_TBOOLEAN:
            data = lua_toboolean(L, 3) ? "true" : "false";
            break;
        case LUA_TTABLE:
            if (!luaValueToJson(L, 3, data, 0)) {
                LogError("[Lua setDBData] cannot convert table to JSON: type=%s user=%lld sub=%lld",
                         g_dbGameType.c_str(), userId, subKey);
                return 0;
            }
            break;
        default:
            data.clear();
            break;
    }

    ensureSqliteInit();
    SqliteDB::getInstance()->setDBData(g_dbGameType, userId, (int)subKey, data);
    return 0;
}

static void deliverDBData(lua_State* L, long long userId, int subKey, const std::string& data) {
    if (luaEventBegin(L, "GetDataFromDBEvent")) {
        lua_pushinteger(L, (lua_Integer)userId);
        lua_pushinteger(L, (lua_Integer)subKey);
        lua_pushlstring(L, data.c_str(), data.size());
        luaEventEnd(L, 3, 0, "GetDataFromDBEvent");
    }
}

static int getDBData(lua_State* L) {
    long long userId = 0;
    long long subKey = 0;
    if (!luaToInt64(L, 1, userId) || !luaToInt64(L, 2, subKey)) {
        LogError("[Lua getDBData] bad user id / sub key (arg1=%s arg2=%s)",
                 luaL_typename(L, 1), luaL_typename(L, 2));
        lua_pushstring(L, "");
        return 1;
    }
    ensureSqliteInit();
    bool found = false;
    std::string data = SqliteDB::getInstance()->getDBData(g_dbGameType, userId, (int)subKey, found);
    deliverDBData(L, userId, (int)subKey, data);
    // Also returned as a value, for scripts that read the result directly.
    lua_pushlstring(L, data.c_str(), data.size());
    return 1;
}

static int getDBDataByGameType(lua_State* L) {
    std::string gameType = "default";
    if (lua_isstring(L, 1)) {
        const char* t = lua_tostring(L, 1);
        if (t && *t) gameType = t;
    }
    long long userId = 0;
    long long subKey = 0;
    if (!luaToInt64(L, 2, userId) || !luaToInt64(L, 3, subKey)) {
        LogError("[Lua getDBDataByGameType] bad user id / sub key (arg2=%s arg3=%s)",
                 luaL_typename(L, 2), luaL_typename(L, 3));
        lua_pushstring(L, "");
        return 1;
    }
    ensureSqliteInit();
    bool found = false;
    std::string data = SqliteDB::getInstance()->getDBData(gameType, userId, (int)subKey, found);
    deliverDBData(L, userId, (int)subKey, data);
    lua_pushlstring(L, data.c_str(), data.size());
    return 1;
}

void registerLuaStubs(lua_State* L) {
    // HostApi table
    lua_newtable(L);

    // log function
    lua_pushcclosure(L, [](lua_State* L) -> int {
        const char* s = lua_tostring(L, 1);
        LogInfo("[HostApi.log] %s", s ? s : "");
        return 0;
    }, 0);
    lua_setfield(L, -2, "log");

    // Register HostApi functions so scripts can send messages
    lua_pushcclosure(L, sendCommonTip, 0);
    lua_setfield(L, -2, "sendCommonTip");
    lua_pushcclosure(L, sendCommonTipByType, 0);
    lua_setfield(L, -2, "sendCommonTipByType");
    lua_pushcclosure(L, broadcastMsg, 0);
    lua_setfield(L, -2, "broadCastMsg");
    lua_pushcclosure(L, broadcastMsgByType, 0);
    lua_setfield(L, -2, "broadCastMsgByType");
    lua_pushcclosure(L, sendGameStatus, 0);
    lua_setfield(L, -2, "sendGameStatus");
    lua_pushcclosure(L, sendSelectRoleData, 0);
    lua_setfield(L, -2, "sendSelectRoleData");

    // showPersonalShop(rakssId) - shows the personal shop icon on mobile clients
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 rakssId = 0;
        if (lua_isnumber(L, 1)) rakssId = (ui64)lua_tointeger(L, 1);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (!mp) return 0;
        if (rakssId == 0) {
            for (auto& entry : Server::Instance()->getNetwork()->getPlayers())
                mp->sendShowPersonalShop(entry.second->getRakssid());
        } else {
            mp->sendShowPersonalShop(rakssId);
        }
        return 0;
    }, 0);
    lua_setfield(L, -2, "showPersonalShop");
    lua_pushcclosure(L, [](lua_State* L) -> int {
        ui64 rakssId = 0;
        if (lua_isnumber(L, 1)) rakssId = (ui64)lua_tointeger(L, 1);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (!mp) return 0;
        if (rakssId == 0) {
            for (auto& entry : Server::Instance()->getNetwork()->getPlayers())
                mp->sendShowPersonalShop(entry.second->getRakssid());
        } else {
            mp->sendShowPersonalShop(rakssId);
        }
        return 0;
    }, 0);
    lua_setfield(L, -2, "sendShowPersonalShop");
    lua_pushcclosure(L, broadcastMsg, 0);
    lua_setfield(L, -2, "sendResetGame");
    lua_pushcclosure(L, resetPos, 0);
    lua_setfield(L, -2, "resetPos");
    lua_pushcclosure(L, resetPosWithYaw, 0);
    lua_setfield(L, -2, "resetPosWithYaw");
    lua_pushcclosure(L, sendPlaySound, 0);
    lua_setfield(L, -2, "sendPlaySound");
    lua_pushcclosure(L, sendStartGame, 0);
    lua_setfield(L, -2, "sendStartGame");
    lua_pushcclosure(L, sendGameover, 0);
    lua_setfield(L, -2, "sendGameover");
    lua_pushcclosure(L, sendSettlement, 0);
    lua_setfield(L, -2, "sendSettlement");
    lua_pushcclosure(L, sendKillMsg, 0);
    lua_setfield(L, -2, "sendKillMsg");

    lua_pushcclosure(L, startDBService, 0);
    lua_setfield(L, -2, "startDBService");
    lua_pushcclosure(L, startDBServiceByGameType, 0);
    lua_setfield(L, -2, "startDBServiceByGameType");
    lua_pushcclosure(L, setServerGameType, 0);
    lua_setfield(L, -2, "setServerGameType");
    lua_pushcclosure(L, setDBData, 0);
    lua_setfield(L, -2, "setDBData");
    lua_pushcclosure(L, getDBData, 0);
    lua_setfield(L, -2, "getDBData");
    lua_pushcclosure(L, getDBDataByGameType, 0);
    lua_setfield(L, -2, "getDBDataByGameType");

    // sendPlayerTeamInfo(json) -> S2CPacketAllPlayerTeamInfo for mobile peers
    lua_pushcclosure(L, [](lua_State* L) -> int {
        const char* result = lua_isstring(L, 1) ? lua_tostring(L, 1) : "[]";
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp)
            mp->sendTeamInfo(std::string(result ? result : "[]"));
        return 0;
    }, 0);
    lua_setfield(L, -2, "sendPlayerTeamInfo");

    // addCommodity(index, type, goodsTable)
    lua_pushcclosure(L, [](lua_State* L) -> int {
        int index = (int)luaL_optinteger(L, 1, 0);
        int type = (int)luaL_optinteger(L, 2, 0);
        MobileProtocol::Good good;
        if (lua_istable(L, 3)) {
            lua_getfield(L, 3, "itemId"); if (lua_isnumber(L, -1)) good.itemId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "itemMeta"); if (lua_isnumber(L, -1)) good.itemMeta = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "itemNum"); if (lua_isnumber(L, -1)) good.itemNum = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "coinId"); if (lua_isnumber(L, -1)) good.coinId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "blockymodsPrice"); if (lua_isnumber(L, -1)) good.blockymodsPrice = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "blockmanPrice"); if (lua_isnumber(L, -1)) good.blockmanPrice = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "limit"); if (lua_isnumber(L, -1)) good.limit = (int)lua_tointeger(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "desc"); if (lua_isstring(L, -1)) good.desc = lua_tostring(L, -1); lua_pop(L, 1);
            lua_getfield(L, 3, "image"); if (lua_isstring(L, -1)) good.icon = lua_tostring(L, -1); lua_pop(L, 1);
        }
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) mp->addCommodity(index, type, good);
        return 0;
    }, 0);
    lua_setfield(L, -2, "addCommodity");

    // changeCommodityList(entityId, rakssid, index)
    lua_pushcclosure(L, [](lua_State* L) -> int {
        i32 entityId = (i32)luaL_optinteger(L, 1, 0);
        ui64 sid = (ui64)luaL_optinteger(L, 2, 0);
        int index = (int)luaL_optinteger(L, 3, 0);
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (mp) mp->changeCommodityList(entityId, sid, index);
        return 0;
    }, 0);
    lua_setfield(L, -2, "changeCommodityList");

    // setGunSetting(settingTable)
    lua_pushcclosure(L, [](lua_State* L) -> int {
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (!mp || !lua_istable(L, 1)) return 0;
        int gunId = 0, maxBullet = 0;
        lua_getfield(L, 1, "gunId"); if (lua_isnumber(L, -1)) gunId = (int)lua_tointeger(L, -1); lua_pop(L, 1);
        lua_getfield(L, 1, "maxBulletNum"); if (lua_isnumber(L, -1)) maxBullet = (int)lua_tointeger(L, -1); lua_pop(L, 1);
        mp->setGunMaxBullet(gunId, maxBullet);
        return 0;
    }, 0);
    lua_setfield(L, -2, "setGunSetting");

    // setBulletClipSetting(bulletId, capacity)
    lua_pushcclosure(L, [](lua_State* L) -> int {
        auto mp = Server::Instance()->getNetwork()->getMobileProtocol();
        if (!mp) return 0;
        int bulletId = (int)luaL_optinteger(L, 1, 0);
        int capacity = (int)luaL_optinteger(L, 2, 0);
        mp->setBulletCapacity(bulletId, capacity);
        return 0;
    }, 0);
    lua_setfield(L, -2, "setBulletClipSetting");

    // Additional no-op functions that scripts might call
    const char* noop_funcs[] = {
        "stopServer", "addCoinMapping",
        "setMaxInventorySize",
        "setPlayerKnockBackCoefficient",
        "setSneakShowName",
        "setBreakBlockSoon", "setCanDamageItem", "showBuyRespawn", "setBlockAttr",
        "setToolAttr", "showGoNpcMerchant", "ZScore", "ZIncrBy", "ZRange",
        "ZExpireat", "ZRemove", "startRedisDBService", "setRedisDBHost",
        "sendRankData", "syncSetBlock", "setAttackCoefficientX", "sendChangeAircraftUI",
        "setFallingSpeed", "setMedichineHealAmount", "sendMemberLeftAndKill",
        "changeSkillType", "sendShowHideAndSeekBtnStatus", "syncGameTimeShowUi",
        "createArrowTipMark", "setDBLogData", "setDisableSelectEntity",
        "sendPickUpItemOrder", "refreshActor", "changePlayerPerspece",
        "setNeedFoodStats", "updateManorInfo", "showPlayerOperation",
        "updateRealTimeRankInfo", "updateMonsterInfo", "updateBossBloodStrip",
        "setGunFireIsNeedBullet", "addMonsterSetting", "addSkillEffect",
        "showUpgradeResourceUI", "sendChangeAircraftUI", "setAllowHeadshot",
        "sendCallOnManorResetClient", "sendRanchGain", "showRanchExTip",
        "showRanchExCurrentItemInfo", "showRanchExItem", "sendRanchOrderHelpResult",
        "sendGotoOtherGame", "sendRanchUnlockItem", "sendMailReceiveResult",
        "sendGiveGiftResult", "sendOpenChest", "sendReleaseManor",
        "platformOrderDispose", "sendRanchWarehouseResult", "sendAppExpResult",
        "setBlockmanEmptyHitTimes", "sendOccupationUnlock", "sendBuyFlying",
        "sendKeepItemTip", "showBuildGrade", "showBuildGuessResult",
        "showBuildGuessUi", "sendGameSettlementExtra", "closeBGM",
        "updateTeamResources", "setHideClouds", "showConsumeCoinTip",
        "updateBuildProgress", "setFoodHeal", "setEntityItemLife",
        "setCanCloseChest", "setShowGunEffectWithSingle", "sendEnterOtherGame",
        "setAutoShootEnable", "setDisarmament",
        "setPlayerOpacity", "sendOpenPixelLvUp", "sendOpenPixelResult",
        "sendPlayerCurrentSeasonInfo", "sendPlayerLastSeasonInfo",
        "thirdPersonDistance", "sendBirdAddScore", "sendBirdReceiveTaskResult",
        "sendBirdSimulatorStoreItem", "sendBirdSimulatorTaskItem",
        "sendBirdSimulatorPersonStoreTab", "random", "changeGuideArrowStatus",
        NULL
    };
    for (int i = 0; noop_funcs[i] != NULL; i++) {
        lua_pushcclosure(L, lua_nop, 0);
        lua_setfield(L, -2, noop_funcs[i]);
    }

    // Missing methods must resolve to a callable no-op closure.  Setting
    // __index to lua_nop directly would return nil (0 results), so any
    // unregistered HostApi call from a game script would abort the script.
    lua_newtable(L);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_pushcclosure(L, lua_nop, 0);
        return 1;
    }, 0);
    lua_setfield(L, -2, "__index");
    lua_setmetatable(L, -2);

    lua_setglobal(L, "HostApi");

    // The reimplementation has no item database, but game scripts call
    // Item.getItemById(id):getItemStackLimit() when they fill a chest. Without
    // this, Item resolves through the _G fallback to a no-op and returns nil,
    // which crashes InventoryUtil.randomItem. Return a small item object.
    lua_newtable(L);
    lua_pushcclosure(L, [](lua_State* L) -> int {
        lua_newtable(L);
        lua_pushcclosure(L, [](lua_State* L) -> int {
            lua_pushinteger(L, 64); // max stack size for every item
            return 1;
        }, 0);
        lua_setfield(L, -2, "getItemStackLimit");
        lua_pushcclosure(L, [](lua_State* L) -> int {
            lua_pushinteger(L, 64);
            return 1;
        }, 0);
        lua_setfield(L, -2, "getMaxStackSize");
        return 1;
    }, 0);
    lua_setfield(L, -2, "getItemById");
    lua_setglobal(L, "Item");

    // Create an event callback registry and real event tables whose
    // registerCallBack stores the Lua callback under the event name.
    lua_newtable(L);
    lua_setglobal(L, "__event_callbacks");

    const char* eventNames[] = {
        "GameInitEvent", "PlayerLoginEvent", "PlayerLogoutEvent", "PlayerDieEvent",
        "PlayerAttackedEvent", "PlayerMoveEvent", "PlayerDynamicAttrEvent",
        "PlayerDynamicAttrAndManorInfoEvent", "ChestOpenEvent", "BlockBreakEvent",
        "BlockBreakWithMetaEvent", "BlockBreakWithGunEvent", "BlockStartBreakEvent",
        "BlockAbortBreakEvent", "BlockTNTExplodeEvent", "BlockTNTExplodeBreakBlockEvent",
        "PlayerPlaceBlockEvent", "PlayerFirstSpawnEvent", "PlayerRespawnEvent",
        "PlayerExchangeItemEvent", "PlayerChangeItemInHandEvent",
        "PlayerUseThrowableItemEvent", "PlayerReadyEvent", "GetDataFromDBEvent",
        "PlayerSelectRoleEvent",
        "GetDataFromDBErrorEvent", "HttpResponseEvent", "CustomTipMsgEvent", NULL
    };
    for (int ei = 0; eventNames[ei]; ei++) {
        lua_newtable(L);
        lua_pushstring(L, eventNames[ei]);
        lua_pushcclosure(L, [](lua_State* L) -> int {
            const char* ev = lua_tostring(L, lua_upvalueindex(1));
            // Scripts use both forms:
            //   Event.registerCallBack(func)      -> func is arg 1
            //   Event:registerCallBack(func)      -> self is arg 1, func is arg 2
            //   BaseListener.registerCallBack(Event, func) -> func is arg 2
            int fnIdx = lua_isfunction(L, 1) ? 1 : (lua_isfunction(L, 2) ? 2 : 0);
            if (fnIdx == 0)
                return 0;
            lua_getglobal(L, "__event_callbacks");
            if (lua_istable(L, -1)) {
                lua_pushvalue(L, fnIdx);
                lua_setfield(L, -2, ev);
            }
            lua_pop(L, 1);
            return 0;
        }, 1);
        lua_setfield(L, -2, "registerCallBack");
        lua_setglobal(L, eventNames[ei]);
    }

    // Set up a global metatable on _G so ANY undefined global returns a stub table
    // with registerCallBack available.
    lua_pushvalue(L, LUA_GLOBALSINDEX);  // _G
    lua_newtable(L);                       // metatable for _G
    lua_pushcclosure(L, [](lua_State* L) -> int {
        // __index metamethod: called when a global is accessed and is nil.
        // Return a stub table with registerCallBack available.
        lua_newtable(L);                    // the stub table
        lua_pushcclosure(L, lua_nop, 0);
        lua_setfield(L, -2, "registerCallBack");
        // Make missing methods no-op functions via __index.
        lua_newtable(L);
        lua_pushcclosure(L, [](lua_State* L) -> int {
            lua_pushcclosure(L, lua_nop, 0);
            return 1;
        }, 0);
        lua_setfield(L, -2, "__index");
        lua_setmetatable(L, -2);
        // memoize in the parent table so identity stays stable
        lua_pushvalue(L, 2);               // key
        lua_pushvalue(L, -2);              // stub (copy)
        lua_settable(L, 1);                // parent[key] = stub
        return 1;
    }, 0);
    lua_setfield(L, -2, "__index");
    lua_setmetatable(L, -2);
    lua_pop(L, 1);
}

// Message handler for lua_pcall: converts the error object into a traceback
// while the failing frames are still on the stack.
static int luaTracebackHandler(lua_State* L) {
    lua_getglobal(L, "debug");
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "traceback");
        lua_remove(L, -2);
        if (lua_isfunction(L, -1)) {
            lua_pushvalue(L, 1);
            lua_pushinteger(L, 1);
            lua_call(L, 2, 1);
            return 1;
        }
        lua_pop(L, 1);
    } else {
        lua_pop(L, 1);
    }
    lua_settop(L, 1);
    return 1;
}

bool luaEventBegin(lua_State* L, const char* eventName) {
    lua_getglobal(L, "__event_callbacks");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        return false;
    }
    lua_getfield(L, -1, eventName);
    lua_remove(L, -2);
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 1);
        return false;
    }
    // Push a traceback message handler underneath the callback so luaEventEnd
    // can report the failing script line.
    lua_pushcclosure(L, luaTracebackHandler, 0);
    lua_insert(L, -2);
    return true;
}

void luaEventEnd(lua_State* L, int nargs, int nresults, const char* eventName) {
    // luaEventBegin left the traceback handler right below the callback.
    int msgh = -(nargs + 2);
    int rc = lua_pcall(L, nargs, nresults, msgh);
    // The message handler stays on the stack below the results/error.
    lua_remove(L, (rc == 0) ? -(nresults + 1) : -2);
    if (rc != 0) {
        const char* err = lua_tostring(L, -1);
        if (eventName)
            LogError("[Lua event %s] %s", eventName, err ? err : "unknown");
        else
            LogError("[Lua event] %s", err ? err : "unknown");
        lua_pop(L, 1);
    }
}