#pragma once
#include "TypeDef.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}
#include "Log/Logger.h"

class LuaEngine
{
public:
    static LuaEngine *getInstance()
    {
        static LuaEngine obj;
        return &obj;
    }

    lua_State * getLuaState() { return m_L; }

    void Load(const char *path);

    void addScriptDir(const char *path);

    bool isLoadSuc() { return m_loadSuc; }

    // constructor defined in LuaEngine.cpp
    LuaEngine();

    void init();

    static int l_print(lua_State* L);

private:
    lua_State *m_L;
    bool   m_loadSuc = false;
};