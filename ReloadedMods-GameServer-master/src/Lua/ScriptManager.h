#pragma once
#include "TypeDef.h"
#include "Lua/LuaEngine.h"

class ScriptManager
{
public:
    static ScriptManager* getInstance()
    {
        static ScriptManager obj;
        return &obj;
    }

    // Load Common (lib) and game (JailBreak) scripts.
    // commonPath: path to Common base (e.g. .../Script/Common)
    // gamePath: path to game src (e.g. .../Script/g1001_g1030/JailBreak/src)
    void loadScripts(const char* commonPath, const char* gamePath);

private:
    ScriptManager() {}
};