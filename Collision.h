#pragma once
#include "box2d/include/box2d/box2d.h"

class Actor;

class Collision {
public:
    Actor* other;
    b2Vec2 point;
    b2Vec2 relative_velocity;
    b2Vec2 normal;

    Collision(Actor* other_actor, b2Vec2 pt, b2Vec2 rel_vel, b2Vec2 norm) {
        other = other_actor;
        point = pt;
        relative_velocity = rel_vel;
        normal = norm;
    }
};