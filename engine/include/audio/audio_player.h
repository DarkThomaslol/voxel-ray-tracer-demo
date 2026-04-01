#pragma once

namespace Tmpl8
{
    class AudioPlayer
    {
    public:
        AudioPlayer();
        ~AudioPlayer();

        bool Init();
        void Play(const char* path);
        void Stop();
        bool IsPlaying() const { return playing; }

        void SetVolume(float v);
        float GetVolume() const;

        const char* GetStatus() const { return status; }

    private:
        char status[256] = "Not initialized";

        void* engine = nullptr;
        void* sound = nullptr;
        bool playing = false;
        bool initialized = false;
    };
}