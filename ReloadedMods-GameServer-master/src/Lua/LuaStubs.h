#pragma once
#include "TypeDef.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

// Registers global stub tables (HostApi, PlayerManager, etc.) that return no-op
// functions for any missing key, so scripts can load/run without full engine support.
void registerLuaStubs(lua_State* L);

// Event callback helpers. luaEventBegin pushes the registered callback for
// eventName onto the stack and returns true if one exists. The caller then
// pushes arguments and calls luaEventEnd to pcall and clean up.
bool luaEventBegin(lua_State* L, const char* eventName);
void luaEventEnd(lua_State* L, int nargs, int nresults = 0, const char* eventName = nullptr);