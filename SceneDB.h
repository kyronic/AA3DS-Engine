#include "Actor.h"
#include "ComponentDB.h"
#include "PhysicsListener.h"
#include "box2d/include/box2d/box2d.h"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

class SceneDB {
    public:
        std::vector<std::shared_ptr<Actor>> actors;
        std::vector<std::shared_ptr<Actor>> sorted_actors;
        //pointers to different assets for ease of use that can be initialized later
        static inline ComponentDB* comp_db = nullptr;
        static inline b2World* physics_world = nullptr;
        static inline lua_State* lua_state = nullptr;
        static inline PhysicsListener* physics_listener = nullptr;

        std::vector<std::shared_ptr<Actor>> actors_to_add;
        std::vector<std::shared_ptr<Actor>> actors_to_remove;

        //current scene name
        std::string name = "";
        void ChangeScene(const std::string &new_scene_name);

        //template cache
        std::unordered_map<std::string, std::shared_ptr<rapidjson::Document>> templates;
        Actor* Instantiate(const std::string &template_name);
        void Destroy(Actor* actor);
        void ProcessActorChanges();
        void push_actors(
            rapidjson::Document &input, 
            ComponentDB &components,
            lua_State* lua_state
        );
        void Start();
        void Update();
        void LateUpdate();
        static void ReportError(const std::string &actor_name, const luabridge::LuaException &e);
};