#pragma once
#include <vector>
#include <string>
#include <unordered_map>

#ifdef __3DS__
	#include <3ds.h>
	#include <citro2d.h>
	//trick to swap between sdl_textures and c2d_image
	typedef C2D_Image PlatformTexture;
#else
	#include "SDL2/SDL.h"
	#include "SDL2_image/SDL_image.h"
	typedef SDL_Texture* PlatformTexture;
#endif

struct ImageDrawRequest {
	std::string image_name;
	float x, y;
	int rotation_degrees;
	float scale_x, scale_y;
	float pivot_x, pivot_y;
	int r, g, b, a;
	int sorting_order;
	//3d depth variable
	float parallax_depth;
};

struct PixelDrawRequest {
	int x, y;
	int r, g, b, a;
};
class ImageDB {
public:

	static void DrawUI(const std::string &image_name, float x, float y);
	static void DrawUIEx(
		const std::string &image_name, 
		float x,
		float y,
		float r,
		float g,
		float b,
		float a,
		float sorting_order
	);
	static void Draw3D(const std::string &image_name, float x, float y, float parallax_depth, bool is_bottom_screen = false);
	static void Draw(const std::string &image_name, float x, float y, bool is_bottom_screen = false);
	static void DrawEx(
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
	);
	static void DrawPixel(float x, float y, float r, float g, float b, float a, bool is_bottom_screen);
	#ifndef __3DS__
		static void AddTexture(const std::string& name, SDL_Texture* texture);
	#endif

	#ifdef __3DS__
		static void RenderSceneTop(float eye_offset);
		static void RenderSceneBottom();
		static void RenderUI();
		static void RenderPixelsTop();
		static void RenderPixelsBottom();
		static void ClearRequests();
		static void Init3DS();
	#else
		static void RenderScene(SDL_Renderer* renderer);
		static void RenderUI(SDL_Renderer* renderer);
		static void RenderPixels(SDL_Renderer* renderer);
	#endif

private:

	#ifdef __3DS__
		static PlatformTexture GetTexture(const std::string &image_name);
		static void LoadSheet(const std::string& t3x_path, const std::string& t3s_path);
		static inline std::vector<C2D_SpriteSheet> loaded_sheets;
		static inline std::unordered_map<std::string, C2D_Image> images_3ds;
		static inline std::vector<ImageDrawRequest> scene_requests_top;
		static inline std::vector<ImageDrawRequest> scene_requests_bottom;
		static inline std::vector<PixelDrawRequest> pixel_requests_top;
		static inline std::vector<PixelDrawRequest> pixel_requests_bottom;
	#else
		static SDL_Texture* GetTexture(const std::string &image_name, SDL_Renderer* renderer);
		static inline std::unordered_map<std::string, PlatformTexture> textures;
		static inline std::vector<ImageDrawRequest> scene_requests;
		static inline std::vector<PixelDrawRequest> pixel_requests;
	#endif
	
	static inline std::vector<ImageDrawRequest> ui_requests;
};