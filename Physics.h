#pragma once
#include "box2d/include/box2d/box2d.h"
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"

class Physics {
public:
    static luabridge::LuaRef Raycast(b2Vec2 pos, b2Vec2 dir, float dist);
    static luabridge::LuaRef RaycastAll(b2Vec2 pos, b2Vec2 dir, float dist);
};