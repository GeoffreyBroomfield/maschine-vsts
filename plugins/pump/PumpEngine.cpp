#include "PumpEngine.h"

#include "PumpParams.h"

#include "dsp/Math.h"

#include <algorithm>

namespace pump {

namespace {

constexpr float kDefaultTempo = 120.f;

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    reset();
}

void Engine::reset()
{
    phase_ = 0.f;
    gain_ = 1.f;
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
}

void Engine::process(const float *inLeft, const float *inRight, float *outLeft, float *outRight, int frames,
                     double hostTempo, double hostProjectTimeMusic, bool tempoValid, bool timeValid)
{
    const int rateIndex = std::clamp(static_cast<int>(std::lround(settings_.rate)), 0, 5);
    const float beatsPerCycle = static_cast<float>(kBeatsPerCycle[rateIndex]);
    const float tempo = (tempoValid && hostTempo > 1.0) ? static_cast<float>(hostTempo) : kDefaultTempo;
    const float release = std::clamp(settings_.release, 0.02f, 1.f);
    const float depth = std::clamp(settings_.depth, 0.f, 1.f);
    const float shape = std::clamp(settings_.shape, 0.f, 1.f);
    const float offset = settings_.offset - std::floor(settings_.offset);
    const float mix = std::clamp(settings_.mix, 0.f, 1.f);
    const float makeup = settings_.makeup;
    const float smoothCoef = settings_.smooth <= 0.0001f
                                 ? 1.f
                                 : lab::dsp::onePoleCoef(0.0005f + 0.018f * settings_.smooth, sampleRate_);

    const double timeAtStart = timeValid ? hostProjectTimeMusic : 0.0;
    const double cyclesPerQuarter = 1.0 / beatsPerCycle;
    const double quartersPerSample = tempo / 60.0 / sampleRate_;
    const float phaseAdvance = static_cast<float>(quartersPerSample * cyclesPerQuarter);
    bool useHostTime = timeValid;

    for (int i = 0; i < frames; ++i) {
        float cyclePhase;
        if (useHostTime) {
            const double quarter = timeAtStart + static_cast<double>(i) * quartersPerSample;
            cyclePhase = static_cast<float>(quarter * cyclesPerQuarter + offset);
        } else {
            cyclePhase = phase_ + offset;
            phase_ += phaseAdvance;
            if (phase_ >= 1.f)
                phase_ -= std::floor(phase_);
        }
        cyclePhase -= std::floor(cyclePhase);

        float duck = 0.f;
        if (cyclePhase < release) {
            const float x = cyclePhase / release;
            duck = std::pow(1.f - x, 1.f + 4.f * shape);
        }
        const float target = 1.f - depth * duck;
        gain_ += smoothCoef * (target - gain_);
        const float gain = (1.f - mix + mix * gain_) * makeup;
        outLeft[i] = inLeft[i] * gain;
        outRight[i] = inRight[i] * gain;
    }
    if (useHostTime) {
        // Keep the fallback phase near the host position if the host drops timing later.
        const double quarter = timeAtStart + static_cast<double>(frames) * quartersPerSample;
        phase_ = static_cast<float>(quarter * cyclesPerQuarter + offset);
        phase_ -= std::floor(phase_);
    }
}

} // namespace pump
