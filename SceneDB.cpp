#include "SceneDB.h"
#include "rapidjson/istreamwrapper.h"
#include "Helper.h"
#include "EventBus.h"
#include <fstream>
#include <iostream>

//error reporting
void SceneDB::ReportError(const std::string &actor_name, const luabridge::LuaException &e) {
    std::string error_message = e.what();

    /* Normalize file paths across platforms */
    std::replace(error_message.begin(), error_message.end(), '\\', '/');

    /* Display (with color codes) */
    std::cout << "\033[31m" << actor_name << " : " << error_message << "\033[0m" << std::endl;
}

Actor* SceneDB::Instantiate(const std::string &template_name) {
    std::shared_ptr<Actor> new_actor = std::make_shared<Actor>();
    new_actor->lua_state = lua_state;

    if (templates.find(template_name) == templates.end()) {
        std::shared_ptr<rapidjson::Document> new_template = std::make_shared<rapidjson::Document>();
        std::ifstream ifs(Helper::GetAssetPath("resources/actor_templates/" + template_name + ".template"));
        if (!ifs.is_open()) {
            Helper::CrashAndPause("error: actor " + template_name + " is missing\n");
        }
        rapidjson::IStreamWrapper isw(ifs);
        new_template->ParseStream(isw);
        templates[template_name] = new_template;
    }

    std::shared_ptr<rapidjson::Document> cached_template = templates[template_name];
    if (cached_template->HasMember("name")) {
        new_actor->name = (*cached_template)["name"].GetString();
    }
    if (cached_template->HasMember("components")) {
        comp_db->CreateComponent((*cached_template)["components"], new_actor, lua_state);
    }

    actors_to_add.push_back(new_actor);
    return new_actor.get();
}

void SceneDB::Destroy(Actor* actor) {
    actor->has_been_removed = true;

    for (auto &[key, comp] : actor->actor_components) {
        (*comp.componentRef)["enabled"] = false;
    }

    for (auto &a : actors) {
        if (a.get() == actor) {
            actors_to_remove.push_back(a);
            return;
        }
    }
    for (auto &a : actors_to_add) {
        if (a.get() == actor) {
            actors_to_remove.push_back(a);
            return;
        }
    }
}

void SceneDB::ProcessActorChanges() {
    for (auto &a : actors_to_add) {
        actors.push_back(a);
    }
    actors_to_add.clear();

    for (auto &a : actors_to_remove) {
        a->OnDestroy();
        actors.erase(std::remove(actors.begin(), actors.end(), a), actors.end());
    }
    actors_to_remove.clear();
}

void SceneDB::push_actors(
    rapidjson::Document &input, 
    ComponentDB &components,
    lua_State* lua_state
) {

    if (!input.HasMember("actors")) {
        return;
    } 

    size_t input_size = input["actors"].Size();

    actors.reserve(input_size);

    for (size_t i = 0; i < input_size; ++i) {
        std::shared_ptr<Actor> new_actor = std::make_shared<Actor>();
        
        if (input["actors"][i].HasMember("template")) {
            std::string template_name = input["actors"][i]["template"].GetString();
            auto iter = templates.find(template_name);

            if (iter == templates.end()) {
                std::shared_ptr<rapidjson::Document> new_template = std::make_shared<rapidjson::Document>();
                std::ifstream ifs(Helper::GetAssetPath("resources/actor_templates/" + template_name + ".template"));

                if (!ifs.is_open()) {
                    Helper::CrashAndPause("error: template " + template_name + " isn't opening");
                }

                rapidjson::IStreamWrapper isw(ifs);
                new_template->ParseStream(isw);
                
                templates[template_name] = new_template;
            }

            std::shared_ptr<rapidjson::Document> cached_template = templates[template_name];

            if (cached_template->HasMember("name")) {
                new_actor->name = (*cached_template)["name"].GetString();
            }

            if (cached_template->HasMember("components")) {
                components.CreateComponent((*cached_template)["components"], new_actor, lua_state);
            }


        }
        if (input["actors"][i].HasMember("name")) {
            std::string player_name = input["actors"][i]["name"].GetString();
            new_actor->name = input["actors"][i]["name"].GetString();
        }
        if (input["actors"][i].HasMember("components")) {
            components.CreateComponent(input["actors"][i]["components"], new_actor, lua_state);
        }
        
        //i think i do this here?
        new_actor->actor_id = i;
        actors.push_back(new_actor);
    }

    return;
}

void SceneDB::Start() {
    //OnStart logic
    for (size_t i = 0; i < actors.size(); ++i) {
        //removal check
        if (actors[i]->has_been_removed) {
            continue;
        }
        for (auto &[key, component] : actors[i]->actor_components) {
            //disabled check
            luabridge::LuaRef enabled = (*component.componentRef)["enabled"];
            if (enabled.isBool() && !enabled.cast<bool>()) {
                continue;
            }

            if (component.hasStart) {
                    
                //function we are parsing from actor
                luabridge::LuaRef start_func = (*component.componentRef)["OnStart"];

                //self is the *component.componentRef table?
                try {
                    start_func(*component.componentRef);
                }
                catch (const luabridge::LuaException &e) {
                    ReportError(actors[i]->name, e);
                }

                component.hasStart = false;
            }
        }
    }
}

void SceneDB::Update() {
    //OnUpdate logic
    for (size_t i = 0; i < actors.size(); ++i) {
        if (actors[i]->has_been_removed) {
            continue;
        }
        for (auto &[key, component] : actors[i]->actor_components) {
            luabridge::LuaRef enabled = (*component.componentRef)["enabled"];
            if (enabled.isBool() && !enabled.cast<bool>()) {
                continue;
            }
            if (component.hasUpdate) {
                    
                //function we are parsing from actor
                luabridge::LuaRef update_func = (*component.componentRef)["OnUpdate"];

                //self is the *component.componentRef table?
                try {
                    update_func(*component.componentRef);
                }
                catch (const luabridge::LuaException &e) {
                    ReportError(actors[i]->name, e);
                }
            }
        }
    }

}
void SceneDB::LateUpdate() { 
    //OnLateUpdate logic
    for (size_t i = 0; i < actors.size(); ++i) {
        if (actors[i]->has_been_removed) {
            continue;
        }
        for (auto &[key, component] : actors[i]->actor_components) {
            luabridge::LuaRef enabled = (*component.componentRef)["enabled"];
            if (enabled.isBool() && !enabled.cast<bool>()) {
                continue;
            }
            if (component.hasLateUpdate) {
                    
                //function we are parsing from actor
                luabridge::LuaRef late_func = (*component.componentRef)["OnLateUpdate"];

                //self is the *component.componentRef table?
                try {
                    late_func(*component.componentRef);
                }
                catch (const luabridge::LuaException &e) {
                    ReportError(actors[i]->name, e);
                }
            }
        }
    }
}

void SceneDB::ChangeScene(const std::string &new_scene_name) {

    EventBus::Clear();

    name = new_scene_name;

    std::vector<std::shared_ptr<Actor>> kept_actors;
    for (auto &actor : actors) {
        if (actor->dont_destroy) {
            kept_actors.push_back(actor);
        }
        else {
            actor->OnDestroy();
        }
    }
    actors = kept_actors;

    actors_to_add.clear();
    actors_to_remove.clear();

    rapidjson::Document new_scene_doc;
    std::ifstream ifs_scene(Helper::GetAssetPath("resources/scenes/" + new_scene_name + ".scene"));
    if (!ifs_scene.is_open()) {
        ///supplementary error check
        Helper::CrashAndPause("error: scene " + new_scene_name + " is missing\n");
    }
    rapidjson::IStreamWrapper isw_scene(ifs_scene);
    new_scene_doc.ParseStream(isw_scene);

    push_actors(new_scene_doc, *comp_db, lua_state);
}
