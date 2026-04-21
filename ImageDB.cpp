#include "ImageDB.h"
#include "Helper.h"
#include "Camera.h"
#include "glm/glm.hpp"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <fstream>

//comparator for stable sort
bool CompareImageRequests(const ImageDrawRequest& a, const ImageDrawRequest& b) {
    return a.sorting_order < b.sorting_order;
}

#ifdef __3DS__
    PlatformTexture ImageDB::GetTexture(const std::string &image_name) {
        if (images_3ds.find(image_name) == images_3ds.end()) {
            Helper::CrashAndPause("error: image not found in any sheet: " + image_name);
        }
        return images_3ds[image_name];
    }

    void ImageDB::ClearRequests() {
        scene_requests_top.clear();
        scene_requests_bottom.clear();
        ui_requests.clear();
        pixel_requests_top.clear();
        pixel_requests_bottom.clear();
    }
#else
    PlatformTexture ImageDB::GetTexture(const std::string &image_name, SDL_Renderer* renderer) {
        if (textures.find(image_name) == textures.end()) {
            std::string path = "resources/images/" + image_name + ".png";
            SDL_Texture* tex = IMG_LoadTexture(renderer, path.c_str());
            if (!tex) {
                //supplementary error check that idk if we need to exit 0 for either
                std::cout << "error: missing image " << image_name;
                exit(0);
            }
            textures[image_name] = tex;
        }
        return textures[image_name];
    }
#endif

void ImageDB::DrawUIEx(
    const std::string &image_name,
    float x,
    float y,
    float r,
    float g,
    float b,
    float a,
    float sorting_order
) {
    //factory function
    ImageDrawRequest req;
    req.image_name = image_name;
    req.x = static_cast<int>(x);
    req.y = static_cast<int>(y);
    req.r = static_cast<int>(r);
    req.g = static_cast<int>(g);
    req.b = static_cast<int>(b);
    req.a = static_cast<int>(a);
    req.sorting_order = static_cast<int>(sorting_order);
    ui_requests.push_back(req);
}

void ImageDB::DrawUI(const std::string &image_name, float x, float y) {
    DrawUIEx(image_name, x, y, 255.0f, 255.0f, 255.0f, 255.0f, 0.0f);
}

void ImageDB::DrawEx(
    const std::string &image_name,
	float x,
	float y,
	float rotation_degrees,
	float scale_x,
	float scale_y,
	float pivot_x,
    float pivot_y,
	float r,
	float g,
	float b,
	float a,
	float sorting_order,
    float parallax_depth,
    bool is_bottom_screen
) {
    ImageDrawRequest req;
    req.image_name = image_name;
    req.x = x;
    req.y = y; 
    req.rotation_degrees = static_cast<int>(rotation_degrees);
    req.scale_x = scale_x;
    req.scale_y = scale_y;
    req.pivot_x = pivot_x;
    req.pivot_y = pivot_y;
    req.r = static_cast<int>(r);
    req.g = static_cast<int>(g);
    req.b = static_cast<int>(b);
    req.a = static_cast<int>(a);
    req.sorting_order = static_cast<int>(sorting_order);

    #ifdef __3DS__
        if (is_bottom_screen) {
            req.parallax_depth = 0.0f;
            scene_requests_bottom.push_back(req);
        }
        else {
            req.parallax_depth = parallax_depth;
            scene_requests_top.push_back(req);
        }
    #else
        scene_requests.push_back(req);
    #endif
}

void ImageDB::Draw3D(const std::string &image_name, float x, float y, float parallax_depth, bool is_bottom_screen) {
    DrawEx(
        image_name,
        x, y,
        0.0f, 1.0f, 1.0f, 0.5f, 0.5f,
        255.0f, 255.0f, 255.0f, 255.0f,
        0.0f,
        parallax_depth,
        is_bottom_screen
    );
}


void ImageDB::Draw(const std::string &image_name, float x, float y, bool is_bottom_screen) {
    Draw3D(image_name, x, y, 0.0f, is_bottom_screen);
}

void ImageDB::DrawPixel(float x, float y, float r, float g, float b, float a, bool is_bottom_screen) {
    PixelDrawRequest req;
    req.x = static_cast<int>(x);
    req.y = static_cast<int>(y);
    req.r = static_cast<int>(r);
    req.g = static_cast<int>(g);
    req.b = static_cast<int>(b);
    req.a = static_cast<int>(a);

    #ifdef __3DS__
        if (is_bottom_screen) {
            pixel_requests_bottom.push_back(req);
        }
        else {
            pixel_requests_top.push_back(req);
        }
    #else
        pixel_requests.push_back(req);
    #endif
}

#ifndef __3DS__
    void ImageDB::AddTexture(const std::string& name, SDL_Texture* texture) {
        textures[name] = texture;
    }
#endif


#ifdef __3DS__
    void ImageDB::RenderSceneTop(float eye_offset) {
        std::stable_sort(scene_requests_top.begin(), scene_requests_top.end(), CompareImageRequests);

        //3d settings
        float slider_state = osGet3DSliderState();
        //max depth definition
        const float MAX_SEPARATION = 10.0f;

        //temp vars for camera
        float cam_x = Camera::GetPositionX();
        float cam_y = Camera::GetPositionY();
        float zoom_factor = Camera::GetZoom();

        // 3DS top screen always 400x240
        float cam_w = 400.0f;
        float cam_h = 240.0f;
        const float pixels_per_meter = 100.0f;

        for (const auto &request : scene_requests_top) {
            
            //3d shift
            float shift_x = request.parallax_depth * slider_state * MAX_SEPARATION * eye_offset;

            float final_rendering_position_x = request.x - cam_x + shift_x;
            float final_rendering_position_y = request.y - cam_y;

            PlatformTexture tex = GetTexture(request.image_name);

            //grabbing dimension from citro2d texture
            float tex_w = tex.subtex->width;
            float tex_h = tex.subtex->height;

            //applying zoom and scale to width/height
            float scaled_w = tex_w * request.scale_x * zoom_factor;
            float scaled_h = tex_h * request.scale_y * zoom_factor;

            //calculating pivot
            float pivot_x_float = request.pivot_x * glm::abs(scaled_w);
            float pivot_y_float = request.pivot_y * glm::abs(scaled_h);

            //calculating final screen coords
            float dest_x = final_rendering_position_x * pixels_per_meter * zoom_factor + (cam_w * 0.5f);
            float dest_y = final_rendering_position_y * pixels_per_meter * zoom_factor + (cam_h * 0.5f);
            
            //apply tint and alpha
            C2D_ImageTint tint;
            C2D_PlainImageTint(
                &tint,
                C2D_Color32(
                    request.r,
                    request.g,
                    request.b,
                    request.a
                ),
                0.0f
            );

            //configure citro2d drawing params
            C2D_DrawParams params;
            params.pos.x = dest_x;
            params.pos.y = dest_y;
            params.pos.w = scaled_w;
            params.pos.h = scaled_h;
            params.center.x = pivot_x_float;
            params.center.y = pivot_y_float;
            //radians conversion
            params.angle = request.rotation_degrees * (M_PI / 180.0f);
            params.depth = 0.5f;
            
            C2D_DrawImage(tex, &params, &tint);
        }

    }

    void ImageDB::RenderSceneBottom() {
        std::stable_sort(scene_requests_bottom.begin(), scene_requests_bottom.end(), CompareImageRequests);

        //temp vars for camera
        float cam_x = Camera::GetPositionX();
        float cam_y = Camera::GetPositionY();
        float zoom_factor = Camera::GetZoom();

        // 3DS top screen always 400x240
        float cam_w = 320.0f;
        float cam_h = 240.0f;
        const float pixels_per_meter = 100.0f;

        for (const auto &request : scene_requests_bottom) {
            float final_rendering_position_x = request.x - cam_x;
            float final_rendering_position_y = request.y - cam_y;

            PlatformTexture tex = GetTexture(request.image_name);

            //grabbing dimension from citro2d texture
            float tex_w = tex.subtex->width;
            float tex_h = tex.subtex->height;

            //applying zoom and scale to width/height
            float scaled_w = tex_w * request.scale_x * zoom_factor;
            float scaled_h = tex_h * request.scale_y * zoom_factor;

            //calculating pivot
            float pivot_x_float = request.pivot_x * glm::abs(scaled_w);
            float pivot_y_float = request.pivot_y * glm::abs(scaled_h);

            //calculating final screen coords
            float dest_x = final_rendering_position_x * pixels_per_meter * zoom_factor + (cam_w * 0.5f);
            float dest_y = final_rendering_position_y * pixels_per_meter * zoom_factor + (cam_h * 0.5f);
            
            //apply tint and alpha
            C2D_ImageTint tint;
            C2D_PlainImageTint(
                &tint,
                C2D_Color32(
                    request.r,
                    request.g,
                    request.b,
                    request.a
                ),
                0.0f
            );

            //configure citro2d drawing params
            C2D_DrawParams params;
            params.pos.x = dest_x;
            params.pos.y = dest_y;
            params.pos.w = scaled_w;
            params.pos.h = scaled_h;
            params.center.x = pivot_x_float;
            params.center.y = pivot_y_float;
            //radians conversion
            params.angle = request.rotation_degrees * (M_PI / 180.0f);
            params.depth = 0.5f;
            
            C2D_DrawImage(tex, &params, &tint);
        }

    }
#else
    void ImageDB::RenderScene(SDL_Renderer* renderer) {
        std::stable_sort(scene_requests.begin(), scene_requests.end(), CompareImageRequests);

        //temp vars for camera
        float cam_x = Camera::GetPositionX();
        float cam_y = Camera::GetPositionY();
        float zoom_factor = Camera::GetZoom();
        int cam_w, cam_h;

        SDL_GetRendererOutputSize(renderer, &cam_w, &cam_h);

        const int pixels_per_meter = 100;

        SDL_RenderSetScale(renderer, zoom_factor, zoom_factor);

        for (const auto &request : scene_requests) {
            float final_rendering_position_x = request.x - cam_x;
            float final_rendering_position_y = request.y - cam_y;

            SDL_Texture* tex = GetTexture(request.image_name, renderer);
            float tex_w, tex_h;
            Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

            int flip_mode = SDL_FLIP_NONE;
            if (request.scale_x < 0) {
                flip_mode |= SDL_FLIP_HORIZONTAL;
            }
            if (request.scale_y < 0) {
                flip_mode |= SDL_FLIP_VERTICAL;
            }

            float x_scale = glm::abs(request.scale_x);
            float y_scale = glm::abs(request.scale_y);

            int scaled_w = static_cast<int>(tex_w * x_scale);
            int scaled_h = static_cast<int>(tex_h * y_scale);

            float pivot_x_float = request.pivot_x * scaled_w;
            float pivot_y_float = request.pivot_y * scaled_h;

            int dest_x = static_cast<int>(final_rendering_position_x * pixels_per_meter + cam_w * 0.5f * (1.0f / zoom_factor) - pivot_x_float);
            int dest_y = static_cast<int>(final_rendering_position_y * pixels_per_meter + cam_h * 0.5f * (1.0f / zoom_factor) - pivot_y_float);

            SDL_SetTextureColorMod(tex, request.r, request.g, request.b);
            SDL_SetTextureAlphaMod(tex, request.a);

            SDL_FRect dstrect = {
                static_cast<float>(dest_x),
                static_cast<float>(dest_y),
                static_cast<float>(scaled_w),
                static_cast<float>(scaled_h)
            };

            SDL_FPoint center = {
                pivot_x_float,
                pivot_y_float
            };

            Helper::SDL_RenderCopyEx(0, "", renderer, tex, nullptr, &dstrect, request.rotation_degrees, &center, static_cast<SDL_RendererFlip>(flip_mode));

            SDL_SetTextureColorMod(tex, 255, 255, 255);
            SDL_SetTextureAlphaMod(tex, 255);

        }

        SDL_RenderSetScale(renderer, 1.0f, 1.0f);

        scene_requests.clear();
    }
#endif

#ifdef __3DS__

    void ImageDB::LoadSheet(const std::string &t3x_path, const std::string &t3s_path) {
        C2D_SpriteSheet new_sheet = C2D_SpriteSheetLoad(t3x_path.c_str());
        if (!new_sheet) {
            Helper::CrashAndPause("error: could not load sheet " + t3x_path);
        }
        loaded_sheets.push_back(new_sheet);

        std::ifstream file(t3s_path);
        if (!file.is_open()) {
            Helper::CrashAndPause("error: could not open " + t3s_path);
        }

        std::string line;
        int current_idx = 0;

        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '-') {
                continue;
            }

            size_t slash_pos = line.find_last_of('/');
            size_t dot_pos = line.find_last_of('.');

            if (dot_pos != std::string::npos) {
                size_t start = 0;
                if (slash_pos != std::string::npos) {
                    start = slash_pos + 1;
                }
                std::string image_name = line.substr(start, dot_pos - start);

                images_3ds[image_name] = C2D_SpriteSheetGetImage(new_sheet, current_idx);
                ++current_idx;
            }
        }
    }
    
    void ImageDB::Init3DS() {
        LoadSheet("romfs:/generated/sprites.t3x", "romfs:/sprites.t3s");
        LoadSheet("romfs:/generated/bg_pack_1.t3x", "romfs:/bg_pack_1.t3s");
        LoadSheet("romfs:/generated/bg_pack_2.t3x", "romfs:/bg_pack_2.t3s");
    }

    void ImageDB::RenderUI() {
        std::stable_sort(ui_requests.begin(), ui_requests.end(), CompareImageRequests);

        for (const auto &req : ui_requests) {
            PlatformTexture tex = GetTexture(req.image_name);

            C2D_ImageTint tint;
            C2D_PlainImageTint(&tint, C2D_Color32(req.r, req.g, req.b, req.a), 0.0f);

            C2D_DrawImageAt(tex, req.x, req.y, 0.5f, &tint, 1.0f, 1.0f);

        }

    }
#else
    void ImageDB::RenderUI(SDL_Renderer* renderer) {
        std::stable_sort(ui_requests.begin(), ui_requests.end(), CompareImageRequests);

        for (const auto &req : ui_requests) {
            //think this code should work even with the typedef change?
            SDL_Texture* tex = GetTexture(req.image_name, renderer);
            float tex_w, tex_h;
            Helper::SDL_QueryTexture(tex, &tex_w, &tex_h);

            SDL_SetTextureColorMod(tex, req.r, req.g, req.b);
            SDL_SetTextureAlphaMod(tex, req.a);

            SDL_FRect dstrect = { static_cast<float>(req.x), static_cast<float>(req.y), static_cast<float>(tex_w), static_cast<float>(tex_h) };
            SDL_FPoint center = { 0.0f, 0.0f };

            Helper::SDL_RenderCopyEx(0, "", renderer, tex, nullptr, &dstrect, 0, &center, SDL_FLIP_NONE);

            SDL_SetTextureColorMod(tex, 255, 255, 255);
            SDL_SetTextureAlphaMod(tex, 255);
        }
        ui_requests.clear();
    }
#endif

#ifdef __3DS__
    void ImageDB::RenderPixelsTop() {
        //blending automatically handled by library
        for (const auto &req : pixel_requests_top) {
            u32 color = C2D_Color32(req.r, req.g, req.b, req.a);
            C2D_DrawRectSolid(req.x, req.y, 0.5f, 1.0f, 1.0f, color);
        }
    }

    void ImageDB::RenderPixelsBottom() {
        //blending automatically handled by library
        for (const auto &req : pixel_requests_bottom) {
            u32 color = C2D_Color32(req.r, req.g, req.b, req.a);
            C2D_DrawRectSolid(req.x, req.y, 0.5f, 1.0f, 1.0f, color);
        }
    }

#else
    void ImageDB::RenderPixels(SDL_Renderer* renderer) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (const auto &req : pixel_requests) {
            SDL_SetRenderDrawColor(renderer, req.r, req.g, req.b, req.a);
            SDL_RenderDrawPoint(renderer, req.x, req.y);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        pixel_requests.clear();
    }
#endif