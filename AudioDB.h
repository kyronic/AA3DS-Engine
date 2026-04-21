#pragma once
#include <unordered_map>
#include <string>
#ifdef __3DS__
	#include <3ds.h>

	//holds hardware buffer and raw memory
	struct HardwareClip {
		ndspWaveBuf wave_buf;
		void* audio_data;
	};
	typedef HardwareClip* PlatformClip;
#else
	#include "SDL2_mixer/SDL_mixer.h"
	typedef Mix_Chunk* PlatformClip;
	#include <filesystem>
#endif

class AudioDB {
public:
	static void Play(int channel, const std::string &clip_name, bool does_loop);
	static void Halt(int channel);
	static void SetVolume(int channel, float volume);
	
	#ifdef __3DS__
		static void Init3DS();
		static void Exit3DS();
	#endif

private:
	static PlatformClip GetClip(const std::string &clip_name);
	static inline std::unordered_map<std::string, PlatformClip> sounds;
};