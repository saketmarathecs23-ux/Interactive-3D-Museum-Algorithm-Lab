#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif
#endif

#include "Feedback.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {
const float BUMP_TIME = 0.30f;
const int RATE = 22050;

void put32(std::vector<unsigned char>& out, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back((unsigned char)(v >> (8 * i)));
}
void put16(std::vector<unsigned char>& out, std::uint16_t v) {
    out.push_back((unsigned char)v);
    out.push_back((unsigned char)(v >> 8));
}
void tag(std::vector<unsigned char>& out, const char* t) { out.insert(out.end(), t, t + 4); }
} // namespace

Feedback::Feedback() : soundOn(true), wasTouching(false), bump(0.0f) {}

void Feedback::update(float deltaTime, bool touching) {
    bump = std::max(0.0f, bump - deltaTime);
    if (touching && !wasTouching) { // react once per contact, not every frame
        bump = BUMP_TIME;
        play(90.0f, 0.16f, 0.8f, 0.8f);
    }
    wasTouching = touching;
}

float Feedback::shake() const {
    return bump <= 0.0f ? 0.0f : 0.025f * (bump / BUMP_TIME) * std::sin(bump * 90.0f);
}

float Feedback::flash() const { return bump / BUMP_TIME; }

void Feedback::playTouch() { play(220.0f, 0.12f, 0.5f, 0.5f); }

void Feedback::playChime(const Vector3& source, const Vector3& listener, const Vector3& forward) {
    const float dx = source.x - listener.x, dz = source.z - listener.z;
    const float distance = std::sqrt(dx * dx + dz * dz);
    // Pan: how far to the listener's right the source lies, -1 .. 1.
    const float pan = distance > 0.01f ? (dx * -forward.z + dz * forward.x) / distance : 0.0f;
    const float volume = 0.9f / (1.0f + 0.25f * distance); // fades with distance
    play(660.0f, 0.45f, volume * std::sqrt((1.0f - pan) * 0.5f), volume * std::sqrt((1.0f + pan) * 0.5f));
}

void Feedback::toggleSound() {
    soundOn = !soundOn;
#ifdef _WIN32
    if (!soundOn) PlaySoundA(NULL, NULL, 0);
#endif
}

// Builds a short decaying tone as a stereo WAV file in memory and plays it.
void Feedback::play(float frequency, float seconds, float leftGain, float rightGain) {
    if (!soundOn) return;
#ifdef _WIN32
    static std::vector<unsigned char> wav; // must outlive asynchronous playback
    PlaySoundA(NULL, NULL, 0);             // stop before overwriting the buffer

    const int samples = (int)(RATE * seconds);
    const std::uint32_t dataBytes = samples * 4;
    wav.clear();
    tag(wav, "RIFF"); put32(wav, 36 + dataBytes); tag(wav, "WAVE");
    tag(wav, "fmt "); put32(wav, 16);
    put16(wav, 1); put16(wav, 2);                  // PCM, two channels
    put32(wav, RATE); put32(wav, RATE * 4);
    put16(wav, 4); put16(wav, 16);                 // 16 bits per sample
    tag(wav, "data"); put32(wav, dataBytes);
    for (int i = 0; i < samples; ++i) {
        const float t = (float)i / RATE;
        const float envelope = std::exp(-5.0f * t / seconds) * std::min(1.0f, t * 300.0f);
        const float s = std::sin(6.2831853f * frequency * t) * envelope * 28000.0f;
        put16(wav, (std::uint16_t)(std::int16_t)(s * leftGain));
        put16(wav, (std::uint16_t)(std::int16_t)(s * rightGain));
    }
    PlaySoundA((LPCSTR)wav.data(), NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
    (void)frequency; (void)seconds; (void)leftGain; (void)rightGain;
#endif
}
