#pragma once

#include "dsp/DelayLine.h"
#include "dsp/Envelope.h"
#include "dsp/LadderFilter.h"
#include "dsp/OnePole.h"
#include "dsp/SlowRandom.h"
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

    float drive = 0.f;
    float drift = 0.f;
    float resonance = 0.30f;
    float highpassHz = 20.f;
    float tilt = 0.f;
    float crush = 0.f;
    float spread = 1.f;
    float rateHz = 0.12f;

    float filterEg = 0.f;
    float egAttackSeconds = 0.35f;
    float egDecaySeconds = 1.2f;
    float keytrack = 0.f;
    float velocitySensitivity = 1.f;
    float glideSeconds = 0.f;
    float ageDrop = 0.f;
    float subTrim = 0.5f;
    float subRoot = 0.f;
};

class Engine
{
public:
    void prepare(double sampleRate);
    void reset();
    void setSettings(const Settings &settings);
    void beginBlock();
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
        float velocityGain = 1.f;
        float panL = 0.7f;
        float panR = 0.7f;
        float currentPitch = -1.f;
        float inc1 = 0.f;
        float inc2 = 0.f;
        float phase1 = 0.f;
        float phase2 = 0.f;
        float filterEnv = 0.f;
        int filterStage = 2;   // 0 attack, 1 decay, 2 done
        float ageGain = 1.f;
        float crushHold = 0.f;
        float crushPhase = 0.f;
        float previousInc2 = 0.f;
        int pendingPitch = -1;
        int pendingNoteId = -1;
        float pendingVelocity = 0.f;
        uint64_t pendingSerial = 0;
        lab::dsp::Adsr env;
        lab::dsp::OnePole highpass;
        lab::dsp::LadderFilter<float> filter;
        lab::dsp::LadderCoefs ladder;
        float ladderMakeup = 1.f;
        lab::dsp::SlowRandom driftRandom;
        lab::dsp::SlowRandom ageRandom;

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
    float filterAttack_ = 1.f;
    float filterDecay_ = 1.f;

    lab::dsp::Smoother cutoffOctaves_;
    lab::dsp::Smoother movement_;
    lab::dsp::Smoother detune_;
    lab::dsp::Smoother chorus_;
    lab::dsp::Smoother level_;
    lab::dsp::Smoother drive_;
    lab::dsp::Smoother drift_;
    lab::dsp::Smoother resonance_;
    lab::dsp::Smoother highpassOctaves_;
    lab::dsp::Smoother tilt_;
    lab::dsp::Smoother crush_;
    lab::dsp::Smoother spread_;
    lab::dsp::Smoother rate_;
    lab::dsp::Smoother filterEg_;
    lab::dsp::Smoother keytrack_;
    lab::dsp::Smoother velSens_;
    lab::dsp::Smoother ageDrop_;
    lab::dsp::Smoother subTrim_;
    lab::dsp::Smoother subRoot_;

    float lfoPhase_ = 0.f;
    float chorusPhase_ = 0.f;
    float lastCutoffOctaves_ = 8.f;
    float lastMovement_ = 0.f;
    float lastDetune_ = 0.f;
    float lastChorus_ = 0.f;
    int lastWave_ = 0;
    int previousWave_ = 0;
    float waveBlend_ = 0.f;
    float waveStep_ = 1.f;
    float lastLevel_ = 0.75f;
    float lastDrive_ = 0.f;
    float lastDrift_ = 0.f;
    float lastResonance_ = 0.30f;
    float lastHighpassHz_ = 20.f;
    float lastTilt_ = 0.f;
    float lastCrush_ = 0.f;
    float lastSpread_ = 1.f;
    float lastRate_ = 0.12f;
    float lastFilterEg_ = 0.f;
    float lastKeytrack_ = 0.f;
    float lastVelSens_ = 1.f;
    float lastAgeDrop_ = 0.f;
    float lastSubTrim_ = 0.5f;
    float lastSubRoot_ = 0.f;
    float lastSubRootRatio_ = 1.f;
    float stealFadeCoef_ = 1.f;
    uint64_t blockSerialStart_ = 0;

    bool driveActive_ = false;
    float driveGain_ = 1.f;
    float driveComp_ = 1.f;
    bool crushActive_ = false;
    float crushHoldSamples_ = 1.f;
    float crushLevels_ = 32768.f;

    std::array<Voice, kNumVoices> voices_;
    lab::dsp::DelayLine chorusLeft_;
    lab::dsp::DelayLine chorusRight_;
    lab::dsp::OnePole tiltLeft_;
    lab::dsp::OnePole tiltRight_;
};

} // namespace afterglow
