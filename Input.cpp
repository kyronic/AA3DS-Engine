#include "Input.h"

#ifdef __3DS__
	//3ds keycode conversion
	const std::unordered_map<std::string, u32> __keycode_to_3ds = {
    {"up", KEY_DUP | KEY_CPAD_UP},       // D-Pad Up or Circle Pad Up
    {"down", KEY_DDOWN | KEY_CPAD_DOWN},
    {"right", KEY_DRIGHT | KEY_CPAD_RIGHT},
    {"left", KEY_DLEFT | KEY_CPAD_LEFT},
    {"space", KEY_A},                    // Map Spacebar to the 'A' button
    {"z", KEY_B},                        // Map Z to the 'B' button
    {"x", KEY_X},                        // Map X to the 'X' button
    {"c", KEY_Y},                        // Map C to the 'Y' button
    {"lshift", KEY_L},                   // Map L-Shift to the Left Bumper
    {"rshift", KEY_R},                   // Map R-Shift to the Right Bumper
    {"escape", KEY_START},               // Map Escape to Start
    {"return", KEY_START},
    {"enter", KEY_START},
    {"tab", KEY_SELECT}                  // Map Tab to Select
	};
#else
	//keycode conversion
	const std::unordered_map<std::string, SDL_Scancode> __keycode_to_scancode = {
		// Directional (arrow) Keys
		{"up", SDL_SCANCODE_UP},
		{"down", SDL_SCANCODE_DOWN},
		{"right", SDL_SCANCODE_RIGHT},
		{"left", SDL_SCANCODE_LEFT},

		// Misc Keys
		{"escape", SDL_SCANCODE_ESCAPE},

		// Modifier Keys
		{"lshift", SDL_SCANCODE_LSHIFT},
		{"rshift", SDL_SCANCODE_RSHIFT},
		{"lctrl", SDL_SCANCODE_LCTRL},
		{"rctrl", SDL_SCANCODE_RCTRL},
		{"lalt", SDL_SCANCODE_LALT},
		{"ralt", SDL_SCANCODE_RALT},

		// Editing Keys
		{"tab", SDL_SCANCODE_TAB},
		{"return", SDL_SCANCODE_RETURN},
		{"enter", SDL_SCANCODE_RETURN},
		{"backspace", SDL_SCANCODE_BACKSPACE},
		{"delete", SDL_SCANCODE_DELETE},
		{"insert", SDL_SCANCODE_INSERT},

		// Character Keys
		{"space", SDL_SCANCODE_SPACE},
		{"a", SDL_SCANCODE_A},
		{"b", SDL_SCANCODE_B},
		{"c", SDL_SCANCODE_C},
		{"d", SDL_SCANCODE_D},
		{"e", SDL_SCANCODE_E},
		{"f", SDL_SCANCODE_F},
		{"g", SDL_SCANCODE_G},
		{"h", SDL_SCANCODE_H},
		{"i", SDL_SCANCODE_I},
		{"j", SDL_SCANCODE_J},
		{"k", SDL_SCANCODE_K},
		{"l", SDL_SCANCODE_L},
		{"m", SDL_SCANCODE_M},
		{"n", SDL_SCANCODE_N},
		{"o", SDL_SCANCODE_O},
		{"p", SDL_SCANCODE_P},
		{"q", SDL_SCANCODE_Q},
		{"r", SDL_SCANCODE_R},
		{"s", SDL_SCANCODE_S},
		{"t", SDL_SCANCODE_T},
		{"u", SDL_SCANCODE_U},
		{"v", SDL_SCANCODE_V},
		{"w", SDL_SCANCODE_W},
		{"x", SDL_SCANCODE_X},
		{"y", SDL_SCANCODE_Y},
		{"z", SDL_SCANCODE_Z},
		{"0", SDL_SCANCODE_0},
		{"1", SDL_SCANCODE_1},
		{"2", SDL_SCANCODE_2},
		{"3", SDL_SCANCODE_3},
		{"4", SDL_SCANCODE_4},
		{"5", SDL_SCANCODE_5},
		{"6", SDL_SCANCODE_6},
		{"7", SDL_SCANCODE_7},
		{"8", SDL_SCANCODE_8},
		{"9", SDL_SCANCODE_9},
		{"/", SDL_SCANCODE_SLASH},
		{";", SDL_SCANCODE_SEMICOLON},
		{"=", SDL_SCANCODE_EQUALS},
		{"-", SDL_SCANCODE_MINUS},
		{".", SDL_SCANCODE_PERIOD},
		{",", SDL_SCANCODE_COMMA},
		{"[", SDL_SCANCODE_LEFTBRACKET},
		{"]", SDL_SCANCODE_RIGHTBRACKET},
		{"\\", SDL_SCANCODE_BACKSLASH},
		{"'", SDL_SCANCODE_APOSTROPHE}
	};
#endif

void Input::Init() {
	#ifndef __3DS__
		for (int code = SDL_SCANCODE_UNKNOWN; code < SDL_NUM_SCANCODES; ++code) {
			keyboard_states[static_cast<SDL_Scancode>(code)] = INPUT_STATE_UP;
		}
	#endif
}

#ifdef __3DS__
	void Input::Update3DS() {
		hidScanInput();

		//functions already built into library for this
		keys_down = hidKeysDown();
		keys_held = hidKeysHeld();
		keys_up = hidKeysUp();

		if (keys_held && KEY_TOUCH) {
			touchPosition touch;
			hidTouchRead(&touch);
			mouse_position.x = static_cast<float>(touch.px);
			mouse_position.y = static_cast<float>(touch.py);
		}
	}
#else
	void Input::ProcessEvent(const SDL_Event &e) {
		if (e.type == SDL_KEYDOWN) {
			keyboard_states[e.key.keysym.scancode] = INPUT_STATE_JUST_BECAME_DOWN;
			just_became_down_scancodes.push_back(e.key.keysym.scancode);
		}
		else if (e.type == SDL_KEYUP) {
			keyboard_states[e.key.keysym.scancode] = INPUT_STATE_JUST_BECAME_UP;
			just_became_up_scancodes.push_back(e.key.keysym.scancode);
		}
		else if (e.type == SDL_MOUSEMOTION) {
			mouse_position.x = static_cast<float>(e.motion.x);
			mouse_position.y = static_cast<float>(e.motion.y);
		}
		else if (e.type == SDL_MOUSEBUTTONDOWN) {
			mouse_button_states[e.button.button] = INPUT_STATE_JUST_BECAME_DOWN;
			just_became_down_buttons.push_back(e.button.button);
		}
		else if  (e.type == SDL_MOUSEBUTTONUP) {
			mouse_button_states[e.button.button] = INPUT_STATE_JUST_BECAME_UP;
			just_became_up_buttons.push_back(e.button.button);
		}
		else if (e.type == SDL_MOUSEWHEEL) {
			mouse_scroll_this_frame = e.wheel.preciseY;
		}
	}
#endif

void Input::LateUpdate() {
	#ifndef __3DS__
		for (const SDL_Scancode &code : just_became_down_scancodes) {
			keyboard_states[code] = INPUT_STATE_DOWN;
		}
		just_became_down_scancodes.clear();

		for (const SDL_Scancode &code : just_became_up_scancodes) {
			keyboard_states[code] = INPUT_STATE_UP;
		}
		just_became_up_scancodes.clear();

		for (const int &button : just_became_down_buttons) {
			mouse_button_states[button] = INPUT_STATE_DOWN;
		}
		just_became_down_buttons.clear();

		for (const int &button : just_became_up_buttons) {
			mouse_button_states[button] = INPUT_STATE_UP;
		}
		just_became_up_buttons.clear();

		mouse_scroll_this_frame = 0;
	#endif
}

bool Input::GetKey(const std::string &keycode) {
	#ifdef __3DS__
		if (__keycode_to_3ds.find(keycode) != __keycode_to_3ds.end()) {
			u32 target_key = __keycode_to_3ds.at(keycode);
			return (keys_held & target_key) || (keys_down & target_key);
		}
	#else
		if (__keycode_to_scancode.find(keycode) == __keycode_to_scancode.end()) {
			return false;
		}
		SDL_Scancode code = __keycode_to_scancode.at(keycode);
		return keyboard_states[code] == INPUT_STATE_DOWN
		|| keyboard_states[code] == INPUT_STATE_JUST_BECAME_DOWN;
	#endif
}

bool Input::GetKeyDown(const std::string &keycode) {
	#ifdef __3DS__
		if (__keycode_to_3ds.find(keycode) != __keycode_to_3ds.end()) {
			return (keys_down & __keycode_to_3ds.at(keycode));
		}
		return false;
	#else
		if (__keycode_to_scancode.find(keycode) == __keycode_to_scancode.end()) {
			return false;
		}
		SDL_Scancode code = __keycode_to_scancode.at(keycode);
		return keyboard_states[code] == INPUT_STATE_JUST_BECAME_DOWN;
	#endif
}

bool Input::GetKeyUp(const std::string &keycode) {
	#ifdef __3DS__
		if (__keycode_to_3ds.find(keycode) != __keycode_to_3ds.end()) {
			return (keys_up & __keycode_to_3ds.at(keycode));
		}
		return false;
	#else
		if (__keycode_to_scancode.find(keycode) == __keycode_to_scancode.end()) {
			return false;
		}
		SDL_Scancode code = __keycode_to_scancode.at(keycode);
		return keyboard_states[code] == INPUT_STATE_JUST_BECAME_UP;
	#endif
}

glm::vec2 Input::GetMousePosition() {
    return mouse_position;
}

bool Input::GetMouseButton(int button) {
	#ifdef __3DS__
		if (button == 1) {
			//left click is treated as touching the screen
			return (keys_held & KEY_TOUCH) || (keys_down & KEY_TOUCH);
		}
		return false;
	#else
		return mouse_button_states[button] == INPUT_STATE_DOWN
		|| mouse_button_states[button] == INPUT_STATE_JUST_BECAME_DOWN;
	#endif
}

bool Input::GetMouseButtonDown(int button) {
	#ifdef __3DS__
		if (button == 1) {
			return (keys_down & KEY_TOUCH);
		}
		return false;
	#else
    	return mouse_button_states[button] == INPUT_STATE_JUST_BECAME_DOWN;
	#endif
}
	
bool Input::GetMouseButtonUp(int button) {
	#ifdef __3DS__
		if (button == 1) {
			return (keys_up & KEY_TOUCH);
		}
		return false;
	#else
    	return mouse_button_states[button] == INPUT_STATE_JUST_BECAME_UP;
	#endif
}
	
float Input::GetMouseScrollDelta() {
	#ifdef __3DS__
		return 0.0f;
	#else
    	return mouse_scroll_this_frame;
	#endif
}

void Input::HideCursor() {
	#ifndef __3DS__
    	SDL_ShowCursor(SDL_DISABLE);
	#endif
}

void Input::ShowCursor() {
	#ifndef __3DS__
    	SDL_ShowCursor(SDL_ENABLE);
	#endif
}