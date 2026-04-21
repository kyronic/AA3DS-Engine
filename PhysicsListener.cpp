#include "PhysicsListener.h"
#include "Actor.h"
#include "Collision.h"

void PhysicsListener::BeginContact(b2Contact* contact) {
    b2Fixture* fixtureA = contact->GetFixtureA();
    b2Fixture* fixtureB = contact->GetFixtureB();

    if (fixtureA->IsSensor() != fixtureB->IsSensor()) {
        return;
    }

    //retrieving the pointers that were tagged
    Actor* actorA = reinterpret_cast<Actor*>(fixtureA->GetUserData().pointer);
    Actor* actorB = reinterpret_cast<Actor*>(fixtureB->GetUserData().pointer);

    if (!actorA || !actorB) {
        return;
    }

    b2WorldManifold worldManifold;
    contact->GetWorldManifold(&worldManifold);
    b2Vec2 point = worldManifold.points[0];
    b2Vec2 normal = worldManifold.normal;

    b2Vec2 velA = fixtureA->GetBody()->GetLinearVelocity();
    b2Vec2 velB = fixtureB->GetBody()->GetLinearVelocity();

    b2Vec2 sentinel(-999.0f, -999.0f);

    //actor A component calls
    if (fixtureA->IsSensor()) {
        Collision collA(actorB, sentinel, velA - velB, sentinel);
        actorA->OnTriggerEnter(collA);
    }
    else {
        Collision collA(actorB, point, velA - velB, normal);
        actorA->OnCollisionEnter(collA);
    }

    //actor B component calls
    if (fixtureB->IsSensor()) {
        Collision collB(actorA, sentinel, velA - velB, sentinel);
        actorB->OnTriggerEnter(collB);
    }
    else {
        Collision collB(actorA, point, velA - velB, normal);
        actorB->OnCollisionEnter(collB);
    }

}

void PhysicsListener::EndContact(b2Contact* contact) {
    b2Fixture* fixtureA = contact->GetFixtureA();
    b2Fixture* fixtureB = contact->GetFixtureB();

    if (fixtureA->IsSensor() != fixtureB->IsSensor()) {
        return;
    }

    //retrieving the pointers that were tagged
    Actor* actorA = reinterpret_cast<Actor*>(fixtureA->GetUserData().pointer);
    Actor* actorB = reinterpret_cast<Actor*>(fixtureB->GetUserData().pointer);

    if (!actorA || !actorB) {
        return;
    }

    b2Vec2 velA = fixtureA->GetBody()->GetLinearVelocity();
    b2Vec2 velB = fixtureB->GetBody()->GetLinearVelocity();

    //non valid values added here
    b2Vec2 sentinel(-999.0f, -999.0f);

    //actor A component calls
    Collision collA(actorB, sentinel, velA - velB, sentinel);
    if (fixtureA->IsSensor()) {
        actorA->OnTriggerExit(collA);
    }
    else {
        actorA->OnCollisionExit(collA);
    }

    //actor B component calls
    Collision collB(actorA, sentinel, velA - velB, sentinel);
    if (fixtureB->IsSensor()) {
        actorB->OnTriggerExit(collB);
    }
    else {
        actorB->OnCollisionExit(collB);
    }

}