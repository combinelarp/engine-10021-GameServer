#pragma once
#include "TypeDef.h"

// Loads spawn position from a map's config.yml file.
// Returns true if a position was found, false otherwise.
bool loadSpawnPosFromConfigYml(const String& mapFolder, int& x, int& y, int& z);