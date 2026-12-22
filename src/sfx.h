#pragma once

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace ryan {

// Tiny zero-asset procedural 8-bit UI sound effects (SDL3 audio stream).
// Always call close() before launching a game so Linux ALSA is 100% free!
class Sfx {
public:
    enum class Sound { Tick, Confirm, Back, Fav, Launch, Wake };

    bool enabled = true;

    bool init() {
        if (stream_) return true;
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
        SDL_AudioSpec spec{SDL_AUDIO_F32, 1, 22050};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream_) return false;
        SDL_ResumeAudioStreamDevice(stream_);
        return true;
    }

    void close() {
        if (stream_) {
            SDL_DestroyAudioStream(stream_);
            stream_ = nullptr;
        }
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    void play(Sound s) {
        if (!enabled) return;
        if (!stream_ && !init()) return;
        auto pushTone = [&](float f0, float f1, float dur, float vol, bool tri) {
            const int sr = 22050;
            int n = std::max(1, int(sr * dur));
            std::vector<float> buf(static_cast<size_t>(n));
            float phase = 0.f;
            for (int i = 0; i < n; ++i) {
                float t = float(i) / float(n);
                float freq = f0 + (f1 - f0) * t;
                phase += freq / float(sr);
                float frac = phase - std::floor(phase);
                float w = tri ? (4.f * std::fabs(frac - 0.5f) - 1.f) : std::sin(frac * 6.2831853f);
                float env = std::min(1.f, t * 25.f) * (1.f - t) * (1.f - t);
                buf[size_t(i)] = w * env * vol;
            }
            SDL_PutAudioStreamData(stream_, buf.data(), int(buf.size() * sizeof(float)));
        };
        SDL_ClearAudioStream(stream_);
        switch (s) {
            case Sound::Tick:    pushTone(680.f, 520.f, 0.028f, 0.08f, true); break;
            case Sound::Confirm: pushTone(520.f, 880.f, 0.055f, 0.11f, false); break;
            case Sound::Back:    pushTone(420.f, 260.f, 0.048f, 0.09f, true); break;
            case Sound::Fav:     pushTone(587.f, 880.f, 0.06f, 0.10f, false); pushTone(880.f, 1175.f, 0.09f, 0.10f, false); break;
            case Sound::Launch:  pushTone(440.f, 660.f, 0.08f, 0.12f, false); pushTone(660.f, 990.f, 0.13f, 0.12f, false); break;
            case Sound::Wake:    pushTone(494.f, 740.f, 0.06f, 0.09f, false); break;
        }
    }

private:
    SDL_AudioStream* stream_ = nullptr;
};

}  // namespace ryan
