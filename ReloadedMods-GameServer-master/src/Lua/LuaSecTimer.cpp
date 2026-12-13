#include "LuaSecTimer.h"
#include "Log/Logger.h"

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

#include <map>
#include <chrono>

struct SecTimerEntry {
    int id;
    bool started = false;
    bool stopped = false;
    int ticks = 0;
    long long lastUpdateMs = 0;
    int ref = LUA_NOREF;
};

static lua_State* g_L = nullptr;
static std::map<int, SecTimerEntry> g_timers;
static int g_idacc = 1;

static long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static int sec_createTimer(lua_State* L) {
    if (lua_type(L, 1) != LUA_TFUNCTION) {
        lua_pushinteger(L, 0);
        return 1;
    }
    int ref = luaL_ref(L, LUA_REGISTRYINDEX);
    SecTimerEntry e;
    e.id = g_idacc++;
    e.ref = ref;
    e.lastUpdateMs = nowMs();
    g_timers[e.id] = e;
    lua_pushinteger(L, e.id);
    return 1;
}

static int sec_startTimer(lua_State* L) {
    int id = (int)luaL_checkinteger(L, 1);
    auto it = g_timers.find(id);
    if (it != g_timers.end()) {
        it->second.started = true;
        it->second.lastUpdateMs = nowMs();
    }
    return 0;
}

static int sec_stopTimer(lua_State* L) {
    int id = (int)luaL_checkinteger(L, 1);
    auto it = g_timers.find(id);
    if (it != g_timers.end()) {
        it->second.stopped = true;
    }
    return 0;
}

void registerSecTimer(lua_State* L) {
    g_L = L;
    lua_newtable(L);

    lua_pushcclosure(L, sec_createTimer, 0);
    lua_setfield(L, -2, "createTimer");

    lua_pushcclosure(L, sec_startTimer, 0);
    lua_setfield(L, -2, "startTimer");

    lua_pushcclosure(L, sec_stopTimer, 0);
    lua_setfield(L, -2, "stopTimer");

    lua_setglobal(L, "SecTimer");
}

void updateSecTimers() {
    if (!g_L) return;
    long long now = nowMs();
    for (auto& kv : g_timers) {
        SecTimerEntry& t = kv.second;
        if (!t.started || t.stopped) continue;
        if (now - t.lastUpdateMs >= 1000) {
            t.ticks += 1;
            t.lastUpdateMs += 1000;
            lua_rawgeti(g_L, LUA_REGISTRYINDEX, t.ref);
            if (lua_isfunction(g_L, -1)) {
                lua_pushinteger(g_L, t.ticks);
                if (lua_pcall(g_L, 1, 0, 0) != 0) {
                    const char* err = lua_tostring(g_L, -1);
                    LogError("[SecTimer] callback error: %s", err ? err : "unknown");
                    lua_pop(g_L, 1);
                }
            } else {
                lua_pop(g_L, 1);
            }
        }
    }
}