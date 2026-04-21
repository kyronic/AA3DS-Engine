#include "EventBus.h"
#include <algorithm>
#include <iostream>

//gemini recommended comparison function to make visual studio stop complaining
bool AreLuaRefsEqual(luabridge::LuaRef a, luabridge::LuaRef b) {
    if (a.state() != b.state()) return false;

    a.push(a.state());
    b.push(b.state());

    bool result = lua_rawequal(a.state(), -1, -2);

    lua_pop(a.state(), 2);
    return result;
}

void EventBus::Publish(const std::string &event_type, luabridge::LuaRef event_object) {

    //no listeners do nothing obv
    if (subscriptions.find(event_type) == subscriptions.end()) {
        return;
    }

    for (auto &sub : subscriptions[event_type]) {
        luabridge::LuaRef component = sub.first;
        luabridge::LuaRef function = sub.second;

        if (!function.isNil()) {
            try {
                function(component, event_object);
            }
            catch (const luabridge::LuaException &e) {
                std::cout << "\033[31mEventBus Publish Error: " << e.what() << "\033[0m\n";
            }
        }
    }
}

void EventBus::Subscribe(const std::string &event_type, luabridge::LuaRef component, luabridge::LuaRef function) {
    pending_subscriptions.push_back({event_type, component, function});
}

void EventBus::Unsubscribe(const std::string &event_type, luabridge::LuaRef component, luabridge::LuaRef function) {
    pending_unsubscriptions.push_back({event_type, component, function});
}

void EventBus::ProcessSubscriptions() {
    //processing additions
    for (auto &pending : pending_subscriptions) {
        std::string type = std::get<0>(pending);
        luabridge::LuaRef comp = std::get<1>(pending);
        luabridge::LuaRef func = std::get<2>(pending);

        subscriptions[type].push_back({comp, func});
    }
    pending_subscriptions.clear();

    //processing removals
    for (auto &pending : pending_unsubscriptions) {
        std::string type = std::get<0>(pending);
        luabridge::LuaRef comp = std::get<1>(pending);
        luabridge::LuaRef func = std::get<2>(pending);

        if (subscriptions.find(type) != subscriptions.end()) {
            auto &subs = subscriptions[type];

            //erase loop
            for (auto it = subs.begin(); it != subs.end();) {
                if (AreLuaRefsEqual(it->first, comp) && AreLuaRefsEqual(it->second, func)) {
                    it = subs.erase(it);
                }
                else {
                    ++it;
                }
            }
        }
    }
    pending_unsubscriptions.clear();
}

void EventBus::Clear() {
    subscriptions.clear();
    pending_subscriptions.clear();
    pending_unsubscriptions.clear();
}