#include "AudioDB.h"
#include "Helper.h"
#include <iostream>
#include <filesystem>

#ifdef __3DS__
    //wav decoder for 3DS
    #define DR_WAV_IMPLEMENTATION
    #include "dr_wav.h"
#else
    #include "AudioHelper.h"
#endif

#ifdef __3DS__
    void AudioDB::Init3DS() {
        ndspInit();
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);

        //initializes all 24 hardware channels
        for (int i = 0; i < 24; ++i) {
            ndspChnSetInterp(i, NDSP_INTERP_LINEAR);
            ndspChnSetRate(i, 22050);
            ndspChnSetFormat(i, NDSP_FORMAT_MONO_PCM16);
        }
    }

    void AudioDB::Exit3DS() {
        //frees linear ram allocated from init3ds() before closing game
        for (auto const &[name, clip] : sounds) {
            linearFree(clip->audio_data);
            delete clip;
        }
        ndspExit();
    }

#endif

#ifdef __3DS__
    PlatformClip AudioDB::GetClip(const std::string &clip_name) {
        if (sounds.find(clip_name) == sounds.end()) {
            std::string path = "romfs:/audio/" + clip_name + ".wav";

            unsigned int channels;
            unsigned int sample_rate;
            drwav_uint64 total_pcm_frame_count;

            //ask dr_wav to decode file directly into standard ram
            int16_t* pcm_data = drwav_open_file_and_read_pcm_frames_s16(
                path.c_str(),
                &channels,
                &sample_rate,
                &total_pcm_frame_count,
                NULL
            );

            if (pcm_data == NULL) {
                Helper::CrashAndPause("failed to load 3ds wav: " + clip_name);
            }

            //exact byte size of raw audio
            u32 data_size = total_pcm_frame_count * channels * sizeof(int16_t);

            //allocate 3DS linear ram and copy audio over
            void* linear_audio_data = linearAlloc(data_size);
            memcpy(linear_audio_data, pcm_data, data_size);

            //free temp standard ram
            drwav_free(pcm_data, NULL);

            //build hardware instruction struct
            HardwareClip* clip = new HardwareClip();
            clip->audio_data = linear_audio_data;

            memset(&clip->wave_buf, 0, sizeof(ndspWaveBuf));
            clip->wave_buf.data_vaddr = clip->audio_data;
            clip->wave_buf.nsamples = total_pcm_frame_count;
            //set during play
            clip->wave_buf.looping = false;
            clip->wave_buf.status = NDSP_WBUF_FREE;

            //push raw data to physical DSP cache
            DSP_FlushDataCache(clip->audio_data, data_size);

            sounds[clip_name] = clip;
        }

        return sounds[clip_name];
    }
#else
    PlatformClip AudioDB::GetClip(const std::string &clip_name) {
        if (sounds.find(clip_name) == sounds.end()) {
            std::string path_wav = "resources/audio/" + clip_name + ".wav";
            std::string path_ogg = "resources/audio/" + clip_name + ".ogg";
            
            Mix_Chunk* chunk = nullptr;
            if (std::filesystem::exists(path_wav)) {
                chunk = AudioHelper::Mix_LoadWAV(path_wav.c_str());
            } 
            else if (std::filesystem::exists(path_ogg)) {
                chunk = AudioHelper::Mix_LoadWAV(path_ogg.c_str());
            }
            
            if (!chunk) {
                //supplementary error check, dunno if should return 0 tho
                std::cout << "error: failed to load audio clip " << clip_name << "\n";
                std::cout << "SDL_mixer Error: " << Mix_GetError() << '\n';
            }

            sounds[clip_name] = chunk;

        }
        return sounds[clip_name];
    }
#endif

void AudioDB::Play(int channel, const std::string &clip_name, bool does_loop) {
    PlatformClip clip = GetClip(clip_name);

    #ifdef __3DS__
        //dont play if specific channel already busy
        if (clip->wave_buf.status == NDSP_WBUF_PLAYING) {
            ndspChnWaveBufClear(channel);
        }

        clip->wave_buf.looping = does_loop;

        //fire hardware command
        ndspChnWaveBufAdd(channel, &clip->wave_buf);
    #else
        if (clip) {
            int loop_count = 0;
            if (does_loop) {
                loop_count = -1;
            }
            AudioHelper::Mix_PlayChannel(channel, clip, loop_count);
        }
    #endif
}

void AudioDB::Halt(int channel) {
    #ifdef __3DS__
        //clears wave buffer queue and stops playback
        ndspChnWaveBufClear(channel);
    #else
        AudioHelper::Mix_HaltChannel(channel);
    #endif
}

void AudioDB::SetVolume(int channel, float volume) {
    #ifdef __3DS__
        //ndsp volume goes from 0.0f to 1.0f, this assumes user volume goes from 0-128 to normalize it
        float normalized_vol = volume / 128.0f;

        //mix stereo pan
        float mix[12];
        memset(mix, 0, sizeof(mix));
        mix[0] = normalized_vol;
        mix[1] = normalized_vol;
        ndspChnSetMix(channel, mix);
    #else
        AudioHelper::Mix_Volume(channel, static_cast<int>(volume));
    #endif
}