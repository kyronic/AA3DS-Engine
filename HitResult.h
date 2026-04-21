#pragma once
#include "box2d/include/box2d/box2d.h"

//forward declarations avoid include errors
class Actor;

class HitResult {
public:
    Actor* actor = nullptr;
    b2Vec2 point;
    b2Vec2 normal;
    bool is_trigger = false;
    float fraction = 0.0f;
};