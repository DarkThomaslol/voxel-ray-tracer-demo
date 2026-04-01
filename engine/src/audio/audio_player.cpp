#pragma warning(push)
#pragma warning(disable: 4239)
#pragma warning(disable: 4244)
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#pragma warning(pop)
#include "audio/audio_player.h"
#include <cstdio>

namespace Tmpl8
{
    AudioPlayer::AudioPlayer()
    {
        engine = new ma_engine();
        sound = new ma_sound();
    }

    AudioPlayer::~AudioPlayer()
    {
        Stop();
        if (initialized) ma_engine_uninit((ma_engine*)engine);
        delete (ma_sound*)sound;
        delete (ma_engine*)engine;
    }

    bool AudioPlayer::Init()
    {
        ma_engine_config config = ma_engine_config_init();
        ma_result result = ma_engine_init(&config, (ma_engine*)engine);
        initialized = (result == MA_SUCCESS);
        snprintf(status, sizeof(status), "Init: %s (code %d)", initialized ? "OK" : "FAILED", result);
        return initialized;
    }

    void AudioPlayer::Play(const char* path)
    {
        if (!initialized)
        {
            snprintf(status, sizeof(status), "Engine not initialized!");
            return;
        }

        FILE* f = nullptr;
        fopen_s(&f, path, "rb");
        if (!f)
        {
            snprintf(status, sizeof(status), "File not found: '%s'", path);
            return;
        }
        fclose(f);

        Stop();

        ma_result result = ma_sound_init_from_file(
            (ma_engine*)engine, path,
            0, nullptr, nullptr, (ma_sound*)sound
        );

        if (result != MA_SUCCESS)
        {
            snprintf(status, sizeof(status), "Load FAILED: '%s' (code %d)", path, result);
            return;
        }

        result = ma_sound_start((ma_sound*)sound);
        playing = (result == MA_SUCCESS);
        snprintf(status, sizeof(status), "Playing: '%s' (%s)", path, playing ? "OK" : "FAILED");
    }

    void AudioPlayer::Stop()
    {
        if (playing)
        {
            ma_sound_stop((ma_sound*)sound);
            ma_sound_uninit((ma_sound*)sound);
            playing = false;
            snprintf(status, sizeof(status), "Stopped");
        }
    }

    void AudioPlayer::SetVolume(float v)
    {
        if (initialized) ma_engine_set_volume((ma_engine*)engine, v);
    }

    float AudioPlayer::GetVolume() const
    {
        if (initialized) return ma_engine_get_volume((ma_engine*)engine);
        return 0.f;
    }
}