#pragma once
#include "TypeDef.h"

// Minimal Vector3 & Vector3i types for Lua registration (matching BMGO layout).
struct Vector3i {
    int x, y, z;
    Vector3i() : x(0), y(0), z(0) {}
    Vector3i(int x, int y, int z) : x(x), y(y), z(z) {}
};

struct Vector3 {
    float x, y, z;  // float to match BMGO
    Vector3() : x(0), y(0), z(0) {}
    Vector3(real32 x, real32 y, real32 z) : x(x), y(y), z(z) {}
};