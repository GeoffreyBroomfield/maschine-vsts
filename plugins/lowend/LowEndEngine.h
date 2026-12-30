#pragma once

#include "dsp/Envelope.h"
#include "dsp/LadderFilter.h"
#include "dsp/Math.h"
#include "dsp/Random.h"
#include "dsp/Saw.h"
#include "dsp/Smoother.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace lowend {

inline constexpr int kControlSamples = 16;

struct Settings
{
    float mode = 0.f;   // 0 = tech bass, 1 = 808, 2 = Reese, 3 = Donk, 4 = Growl
    float cutoffHz = 400.f;
    float sub = 0.55f;
    float harmonics = 0.25f;
    float drive = 0.35f;
    float glideSeconds = 0.015f;
    float level = 0.85f;
    float click = 0.20f;
    float attackSeconds = 0.004f;
    float decaySeconds = 0.35f;
    float sustain = 0.35f;
    float releaseSeconds = 0.25f;
    float filterEg = 0.55f;
    float filterDecaySeconds = 0.25f;
    float resonance = 0.35f;
    float sub2 = 0.40f;
    float pitchEgSemitones = 0.f;
    float pitchDecaySeconds = 0.06f;
    float pitchVel = 0.50f;
    float filterEgVel = 0.50f;
    // The two later modes' controls. Each is a no-op in modes 0-2.
    float modeMod = 0.f;    // Donk: pitch snap on the transient; Growl: sweep LFO rate
    float formant = 0.f;    // Donk: overbite octave; Growl: FM ratio and vowel centre
    float fold = 0.f;       // Donk: resonant peak ring; Growl: wavefold and notch mix
    float subSplit = 1.f;   // Growl: clean sub anchor under the filtered voice
    float subRoot = 0.f;
    float sub2Root = 0.f;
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
    // A state-variable filter (topology-preserving form) for the two later modes: Donk's
    // resonant peak and Growl's notch. Coefficients are set once per control block.
    struct Svf
    {
        float ic1 = 0.f;
        float ic2 = 0.f;
        float a1 = 0.f;
        float a2 = 0.f;
        float a3 = 0.f;
        float k = 1.f;

        void reset() { ic1 = 0.f; ic2 = 0.f; }

        void set(float cutoffHz, float sampleRate, float resonance)
        {
            const float fc = std::clamp(cutoffHz, 20.f, 0.45f * sampleRate);
            const float g = std::tan(lab::dsp::kPi * fc / sampleRate);
            k = 1.f / std::max(0.3f, resonance);
            a1 = 1.f / (1.f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        void process(float x, float &low, float &band)
        {
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1;
            ic2 = 2.f * v2 - ic2;
            low = v2;
            band = v1;
        }
    };

    void updateControl(bool snap);
    void startNote(int pitch, float velocity);
    void removeHeld(int pitch);
    bool isHeld(int pitch) const;

    int framesToControl_ = 0;
    int idleFrames_ = 0;
    int tailFrames_ = 0;
    int fadeFrames_ = 0;
    int fadeLength_ = 0;
    int pendingPitch_ = -1;
    float pendingVelocity_ = 0.f;
    bool sleeping_ = true;
    bool active_ = false;
    bool held_ = false;
    int pitch_ = -1;
    int heldNotes_[8] = {};
    int heldCount_ = 0;
    float velocity_ = 0.f;

    float sampleRate_ = 48000.f;
    float controlRate_ = 3000.f;
    float targetHz_ = 55.f;
    float currentHz_ = 55.f;
    float subPhase_ = 0.f;
    float sub2Phase_ = 0.f;
    float mainPhase_ = 0.f;
    float modPhase_ = 0.f;      // Growl's FM modulator
    float growlPhase_ = 0.f;    // Growl's sweep LFO
    float lastGrowlLfo_ = 0.f;
    float pitchEnv_ = 0.f;
    float pitchEgEnv_ = 1.f;
    float filterEnv_ = 1.f;
    float clickEnv_ = 0.f;
    float clickDecay_ = 0.f;
    float pitchDecay_ = 0.f;
    float pitchEgDecay_ = 0.001f;
    float filterDecayCoef_ = 0.001f;

    Settings settings_;
    lab::dsp::Adsr::Coefs envelope_;
    lab::dsp::Smoother cutoffOctaves_;
    lab::dsp::Smoother drive_;
    lab::dsp::Smoother sub_;
    lab::dsp::Smoother harmonics_;
    lab::dsp::Smoother sub2_;
    lab::dsp::Smoother click_;
    lab::dsp::Smoother level_;
    lab::dsp::Smoother filterEg_;
    lab::dsp::Smoother resonance_;
    lab::dsp::Smoother modeMod_;
    lab::dsp::Smoother formant_;
    lab::dsp::Smoother fold_;
    lab::dsp::Smoother subSplit_;
    lab::dsp::Smoother subRoot_;
    lab::dsp::Smoother sub2Root_;

    float lastCutoffOctaves_ = 9.f;
    float lastDrive_ = 0.35f;
    float lastSub_ = 0.55f;
    float lastHarmonics_ = 0.25f;
    float lastSub2_ = 0.40f;
    float lastClick_ = 0.20f;
    float lastLevel_ = 0.85f;
    float lastFilterEg_ = 0.55f;
    float lastResonance_ = 0.35f;
    float lastModeMod_ = 0.f;
    float lastFormant_ = 0.f;
    float lastFold_ = 0.f;
    float lastSubSplit_ = 1.f;
    float lastSubRoot_ = 0.f;
    float lastSub2Root_ = 0.f;
    float lastSubRatio_ = 1.f;
    float lastSub2Ratio_ = 1.f;

    lab::dsp::Saw sawA_;
    lab::dsp::Saw sawB_;
    lab::dsp::Saw sawHigh_;
    lab::dsp::Adsr env_;
    lab::dsp::LadderFilter<float> filter_;
    lab::dsp::Random noise_{0x5EED1234u};
    Svf ringSvf_;
    Svf vowelSvf_;
};

} // namespace lowend
