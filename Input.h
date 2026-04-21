#ifndef INPUT_H
#define INPUT_H

#include "glm/glm.hpp"
#include <unordered_map>
#include <vector>
#include <string>

#ifdef __3DS__
	#include <3ds.h>
#else
	#include "SDL2/SDL.h"
#endif

enum INPUT_STATE { INPUT_STATE_UP, INPUT_STATE_JUST_BECAME_DOWN, INPUT_STATE_DOWN, INPUT_STATE_JUST_BECAME_UP };

class Input
{
public:
	static void Init(); // Call before main loop begins.
	#ifdef __3DS__
		static void Update3DS(); //process event replacement
	#else
		static void ProcessEvent(const SDL_Event & e); // Call every frame at start of event loop.
	#endif
	static void LateUpdate(); // Call at frame end.

	static bool GetKey(const std::string &keycode);
	static bool GetKeyDown(const std::string &keycode);
	static bool GetKeyUp(const std::string &keycode);

	static glm::vec2 GetMousePosition();

	static bool GetMouseButton(int button);
	static bool GetMouseButtonDown(int button);
	static bool GetMouseButtonUp(int button);
	static float GetMouseScrollDelta();
	static void HideCursor();
	static void ShowCursor();

private:
	static inline glm::vec2 mouse_position;

	#ifdef __3DS__
		//3DS hardware states
		static inline u32 keys_down = 0;
		static inline u32 keys_held = 0;
		static inline u32 keys_up = 0;
	#else
		static inline std::unordered_map<SDL_Scancode, INPUT_STATE> keyboard_states;
		static inline std::vector<SDL_Scancode> just_became_down_scancodes;
		static inline std::vector<SDL_Scancode> just_became_up_scancodes;
		static inline std::unordered_map<int, INPUT_STATE> mouse_button_states;
		static inline std::vector<int> just_became_down_buttons;
		static inline std::vector<int> just_became_up_buttons;
		static inline float mouse_scroll_this_frame = 0;
	#endif
};

#endif
