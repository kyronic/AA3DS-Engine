#include "Physics.h"
#include "HitResult.h"
#include "SceneDB.h"
#include <vector>
#include <algorithm>

class RaycastCallbackClosest : public b2RayCastCallback {
public:
    bool hit = false;
    HitResult result;

    float ReportFixture(
        b2Fixture* fixture, 
        const b2Vec2 &point, 
        const b2Vec2 &normal,
        float fraction
    ) override {
        Actor* hit_actor = reinterpret_cast<Actor*>(fixture->GetUserData().pointer);

        if (!hit_actor) {
            return -1.0f;
        }

        hit = true;
        result.actor = hit_actor;
        result.point = point;
        result.normal = normal;
        result.is_trigger = fixture->IsSensor();
        result.fraction = fraction;
        
        //want exact distance
        return fraction;
    }
};

class RaycastCallbackAll : public b2RayCastCallback {
public:
    std::vector<HitResult> results;

    float ReportFixture(
        b2Fixture* fixture,
        const b2Vec2 &point,
        const b2Vec2 &normal,
        float fraction
    ) override {
        Actor* hit_actor = reinterpret_cast<Actor*>(fixture->GetUserData().pointer);

        if (!hit_actor) {
            return -1.0f;
        }

        HitResult res;
        res.actor = hit_actor;
        res.point = point;
        res.normal = normal;
        res.is_trigger = fixture->IsSensor();
        res.fraction = fraction;

        results.push_back(res);

        return 1.0f;
    }

};

luabridge::LuaRef Physics::Raycast(b2Vec2 pos, b2Vec2 dir, float dist) {
    if (dist <= 0.0f || SceneDB::physics_world == nullptr) {
        //returns nil
        return luabridge::LuaRef(SceneDB::lua_state);
    }

    dir.Normalize();
    b2Vec2 p1 = pos;
    b2Vec2 p2 = p1 + (dist * dir);

    RaycastCallbackClosest callback;
    SceneDB::physics_world->RayCast(&callback, p1, p2);

    if (callback.hit) {
        luabridge::LuaRef hit_table = luabridge::newTable(SceneDB::lua_state);
        hit_table["actor"] = callback.result.actor;
        hit_table["point"] = callback.result.point;
        hit_table["normal"] = callback.result.normal;
        hit_table["is_trigger"] = callback.result.is_trigger;
        return hit_table;
    }

    //returns nil, not sure if always tho
    return luabridge::LuaRef(SceneDB::lua_state);
}

luabridge::LuaRef Physics::RaycastAll(b2Vec2 pos, b2Vec2 dir, float dist) {
    luabridge::LuaRef results_table = luabridge::newTable(SceneDB::lua_state);

    if (dist <= 0.0f || SceneDB::physics_world == nullptr) {
        return results_table;
    }

    dir.Normalize();
    b2Vec2 p1 = pos;
    b2Vec2 p2 = p1 + (dist * dir);

    RaycastCallbackAll callback;
    SceneDB::physics_world->RayCast(&callback, p1, p2);

    //sort by distance ascending
    std::sort(callback.results.begin(), callback.results.end(), [](const HitResult &a, const HitResult &b) {
        return a.fraction < b.fraction;
    });

    for (size_t i = 0; i < callback.results.size(); ++i) {
        luabridge::LuaRef hit_table = luabridge::newTable(SceneDB::lua_state);
        hit_table["actor"] = callback.results[i].actor;
        hit_table["point"] = callback.results[i].point;
        hit_table["normal"] = callback.results[i].normal;
        hit_table["is_trigger"] = callback.results[i].is_trigger;

        results_table[i + 1] = hit_table;
    }

    return results_table;
}