#pragma once

#include "dsp/DelayLine.h"
#include "dsp/Envelope.h"
#include "dsp/EnvelopeFollower.h"
#include "dsp/LadderFilter.h"
#include "dsp/OnePole.h"
#include "dsp/Smoother.h"
#include "SnarlWavetable.h"

#include <algorithm>
#include <array>
#include <cmath>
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

    // Appended character controls: table set, filter model, transient pitch envelope and extra LFO sends.
    float waveSet = 0.f;          // 0 Classic, 1 Character
    float filterType = 0.f;       // 0 LP24, 1 LP12, 2 BP12, 3 HP12, 4 Notch
    float pitchEg = 0.f;          // semitones, -24..+24
    float pitchDecaySeconds = 0.04f;
    float modDrive = 0.f;         // LFO -> Drive amount, 0..1
    float modPresence = 0.f;      // LFO -> Presence amount, 0..1
    float modUnison = 0.f;        // LFO -> Unison amount, 0..1
    float lfoPitch = 0.f;         // LFO -> pitch depth, semitones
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
    struct SvfCoefs
    {
        float g = 0.f;
        float k = 1.f;
        float a1 = 1.f;
        float a2 = 0.f;
        float a3 = 0.f;

        static SvfCoefs make(float cutoffHz, float sampleRate, float resonance)
        {
            const float fc = std::clamp(cutoffHz, 20.f, 0.45f * sampleRate);
            const float g = lab::dsp::tanPade(lab::dsp::kPi * fc / sampleRate);
            const float q = 0.707f + std::clamp(resonance, 0.f, 1.f) * 11.3f;
            SvfCoefs c;
            c.g = g;
            c.k = 1.f / q;
            c.a1 = 1.f / (1.f + g * (g + c.k));
            c.a2 = g * c.a1;
            c.a3 = g * c.a2;
            return c;
        }
    };

    struct SvfFilter
    {
        float ic1 = 0.f;
        float ic2 = 0.f;

        void reset()
        {
            ic1 = ic2 = 0.f;
        }
        float process(float x, const SvfCoefs &c, int mode)
        {
            const float v3 = x - ic2;
            const float v1 = c.a1 * ic1 + c.a2 * v3;
            const float v2 = ic2 + c.a2 * ic1 + c.a3 * v3;
            ic1 = 2.f * v1 - ic1;
            ic2 = 2.f * v2 - ic2;
            switch (mode) {
            case 1: return v2;
            case 2: return v1 * c.k;
            case 3: return x - c.k * v1 - v2;
            case 4: return x - c.k * v1;
            default: return v2;
            }
        }
    };

    struct Voice
    {
        bool held = false;
        int pitch = -1;
        int rootPitch = -1;
        int noteId = -1;
        uint64_t owner = 0;
        uint64_t serial = 0;
        float velocity = 0.f;
        float baseInc = 0.f;
        float pitchEnv = 0.f;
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
        SvfFilter svf;
        SvfCoefs svfCoefs;
        float filterMakeup = 1.f;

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
    void startVoice(int slot, int pitch, int rootPitch, int noteId, uint64_t owner, float velocity, uint64_t serial);
    void applyGlue(float &left, float &right);
    void applyChorus(float &left, float &right);

    int framesToControl_ = 0;
    int idleFrames_ = 0;
    int tailFrames_ = 0;
    bool sleeping_ = true;
    bool transportValid_ = false;
    uint64_t serial_ = 0;
    uint64_t eventSerial_ = 0;
    uint32_t noiseCrushPeriod_ = 32;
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
    lab::dsp::Smoother voiceNorm_;
    lab::dsp::Smoother modDrive_;
    lab::dsp::Smoother modPresence_;
    lab::dsp::Smoother modUnison_;
    lab::dsp::Smoother lfoPitch_;

    Biquad presenceL_;
    Biquad presenceR_;
    GlueState glueState_;
    lab::dsp::DelayLine chorusDelayL_;
    lab::dsp::DelayLine chorusDelayR_;
    float chorusPhase_ = 0.f;
    float chorusSin_ = 0.f;
    float chorusCos_ = 1.f;
    float chorusSinStep_ = 0.f;
    float chorusCosStep_ = 1.f;
    uint32_t chorusReseed_ = 0;

    int lastWave_ = 3;
    int lastBank_ = 3;
    int lastFilterType_ = 0;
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
    float lastWarpModAmount_ = 0.f;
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
    float lastVoiceNorm_ = 1.f;
    float lastPresenceMod_ = 0.f;
    float lastUnisonMod_ = 0.f;
    float lastModDrive_ = 0.f;
    float lastModPresence_ = 0.f;
    float lastModUnison_ = 0.f;
    float lastLfoPitch_ = 0.f;
    float lastPitchEg_ = 0.f;
    float pitchEnvCoef_ = 0.f;
    float driveGain_ = 1.f;
    float driveComp_ = 1.f;
    bool driveActive_ = false;

    std::array<Voice, kNumVoices> voices_;
};

} // namespace snarl
