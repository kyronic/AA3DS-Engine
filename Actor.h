#pragma once
#include <string>
#include <memory>
#include <optional>
#include <unordered_map>
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include "Component.h"
#include "Collision.h"

class Actor {
    public:
        std::string name = "";
        int actor_id = 0;
        static inline int runtime_component_counter = 0;
        bool has_been_removed = false;
        bool dont_destroy = false;

        //testing this for now, makes returning nil easier
        lua_State* lua_state = nullptr;
        std::map<std::string, Component> actor_components;
        std::vector<std::string> components_to_remove;
        std::vector<Component> components_to_add;

        std::string GetName();
        int GetID();
        luabridge::LuaRef AddComponent(const std::string &type_name);
        void RemoveComponent(luabridge::LuaRef component_ref);
        void ProcessComponentChanges();
        luabridge::LuaRef GetComponentByKey(const std::string &key);
        luabridge::LuaRef GetComponent(const std::string &type_name);
        luabridge::LuaRef GetComponents(const std::string &type_name);
        void OnCollisionEnter(const Collision &collision);
        void OnCollisionExit(const Collision &collision);
        void OnTriggerEnter(const Collision &collision);
        void OnTriggerExit(const Collision &collision);
        void OnDestroy();
};