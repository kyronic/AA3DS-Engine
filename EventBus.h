#pragma once
#include <string>
#include <vector>
#include <map>
#include <tuple>
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"

class EventBus {
public:
    
    //defining pair for ease of reading
    using Subscription = std::pair<luabridge::LuaRef, luabridge::LuaRef>;

    static void Publish(const std::string &event_type, luabridge::LuaRef event_object);
    static void Subscribe(const std:: string &event_type, luabridge::LuaRef component, luabridge::LuaRef function);
    static void Unsubscribe(const std::string &event_type, luabridge::LuaRef component, luabridge::LuaRef function);

    static void ProcessSubscriptions();
    static void Clear();

private:
    static inline std::map<std::string, std::vector<Subscription>> subscriptions;
    static inline std::vector<std::tuple<std::string, luabridge::LuaRef, luabridge::LuaRef>> pending_subscriptions;
    static inline std::vector<std::tuple<std::string, luabridge::LuaRef, luabridge::LuaRef>> pending_unsubscriptions;
};