#pragma once

#include "dsp/Allpass.h"
#include "dsp/DelayLine.h"
#include "dsp/OnePole.h"
#include "dsp/Smoother.h"

#include <array>

namespace rumble {

inline constexpr int kControlSamples = 32;

struct Settings
{
    float size = 0.40f;
    float decay = 0.62f;
    float toneHz = 1800.f;
    float predelayMs = 12.f;
    float drive = 0.30f;
    float width = 0.60f;
    float mix = 0.35f;
    float level = 0.85f;
};

class Engine
{
public:
    void prepare(double sampleRate);
    void reset();
    void setSettings(const Settings &settings);
    void process(const float *inLeft, const float *inRight, float *outLeft, float *outRight, int frames);

private:
    void updateControl(bool snap);

    int framesToControl_ = 0;
    float sampleRate_ = 48000.f;
    float controlRate_ = 1500.f;

    Settings settings_;
    lab::dsp::Smoother size_;
    lab::dsp::Smoother decay_;
    lab::dsp::Smoother toneOctaves_;
    lab::dsp::Smoother predelay_;
    lab::dsp::Smoother drive_;
    lab::dsp::Smoother width_;
    lab::dsp::Smoother mix_;
    lab::dsp::Smoother level_;

    float lastSize_ = 0.40f;
    float lastDecay_ = 0.62f;
    float lastToneOctaves_ = 10.8f;
    float lastPredelay_ = 12.f;
    float lastDrive_ = 0.30f;
    float lastWidth_ = 0.60f;
    float lastMix_ = 0.35f;
    float lastLevel_ = 0.85f;

    lab::dsp::DelayLine predelayLine_;
    lab::dsp::Allpass diffuserA_;
    lab::dsp::Allpass diffuserB_;
    std::array<lab::dsp::DelayLine, 4> lines_;
    std::array<lab::dsp::OnePole, 4> dampers_;
};

} // namespace rumble
