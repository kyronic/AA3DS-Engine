#include "Rigidbody.h"
#include "SceneDB.h"
#include "glm/glm.hpp"

void Rigidbody::OnStart() {
    //creating world
    if (SceneDB::physics_world == nullptr) {
        SceneDB::physics_world = new b2World(b2Vec2(0.0f, 9.8f));
        SceneDB::physics_listener = new PhysicsListener();
        SceneDB::physics_world->SetContactListener(SceneDB::physics_listener);
    }

    //initializing body parameters
    b2BodyDef bodyDef;
    if (body_type == "dynamic") {
        bodyDef.type = b2_dynamicBody;
    }
    else if (body_type == "static") {
        bodyDef.type = b2_staticBody;
    }
    else if (body_type == "kinematic") {
        bodyDef.type = b2_kinematicBody;
    }

    bodyDef.position.Set(x, y);

    bodyDef.angle = rotation * (b2_pi / 180.0f);
    bodyDef.bullet = precise;
    bodyDef.angularDamping = angular_friction;
    bodyDef.gravityScale = gravity_scale;

    //put the body in the world atp
    body = SceneDB::physics_world->CreateBody(&bodyDef);

    if (has_collider) {
        b2FixtureDef colliderDef;
        colliderDef.density = density;
        colliderDef.friction = friction;
        colliderDef.restitution = bounciness;

        b2PolygonShape boxShape;
        b2CircleShape circleShape;

        if (collider_type == "box") {
            boxShape.SetAsBox(width * 0.5f, height * 0.5f);
            colliderDef.shape = &boxShape;
        }
        else if (collider_type == "circle") {
            circleShape.m_radius = radius;
            colliderDef.shape = &circleShape;
        }

        colliderDef.userData.pointer = reinterpret_cast<uintptr_t>(actor);

        body->CreateFixture(&colliderDef);
    }

    if (has_trigger) {
        b2FixtureDef triggerDef;
        triggerDef.isSensor = true;
        triggerDef.density = density;

        b2PolygonShape boxShape;
        b2CircleShape circleShape;

        if (trigger_type == "box") {
            boxShape.SetAsBox(trigger_width * 0.5f, trigger_height * 0.5f);
            triggerDef.shape = &boxShape;
        }
        else if (trigger_type == "circle") {
            circleShape.m_radius = trigger_radius;
            triggerDef.shape = &circleShape;
        }

        triggerDef.userData.pointer = reinterpret_cast<uintptr_t>(actor);

        body->CreateFixture(&triggerDef);
    }

    if (!has_collider && !has_trigger) {
        b2PolygonShape phantomShape;
        phantomShape.SetAsBox(width * 0.5f, height * 0.5f);

        b2FixtureDef phantomDef;
        phantomDef.shape = &phantomShape;
        phantomDef.density = density;
        phantomDef.isSensor = true;

        body->CreateFixture(&phantomDef);
    }
}

void Rigidbody::OnDestroy() {
    if (body != nullptr && SceneDB::physics_world != nullptr) {
        SceneDB::physics_world->DestroyBody(body);
        body = nullptr;
    }
}

void Rigidbody::AddForce(b2Vec2 force) {
    if (body) {
        body->ApplyForceToCenter(force, true);
    }
}

void Rigidbody::SetVelocity(b2Vec2 velocity) {
    if (body) {
        body->SetLinearVelocity(velocity);
    }
}

void Rigidbody::SetPosition(b2Vec2 position) {
    if (body) {
        body->SetTransform(position, body->GetAngle());
    }
    else {
        x = position.x;
        y = position.y;
    }
}

void Rigidbody::SetRotation(float degrees_clockwise) {
    if (body) {
        body->SetTransform(body->GetPosition(), degrees_clockwise * (b2_pi / 180.0f));
    }
    else {
        rotation = degrees_clockwise;
    }
}

void Rigidbody::SetAngularVelocity(float degrees_clockwise) {
    if (body) {
        body->SetAngularVelocity(degrees_clockwise * (b2_pi / 180.0f));
    }
}

void Rigidbody::SetGravityScale(float custom_gravity_scale) {
    if (body) {
        body->SetGravityScale(custom_gravity_scale);
    }
    //syncing properties
    gravity_scale = custom_gravity_scale;
}

void Rigidbody::SetUpDirection(b2Vec2 direction) {
    if (body) {
        direction.Normalize();
        float angle = glm::atan(direction.x, -direction.y);
        body->SetTransform(body->GetPosition(), angle);
    }
}

void Rigidbody::SetRightDirection(b2Vec2 direction) {
    if (body) {
        direction.Normalize();
        float angle = glm::atan(direction.x, -direction.y) - (b2_pi / 2.0f);
        body->SetTransform(body->GetPosition(), angle);
    }
}

b2Vec2 Rigidbody::GetVelocity() {
    if (body) {
        return body->GetLinearVelocity();
    }
    return b2Vec2(0.0f, 0.0f);
}

float Rigidbody::GetAngularVelocity() {
    if (body) {
        return body->GetAngularVelocity() * (180.0f / b2_pi);
    }
    return 0.0f;
}

float Rigidbody::GetGravityScale() {
    if (body) {
        return body->GetGravityScale();
    }
    return gravity_scale;
}

b2Vec2 Rigidbody::GetUpDirection() {
    if (body) {
        float angle = body->GetAngle();
        return b2Vec2(glm::sin(angle), -glm::cos(angle));
    }
    return b2Vec2(0.0f, -1.0f);
}

b2Vec2 Rigidbody::GetRightDirection() {
    if (body) {
        float angle = body->GetAngle();
        return b2Vec2(glm::cos(angle), glm::sin(angle));
    }
    return b2Vec2(1.0f, 0.0f);
}

b2Vec2 Rigidbody::GetPosition() {
    if (body) {
        return body->GetPosition();
    }
    return b2Vec2(x , y);
}

float Rigidbody::GetRotation() {
    if (body) {
        //convert back to degrees for lua
        return body->GetAngle() * (180.0f / b2_pi);
    }
    return rotation;
}