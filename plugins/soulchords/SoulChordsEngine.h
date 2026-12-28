#pragma once

#include "dsp/DelayLine.h"
#include "dsp/Envelope.h"
#include "dsp/LadderFilter.h"
#include "dsp/Smoother.h"

#include <array>
#include <cstdint>

namespace soulchords {

inline constexpr int kNumVoices = 16;
inline constexpr int kControlSamples = 16;

struct Settings
{
    float key = 0.f;
    float bank = 0.f;
    float voicing = 0.f;
    float strumSeconds = 0.018f;
    float attackSeconds = 0.04f;
    float releaseSeconds = 1.2f;
    float toneHz = 2800.f;
    float chorus = 0.35f;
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
        bool pending = false;
        int delaySamples = 0;
        int pitch = -1;
        int triggerSlot = -1;
        uint64_t serial = 0;
        float velocity = 0.f;
        float phase = 0.f;
        float inc = 0.f;
        float panL = 0.7f;
        float panR = 0.7f;
        lab::dsp::Adsr env;

        bool active() const { return pending || !env.idle(); }
        float level() const { return env.level(); }
    };

    void updateControl(bool snap);
    int slotForPitch(int pitch) const;
    int allocateVoice();
    void releaseSlot(int slot);
    void startVoice(int slotIndex, int pitch, int triggerSlot, float velocity, int delaySamples,
                    uint64_t serial);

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
    lab::dsp::Smoother chorus_;
    float lastToneOctaves_ = 11.5f;
    float lastChorus_ = 0.35f;
    float chorusPhase_ = 0.f;

    std::array<Voice, kNumVoices> voices_;
    lab::dsp::LadderFilter<float> filterLeft_;
    lab::dsp::LadderFilter<float> filterRight_;
    lab::dsp::DelayLine chorusLeft_;
    lab::dsp::DelayLine chorusRight_;
};

} // namespace soulchords
