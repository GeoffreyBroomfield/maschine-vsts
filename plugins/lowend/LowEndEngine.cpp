#include "LowEndEngine.h"

#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include <algorithm>
#include <cmath>

namespace lowend {

namespace {

constexpr float kSmoothingSeconds = 0.02f;
constexpr float kOutputTrim = 0.74f;
constexpr float kFilterEnvOctaves = 4.2f;
constexpr float kMaxResonance = 3.6f;
constexpr float kMinResonance = 0.12f;
constexpr float kReeseDetuneCents = 9.f;
constexpr float kPitchDropAmount = 0.85f;
constexpr float kTwoPi = 2.f * lab::dsp::kPi;

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / kControlSamples;
    tailFrames_ = static_cast<int>(0.35f * sampleRate_);
    fadeLength_ = std::max(1, static_cast<int>(0.002f * sampleRate_));
    clickDecay_ = std::exp(-1.f / (0.0015f * sampleRate_));
    pitchDecay_ = std::exp(-1.f / (0.028f * sampleRate_));

    for (lab::dsp::Smoother *smoother : {&cutoffOctaves_, &drive_, &sub_, &harmonics_, &sub2_, &click_, &level_,
                                          &filterEg_, &resonance_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

    reset();
}

void Engine::reset()
{
    active_ = false;
    held_ = false;
    pitch_ = -1;
    heldCount_ = 0;
    fadeFrames_ = 0;
    pendingPitch_ = -1;
    pendingVelocity_ = 0.f;
    velocity_ = 0.f;
    subPhase_ = 0.f;
    sub2Phase_ = 0.f;
    mainPhase_ = 0.f;
    pitchEnv_ = 0.f;
    pitchEgEnv_ = 0.f;
    filterEnv_ = 0.f;
    clickEnv_ = 0.f;
    env_.reset();
    sawA_.reset(0.f);
    sawB_.reset(0.f);
    sawHigh_.reset(0.f);
    filter_.reset();
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
    envelope_.attack = lab::dsp::Adsr::attackCoef(std::max(0.0005f, settings.attackSeconds), sampleRate_);
    envelope_.decay = lab::dsp::Adsr::fallCoef(std::max(0.005f, settings.decaySeconds), sampleRate_);
    envelope_.release = lab::dsp::Adsr::fallCoef(std::max(0.005f, settings.releaseSeconds), sampleRate_);
    envelope_.sustain = std::clamp(settings.sustain, 0.f, 1.f);
    filterDecayCoef_ = lab::dsp::Adsr::fallCoef(std::max(0.005f, settings.filterDecaySeconds), sampleRate_);
    pitchEgDecay_ = lab::dsp::Adsr::fallCoef(std::max(0.001f, settings.pitchDecaySeconds), sampleRate_);
}

void Engine::updateControl(bool snap)
{
    const float cutoffTarget = std::log2(std::clamp(settings_.cutoffHz, 40.f, 12000.f));
    if (snap) {
        cutoffOctaves_.reset(cutoffTarget);
        drive_.reset(settings_.drive);
        sub_.reset(settings_.sub);
        harmonics_.reset(settings_.harmonics);
        sub2_.reset(settings_.sub2);
        click_.reset(settings_.click);
        level_.reset(settings_.level);
        filterEg_.reset(settings_.filterEg);
        resonance_.reset(settings_.resonance);
    }
    lastCutoffOctaves_ = cutoffOctaves_.next(cutoffTarget);
    lastDrive_ = drive_.next(settings_.drive);
    lastSub_ = sub_.next(settings_.sub);
    lastHarmonics_ = harmonics_.next(settings_.harmonics);
    lastSub2_ = sub2_.next(settings_.sub2);
    lastClick_ = click_.next(settings_.click);
    lastLevel_ = level_.next(settings_.level);
    lastFilterEg_ = filterEg_.next(settings_.filterEg);
    lastResonance_ = resonance_.next(settings_.resonance);
}

void Engine::startNote(int pitch, float velocity)
{
    pitch_ = pitch;
    velocity_ = std::clamp(velocity, 0.f, 1.f);
    targetHz_ = lab::dsp::noteToHz(static_cast<float>(pitch));
    if (!active_ || settings_.glideSeconds <= 0.0001f)
        currentHz_ = targetHz_;

    // LowEnd is one voice and a new note replaces the previous one, like a sampler's "cut itself".
    // Resetting the amplitude envelope alone leaves the previous note ringing in the ladder
    // filter, which sits after the VCA, and the oscillators running from their old phase. Every
    // piece of voice state starts over so nothing from the last note bleeds into this one.
    subPhase_ = 0.f;
    sub2Phase_ = 0.f;
    mainPhase_ = 0.f;
    sawA_.reset(0.f);
    sawB_.reset(0.f);
    sawHigh_.reset(0.f);
    filter_.reset();
    pitchEnv_ = 1.f;
    pitchEgEnv_ = 1.f;
    filterEnv_ = 1.f;
    clickEnv_ = 1.f;
    env_.reset();
    env_.gateOn();
    active_ = true;
    held_ = true;
}

void Engine::removeHeld(int pitch)
{
    for (int i = 0; i < heldCount_; ++i) {
        if (heldNotes_[i] == pitch) {
            for (int j = i + 1; j < heldCount_; ++j)
                heldNotes_[j - 1] = heldNotes_[j];
            --heldCount_;
            return;
        }
    }
}

bool Engine::isHeld(int pitch) const
{
    for (int i = 0; i < heldCount_; ++i) {
        if (heldNotes_[i] == pitch)
            return true;
    }
    return false;
}

void Engine::noteOn(int pitch, int noteId, float velocity)
{
    (void)noteId;
    if (sleeping_) {
        sleeping_ = false;
        idleFrames_ = 0;
        framesToControl_ = 0;
        updateControl(true);
    }
    removeHeld(pitch);
    if (heldCount_ < 8)
        heldNotes_[heldCount_++] = pitch;

    // Cutting the sounding note from one sample to the next steps the output to zero and clicks.
    // Fade the voice out over two milliseconds first, then start the new note from silence. A
    // second note that lands during the fade replaces the first and starts when the fade ends.
    if (active_) {
        pendingPitch_ = pitch;
        pendingVelocity_ = std::clamp(velocity, 0.f, 1.f);
        if (fadeFrames_ == 0)
            fadeFrames_ = fadeLength_;
        return;
    }
    startNote(pitch, velocity);
}

void Engine::noteOff(int pitch, int noteId)
{
    (void)noteId;
    removeHeld(pitch);
    if (pitch != pitch_)
        return;
    if (heldCount_ > 0) {
        const int next = heldNotes_[heldCount_ - 1];
        pitch_ = next;
        targetHz_ = lab::dsp::noteToHz(static_cast<float>(next));
        if (settings_.glideSeconds <= 0.0001f)
            currentHz_ = targetHz_;
    } else {
        held_ = false;
        env_.gateOff();
    }
}

bool Engine::render(float *left, float *right, int frames)
{
    if (sleeping_) {
        std::fill(left, left + frames, 0.f);
        std::fill(right, right + frames, 0.f);
        return true;
    }

    const int mode = std::clamp(static_cast<int>(std::lround(settings_.mode)), 0, 2);
    const bool is808 = mode == 1;
    const bool isReese = mode == 2;
    const float reeseDetune = std::exp2(kReeseDetuneCents / 1200.f);
    const float techDetune = std::exp2(8.f / 1200.f);
    const float pitchVelScale = 1.f - std::clamp(settings_.pitchVel, 0.f, 1.f) * (1.f - velocity_);
    const float filterVelScale = 1.f - std::clamp(settings_.filterEgVel, 0.f, 1.f) * (1.f - velocity_);

    while (frames > 0) {
        if (framesToControl_ == 0) {
            updateControl(false);
            framesToControl_ = kControlSamples;
        }
        const int count = std::min(frames, framesToControl_);

        const float baseCutoff = std::exp2(lastCutoffOctaves_);
        const float cutoffMod = filterEnv_ * lastFilterEg_ * filterVelScale * kFilterEnvOctaves;
        const float cutoffHz = std::clamp(baseCutoff * std::exp2(cutoffMod), 30.f, 0.24f * sampleRate_);
        const float resonance = std::clamp(0.15f + (kMaxResonance - 0.15f) * lastResonance_, kMinResonance,
                                           kMaxResonance);
        const lab::dsp::LadderCoefs ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, resonance);
        const float ladderMakeup = 1.f + resonance;

        const float glideCoef = settings_.glideSeconds > 0.0001f
                                    ? lab::dsp::onePoleCoef(settings_.glideSeconds, sampleRate_)
                                    : 1.f;

        for (int i = 0; i < count; ++i) {
            if (!active_) {
                left[i] = right[i] = 0.f;
                continue;
            }
            currentHz_ += glideCoef * (targetHz_ - currentHz_);
            const float pEnv = env_.next(envelope_);
            if (fadeFrames_ == 0 && pEnv < 1e-4f &&
                (env_.idle() || env_.releasing() || envelope_.sustain < 0.001f)) {
                env_.reset();
                active_ = false;
                held_ = false;
                heldCount_ = 0;
                left[i] = right[i] = 0.f;
                continue;
            }

            pitchEnv_ *= pitchDecay_;
            pitchEgEnv_ -= pitchEgDecay_ * pitchEgEnv_;
            filterEnv_ -= filterDecayCoef_ * filterEnv_;
            clickEnv_ *= clickDecay_;

            const float pitchSemitones = settings_.pitchEgSemitones * pitchVelScale * pitchEgEnv_;
            const float pitchedHz = currentHz_ * std::exp2(pitchSemitones / 12.f);
            const float centerInc = std::min(pitchedHz / sampleRate_, 0.24f);
            float raw = 0.f;
            if (is808) {
                const float inc808 = std::min(centerInc * (1.f + kPitchDropAmount * pitchEnv_), 0.24f);
                mainPhase_ += inc808;
                if (mainPhase_ >= 1.f)
                    mainPhase_ -= 1.f;
                const float body = std::sin(mainPhase_ * kTwoPi);
                raw += body * 0.92f;
                raw += (std::sin(2.f * mainPhase_ * kTwoPi) * 0.65f + std::sin(3.f * mainPhase_ * kTwoPi) * 0.30f)
                       * lastHarmonics_ * 0.55f;
            } else if (isReese) {
                const float incA = std::min(centerInc / reeseDetune, 0.24f);
                const float incB = std::min(centerInc * reeseDetune, 0.24f);
                const float incHigh = std::min(centerInc * 2.f, 0.24f);
                raw += (sawA_.next(incA) + sawB_.next(incB)) * 0.40f;
                raw += sawHigh_.next(incHigh) * lastHarmonics_ * 0.42f;
            } else {
                const float incB = std::min(centerInc * techDetune, 0.24f);
                const float incHigh = std::min(centerInc * 2.f, 0.24f);
                raw += sawA_.next(centerInc) * 0.62f;
                raw += sawB_.next(incB) * 0.32f;
                raw += sawHigh_.next(incHigh) * lastHarmonics_ * 0.46f;
            }

            subPhase_ += centerInc;
            if (subPhase_ >= 1.f)
                subPhase_ -= 1.f;
            sub2Phase_ += centerInc * 0.5f;
            if (sub2Phase_ >= 1.f)
                sub2Phase_ -= 1.f;
            raw += std::sin(subPhase_ * kTwoPi) * lastSub_ * 0.80f;
            raw += std::sin(sub2Phase_ * kTwoPi) * lastSub2_ * 0.90f;
            raw *= pEnv * velocity_;

            const float clickNoise = noise_.bipolar() * clickEnv_ * lastClick_ * 0.55f;
            const float drive = 1.f + 7.f * lastDrive_;
            const float driveComp = 1.f / (1.f + 2.0f * lastDrive_);
            const float driven = lab::dsp::tanhPade((raw + clickNoise) * drive) * driveComp;
            const float filtered = filter_.process(driven, ladder) * ladderMakeup;
            float out = lab::dsp::softClip(filtered * lastLevel_ * kOutputTrim, 0.65f, 0.95f);
            if (fadeFrames_ > 0) {
                out *= lab::dsp::smoothstep(static_cast<float>(fadeFrames_) / static_cast<float>(fadeLength_));
                if (--fadeFrames_ == 0 && pendingPitch_ >= 0) {
                    const int pitch = pendingPitch_;
                    const float velocity = pendingVelocity_;
                    pendingPitch_ = -1;
                    if (isHeld(pitch)) {
                        startNote(pitch, velocity);
                    } else {
                        active_ = false;
                        held_ = false;
                        env_.reset();
                        filter_.reset();
                    }
                }
            }
            left[i] = out;
            right[i] = out;
        }

        idleFrames_ = active_ ? 0 : idleFrames_ + count;
        left += count;
        right += count;
        frames -= count;
        framesToControl_ -= count;
    }

    if (idleFrames_ > tailFrames_) {
        sleeping_ = true;
        filter_.reset();
        env_.reset();
        active_ = false;
        return true;
    }
    return false;
}

} // namespace lowend