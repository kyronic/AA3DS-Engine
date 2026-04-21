#include "ParticleSystem.h"
#include "Actor.h"
#include "Helper.h"
#include "ImageDB.h"
#include "glm/glm.hpp"

#ifndef __3DS__
    extern SDL_Renderer* game_renderer;

    SDL_Texture* CreateDefaultParticleTexture(SDL_Renderer* renderer) {
        SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, 8, 8, 32, SDL_PIXELFORMAT_RGBA8888);

        Uint32 white_color = SDL_MapRGBA(surface->format, 255, 255, 255, 255);
        SDL_FillRect(surface, NULL, white_color);
        
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        //clean memory
        SDL_FreeSurface(surface);
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);


        
        return texture;
    }
#endif

void ParticleSystem::OnStart() {
    
    //randomization of angles and radius for particle effect
    angle_gen = RandomEngine(emit_angle_min, emit_angle_max, 298);
    radius_gen = RandomEngine(emit_radius_min, emit_radius_max, 404);
    rotation_gen = RandomEngine(rotation_min, rotation_max, 440);
    scale_gen = RandomEngine(start_scale_min, start_scale_max, 494);
    speed_gen = RandomEngine(start_speed_min, start_speed_max, 498);
    rotation_speed_gen = RandomEngine(rotation_speed_min, rotation_speed_max, 305);

    #ifndef __3DS__
        if (default_texture == nullptr) {
            default_texture = CreateDefaultParticleTexture(game_renderer);
            //add texture function backdoor to add default particle texture
            ImageDB::AddTexture("default_particle", default_texture);
        }
    #endif

}

void ParticleSystem::Play() {
    is_playing = true;
}

void ParticleSystem::Stop() {
    is_playing = false;
}

void ParticleSystem::Burst() {
    if (burst_quantity < 1) {
        burst_quantity = 1;
    }

    for (int i = 0; i < burst_quantity; ++i) {
        Particle p;
        p.active = true;
        p.frames_alive = 0;
        
        //same logic
        float theta_rad = glm::radians(angle_gen.Sample());
        float r = radius_gen.Sample();
        float cos_angle = glm::cos(theta_rad);
        float sin_angle = glm::sin(theta_rad);

        p.x = x + cos_angle * r;
        p.y = y + sin_angle * r;
        
        p.rotation = rotation_gen.Sample();
        p.initial_scale = scale_gen.Sample();
        p.scale = p.initial_scale;
        
        float speed = speed_gen.Sample();
        p.velocity_x = cos_angle * speed;
        p.velocity_y = sin_angle * speed;
        p.angular_velocity = rotation_speed_gen.Sample();

        p.r = start_color_r;
        p.g = start_color_g;
        p.b = start_color_b;
        p.a = start_color_a;

        if (!free_list.empty()) {
            size_t index = free_list.front();
            free_list.pop();
            particles[index] = p;
        } else {
            particles.push_back(p);
        }
    }
}

void ParticleSystem::OnUpdate() {

    //placeholder enabled check
    if (!enabled) {
        return;
    }

    if (frames_between_bursts < 1) {
        frames_between_bursts = 1;
    }

    if (burst_quantity < 1) {
        burst_quantity = 1;
    }

    if (duration_frames < 1) {
        duration_frames = 1;
    }

    //logic occurs on exact frame only
    if (is_playing && local_frame_number % frames_between_bursts == 0) {
        Burst();
    }

    std::string draw_image = "";
    if (image.empty()) {
        draw_image = "default_particle";
    }
    else {
        draw_image = image;
    }

    //transform loop
    for (size_t i = 0; i < particles.size(); ++i) {

        if (!particles[i].active) {
            continue;
        }

        if (particles[i].frames_alive >= duration_frames) {
            particles[i].active = false;
            free_list.push(i);
            continue;
        }

        particles[i].velocity_x += gravity_scale_x;
        particles[i].velocity_y += gravity_scale_y;

        particles[i].velocity_x *= drag_factor;
        particles[i].velocity_y *= drag_factor;
        particles[i].angular_velocity *= angular_drag_factor;

        particles[i].x += particles[i].velocity_x;
        particles[i].y += particles[i].velocity_y;
        particles[i].rotation += particles[i].angular_velocity;
        
        float progress = static_cast<float>(particles[i].frames_alive) / duration_frames;

        if (end_scale >= 0.0f) {
            particles[i].scale = glm::mix(particles[i].initial_scale, end_scale, progress);
        }

        if (end_color_r >= 0) {
            particles[i].r = static_cast<int>(glm::mix(static_cast<float>(start_color_r), static_cast<float>(end_color_r), progress));
        }
        if (end_color_g >= 0) {
            particles[i].g = static_cast<int>(glm::mix(static_cast<float>(start_color_g), static_cast<float>(end_color_g), progress));
        }
        if (end_color_b >= 0) {
            particles[i].b = static_cast<int>(glm::mix(static_cast<float>(start_color_b), static_cast<float>(end_color_b), progress));
        }
        if (end_color_a >= 0) {
            particles[i].a = static_cast<int>(glm::mix(static_cast<float>(start_color_a), static_cast<float>(end_color_a), progress));
        }

        //particle rendering
        ImageDB::DrawEx(
            draw_image,
            particles[i].x,
            particles[i].y,
            particles[i].rotation, //rotation
            particles[i].scale, particles[i].scale, //scale x & y
            0.5f, 0.5f, //pivot x & y
            particles[i].r, particles[i].g, particles[i].b, particles[i].a, //rgba & tint
            sorting_order //sort order
        );

        ++particles[i].frames_alive;
    }

    //keeps track of frames this way
    ++local_frame_number;
}

void ParticleSystem::OnDestroy() {

}