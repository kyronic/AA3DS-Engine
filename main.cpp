#include "SceneDB.h"
#include "rapidjson/istreamwrapper.h"

#ifdef __3DS__
    #include <3ds.h>
    #include <citro2d.h>
#else
    #include "SDL2/SDL.h"
    #include "SDL2_image/SDL_image.h"
    #include "SDL2_mixer/SDL_mixer.h"
    #include "SDL2_ttf/SDL_ttf.h"
    #include "AudioHelper.h"
#endif

#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include "Helper.h"
#include "ImageDB.h"
#include "TextDB.h"
#include "AudioDB.h"
#include "Input.h"
#include "ComponentDB.h"
#include "Camera.h"
#include "Rigidbody.h"
#include "Collision.h"
#include "Physics.h"
#include "EventBus.h"
#include "ParticleSystem.h"
#include "box2d/include/box2d/box2d.h"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <optional>

//global current scene pointer
SceneDB* current_scene = nullptr;
#ifndef __3DS__
    SDL_Renderer* game_renderer = nullptr;
#else
    //basically like sdl renderer but 3ds lingo version
    C3D_RenderTarget* top_screen = nullptr;
#endif

//this needs access to the scene so putting it here
Actor* ActorFind(const std::string &name) {
    for (auto &actor : current_scene->actors) {
        if (actor->name == name && !actor->has_been_removed) {
            return actor.get();
        }
    }
    for (auto &actor : current_scene->actors_to_add) {
        if (actor->name == name && !actor->has_been_removed) {
            return actor.get();
        }
    }
    return nullptr;
}

luabridge::LuaRef ActorFindAll(const std::string &name, lua_State* L) {
    luabridge::LuaRef table = luabridge::newTable(L);
    //lua 1 indexed
    int index = 1;
    for (auto &actor : current_scene->actors) {
        if (actor->name == name && !actor->has_been_removed) {
            table[index] = actor.get();
            ++index;
        }
    }
    for (auto &actor : current_scene->actors_to_add) {
        if (actor->name == name && !actor->has_been_removed) {
            table[index] = actor.get();
            ++index;
        }
    }
    return table;
}

//actor api globals
Actor* ActorInstantiate(const std::string &template_name) {
    return current_scene->Instantiate(template_name);
}
void ActorDestroy(Actor* actor) {
    current_scene->Destroy(actor);
}

//scene api globals
std::string next_scene_to_load = "";
bool should_load_scene = false;

void SceneLoad(const std::string &scene_name) {
    next_scene_to_load = scene_name;
    should_load_scene = true;
}

void LuaDrawEx(const std::string &image_name, float x, float y, float rotation, float scale_x, float scale_y, float pivot_x, float pivot_y, float r, float g, float b, float a, float sorting_order, float parallax_depth) {
    ImageDB::DrawEx(image_name, x, y, rotation, scale_x, scale_y, pivot_x, pivot_y, r, g, b, a, sorting_order, parallax_depth, false);
}

std::string SceneGetCurrent() {
    return current_scene->name;
}

void SceneDontDestroy(Actor* actor) {
    if (actor) {
        actor->dont_destroy = true;
    }
}

int main(int argc, char* argv[]) {

    #ifdef __3DS__
        romfsInit();
        gfxInitDefault();
        gfxSet3D(true);
        consoleInit(GFX_BOTTOM, NULL);
    #endif

    std::string input = "";
    std::ifstream ifs(Helper::GetAssetPath("resources/game.config"));

    if (!ifs.is_open()) {
        Helper::CrashAndPause("error: resources/game.config missing");
    }

    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document game_config;
    rapidjson::Document rendering_config;

    game_config.ParseStream(isw);

    if (!game_config.HasMember("initial_scene")) {
        std::cout << "error: initial_scene unspecified";
        return 0;
    }

    std::string scene_name = game_config["initial_scene"].GetString();

    //scene input logic
    rapidjson::Document initial_scene;
    std::ifstream ifs_scene(Helper::GetAssetPath("resources/scenes/" + scene_name + ".scene"));
    if (!ifs_scene.is_open()) {
        Helper::CrashAndPause("error: scene " + scene_name + " is missing or failed to open");    
    }
    rapidjson::IStreamWrapper isw_scene(ifs_scene);
    initial_scene.ParseStream(isw_scene);
    if (initial_scene.HasParseError()) {
        std::cout << "parsing error\n";
    }

    //changing this to 640x360 instead of 13x9
    std::optional<int> x_dim = 400;
    std::optional<int> y_dim = 240;

    std::optional<int> clear_color_r = 255;
    std::optional<int> clear_color_g = 255;
    std::optional<int> clear_color_b = 255;

        //measure performance of using 2 ifstreams later
    std::ifstream ifs2(Helper::GetAssetPath("resources/rendering.config"));
    if (!ifs2.is_open()) {
        Helper::CrashAndPause("error: rendering config failed to load");
    }
    rapidjson::IStreamWrapper isw2(ifs2);
    rendering_config.ParseStream(isw2);
    if (rendering_config.HasMember("x_resolution")) {
        x_dim = rendering_config["x_resolution"].GetInt();
    }
    if (rendering_config.HasMember("y_resolution")) {
        y_dim = rendering_config["y_resolution"].GetInt();
    }
    if (rendering_config.HasMember("clear_color_r")) {
        clear_color_r = rendering_config["clear_color_r"].GetInt();
    }
    if (rendering_config.HasMember("clear_color_g")) {
        clear_color_g = rendering_config["clear_color_g"].GetInt();
    }
    if (rendering_config.HasMember("clear_color_b")) {
        clear_color_b = rendering_config["clear_color_b"].GetInt();
    }


    if (game_config.HasMember("game_start_message")) {
        //apparently we not doing this rn idk y
        //std::cout << game_config["game_start_message"].GetString() << '\n';
    }


    const char* window_title = "";

    if (game_config.HasMember("game_title")) {
        window_title = game_config["game_title"].GetString();
    }

    #ifdef __3DS__
        AudioDB::Init3DS();
        C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
        C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
        C2D_Prepare();

        //eye targets for 3d
        C3D_RenderTarget* top_left = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
        C3D_RenderTarget* top_right = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
        C3D_RenderTarget* bottom_screen = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

        ImageDB::Init3DS();
        TextDB::Init3DS();
    #else
        //initializations
        SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
        //Mix_Init(MIX_INIT_OGG | MIX_INIT_MP3);
        TTF_Init();
        AudioHelper::Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);

        //create a window
        SDL_Window* game_window = Helper::SDL_CreateWindow(
            window_title,
            SDL_WINDOWPOS_UNDEFINED,
            SDL_WINDOWPOS_UNDEFINED,
            x_dim.value(),
            y_dim.value(),
            SDL_WINDOW_SHOWN
        );

        game_renderer = Helper::SDL_CreateRenderer(
            game_window,
            -1,
            SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED
        );
    #endif

    //lua declarations
    lua_State* lua_state = luaL_newstate();
    luaL_openlibs(lua_state);

    /* Debug static class */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Debug")
            .addFunction("Log", ComponentDB::CppLog)
            .addFunction("LogError", ComponentDB::CppLogError)
            .endNamespace();

    /* Actor Class */
    luabridge::getGlobalNamespace(lua_state)
            .beginClass<Actor>("Actor_obj")
            .addFunction("GetName", &Actor::GetName)
            .addFunction("GetID", &Actor::GetID)
            .addFunction("GetComponentByKey", &Actor::GetComponentByKey)
            .addFunction("GetComponent", &Actor::GetComponent)
            .addFunction("GetComponents", &Actor::GetComponents)
            .addFunction("AddComponent", &Actor::AddComponent)
            .addFunction("RemoveComponent", &Actor::RemoveComponent)
            .endClass();
    
    /* Rigidbody Class */
    luabridge::getGlobalNamespace(lua_state)
            .beginClass<Rigidbody>("Rigidbody")
            .addProperty("x", &Rigidbody::x)
            .addProperty("y", &Rigidbody::y)
            .addProperty("body_type", &Rigidbody::body_type)
            .addProperty("precise", &Rigidbody::precise)
            .addProperty("gravity_scale", &Rigidbody::gravity_scale)
            .addProperty("density", &Rigidbody::density)
            .addProperty("angular_friction", &Rigidbody::angular_friction)
            .addProperty("rotation", &Rigidbody::rotation)
            .addProperty("has_collider", &Rigidbody::has_collider)
            .addProperty("has_trigger", &Rigidbody::has_trigger)
            .addProperty("collider_type", &Rigidbody::collider_type)
            .addProperty("width", &Rigidbody::width)
            .addProperty("height", &Rigidbody::height)
            .addProperty("radius", &Rigidbody::radius)
            .addProperty("friction", &Rigidbody::friction)
            .addProperty("bounciness", &Rigidbody::bounciness)
            .addProperty("trigger_type", &Rigidbody::trigger_type)
            .addProperty("trigger_width", &Rigidbody::trigger_width)
            .addProperty("trigger_height", &Rigidbody::trigger_height)
            .addProperty("trigger_radius", &Rigidbody::trigger_radius)
            //properties to help it masquerade as a lua_table
            .addProperty("actor", &Rigidbody::actor)
            .addProperty("key", &Rigidbody::key)
            .addProperty("enabled", &Rigidbody::enabled)
            //initialization and denitialization
            .addFunction("OnStart", &Rigidbody::OnStart)
            .addFunction("OnDestroy", &Rigidbody::OnDestroy)
            //setting / adding
            .addFunction("AddForce", &Rigidbody::AddForce)
            .addFunction("SetVelocity", &Rigidbody::SetVelocity)
            .addFunction("SetPosition", &Rigidbody::SetPosition)
            .addFunction("SetRotation", &Rigidbody::SetRotation)
            .addFunction("SetAngularVelocity", &Rigidbody::SetAngularVelocity)
            .addFunction("SetGravityScale", &Rigidbody::SetGravityScale)
            .addFunction("SetUpDirection", &Rigidbody::SetUpDirection)
            .addFunction("SetRightDirection", &Rigidbody::SetRightDirection)
            //getters
            .addFunction("GetVelocity", &Rigidbody::GetVelocity)
            .addFunction("GetAngularVelocity", &Rigidbody::GetAngularVelocity)
            .addFunction("GetGravityScale", &Rigidbody::GetGravityScale)
            .addFunction("GetUpDirection", &Rigidbody::GetUpDirection)
            .addFunction("GetRightDirection", &Rigidbody::GetRightDirection)
            .addFunction("GetPosition", &Rigidbody::GetPosition)
            .addFunction("GetRotation", &Rigidbody::GetRotation)
            .endClass();
    
    /* Particle System Class */
    luabridge::getGlobalNamespace(lua_state)
            .beginClass<ParticleSystem>("ParticleSystem")
            .addProperty("actor", &ParticleSystem::actor)
            .addProperty("key", &ParticleSystem::key)
            .addProperty("enabled", &ParticleSystem::enabled)
            .addProperty("x", &ParticleSystem::x)
            .addProperty("y", &ParticleSystem::y)
            .addProperty("frames_between_bursts", &ParticleSystem::frames_between_bursts)
            .addProperty("burst_quantity", &ParticleSystem::burst_quantity)
            .addProperty("start_scale_min", &ParticleSystem::start_scale_min)
            .addProperty("start_scale_max", &ParticleSystem::start_scale_max)
            .addProperty("rotation_min", &ParticleSystem::rotation_min)
            .addProperty("rotation_max", &ParticleSystem::rotation_max)
            .addProperty("start_color_r", &ParticleSystem::start_color_r)
            .addProperty("start_color_g", &ParticleSystem::start_color_g)
            .addProperty("start_color_b", &ParticleSystem::start_color_b)
            .addProperty("start_color_a", &ParticleSystem::start_color_a)
            .addProperty("image", &ParticleSystem::image)
            .addProperty("sorting_order", &ParticleSystem::sorting_order)
            .addProperty("parallax_depth", &ParticleSystem::parallax_depth)
            .addProperty("is_bottom_screen", &ParticleSystem::is_bottom_screen)
            .addProperty("duration_frames", &ParticleSystem::duration_frames)
            .addProperty("start_speed_min", &ParticleSystem::start_speed_min)
            .addProperty("start_speed_max", &ParticleSystem::start_speed_max)
            .addProperty("rotation_speed_min", &ParticleSystem::rotation_speed_min)
            .addProperty("rotation_speed_max", &ParticleSystem::rotation_speed_max)
            .addProperty("gravity_scale_x", &ParticleSystem::gravity_scale_x)
            .addProperty("gravity_scale_y", &ParticleSystem::gravity_scale_y)
            .addProperty("drag_factor", &ParticleSystem::drag_factor)
            .addProperty("angular_drag_factor", &ParticleSystem::angular_drag_factor)
            .addProperty("end_scale", &ParticleSystem::end_scale)
            .addProperty("end_color_r", &ParticleSystem::end_color_r)
            .addProperty("end_color_g", &ParticleSystem::end_color_g)
            .addProperty("end_color_b", &ParticleSystem::end_color_b)
            .addProperty("end_color_a", &ParticleSystem::end_color_a)
            .addProperty("emit_angle_min", &ParticleSystem::emit_angle_min)
            .addProperty("emit_angle_max", &ParticleSystem::emit_angle_max)
            .addProperty("emit_radius_min", &ParticleSystem::emit_radius_min)
            .addProperty("emit_radius_max", &ParticleSystem::emit_radius_max)
            .addFunction("Play", &ParticleSystem::Play)
            .addFunction("Stop", &ParticleSystem::Stop)
            .addFunction("Burst", &ParticleSystem::Burst)
            .addFunction("OnStart", &ParticleSystem::OnStart)
            .addFunction("OnUpdate", &ParticleSystem::OnUpdate)
            .addFunction("OnDestroy", &ParticleSystem::OnDestroy)
            .endClass();

    /* Collision Class */
    luabridge::getGlobalNamespace(lua_state)
            .beginClass<Collision>("Collision")
            .addProperty("other", &Collision::other)
            .addProperty("point", &Collision::point)
            .addProperty("relative_velocity", &Collision::relative_velocity)
            .addProperty("normal", &Collision::normal)
            .endClass();

    /* Vector2 (Box2d b2Vec2) API */
    luabridge::getGlobalNamespace(lua_state)
            .beginClass<b2Vec2>("Vector2")
            .addConstructor<void(*) (float, float)>()
            .addProperty("x", &b2Vec2::x)
            .addProperty("y", &b2Vec2::y)
            .addFunction("Normalize", &b2Vec2::Normalize)
            .addFunction("Length", &b2Vec2::Length)
            .addFunction("__add", &b2Vec2::operator_add)
            .addFunction("__sub", &b2Vec2::operator_sub)
            .addFunction("__mul", &b2Vec2::operator_mul)
            .endClass();
    
    /* EventBus API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Event")
            .addFunction("Publish", EventBus::Publish)
            .addFunction("Subscribe", EventBus::Subscribe)
            .addFunction("Unsubscribe", EventBus::Unsubscribe)
            .endNamespace();
    
    /* Vector2 Math Functions */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Vector2")
            .addFunction("Distance", &b2Distance)
            // no .addStaticFunction exists so just using .addFunction for now
            .addFunction("Dot", static_cast<float (*)(const b2Vec2&, const b2Vec2&)>(&b2Dot))
            .endNamespace();

    /* Global Actor Functions */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Actor")
            .addFunction("Find", ActorFind)
            .addFunction("FindAll", ActorFindAll)
            .addFunction("Instantiate", ActorInstantiate)
            .addFunction("Destroy", ActorDestroy)
            .endNamespace();

    /* Application API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Application")
            .addFunction("Quit", ComponentDB::ApplicationQuit)
            .addFunction("Sleep", ComponentDB::ApplicationSleep)
            .addFunction("GetFrame", ComponentDB::ApplicationGetFrame)
            .addFunction("OpenURL", ComponentDB::ApplicationOpenURL)
            .addFunction("GetAssetPath", Helper::GetAssetPath)
            .endNamespace();
    
    /* Physics API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Physics")
            .addFunction("Raycast", Physics::Raycast)
            .addFunction("RaycastAll", Physics::RaycastAll)
            .endNamespace();
        
    /* glm::vec2 Class for Mouse Position */
    luabridge::getGlobalNamespace(lua_state)
            .beginClass<glm::vec2>("vec2")
            .addProperty("x", &glm::vec2::x)
            .addProperty("y", &glm::vec2::y)
            .endClass();
    
    /* Input API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Input")
            .addFunction("GetKey", Input::GetKey)
            .addFunction("GetKeyDown", Input::GetKeyDown)
            .addFunction("GetKeyUp", Input::GetKeyUp)
            .addFunction("GetMousePosition", Input::GetMousePosition)
            .addFunction("GetMouseButton", Input::GetMouseButton)
            .addFunction("GetMouseButtonDown", Input::GetMouseButtonDown)
            .addFunction("GetMouseButtonUp", Input::GetMouseButtonUp)
            .addFunction("GetMouseScrollDelta", Input::GetMouseScrollDelta)
            .addFunction("HideCursor", Input::HideCursor)
            .addFunction("ShowCursor", Input::ShowCursor)
            .endNamespace();

    /* Text API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Text")
            .addFunction("Draw", TextDB::Draw)
            .addFunction("Draw3D", TextDB::Draw3D)
            .endNamespace();
    
    /* Audio API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Audio")
            .addFunction("Play", AudioDB::Play)
            .addFunction("Halt", AudioDB::Halt)
            .addFunction("SetVolume", AudioDB::SetVolume)
            .endNamespace();
    
    /* Image API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Image")
            .addFunction("DrawUI", ImageDB::DrawUI)
            .addFunction("DrawUIEx", ImageDB::DrawUIEx)
            .addFunction("Draw", ImageDB::Draw)
            .addFunction("Draw3D", ImageDB::Draw3D)
            .addFunction("DrawEx", LuaDrawEx)
            .addFunction("DrawPixel", ImageDB::DrawPixel)
            .endNamespace();
    
    /* Camera API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Camera")
            .addFunction("SetPosition", Camera::SetPosition)
            .addFunction("GetPositionX", Camera::GetPositionX)
            .addFunction("GetPositionY", Camera::GetPositionY)
            .addFunction("SetZoom", Camera::SetZoom)
            .addFunction("GetZoom", Camera::GetZoom)
            .endNamespace();

    /* Scene API */
    luabridge::getGlobalNamespace(lua_state)
            .beginNamespace("Scene")
            .addFunction("Load", SceneLoad)
            .addFunction("GetCurrent", SceneGetCurrent)
            .addFunction("DontDestroy", SceneDontDestroy)
            .endNamespace();
    

    //new push_actors, figure out pushing renderer later
    ComponentDB Components;
    SceneDB scene;
    current_scene = &scene;
    current_scene->name = scene_name;
    SceneDB::comp_db = &Components;
    SceneDB::lua_state = lua_state;
    current_scene->push_actors(initial_scene, Components, lua_state);

    //sort by render_order val
    current_scene->sorted_actors = current_scene->actors;

    //initializing input manager
    Input input_manager;
    input_manager.Init();

    //i think this is right to increase channel allocation
    #ifndef __3DS__
        AudioHelper::Mix_AllocateChannels(50);
    #endif
    #ifdef __3DS__
        
        while (aptMainLoop() && input != "quit") {
            //3DS input
            input_manager.Update3DS();
            if (input_manager.GetKeyDown("escape")) {
                break;
            }
    #else

        while (input != "quit") {

            //gonna do rendering logic right here for now
            //(until i see a reason to do it elsewhere)
            SDL_Event next_event;

            bool sdl_quit = false;

            //just boilerplate code from lecture ig?
            while (Helper::SDL_PollEvent(&next_event)) {

                input_manager.ProcessEvent(next_event);

                if (next_event.type == SDL_QUIT) {
                    sdl_quit = true;
                }
            }
    #endif

        if (should_load_scene) {
            current_scene->ChangeScene(next_scene_to_load);
            should_load_scene = false;
        }

        current_scene->Start();

        current_scene->Update();

        current_scene->LateUpdate();

        //cleanup
        current_scene->ProcessActorChanges();
        for (auto &actor : current_scene->actors) {
            actor->ProcessComponentChanges();
        }

        EventBus::ProcessSubscriptions();

        if (SceneDB::physics_world != nullptr) {
            //stepping the physics world
            SceneDB::physics_world->Step(1.0f / 60.0f, 8, 3);
        }
    
    #ifdef __3DS__
        //3ds render stuff
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(
            top_left, 
            C2D_Color32(
                clear_color_r.value(), 
                clear_color_g.value(), 
                clear_color_b.value(), 
                255)
        );
        C2D_SceneBegin(top_left);

        ImageDB::RenderSceneTop(-1.0f);
        ImageDB::RenderUI();
        TextDB::RenderTop(-1.0f);
        ImageDB::RenderPixelsTop();

        if (osGet3DSliderState() > 0.0f) {
            C2D_TargetClear(
            top_right, 
            C2D_Color32(
                clear_color_r.value(), 
                clear_color_g.value(), 
                clear_color_b.value(), 
                255)
            );
            C2D_SceneBegin(top_right);
            ImageDB::RenderSceneTop(1.0f);
            ImageDB::RenderUI();
            TextDB::RenderTop(1.0f);
            ImageDB::RenderPixelsTop();
        }

        //bottom screen rendering
        C2D_TargetClear(bottom_screen, C2D_Color32(clear_color_r.value(), clear_color_g.value(), clear_color_b.value(), 255));
        C2D_SceneBegin(bottom_screen);
        ImageDB::RenderSceneBottom();
        TextDB::RenderBottom();
        ImageDB::RenderPixelsBottom();

        //manual clearing of vectors due to double draw
        ImageDB::ClearRequests();
        TextDB::ClearRequests();

        C3D_FrameEnd(0);

        ++Helper::frame_number;
    #else


        SDL_SetRenderDrawColor(
            game_renderer,
            clear_color_r.value(),
            clear_color_g.value(),
            clear_color_b.value(),
            255
        );
        SDL_RenderClear(game_renderer);

        //image rendering step
        ImageDB::RenderScene(game_renderer);
        ImageDB::RenderUI(game_renderer);
        TextDB::Render(game_renderer);
        ImageDB::RenderPixels(game_renderer);
        

        //probably have to check for sdl_quit here?
        if (!sdl_quit) {
            SDL_SetRenderDrawColor(
                game_renderer,
                clear_color_r.value(),
                clear_color_g.value(),
                clear_color_b.value(),
                255
            );
        }

        Helper::SDL_RenderPresent(game_renderer);

        if (sdl_quit) {
            exit(0);
        }
    #endif

        //call this here?
        input_manager.LateUpdate();
    }

    #ifdef __3DS__
        //freeing memory
        AudioDB::Exit3DS();
    #endif

    return 0;
}