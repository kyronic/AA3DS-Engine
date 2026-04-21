#pragma once
#include "box2d/include/box2d/box2d.h"
#include "Actor.h"
#include <string>

class Rigidbody {
public:
    //public properties
    float x = 0.0f;
    float y = 0.0f;
    std::string body_type = "dynamic";
    std::string collider_type = "box";
    std::string trigger_type = "box";
    bool precise = true;
    float trigger_width = 1.0f;
    float trigger_height = 1.0f;
    float trigger_radius = 0.5f;
    float gravity_scale = 1.0f;
    float density = 1.0f;
    float angular_friction = 0.3f;
    float rotation = 0.0f;
    bool has_collider = true;
    bool has_trigger = true;
    float width = 1.0f;
    float height = 1.0f;
    float radius = 0.5f;
    float friction = 0.3f;
    float bounciness = 0.3f;


    //internal properties to store info about body
    b2Body* body = nullptr;
    Actor* actor = nullptr;
    std::string key = "";
    bool enabled = true;


    void OnStart();
    void OnDestroy();

    void AddForce(b2Vec2 force);
    void SetVelocity(b2Vec2 velocity);
    void SetPosition(b2Vec2 position);
    void SetRotation(float degrees_clockwise);
    void SetAngularVelocity(float degrees_clockwise);
    void SetGravityScale(float custom_gravity_scale);
    void SetUpDirection(b2Vec2 direction);
    void SetRightDirection(b2Vec2 direction);

    b2Vec2 GetVelocity();
    float GetAngularVelocity();
    float GetGravityScale();
    b2Vec2 GetUpDirection();
    b2Vec2 GetRightDirection();
    b2Vec2 GetPosition();
    float GetRotation();

};