#pragma once

#include <cmath>

namespace pump {

struct Settings
{
    float rate = 2.f;
    float depth = 0.80f;
    float shape = 0.50f;
    float offset = 0.f;
    float release = 0.45f;
    float mix = 1.f;
    float makeup = 1.f;
    float smooth = 0.20f;
};

class Engine
{
public:
    void prepare(double sampleRate);
    void reset();
    void setSettings(const Settings &settings);
    void process(const float *inLeft, const float *inRight, float *outLeft, float *outRight, int frames,
                 double hostTempo, double hostProjectTimeMusic, bool tempoValid, bool timeValid);

private:
    float sampleRate_ = 48000.f;
    Settings settings_;
    float phase_ = 0.f;
    float gain_ = 1.f;
};

} // namespace pump
