#include "ScriptManager.h"
#include "Lua/LuaEngine.h"
#include "Log/Logger.h"

void ScriptManager::loadScripts(const char* commonPath, const char* gamePath)
{
    LuaEngine* engine = LuaEngine::getInstance();
    lua_State* L = engine->getLuaState();

    // Add both script directories to package.path.
    engine->addScriptDir(commonPath);
    engine->addScriptDir(gamePath);

    // Set a global GamePath used by some scripts.
    lua_pushstring(L, gamePath);
    lua_setglobal(L, "GamePath");

    // Load the game's ScriptMain.lua
    std::string mainPath = std::string(gamePath) + "/ScriptMain.lua";
    LogInfo("Loading script: %s", mainPath.c_str());
    engine->Load(mainPath.c_str());

    if (engine->isLoadSuc()) {
        LogInfo("Scripts loaded successfully");
    } else {
        LogWarn("Scripts may not have loaded fully");
    }
}