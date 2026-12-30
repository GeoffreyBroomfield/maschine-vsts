#pragma once

#include "dsp/DelayLine.h"
#include "dsp/Envelope.h"
#include "dsp/EnvelopeFollower.h"
#include "dsp/LadderFilter.h"
#include "dsp/OnePole.h"
#include "dsp/Smoother.h"
#include "SnarlWavetable.h"

#include <array>
#include <cstdint>

namespace snarl {

inline constexpr int kNumVoices = 8;
inline constexpr int kControlSamples = 16;
inline constexpr int kNumUnison = 3;

struct Settings
{
    float wave = 3.f;
    float morph = 0.35f;
    float cutoffHz = 5000.f;
    float resonance = 0.15f;
    float drive = 0.15f;
    float unison = 0.35f;
    float sub = 0.15f;
    float level = 0.78f;

    float lfoRate = 3.f;
    float lfoDepth = 0.f;
    float lfoShape = 0.f;
    float filterEg = 0.25f;
    float attackSeconds = 0.004f;
    float decaySeconds = 0.4f;
    float sustain = 0.55f;
    float releaseSeconds = 0.25f;

    // Appended FX and chord controls. Older presets omit these and get the defaults.
    float shape = 0.f;    // 0 soft, 1 fold, 2 hard
    float glue = 0.f;     // multiband OTT-style compression
    float presence = 0.f; // 2.4 kHz peaking EQ
    float chorus = 0.f;
    float chord = 0.f;    // 0 off, 1 octave, 2 fifth, 3 major, 4 minor, 5 sus2, 6 min7, 7 maj7
    float subRoot = 0.f;

    // Appended v2 controls: warp, sub shape, noise and oscillator tuning.
    float warp = 0.f;        // 0 off, 1 sync, 2 bend+, 3 bend-, 4 mirror, 5 quantize, 6 fm, 7 am, 8 4saw, 9 peak
    float warpAmount = 0.f;
    float subShape = 0.f;    // 0 sine, 1 triangle, 2 square, 3 saw
    float noiseType = 0.f;   // 0 white, 1 pink, 2 brown, 3 blue, 4 crush
    float noiseLevel = 0.f;
    float noisePitch = 16000.f; // low-pass cutoff on the noise, Hz
    float noiseWidth = 0.f;  // 0 mono, 1 stereo
    float oscOct = 0.f;      // octaves, -2..+2
    float oscFine = 0.f;     // cents, -100..+100
};

class Engine
{
public:
    void prepare(double sampleRate);
    void reset();
    void setSettings(const Settings &settings);
    void setTransport(float tempoBpm, bool tempoValid, double projectTimeMusic, bool timeValid);
    void noteOn(int pitch, int noteId, float velocity);
    void noteOff(int pitch, int noteId);
    bool render(float *left, float *right, int frames);

private:
    struct Voice
    {
        bool held = false;
        int pitch = -1;
        int rootPitch = -1;
        int noteId = -1;
        uint64_t serial = 0;
        float velocity = 0.f;
        float baseInc = 0.f;
        float inc[kNumUnison] = {};
        float phase[kNumUnison] = {};
        float subPhase = 0.f;
        uint32_t noiseState[2] = {};
        uint32_t noiseClock[2] = {};
        float noisePink[2][3] = {};
        float noiseBrown[2] = {};
        float noiseLast[2] = {};
        float noiseCrush[2] = {};
        float noiseLp[2] = {};
        int mip = kNumMips - 1;
        float panL = 0.70710678f;
        float panR = 0.70710678f;
        float ladderMakeup = 1.f;
        float openMix = 0.f;
        float openGain = 0.55f;
        lab::dsp::Adsr env;
        lab::dsp::Adsr filterEnv;
        lab::dsp::LadderFilter<float> filter;
        lab::dsp::LadderCoefs ladder;

        bool active() const { return !env.idle(); }
    };

    struct Biquad
    {
        float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;

        void reset()
        {
            z1 = z2 = 0.f;
        }
        void setPeaking(float hz, float q, float gainDb, float sampleRate);
        float process(float x);
    };

    struct GlueState
    {
        lab::dsp::OnePole lpLowL, lpMidL, lpLowR, lpMidR;
        lab::dsp::EnvelopeFollower env[3];

        void prepare(float sampleRate);
        void reset();
    };

    void updateEnvelope();
    void updateControl(bool snap);
    float noiseSample(Voice &voice, int channel, int type, float coef);
    int chooseVoice();
    void startVoice(int slot, int pitch, int noteId, float velocity, uint64_t serial);
    void applyGlue(float &left, float &right);
    void applyChorus(float &left, float &right);

    int framesToControl_ = 0;
    int idleFrames_ = 0;
    int tailFrames_ = 0;
    bool sleeping_ = true;
    uint64_t serial_ = 0;
    float sampleRate_ = 48000.f;
    float controlRate_ = 3000.f;
    float tempo_ = 120.f;

    Settings settings_;
    lab::dsp::Adsr::Coefs envelope_;
    const WavetableSet *tables_ = nullptr;

    lab::dsp::Smoother morph_;
    lab::dsp::Smoother cutoffOctaves_;
    lab::dsp::Smoother resonance_;
    lab::dsp::Smoother drive_;
    lab::dsp::Smoother unison_;
    lab::dsp::Smoother sub_;
    lab::dsp::Smoother level_;
    lab::dsp::Smoother lfoDepth_;
    lab::dsp::Smoother filterEg_;
    lab::dsp::Smoother glue_;
    lab::dsp::Smoother presence_;
    lab::dsp::Smoother chorus_;
    lab::dsp::Smoother subRoot_;
    lab::dsp::Smoother warpAmount_;
    lab::dsp::Smoother noise_;
    lab::dsp::Smoother noiseWidth_;

    Biquad presenceL_;
    Biquad presenceR_;
    GlueState glueState_;
    lab::dsp::DelayLine chorusDelayL_;
    lab::dsp::DelayLine chorusDelayR_;
    float chorusPhase_ = 0.f;

    int lastWave_ = 3;
    int lastLfoRate_ = 3;
    int lastLfoShape_ = 0;
    float lfoPhase_ = 0.f;
    float lastMorph_ = 0.35f;
    float lastCutoffOctaves_ = 11.77f;
    float lastResonance_ = 0.15f;
    float lastDrive_ = 0.15f;
    float lastUnison_ = 0.35f;
    float lastSub_ = 0.15f;
    float lastLevel_ = 0.78f;
    float lastLfoDepth_ = 0.f;
    float lastFilterEg_ = 0.25f;
    float lastShape_ = 0.f;
    float lastGlue_ = 0.f;
    float lastPresence_ = 0.f;
    float lastChorus_ = 0.f;
    float lastPresenceGainDb_ = -100.f;
    float lastSubRoot_ = 0.f;
    float lastSubRatio_ = 1.f;
    float lastWarp_ = 0.f;
    float lastWarpAmount_ = 0.f;
    float lastWarpFactor_ = 1.f;
    float lastSubShape_ = 0.f;
    float lastNoiseType_ = 0.f;
    float lastNoise_ = 0.f;
    float lastNoisePitch_ = 16000.f;
    float lastNoiseWidth_ = 0.f;
    float lastNoiseCoef_ = 1.f;
    float lastOscRatio_ = 1.f;
    float lastMorphMod_ = 0.35f;
    float lastCutoffModOctaves_ = 11.77f;
    float lastSideGain_ = 0.f;
    float lastOscNorm_ = 1.f;
    float driveGain_ = 1.f;
    float driveComp_ = 1.f;
    bool driveActive_ = false;

    std::array<Voice, kNumVoices> voices_;
};

} // namespace snarl
