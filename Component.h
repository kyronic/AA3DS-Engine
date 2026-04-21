#pragma once
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include <memory>
#include <string>

class Component {
    
public:

    //figure this stuff out later
    explicit Component() {};

    bool IsEnabled() { return true; };

    std::shared_ptr<luabridge::LuaRef> componentRef;
    std::string type;
    std::string key;

    bool has_been_removed = false;
    bool hasStart;
    bool hasUpdate;
    bool hasLateUpdate;

};