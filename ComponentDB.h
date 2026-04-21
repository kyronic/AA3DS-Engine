#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include "rapidjson/document.h"
#include "Component.h"
#include "Actor.h"

class ComponentDB {

public:
    
    
    static void EstablishInheritance(
        luabridge::LuaRef &instance_table, 
        luabridge::LuaRef &parent_table,
        lua_State* lua_state
    );
    static luabridge::LuaRef CreateRuntimeComponent(
        const std::string &type,
        const std::string &key,
        Actor* actor,
        lua_State* lua_state
    );
    static void CppLog (const std::string &message);
    static void CppLogError (const std::string &message);
    static void ApplicationQuit();
    static void ApplicationSleep(int dur_ms);
    static int ApplicationGetFrame();
    static void ApplicationOpenURL(const std::string &url);
    void CreateComponent(
        const rapidjson::Value &components_json, 
        std::shared_ptr<Actor> &actor,
        lua_State* lua_state
    );

};