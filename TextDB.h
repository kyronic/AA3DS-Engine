#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <queue>

#ifdef __3DS__
	#include <3ds.h>
	#include <citro2d.h>
	typedef C2D_Font PlatformFont;
#else
	#include "SDL2/SDL.h"
	#include "SDL2_ttf/SDL_ttf.h"
	#include "Helper.h"
	typedef TTF_Font* PlatformFont;
#endif



struct TextDrawRequest {
	std::string text;
	int x, y;
	std::string font_name;
	int font_size;
	//no longer using SDL_Color to allow cross-platform usage
	int r, g, b, a;
	float parallax_depth;
};
class TextDB {
public:

	#ifdef __3DS__
		static void RenderTop(float eye_offset);
		static void RenderBottom();
		static void ClearRequests();
		static void Init3DS();
		static void Draw(
			const std::string &str_content, 
			float x, 
			float y,
			const std::string &font_name,
			float font_size,
			float r,
			float g,
			float b,
			float a,
			bool is_bottom_screen = false
		);
		static void Draw3D(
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
			bool is_bottom_screen = false
		);
	#else
		static void Render(SDL_Renderer* renderer);
		static void Draw(
		const std::string &str_content, 
		float x, 
		float y,
		const std::string &font_name,
		float font_size,
		float r,
		float g,
		float b,
		float a
	);
	#endif

private:
	#ifdef __3DS__
		static PlatformFont GetFont(const std::string &font_name);
		static inline std::unordered_map<std::string, PlatformFont> fonts;
		//buffer memory pool
		static inline C2D_TextBuf dynamic_text_buf;
		static inline std::vector<TextDrawRequest> text_requests_top;
		static inline std::vector<TextDrawRequest> text_requests_bottom;
	#else
		static PlatformFont GetFont(const std::string &font_name, int font_size);
		static inline std::unordered_map<std::string, std::unordered_map<int, PlatformFont>> fonts;
		static inline std::vector<TextDrawRequest> draw_queue;
	#endif
};