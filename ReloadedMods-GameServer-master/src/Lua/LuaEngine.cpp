#include "LuaEngine.h"
#include "LuaStubs.h"
#include "LuaTypeReg.h"
#include "LuaSecTimer.h"
#include "LuaRegister/3rd/lbitop.h"
#include "Log/Logger.h"

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

LuaEngine::LuaEngine() { init(); }

void LuaEngine::init()
{
    m_L = luaL_newstate();
    luaL_openlibs(m_L);

    // lbitop
    luaopen_bitop(m_L);

    // Register stub globals so scripts can reference HostApi etc.
    registerLuaStubs(m_L);
    // Register Lua types (Vector3, Vector3i, ...)
    registerLuaTypes(m_L);
    registerSecTimer(m_L);

    lua_pushcclosure(m_L, l_print, 0);
    lua_setglobal(m_L, "print");

    m_loadSuc = true;
}

void LuaEngine::addScriptDir(const char *path)
{
    lua_getglobal(m_L, "package");
    lua_getfield(m_L, -1, "path");
    const char* cur_path = lua_tostring(m_L, -1);
    if (cur_path) {
        lua_pushfstring(m_L, "%s;%s/?.lua;%s/?/init.lua", cur_path, path, path);
    } else {
        lua_pushfstring(m_L, "%s/?.lua;%s/?/init.lua", path, path);
    }
    lua_setfield(m_L, -3, "path");
    lua_pop(m_L, 2);
}

int LuaEngine::l_print(lua_State* L)
{
    int n = lua_gettop(L);
    String str = "";
    for (int i = 1; i <= n; i++)
    {
        const char * s = lua_tostring(L, i);
        if (s)
            str += s;
        else
            str += luaL_typename(L, i);
        if (i < n)
            str += '\t';
    }
    LogInfo("[Lua] %s", str.c_str());
    return 0;
}

void LuaEngine::Load(const char *path)
{
    if (luaL_loadfile(m_L, path) != 0) {
        LogError("[Lua] loadfile error: %s", lua_tostring(m_L, -1));
        lua_pop(m_L, 1);
        return;
    }
    if (lua_pcall(m_L, 0, 0, 0) != 0) {
        LogError("[Lua] pcall error: %s", lua_tostring(m_L, -1));
        lua_pop(m_L, 1);
    }
}