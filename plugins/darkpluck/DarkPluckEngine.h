#pragma once

#include "dsp/Envelope.h"
#include "dsp/LadderFilter.h"
#include "dsp/Smoother.h"

#include <array>
#include <cstdint>

namespace darkpluck {

inline constexpr int kNumVoices = 8;
inline constexpr int kControlSamples = 16;

struct Settings
{
    float mod = 0.35f;
    float decaySeconds = 0.35f;
    float toneHz = 2200.f;
    float drive = 0.30f;
    float sub = 0.20f;
    float width = 0.50f;
    float attackSeconds = 0.002f;
    float level = 0.78f;
    float subRoot = 0.f;
};

class Engine
{
public:
    void prepare(double sampleRate);
    void reset();
    void setSettings(const Settings &settings);
    void noteOn(int pitch, int noteId, float velocity);
    void noteOff(int pitch, int noteId);
    bool render(float *left, float *right, int frames);

private:
    struct Voice
    {
        bool held = false;
        int pitch = -1;
        int noteId = -1;
        uint64_t serial = 0;
        float velocity = 0.f;
        float phase = 0.f;
        float modPhase = 0.f;
        float subPhase = 0.f;
        float inc = 0.f;
        float panL = 0.7f;
        float panR = 0.7f;
        lab::dsp::Adsr env;

        bool active() const { return !env.idle(); }
        float level() const { return env.level(); }
    };

    void updateControl(bool snap);
    void startVoice(int slot, int pitch, int noteId, float velocity, uint64_t serial);

    int framesToControl_ = 0;
    int idleFrames_ = 0;
    int tailFrames_ = 0;
    bool sleeping_ = true;
    uint64_t serial_ = 0;
    float sampleRate_ = 48000.f;
    float controlRate_ = 3000.f;

    Settings settings_;
    lab::dsp::Adsr::Coefs envelope_;
    lab::dsp::Smoother toneOctaves_;
    lab::dsp::Smoother mod_;
    lab::dsp::Smoother drive_;
    lab::dsp::Smoother sub_;
    lab::dsp::Smoother width_;
    lab::dsp::Smoother level_;
    lab::dsp::Smoother subRoot_;

    float lastToneOctaves_ = 11.f;
    float lastMod_ = 0.35f;
    float lastDrive_ = 0.30f;
    float lastSub_ = 0.20f;
    float lastWidth_ = 0.50f;
    float lastLevel_ = 0.78f;
    float lastSubRoot_ = 0.f;
    float lastSubRatio_ = 1.f;

    std::array<Voice, kNumVoices> voices_;
    lab::dsp::LadderFilter<float> filterLeft_;
    lab::dsp::LadderFilter<float> filterRight_;
};

} // namespace darkpluck
