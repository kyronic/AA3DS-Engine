#include "Actor.h"
#include "ComponentDB.h"


std::string Actor::GetName() {
    return name;
}

int Actor::GetID() {
    return actor_id;
}

luabridge::LuaRef Actor::AddComponent(const std::string &type_name) {
    std::string key = "r" + std::to_string(runtime_component_counter);
    ++runtime_component_counter;
    return ComponentDB::CreateRuntimeComponent(type_name, key, this, lua_state);
}

void Actor::RemoveComponent(luabridge::LuaRef component_ref) {
    component_ref["enabled"] = false;
    std::string key = component_ref["key"].cast<std::string>();

    if (actor_components.find(key) != actor_components.end()) {
        actor_components[key].has_been_removed = true;
        components_to_remove.push_back(key);
    }
    else {
        for (auto it = components_to_add.begin(); it != components_to_add.end(); ++it) {
            if (it->key == key) {
                components_to_add.erase(it);
                break;
            }
        }
    }
}

void Actor::OnDestroy() {
    for (auto const &[key, comp] : actor_components) {
        luabridge::LuaRef func = (*comp.componentRef)["OnDestroy"];
        if (!func.isNil()) {
            func(*comp.componentRef);
        }
    }
}

void Actor::ProcessComponentChanges() {
    for (const auto &key : components_to_remove) {
        //calling destroyed component functions
        luabridge::LuaRef func = (*actor_components[key].componentRef)["OnDestroy"];
        if (!func.isNil()) {
            func(*actor_components[key].componentRef);
        }
        actor_components.erase(key);
    }
    components_to_remove.clear();

    for (const auto &comp : components_to_add) {
        actor_components[comp.key] = comp;
    }
    components_to_add.clear();
}

luabridge::LuaRef Actor::GetComponentByKey(const std::string &key) {
    if (actor_components.find(key) != actor_components.end() && !actor_components[key].has_been_removed) {
        return *(actor_components[key].componentRef);
    }
    for (auto &comp : components_to_add) {
        if (comp.key == key && !comp.has_been_removed) {
            return *(comp.componentRef);
        }
    }
    return luabridge::LuaRef(lua_state);
}

luabridge::LuaRef Actor::GetComponent(const std::string &type_name) {
    //cute gemini recommended looping structures
    for (auto &[key, comp] :  actor_components) {
        if (comp.type == type_name && !comp.has_been_removed) {
            return *(comp.componentRef);
        }
    }
    for (auto &comp : components_to_add) {
        if (comp.type == type_name && !comp.has_been_removed) {
            return *(comp.componentRef);
        }
    }
    return luabridge::LuaRef(lua_state);
}


luabridge::LuaRef Actor::GetComponents(const std::string &type_name) {
    luabridge::LuaRef table = luabridge::newTable(lua_state);
    //indexing by 1 cuz lua
    int index = 1;

    for (auto &[key, comp] : actor_components) {
        if (comp.type == type_name && !comp.has_been_removed) {
            table[index] = *(comp.componentRef);
            ++index;
        }
    }
    for (auto &comp : components_to_add) {
        if (comp.type == type_name && !comp.has_been_removed) {
            table[index] = *(comp.componentRef);
            ++index;
        }
    }

    return table;
}

void Actor::OnCollisionEnter(const Collision &collision) {
    for (auto const &[key, comp] : actor_components) {
        if (comp.has_been_removed) {
            continue;
        }
        //skipping disabled components
        if (!(*comp.componentRef)["enabled"].cast<bool>()) {
            continue;
        }

        luabridge::LuaRef func = (*comp.componentRef)["OnCollisionEnter"];
        if (!func.isNil()) {
            func(*comp.componentRef, collision);
        }
    }
}

//more or less the same as OnCollisionEnter except exiting
void Actor::OnCollisionExit(const Collision &collision) {
    for (auto const &[key, comp] : actor_components) {
        if (comp.has_been_removed) {
            continue;
        }
        //skipping disabled components
        if (!(*comp.componentRef)["enabled"].cast<bool>()) {
            continue;
        }

        luabridge::LuaRef func = (*comp.componentRef)["OnCollisionExit"];
        if (!func.isNil()) {
            func(*comp.componentRef, collision);
        }
    }
}

//lotta functions that all do the same thing but whatever
void Actor::OnTriggerEnter(const Collision &collision) {
    for (auto const &[key, comp] : actor_components) {
        if (comp.has_been_removed) {
            continue;
        }
        //skipping disabled components
        if (!(*comp.componentRef)["enabled"].cast<bool>()) {
            continue;
        }

        luabridge::LuaRef func = (*comp.componentRef)["OnTriggerEnter"];
        if (!func.isNil()) {
            func(*comp.componentRef, collision);
        }
    }
}

void Actor::OnTriggerExit(const Collision &collision) {
    for (auto const &[key, comp] : actor_components) {
        if (comp.has_been_removed) {
            continue;
        }
        //skipping disabled components
        if (!(*comp.componentRef)["enabled"].cast<bool>()) {
            continue;
        }

        luabridge::LuaRef func = (*comp.componentRef)["OnTriggerExit"];
        if (!func.isNil()) {
            func(*comp.componentRef, collision);
        }
    }
}