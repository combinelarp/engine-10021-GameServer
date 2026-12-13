#pragma once
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}
void registerSecTimer(lua_State* L);
void updateSecTimers();