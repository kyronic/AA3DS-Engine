#pragma once
#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"
#include "Helper.h"
#ifndef __3DS__
    #include "SDL2/SDL.h"
#endif
#include <queue>

//declaration so compiler knows where to find it
class Actor;

struct Particle {
    float x;
    float y;
    float scale;
    float rotation;

    //physics properties
    bool active = false;
    int frames_alive = 0;
    float initial_scale = 1.0f;
    float velocity_x = 0.0f;
    float velocity_y = 0.0f;
    float angular_velocity = 0.0f;

    //colors
    int r = 255;
    int g = 255;
    int b = 255;
    int a = 255;
};

class ParticleSystem {
public:
    Actor* actor = nullptr;
    std::string key = "";
    bool enabled = true;
    bool is_playing = true;

    //configurable properties
    float x = 0.0f;
    float y = 0.0f;
    int frames_between_bursts = 1;
    int burst_quantity = 1;
    float start_scale_min = 1.0f;
    float start_scale_max = 1.0f;
    float rotation_min = 0.0f;
    float rotation_max = 0.0f;
    int start_color_r = 255;
    int start_color_g = 255;
    int start_color_b = 255;
    int start_color_a = 255;
    float emit_angle_min = 0.0f;
    float emit_angle_max = 360.0f;
    float emit_radius_min = 0.0f;
    float emit_radius_max = 0.5f;
    std::string image = "";
    int sorting_order = 9999;
    float parallax_depth = 0.0f;
    bool is_bottom_screen = false;

    //animation properties
    int duration_frames = 300;
    float start_speed_min = 0.0f;
    float start_speed_max = 0.0f;
    float rotation_speed_min = 0.0f;
    float rotation_speed_max = 0.0f;
    float gravity_scale_x = 0.0f;
    float gravity_scale_y = 0.0f;
    float drag_factor = 1.0f;
    float angular_drag_factor = 1.0f;

    //end properties
    float end_scale = -1.0f;
    int end_color_r = -1;
    int end_color_g = -1;
    int end_color_b = -1;
    int end_color_a = -1;

    int local_frame_number = 0;
    

    RandomEngine angle_gen;
    RandomEngine radius_gen;
    RandomEngine scale_gen;
    RandomEngine rotation_gen;
    RandomEngine speed_gen;
    RandomEngine rotation_speed_gen;

    std::vector<Particle> particles;
    std::queue<size_t> free_list;

    #ifndef __3DS__
        static inline SDL_Texture* default_texture = nullptr;
    #endif

    void OnStart();
    void OnUpdate();
    void OnDestroy();

    //lua funcs
    void Play();
    void Stop();
    void Burst();
};