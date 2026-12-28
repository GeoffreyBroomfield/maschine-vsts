#pragma once

#include "dsp/DelayLine.h"
#include "dsp/Envelope.h"
#include "dsp/LadderFilter.h"
#include "dsp/Smoother.h"

#include <array>
#include <cstdint>

namespace afterglow {

inline constexpr int kNumVoices = 6;
inline constexpr int kControlSamples = 16;

struct Settings
{
    float attackSeconds = 1.2f;
    float releaseSeconds = 2.5f;
    float cutoffHz = 1400.f;
    float movement = 0.45f;
    float detune = 0.30f;
    float chorus = 0.40f;
    float wave = 0.f;
    float level = 0.75f;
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
        float panL = 0.7f;
        float panR = 0.7f;
        float inc1 = 0.f;
        float inc2 = 0.f;
        float phase1 = 0.f;
        float phase2 = 0.f;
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
    lab::dsp::Smoother cutoffOctaves_;
    lab::dsp::Smoother movement_;
    lab::dsp::Smoother detune_;
    lab::dsp::Smoother chorus_;
    lab::dsp::Smoother level_;

    float lfoPhase_ = 0.f;
    float lfoRate_ = 0.12f;
    float chorusPhase_ = 0.f;
    float lastCutoffOctaves_ = 8.f;
    float lastMovement_ = 0.f;
    float lastDetune_ = 0.f;
    float lastChorus_ = 0.f;
    int lastWave_ = 0;
    float lastLevel_ = 0.75f;

    std::array<Voice, kNumVoices> voices_;
    lab::dsp::LadderFilter<float> filterLeft_;
    lab::dsp::LadderFilter<float> filterRight_;
    lab::dsp::DelayLine chorusLeft_;
    lab::dsp::DelayLine chorusRight_;
};

} // namespace afterglow
