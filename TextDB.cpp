#include "TextDB.h"
#include "Helper.h"
#include <iostream>

void TextDB::Draw3D(
    const std::string &str_content,
    float x,
    float y,
    float parallax_depth,
    const std::string &font_name,
    float font_size,
    float r,
    float g,
    float b,
    float a,
    bool is_bottom_screen
) {
    TextDrawRequest req;
    req.text = str_content;
    req.x = static_cast<int>(x);
    req.y = static_cast<int>(y);
    req.font_name = font_name;
    req.font_size = static_cast<int>(font_size);
    req.r = static_cast<int>(r);
    req.g = static_cast<int>(g);
    req.b = static_cast<int>(b);
    req.a = static_cast<int>(a);

    #ifdef __3DS__
        if (is_bottom_screen) {
            req.parallax_depth = 0.0f;
            text_requests_bottom.push_back(req);
        }
        else {
            req.parallax_depth = parallax_depth;
            text_requests_top.push_back(req);
        }
    #else
        draw_queue.push(req);
    #endif
}

void TextDB::Draw(const std::string &str_content, float x, float y, const std::string &font_name, float font_size, float r, float g, float b, float a, bool is_bottom_screen) {
    TextDB::Draw3D(str_content, x, y, 0.0f, font_name, font_size, r, g, b, a, is_bottom_screen);
}

#ifdef __3DS__
    void TextDB::Init3DS() {
        dynamic_text_buf = C2D_TextBufNew(4096);
    }

    PlatformFont TextDB::GetFont(const std::string &font_name) {
        if (fonts.find(font_name) == fonts.end()) {
            //previous logic that i will have to work on later
            //3ds fonts use bcfnt format huh
            std::string path = "romfs:/fonts/" + font_name + ".bcfnt";
            PlatformFont font = C2D_FontLoad(path.c_str());
            
            //testing logic
            //PlatformFont font = C2D_FontLoadSystem(CFG_REGION_USA);

            if (!font) {
                Helper::CrashAndPause("Failed to load custom font: " + font_name);
            }
            fonts[font_name] = font;
        }
        return fonts[font_name];
    }
#else
    PlatformFont TextDB::GetFont(const std::string &font_name, int font_size) {
        if (fonts[font_name].find(font_size) == fonts[font_name].end()) {
            std::string path = "resources/fonts/" + font_name + ".ttf";
            TTF_Font* font = TTF_OpenFont(path.c_str(), font_size);
            
            //supplementary error check
            if (!font) {
                std::cout << "error: font " << font_name << " missing";
                exit(0);
            }
            fonts[font_name][font_size] = font;
        }
        return fonts[font_name][font_size];
    }
#endif

#ifdef __3DS__
    void TextDB::RenderTop(float eye_offset) {
        C2D_TextBufClear(dynamic_text_buf);
        float slider_state = osGet3DSliderState();
        const float MAX_SEPARATION = 10.0f;

        for (const auto &req : text_requests_top) {
            PlatformFont font = GetFont(req.font_name);

            C2D_Text text_obj;
            C2D_TextFontParse(&text_obj, font, dynamic_text_buf, req.text.c_str());
            C2D_TextOptimize(&text_obj);

            //standard base font roughly size 30, so scaling appropriately
            float scale = req.font_size / 30.0f;

            //draw directly to gpu
            u32 color = C2D_Color32(req.r, req.g, req.b, req.a);
            float shift_x = req.parallax_depth * slider_state * MAX_SEPARATION * eye_offset;
            C2D_DrawText(&text_obj, C2D_WithColor, req.x, req.y, 0.5f, scale, scale, color);
        }
    }

    void TextDB::RenderBottom() {
        C2D_TextBufClear(dynamic_text_buf);
        for (const auto &req : text_requests_bottom) {
            PlatformFont font = GetFont(req.font_name);
            C2D_Text text_obj;
            C2D_TextFontParse(&text_obj, font, dynamic_text_buf, req.text.c_str());
            C2D_TextOptimize(&text_obj);

            float scale = req.font_size / 30.0f;
            u32 color = C2D_Color32(req.r, req.g, req.b, req.a);
            C2D_DrawText(&text_obj, C2D_WithColor, req.x, req.y, 0.5f, scale, scale, color);
        }
    }

    void TextDB::ClearRequests() {
        text_requests_top.clear();
        text_requests_bottom.clear();
    }
#else
    void TextDB::Render(SDL_Renderer* renderer) {
        while (!draw_queue.empty()) {
            TextDrawRequest req = draw_queue.front();
            draw_queue.pop();

            TTF_Font* font = GetFont(req.font_name, req.font_size);

            SDL_Color req_color = {
                static_cast<Uint8>(req.r), 
                static_cast<Uint8>(req.g), 
                static_cast<Uint8>(req.b), 
                static_cast<Uint8>(req.a)
            };

            SDL_Surface* surface = TTF_RenderText_Solid(font, req.text.c_str(), req_color);
            if (surface) {
                SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
                SDL_FRect dst = { 
                    static_cast<float>(req.x), 
                    static_cast<float>(req.y), 
                    static_cast<float>(surface->w), 
                    static_cast<float>(surface->h) 
                };

                Helper::SDL_RenderCopyEx(
                    0,
                    "",
                    renderer,
                    texture,
                    nullptr,
                    &dst,
                    0.0f,
                    nullptr,
                    SDL_FLIP_NONE
                );

                SDL_DestroyTexture(texture);
                SDL_FreeSurface(surface);
            }
        }
    }
#endif