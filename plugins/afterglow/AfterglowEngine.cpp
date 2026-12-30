#include "AfterglowEngine.h"

#include "AfterglowWaves.h"
#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include <algorithm>
#include <cmath>

namespace afterglow {

namespace {

constexpr float kOscillatorGain = 0.42f;
constexpr float kFilterInputGain = 0.28f;
constexpr float kVoiceGain = kOscillatorGain / kFilterInputGain;
constexpr float kOutputTrim = 1.10f;
constexpr float kMaxDetuneCents = 13.f;
constexpr float kMaxDriftCents = 22.f;
constexpr float kDriftHz = 0.35f;
constexpr float kAgeHz = 0.18f;
constexpr float kAgeDropDepth = 0.70f;
constexpr float kAgePitchCents = 6.f;
constexpr float kMovementOctaves = 1.65f;
constexpr float kFilterEgOctaves = 4.2f;
constexpr float kKeytrackReference = 60.f;
constexpr float kMaxResonance = 3.6f;
constexpr float kLadderMakeupScale = 1.05f;
constexpr float kDriveGain = 7.f;
constexpr float kDriveComp = 2.5f;
constexpr float kCrushOctaves = 5.f;
constexpr float kTiltCornerHz = 1600.f;
constexpr float kTiltGain = 0.5f;
constexpr float kChorusBaseSeconds = 0.018f;
constexpr float kChorusDepthSeconds = 0.0032f;
constexpr float kSmoothingSeconds = 0.035f;
constexpr float kStealFadeSeconds = 0.002f;
constexpr float kWaveFadeSeconds = 0.006f;
constexpr float kCenterPan = 0.70710678f;

constexpr float kPans[kNumVoices][2] = {{0.94f, 0.34f}, {0.34f, 0.94f}, {0.85f, 0.53f},
                                        {0.53f, 0.85f}, {0.74f, 0.67f}, {0.67f, 0.74f}};

float quantize(float x, float levels)
{
    if (x >= 0.f)
        return static_cast<float>(static_cast<int>(x * levels + 0.5f)) / levels;
    return -static_cast<float>(static_cast<int>(-x * levels + 0.5f)) / levels;
}

float polyBlep(float phase, float inc)
{
    if (phase < inc) {
        const float t = phase / inc;
        return t + t - t * t - 1.f;
    }
    if (phase > 1.f - inc) {
        const float t = (phase - 1.f) / inc;
        return t * t + t + t + 1.f;
    }
    return 0.f;
}

float sawWave(float phase, float inc)
{
    return 2.f * phase - 1.f - polyBlep(phase, inc);
}

float pulseWave(float phase, float inc, float width)
{
    float value = phase < width ? 1.f : -1.f;
    value += polyBlep(phase, inc);
    float shifted = phase - width;
    if (shifted < 0.f)
        shifted += 1.f;
    value -= polyBlep(shifted, inc);
    return value;
}

float triangleWave(float phase)
{
    return phase < 0.5f ? 4.f * phase - 1.f : 3.f - 4.f * phase;
}

float sineWave(float phase)
{
    return std::sin(2.f * lab::dsp::kPi * phase);
}

float secondOscillatorHz(int wave, float hz, float detuneRatio, float subRatio)
{
    if (isSubWave(wave))
        return hz * 0.5f * subRatio;
    if (isOctaveWave(wave))
        return hz * 2.f;
    return hz * detuneRatio;
}

void oscillatorPair(int wave, float phase1, float inc1, float phase2, float inc2, float &osc1, float &osc2)
{
    switch (wave) {
    case kSawSqr:
        osc1 = sawWave(phase1, inc1);
        osc2 = pulseWave(phase2, inc2, 0.5f);
        break;
    case kPulse:
        osc1 = pulseWave(phase1, inc1, 0.42f);
        osc2 = pulseWave(phase2, inc2, 0.58f);
        break;
    case kTriSaw:
        osc1 = triangleWave(phase1);
        osc2 = sawWave(phase2, inc2);
        break;
    case kSineSine:
        osc1 = sineWave(phase1);
        osc2 = sineWave(phase2);
        break;
    case kSawSub:
        osc1 = sawWave(phase1, inc1);
        osc2 = sineWave(phase2);
        break;
    case kSawTri:
        osc1 = sawWave(phase1, inc1);
        osc2 = triangleWave(phase2);
        break;
    case kSqrSqr:
        osc1 = pulseWave(phase1, inc1, 0.5f);
        osc2 = pulseWave(phase2, inc2, 0.5f);
        break;
    case kSqrSub:
        osc1 = pulseWave(phase1, inc1, 0.5f);
        osc2 = sineWave(phase2);
        break;
    case kSqrOct:
        osc1 = pulseWave(phase1, inc1, 0.5f);
        osc2 = pulseWave(phase2, inc2, 0.5f);
        break;
    case kTriTri:
        osc1 = triangleWave(phase1);
        osc2 = triangleWave(phase2);
        break;
    case kTriSub:
        osc1 = triangleWave(phase1);
        osc2 = sineWave(phase2);
        break;
    case kSineTri:
        osc1 = sineWave(phase1);
        osc2 = triangleWave(phase2);
        break;
    case kSineSaw:
        osc1 = sineWave(phase1);
        osc2 = sawWave(phase2, inc2);
        break;
    case kSineSub:
        osc1 = sineWave(phase1);
        osc2 = sineWave(phase2);
        break;
    case kSawOct:
    case kSawSaw:
    default:
        osc1 = sawWave(phase1, inc1);
        osc2 = sawWave(phase2, inc2);
        break;
    }
}

float mixOscillatorPair(int wave, float osc1, float osc2, float subTrim)
{
    if (isSubWave(wave))
        return osc1 * (1.f - subTrim) + osc2 * subTrim;
    return 0.5f * (osc1 + osc2);
}

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / kControlSamples;
    tailFrames_ = static_cast<int>(0.6f * sampleRate_);
    waveStep_ = 1.f / (kWaveFadeSeconds * sampleRate_);
    stealFadeCoef_ = lab::dsp::Adsr::fallCoef(kStealFadeSeconds, sampleRate_);

    for (lab::dsp::Smoother *smoother :
         {&cutoffOctaves_, &movement_, &detune_, &chorus_, &level_, &drive_, &drift_, &resonance_,
          &highpassOctaves_, &tilt_, &crush_, &spread_, &rate_, &filterEg_, &keytrack_, &velSens_, &ageDrop_,
          &subTrim_, &subRoot_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

    const size_t chorusDelay = static_cast<size_t>(0.045f * sampleRate_);
    chorusLeft_.prepare(chorusDelay);
    chorusRight_.prepare(chorusDelay);
    tiltLeft_.setCutoff(kTiltCornerHz, sampleRate_);
    tiltRight_.setCutoff(kTiltCornerHz, sampleRate_);

    for (int slot = 0; slot < kNumVoices; ++slot) {
        Voice &voice = voices_[slot];
        voice = Voice{};
        voice.driftRandom.prepare(kDriftHz, controlRate_,
                                  0xAF610000u + static_cast<uint32_t>(slot) * 0x9E3779B9u);
        voice.ageRandom.prepare(kAgeHz, controlRate_, 0x5E7A0000u + static_cast<uint32_t>(slot) * 0x9E3779B9u);
    }
    setSettings(settings_);
    reset();
}

void Engine::reset()
{
    for (Voice &voice : voices_) {
        voice.held = false;
        voice.pitch = -1;
        voice.noteId = -1;
        voice.serial = 0;
        voice.velocity = 0.f;
        voice.velocityGain = 1.f;
        voice.panL = kCenterPan;
        voice.panR = kCenterPan;
        voice.currentPitch = -1.f;
        voice.inc1 = 0.f;
        voice.inc2 = 0.f;
        voice.phase1 = 0.f;
        voice.phase2 = 0.f;
        voice.filterEnv = 0.f;
        voice.filterStage = 2;
        voice.ageGain = 1.f;
        voice.crushHold = 0.f;
        voice.crushPhase = 0.f;
        voice.previousInc2 = 0.f;
        voice.pendingPitch = -1;
        voice.pendingNoteId = -1;
        voice.pendingVelocity = 0.f;
        voice.pendingSerial = 0;
        voice.env.reset();
        voice.highpass.reset();
        voice.filter.reset();
        voice.ladder = lab::dsp::LadderCoefs{};
        voice.ladderMakeup = 1.f;
    }
    chorusLeft_.clear();
    chorusRight_.clear();
    tiltLeft_.reset();
    tiltRight_.reset();
    lfoPhase_ = 0.f;
    chorusPhase_ = 0.f;
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
    driveActive_ = false;
    crushActive_ = false;
    crushHoldSamples_ = 1.f;
    lastSubRoot_ = std::clamp(settings_.subRoot, -24.f, 24.f);
    lastSubRootRatio_ = std::exp2(lastSubRoot_ / 12.f);
    subRoot_.reset(lastSubRoot_);
    crushLevels_ = 32768.f;
    lastWave_ = std::clamp(static_cast<int>(std::lround(settings_.wave)), 0, static_cast<int>(kWaveCount) - 1);
    previousWave_ = lastWave_;
    waveBlend_ = 0.f;
    blockSerialStart_ = serial_;
    envelope_.decay = lab::dsp::Adsr::fallCoef(1.4f, sampleRate_);
    envelope_.sustain = 0.78f;
}

void Engine::beginBlock()
{
    blockSerialStart_ = serial_;
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
    envelope_.attack = lab::dsp::Adsr::attackCoef(std::max(0.005f, settings.attackSeconds), sampleRate_);
    envelope_.release = lab::dsp::Adsr::fallCoef(std::max(0.01f, settings.releaseSeconds), sampleRate_);
    filterAttack_ = lab::dsp::Adsr::attackCoef(std::max(0.001f, settings.egAttackSeconds), controlRate_);
    filterDecay_ = lab::dsp::Adsr::fallCoef(std::max(0.005f, settings.egDecaySeconds), controlRate_);
}

void Engine::updateControl(bool snap)
{
    const float cutoffTarget = std::log2(std::clamp(settings_.cutoffHz, 40.f, 18000.f));
    const float highpassTarget = std::log2(std::clamp(settings_.highpassHz, 20.f, 600.f));
    const float movementTarget = std::clamp(settings_.movement, 0.f, 1.f);
    const float detuneTarget = std::clamp(settings_.detune, 0.f, 1.f);
    const float chorusTarget = std::clamp(settings_.chorus, 0.f, 1.f);
    const float levelTarget = std::clamp(settings_.level, 0.f, 1.f);
    const float driveTarget = std::clamp(settings_.drive, 0.f, 1.f);
    const float driftTarget = std::clamp(settings_.drift, 0.f, 1.f);
    const float resonanceTarget = std::clamp(settings_.resonance, 0.f, 1.f);
    const float tiltTarget = std::clamp(settings_.tilt, -1.f, 1.f);
    const float crushTarget = std::clamp(settings_.crush, 0.f, 1.f);
    const float spreadTarget = std::clamp(settings_.spread, 0.f, 1.f);
    const float rateTarget = std::clamp(settings_.rateHz, 0.05f, 4.f);
    const float filterEgTarget = std::clamp(settings_.filterEg, -1.f, 1.f);
    const float keytrackTarget = std::clamp(settings_.keytrack, 0.f, 1.f);
    const float velSensTarget = std::clamp(settings_.velocitySensitivity, 0.f, 1.f);
    const float ageDropTarget = std::clamp(settings_.ageDrop, 0.f, 1.f);
    const float subTrimTarget = std::clamp(settings_.subTrim, 0.f, 1.f);
    const float subRootTarget = std::clamp(settings_.subRoot, -24.f, 24.f);

    const int waveTarget = std::clamp(static_cast<int>(std::lround(settings_.wave)), 0, static_cast<int>(kWaveCount) - 1);
    if (waveTarget != lastWave_) {
        if (snap) {
            lastWave_ = waveTarget;
            previousWave_ = waveTarget;
            waveBlend_ = 0.f;
        } else {
            for (Voice &voice : voices_)
                voice.previousInc2 = voice.inc2;
            previousWave_ = lastWave_;
            lastWave_ = waveTarget;
            waveBlend_ = 1.f;
        }
    }

    if (snap) {
        cutoffOctaves_.reset(cutoffTarget);
        movement_.reset(movementTarget);
        detune_.reset(detuneTarget);
        chorus_.reset(chorusTarget);
        level_.reset(levelTarget);
        drive_.reset(driveTarget);
        drift_.reset(driftTarget);
        resonance_.reset(resonanceTarget);
        highpassOctaves_.reset(highpassTarget);
        tilt_.reset(tiltTarget);
        crush_.reset(crushTarget);
        spread_.reset(spreadTarget);
        rate_.reset(rateTarget);
        filterEg_.reset(filterEgTarget);
        keytrack_.reset(keytrackTarget);
        velSens_.reset(velSensTarget);
        ageDrop_.reset(ageDropTarget);
        subTrim_.reset(subTrimTarget);
        subRoot_.reset(subRootTarget);
    }
    lastCutoffOctaves_ = cutoffOctaves_.next(cutoffTarget);
    lastMovement_ = movement_.next(movementTarget);
    lastDetune_ = detune_.next(detuneTarget);
    lastChorus_ = chorus_.next(chorusTarget);
    lastLevel_ = level_.next(levelTarget);
    lastDrive_ = drive_.next(driveTarget);
    lastDrift_ = drift_.next(driftTarget);
    lastResonance_ = resonance_.next(resonanceTarget);
    lastHighpassHz_ = std::exp2(highpassOctaves_.next(highpassTarget));
    lastTilt_ = tilt_.next(tiltTarget);
    lastCrush_ = crush_.next(crushTarget);
    lastSpread_ = spread_.next(spreadTarget);
    lastRate_ = rate_.next(rateTarget);
    lastFilterEg_ = filterEg_.next(filterEgTarget);
    lastKeytrack_ = keytrack_.next(keytrackTarget);
    lastVelSens_ = velSens_.next(velSensTarget);
    lastAgeDrop_ = ageDrop_.next(ageDropTarget);
    lastSubTrim_ = subTrim_.next(subTrimTarget);
    lastSubRoot_ = subRoot_.next(subRootTarget);
    lastSubRootRatio_ = std::exp2(lastSubRoot_ / 12.f);

    const float controlSeconds = 1.f / controlRate_;
    lfoPhase_ += 2.f * lab::dsp::kPi * lastRate_ * controlSeconds;
    if (lfoPhase_ >= 2.f * lab::dsp::kPi)
        lfoPhase_ -= 2.f * lab::dsp::kPi;

    driveActive_ = lastDrive_ > 0.0001f;
    driveGain_ = 1.f + kDriveGain * lastDrive_;
    driveComp_ = 1.f / (1.f + kDriveComp * lastDrive_);
    const bool wasCrushActive = crushActive_;
    crushActive_ = lastCrush_ > 0.0005f;
    if (crushActive_ && !wasCrushActive) {
        for (Voice &voice : voices_) {
            voice.crushHold = 0.f;
            voice.crushPhase = 1.f;
        }
    }
    if (crushActive_) {
        crushHoldSamples_ = std::clamp(std::exp2(lastCrush_ * kCrushOctaves), 1.f, 32.f);
        const float bits = 16.f - 11.f * lastCrush_;
        crushLevels_ = std::exp2(bits - 1.f);
    } else {
        crushHoldSamples_ = 1.f;
        crushLevels_ = 32768.f;
    }

    const float glideSeconds = std::clamp(settings_.glideSeconds, 0.f, 0.4f);
    const float glideCoef = glideSeconds > 0.0001f ? lab::dsp::onePoleCoef(glideSeconds, controlRate_) : 0.f;
    const float detuneRatio = std::exp2(kMaxDetuneCents * lastDetune_ / 1200.f);
    const float resonance = std::clamp(lastResonance_ * kMaxResonance, 0.f, kMaxResonance);
    const float ladderMakeup = 1.f + kLadderMakeupScale * std::sqrt(resonance);
    const float lfo = std::sin(lfoPhase_);
    const float velocitySensitivity = lastVelSens_;

    for (int slot = 0; slot < kNumVoices; ++slot) {
        Voice &voice = voices_[slot];
        if (voice.pendingPitch >= 0 && !voice.active()) {
            const int pendingPitch = voice.pendingPitch;
            const int pendingNoteId = voice.pendingNoteId;
            const float pendingVelocity = voice.pendingVelocity;
            const uint64_t pendingSerial = voice.pendingSerial;
            startVoice(slot, pendingPitch, pendingNoteId, pendingVelocity, pendingSerial);
        }
        if (!voice.active())
            continue;

        const float targetPitch = static_cast<float>(voice.pitch);
        if (glideCoef > 0.f)
            voice.currentPitch += glideCoef * (targetPitch - voice.currentPitch);
        else
            voice.currentPitch = targetPitch;

        const float driftValue = voice.driftRandom.next();
        const float ageValue = voice.ageRandom.next();
        const float driftCents = lastDrift_ * kMaxDriftCents * driftValue;
        const float ageAmount = lastAgeDrop_ * std::max(0.f, ageValue);
        const float ageCents = -kAgePitchCents * ageAmount;
        const float hz = lab::dsp::noteToHz(voice.currentPitch + (driftCents + ageCents) / 100.f);
        voice.inc1 = std::min(hz / detuneRatio / sampleRate_, 0.24f);
        voice.inc2 =
            std::min(secondOscillatorHz(lastWave_, hz, detuneRatio, lastSubRootRatio_) / sampleRate_, 0.24f);
        if (snap)
            voice.previousInc2 = voice.inc2;

        voice.velocityGain = 1.f - velocitySensitivity * (1.f - voice.velocity);
        voice.ageGain = 1.f - ageAmount * kAgeDropDepth;
        voice.panL = kCenterPan + (kPans[slot][0] - kCenterPan) * lastSpread_;
        voice.panR = kCenterPan + (kPans[slot][1] - kCenterPan) * lastSpread_;

        if (voice.filterStage == 0) {
            voice.filterEnv += filterAttack_ * (1.25f - voice.filterEnv);
            if (voice.filterEnv >= 1.f) {
                voice.filterEnv = 1.f;
                voice.filterStage = 1;
            }
        } else if (voice.filterStage == 1) {
            voice.filterEnv -= filterDecay_ * voice.filterEnv;
            if (voice.filterEnv < 1e-4f) {
                voice.filterEnv = 0.f;
                voice.filterStage = 2;
            }
        }

        float cutoffOctaves = lastCutoffOctaves_ + lastMovement_ * kMovementOctaves * lfo;
        cutoffOctaves += lastFilterEg_ * voice.filterEnv * voice.velocityGain * kFilterEgOctaves;
        cutoffOctaves += lastKeytrack_ * (voice.currentPitch - kKeytrackReference) / 12.f;
        cutoffOctaves = std::clamp(cutoffOctaves, 5.3f, 14.1f);
        const float cutoffHz = std::clamp(std::exp2(cutoffOctaves), 30.f, 0.24f * sampleRate_);
        voice.ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, resonance);
        voice.ladderMakeup = ladderMakeup;
        voice.highpass.setCutoff(lastHighpassHz_, sampleRate_);
    }
}

void Engine::startVoice(int slot, int pitch, int noteId, float velocity, uint64_t serial)
{
    Voice &voice = voices_[slot];
    const float targetPitch = static_cast<float>(pitch);
    const bool hadPitch = voice.pitch >= 0;
    float glideFrom = -1.f;
    if (settings_.glideSeconds > 0.0001f) {
        if (hadPitch) {
            glideFrom = voice.currentPitch >= 0.f ? voice.currentPitch : static_cast<float>(voice.pitch);
        } else {
            // An unused slot takes its glide start from the nearest old voice still sounding.
            // Voices started in this block are excluded so the notes of one chord do not glide
            // into each other.
            float nearest = 1e9f;
            for (const Voice &other : voices_) {
                if (&other == &voice || other.serial > blockSerialStart_ || !other.active())
                    continue;
                if (other.currentPitch < 0.f)
                    continue;
                const float distance = std::fabs(other.currentPitch - targetPitch);
                if (distance < nearest) {
                    nearest = distance;
                    glideFrom = other.currentPitch;
                }
            }
        }
    }
    const bool glide = glideFrom >= 0.f;

    voice.held = true;
    voice.pitch = pitch;
    voice.noteId = noteId;
    voice.serial = serial;
    voice.pendingPitch = -1;
    voice.pendingNoteId = -1;
    voice.pendingVelocity = 0.f;
    voice.pendingSerial = 0;
    voice.velocity = std::clamp(velocity, 0.f, 1.f);
    voice.velocityGain = 1.f - std::clamp(lastVelSens_, 0.f, 1.f) * (1.f - voice.velocity);
    voice.ageGain = 1.f;
    voice.panL = kCenterPan + (kPans[slot][0] - kCenterPan) * lastSpread_;
    voice.panR = kCenterPan + (kPans[slot][1] - kCenterPan) * lastSpread_;
    voice.env.reset();
    voice.env.gateOn();
    voice.filterEnv = 0.f;
    voice.filterStage = 0;
    voice.highpass.reset();
    voice.filter.reset();
    voice.crushHold = 0.f;
    voice.crushPhase = 1.f;

    if (!glide || !hadPitch) {
        voice.phase1 = 0.11f + 0.13f * static_cast<float>(slot);
        voice.phase2 = 0.37f + 0.17f * static_cast<float>(slot);
    }
    voice.currentPitch = glide ? glideFrom : targetPitch;

    const float detuneRatio = std::exp2(kMaxDetuneCents * lastDetune_ / 1200.f);
    const float hz = lab::dsp::noteToHz(voice.currentPitch);
    voice.inc1 = std::min(hz / detuneRatio / sampleRate_, 0.24f);
    voice.inc2 =
        std::min(secondOscillatorHz(lastWave_, hz, detuneRatio, lastSubRootRatio_) / sampleRate_, 0.24f);
    voice.previousInc2 =
        waveBlend_ > 0.f
            ? std::min(secondOscillatorHz(previousWave_, hz, detuneRatio, lastSubRootRatio_) / sampleRate_, 0.24f)
            : voice.inc2;

    const float resonance = std::clamp(lastResonance_ * kMaxResonance, 0.f, kMaxResonance);
    const float cutoffHz = std::clamp(std::exp2(lastCutoffOctaves_), 30.f, 0.24f * sampleRate_);
    voice.ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, resonance);
    voice.ladderMakeup = 1.f + kLadderMakeupScale * std::sqrt(resonance);
    voice.highpass.setCutoff(lastHighpassHz_, sampleRate_);
}

void Engine::noteOn(int pitch, int noteId, float velocity)
{
    if (sleeping_) {
        sleeping_ = false;
        idleFrames_ = 0;
        framesToControl_ = 0;
        updateControl(true);
    }
    int chosen = -1;
    for (int i = 0; i < kNumVoices; ++i) {
        if (!voices_[i].active() && voices_[i].pendingPitch < 0) {
            chosen = i;
            break;
        }
    }
    if (chosen < 0) {
        for (int i = 0; i < kNumVoices; ++i) {
            Voice &candidate = voices_[i];
            if (candidate.pendingPitch >= 0)
                continue;
            if (chosen < 0) {
                chosen = i;
                continue;
            }
            Voice &best = voices_[chosen];
            if (candidate.held != best.held) {
                if (!candidate.held)
                    chosen = i;
            } else if (candidate.held ? candidate.serial < best.serial : candidate.level() < best.level()) {
                chosen = i;
            }
        }
    }
    if (chosen < 0)
        chosen = 0;

    const uint64_t serial = ++serial_;
    Voice &voice = voices_[chosen];
    if (voice.pendingPitch >= 0) {
        if (!voice.active()) {
            startVoice(chosen, pitch, noteId, velocity, serial);
            return;
        }
        voice.pendingPitch = pitch;
        voice.pendingNoteId = noteId;
        voice.pendingVelocity = velocity;
        voice.pendingSerial = serial;
        return;
    }
    if (voice.active()) {
        voice.held = false;
        voice.pendingPitch = pitch;
        voice.pendingNoteId = noteId;
        voice.pendingVelocity = velocity;
        voice.pendingSerial = serial;
        voice.env.fadeOut(stealFadeCoef_);
        return;
    }
    startVoice(chosen, pitch, noteId, velocity, serial);
}

void Engine::noteOff(int pitch, int noteId)
{
    bool found = false;
    if (noteId != -1) {
        for (Voice &voice : voices_) {
            if (voice.pendingPitch >= 0 && voice.pendingNoteId == noteId) {
                voice.pendingPitch = -1;
                voice.pendingNoteId = -1;
                voice.pendingVelocity = 0.f;
                voice.pendingSerial = 0;
                found = true;
            }
            if (voice.held && voice.noteId == noteId) {
                voice.held = false;
                voice.env.gateOff();
                found = true;
            }
        }
    }
    if (found)
        return;
    bool canceledPending = false;
    for (Voice &voice : voices_) {
        if (voice.pendingPitch >= 0 && voice.pendingPitch == pitch) {
            voice.pendingPitch = -1;
            voice.pendingNoteId = -1;
            voice.pendingVelocity = 0.f;
            voice.pendingSerial = 0;
            canceledPending = true;
        }
    }
    Voice *oldest = nullptr;
    for (Voice &voice : voices_) {
        if (voice.held && voice.pitch == pitch && (!oldest || voice.serial < oldest->serial))
            oldest = &voice;
    }
    if (oldest) {
        oldest->held = false;
        oldest->env.gateOff();
    } else if (canceledPending) {
        return;
    }
}

bool Engine::render(float *left, float *right, int frames)
{
    if (sleeping_) {
        std::fill(left, left + frames, 0.f);
        std::fill(right, right + frames, 0.f);
        return true;
    }

    while (frames > 0) {
        if (framesToControl_ == 0) {
            updateControl(false);
            framesToControl_ = kControlSamples;
        }
        const int count = std::min(frames, framesToControl_);

        bool sounding = false;
        for (int i = 0; i < count; ++i) {
            const float waveBlend = waveBlend_;
            if (waveBlend_ > 0.f)
                waveBlend_ = std::max(0.f, waveBlend_ - waveStep_);
            float busLeft = 0.f;
            float busRight = 0.f;
            for (Voice &voice : voices_) {
                if (!voice.active())
                    continue;
                const float env = voice.env.next(envelope_);
                voice.phase1 += voice.inc1;
                if (voice.phase1 >= 1.f)
                    voice.phase1 -= 1.f;
                voice.phase2 += voice.inc2;
                if (voice.phase2 >= 1.f)
                    voice.phase2 -= 1.f;
                float osc1;
                float osc2;
                oscillatorPair(lastWave_, voice.phase1, voice.inc1, voice.phase2, voice.inc2, osc1, osc2);
                float mixed = mixOscillatorPair(lastWave_, osc1, osc2, lastSubTrim_);
                if (waveBlend > 0.f && previousWave_ != lastWave_) {
                    float old1;
                    float old2;
                    oscillatorPair(previousWave_, voice.phase1, voice.inc1, voice.phase2, voice.previousInc2,
                                   old1, old2);
                    const float oldMixed = mixOscillatorPair(previousWave_, old1, old2, lastSubTrim_);
                    mixed += (oldMixed - mixed) * waveBlend;
                }

                float voiceSignal = voice.highpass.highpass(mixed * kFilterInputGain);
                if (driveActive_)
                    voiceSignal = lab::dsp::tanhPade(voiceSignal * driveGain_) * driveComp_;
                voiceSignal = voice.filter.process(voiceSignal, voice.ladder) * voice.ladderMakeup;

                if (crushActive_) {
                    if (voice.crushPhase >= 1.f) {
                        voice.crushPhase -= 1.f;
                        voice.crushHold = quantize(voiceSignal, crushLevels_);
                    }
                    voiceSignal = voice.crushHold;
                    voice.crushPhase += 1.f / crushHoldSamples_;
                }

                const float amp = env * voice.velocityGain * voice.ageGain * kVoiceGain;
                busLeft += voiceSignal * amp * voice.panL;
                busRight += voiceSignal * amp * voice.panR;
                sounding = true;
            }

            chorusPhase_ += 2.f * lab::dsp::kPi * 0.23f / sampleRate_;
            if (chorusPhase_ >= 2.f * lab::dsp::kPi)
                chorusPhase_ -= 2.f * lab::dsp::kPi;
            const float base = kChorusBaseSeconds * sampleRate_;
            const float depth = kChorusDepthSeconds * sampleRate_;
            const float delayL = base + depth * (0.5f + 0.5f * std::sin(chorusPhase_));
            const float delayR = base + depth * (0.5f + 0.5f * std::sin(chorusPhase_ + 1.9f));
            const float wetL = chorusLeft_.read(delayL);
            const float wetR = chorusRight_.read(delayR);
            chorusLeft_.write(busLeft);
            chorusRight_.write(busRight);
            const float wet = lastChorus_ * 0.55f;
            const float dry = 1.f - lastChorus_ * 0.30f;
            float outL = busLeft * dry + wetL * wet;
            float outR = busRight * dry + wetR * wet;

            const float lowL = tiltLeft_.lowpass(outL);
            const float lowR = tiltRight_.lowpass(outR);
            const float lowGain = 1.f + kTiltGain * lastTilt_;
            const float highGain = 1.f - kTiltGain * lastTilt_;
            outL = lowL * lowGain + (outL - lowL) * highGain;
            outR = lowR * lowGain + (outR - lowR) * highGain;

            const float trim = lastLevel_ * kOutputTrim;
            outL = lab::dsp::softClip(outL * trim, 0.62f, 0.95f);
            outR = lab::dsp::softClip(outR * trim, 0.62f, 0.95f);
            left[i] = outL;
            right[i] = outR;
        }

        idleFrames_ = sounding ? 0 : idleFrames_ + count;
        left += count;
        right += count;
        frames -= count;
        framesToControl_ -= count;
    }

    if (idleFrames_ > tailFrames_) {
        sleeping_ = true;
        chorusLeft_.clear();
        chorusRight_.clear();
        tiltLeft_.reset();
        tiltRight_.reset();
        for (Voice &voice : voices_) {
            voice.highpass.reset();
            voice.filter.reset();
            voice.crushHold = 0.f;
            voice.crushPhase = 0.f;
            voice.pitch = -1;
            voice.currentPitch = -1.f;
            voice.pendingPitch = -1;
            voice.pendingNoteId = -1;
            voice.pendingVelocity = 0.f;
            voice.pendingSerial = 0;
        }
        previousWave_ = lastWave_;
        waveBlend_ = 0.f;
        return true;
    }
    return false;
}

} // namespace afterglow
