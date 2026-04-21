#include "ComponentDB.h"
#include "Helper.h"
#include "Rigidbody.h"
#include "ParticleSystem.h"
#include <thread>

void ComponentDB::EstablishInheritance(
    luabridge::LuaRef &instance_table, 
    luabridge::LuaRef &parent_table,
    lua_State* lua_state
) {
    /* We must create a metatable to establish inheritance in lua. */
    luabridge::LuaRef new_metatable = luabridge::newTable(lua_state);
    new_metatable["__index"] = parent_table;

    /* We must use the raw lua C-API (lua stack) to perform a "setmetatable" operation. */
    instance_table.push(lua_state);
    new_metatable.push(lua_state);
    lua_setmetatable(lua_state, -2);
    lua_pop(lua_state, 1);
}

void ComponentDB::CppLog(const std::string &message) {
    std::cout << message << '\n';
}

void ComponentDB::CppLogError(const std::string &message) {
    std::cout << message << '\n';
}

void ComponentDB::ApplicationQuit() {
    exit(0);
}

void ComponentDB::ApplicationSleep(int dur_ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(dur_ms));
}

int ComponentDB::ApplicationGetFrame() {
    return Helper::GetFrameNumber();
}

void ComponentDB::ApplicationOpenURL(const std::string &url) {

    std::string command = "";

    #if defined(_WIN32)
        command = "start " + url;
    #elif defined(__APPLE__)
        command = "open " + url;
    #else
        command = "xdg-open " + url;
    #endif

    std::system(command.c_str());
}

void ComponentDB::CreateComponent(
    const rapidjson::Value &components_json, 
    std::shared_ptr<Actor> &actor,
    lua_State* lua_state
) {

    //gemini recommended looping structure
    for (auto &comp_iter : components_json.GetObject()) {
        std::string key = comp_iter.name.GetString();
        
        bool is_override = false;

        luabridge::LuaRef instance_table = luabridge::newTable(lua_state);

        if (actor->actor_components.find(key) != actor->actor_components.end()) {
            is_override = true;
        }

        if (is_override) {
            instance_table = *(actor->actor_components[key].componentRef);
        }
        else {
            if (!comp_iter.value.HasMember("type")) {
                continue;
            }
            std::string type = comp_iter.value["type"].GetString();
            //hardcoded rigid body check
            if (type == "Rigidbody") {
                //not liking the new keyword but sticking with a traditional pointer will require this for now
                instance_table = luabridge::LuaRef(lua_state, new Rigidbody());
            }
            else if (type == "ParticleSystem") {
                instance_table = luabridge::LuaRef(lua_state, new ParticleSystem());
            }
            else {

                std::string file_path = Helper::GetAssetPath("resources/component_types/" + type + ".lua");
            
                luabridge::LuaRef parent_table = luabridge::getGlobal(lua_state, type.c_str());

                //optimization to prevent excessive calls to this function
                if (parent_table.isNil()) {
                    if (luaL_dofile(lua_state, file_path.c_str()) != LUA_OK) {
                        std::string error_msg = lua_tostring(lua_state, -1);
                        Helper::CrashAndPause("Problem with lua file " + type + "\nError: " + error_msg);
                    }

                    parent_table = luabridge::getGlobal(lua_state, type.c_str());

                }

                EstablishInheritance(instance_table, parent_table, lua_state);

            }

            instance_table["key"] = key;

            actor->lua_state = lua_state;

            instance_table["actor"] = actor.get();
            //enabling actor by default
            instance_table["enabled"] = true;

            Component new_component;
            new_component.type = type;

            new_component.componentRef = std::make_shared<luabridge::LuaRef>(instance_table);

            //check for start/update/late update functions
            new_component.hasStart = !instance_table["OnStart"].isNil();
            new_component.hasUpdate = !instance_table["OnUpdate"].isNil();
            new_component.hasLateUpdate = !instance_table["OnLateUpdate"].isNil();

            actor->actor_components[key] = new_component;
        }

        //injecting properties here for components
        for (auto &prop : comp_iter.value.GetObject()) {
            std::string prop_name = prop.name.GetString();

            if (prop_name == "type") {
                continue;
            }

            if (prop.value.IsString()) {
                instance_table[prop_name] = prop.value.GetString();
            }
            else if (prop.value.IsInt()) {
                instance_table[prop_name] = prop.value.GetInt();
            }
            else if (prop.value.IsFloat() || prop.value.IsDouble()) {
                //not sure if double check necessary?
                instance_table[prop_name] = static_cast<float>(prop.value.GetDouble());
            }
            else if (prop.value.IsBool()) {
                instance_table[prop_name] = prop.value.GetBool();
            }

        }
    }
}

luabridge::LuaRef ComponentDB::CreateRuntimeComponent(
        const std::string &type,
        const std::string &key,
        Actor* actor,
        lua_State* lua_state
    ) {

        luabridge::LuaRef instance_table = luabridge::newTable(lua_state);
        
        if (type == "Rigidbody") {
            instance_table = luabridge::LuaRef(lua_state, new Rigidbody());
        }
        else {
            std::string file_path = Helper::GetAssetPath("resources/component_types/" + type + ".lua");

            luabridge::LuaRef parent_table = luabridge::getGlobal(lua_state, type.c_str());
            if (parent_table.isNil()) {
                if (luaL_dofile(lua_state, file_path.c_str()) != LUA_OK) {
                    std::string error_msg = lua_tostring(lua_state, -1);
                    Helper::CrashAndPause("Problem with lua file " + type + "\nError: " + error_msg);
                }

                luaL_dofile(lua_state, file_path.c_str());
                parent_table = luabridge::getGlobal(lua_state, type.c_str());
            }

            EstablishInheritance(instance_table, parent_table, lua_state);
        }

        instance_table["key"] = key;
        instance_table["actor"] = actor;
        instance_table["enabled"] = true;

        Component new_component;
        new_component.type = type;
        new_component.key = key;
        new_component.componentRef = std::make_shared<luabridge::LuaRef>(instance_table);
        new_component.hasStart = !instance_table["OnStart"].isNil();
        new_component.hasUpdate = !instance_table["OnUpdate"].isNil();
        new_component.hasLateUpdate = !instance_table["OnLateUpdate"].isNil();

        actor->components_to_add.push_back(new_component);

        return instance_table;
}