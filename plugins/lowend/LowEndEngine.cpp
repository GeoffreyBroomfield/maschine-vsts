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

// Donk: a pitch snap on the transient, key tracking on the cutoff, and a resonant peak that
// Fold mixes in beside the ladder.
constexpr float kDonkPitchSnap = 0.85f;
constexpr float kDonkKeyTrack = 0.75f;
constexpr float kDonkOverbite = 0.62f;
constexpr float kDonkRingResonance = 5.f;
constexpr float kDonkRingMix = 0.85f;

// Growl: a tight detuned pair, FM at a Moveable ratio, a sweep LFO in octaves and the vowel
// notch's Q.
constexpr float kGrowlDetuneCents = 5.f;
constexpr float kGrowlLfoMinHz = 0.25f;
constexpr float kGrowlLfoMaxHz = 12.f;
constexpr float kGrowlLfoOctaves = 1.0f;
constexpr float kGrowlVowelResonance = 2.2f;

// A triangle with the same phase convention as the saws: -1 at phase 0, +1 at half.
float triangle(float phase)
{
    phase -= std::floor(phase);
    return 1.f - 4.f * std::fabs(phase - 0.5f);
}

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
                                          &filterEg_, &resonance_, &modeMod_, &formant_, &fold_, &subSplit_,
                                          &subRoot_, &sub2Root_})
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
    modPhase_ = 0.f;
    growlPhase_ = 0.f;
    lastGrowlLfo_ = 0.f;
    pitchEnv_ = 0.f;
    pitchEgEnv_ = 0.f;
    filterEnv_ = 0.f;
    clickEnv_ = 0.f;
    env_.reset();
    sawA_.reset(0.f);
    sawB_.reset(0.f);
    sawHigh_.reset(0.f);
    filter_.reset();
    ringSvf_.reset();
    vowelSvf_.reset();
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
    lastSubRoot_ = std::clamp(settings_.subRoot, -24.f, 24.f);
    lastSub2Root_ = std::clamp(settings_.sub2Root, -24.f, 24.f);
    lastSubRatio_ = std::exp2(lastSubRoot_ / 12.f);
    lastSub2Ratio_ = std::exp2(lastSub2Root_ / 12.f);
    subRoot_.reset(lastSubRoot_);
    sub2Root_.reset(lastSub2Root_);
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
        modeMod_.reset(settings_.modeMod);
        formant_.reset(settings_.formant);
        fold_.reset(settings_.fold);
        subSplit_.reset(settings_.subSplit);
        subRoot_.reset(std::clamp(settings_.subRoot, -24.f, 24.f));
        sub2Root_.reset(std::clamp(settings_.sub2Root, -24.f, 24.f));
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
    lastModeMod_ = modeMod_.next(settings_.modeMod);
    lastFormant_ = formant_.next(settings_.formant);
    lastFold_ = fold_.next(settings_.fold);
    lastSubSplit_ = subSplit_.next(settings_.subSplit);
    lastSubRoot_ = subRoot_.next(std::clamp(settings_.subRoot, -24.f, 24.f));
    lastSub2Root_ = sub2Root_.next(std::clamp(settings_.sub2Root, -24.f, 24.f));
    lastSubRatio_ = std::exp2(lastSubRoot_ / 12.f);
    lastSub2Ratio_ = std::exp2(lastSub2Root_ / 12.f);

    // Growl's sweep: Mode Mod sets the rate over the control-rate steps.
    const float growlRate = kGrowlLfoMinHz + (kGrowlLfoMaxHz - kGrowlLfoMinHz) * lastModeMod_;
    growlPhase_ += growlRate / controlRate_;
    growlPhase_ -= std::floor(growlPhase_);
    lastGrowlLfo_ = std::sin(growlPhase_ * kTwoPi);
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
    modPhase_ = 0.f;
    growlPhase_ = 0.f;
    sawA_.reset(0.f);
    sawB_.reset(0.f);
    sawHigh_.reset(0.f);
    filter_.reset();
    ringSvf_.reset();
    vowelSvf_.reset();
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

    const int mode = std::clamp(static_cast<int>(std::lround(settings_.mode)), 0, 4);
    const bool is808 = mode == 1;
    const bool isReese = mode == 2;
    const bool isDonk = mode == 3;
    const bool isGrowl = mode == 4;
    const float reeseDetune = std::exp2(kReeseDetuneCents / 1200.f);
    const float techDetune = std::exp2(8.f / 1200.f);
    const float growlDetune = std::exp2(kGrowlDetuneCents / 1200.f);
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
        float cutoffHz = std::clamp(baseCutoff * std::exp2(cutoffMod), 30.f, 0.24f * sampleRate_);
        // Donk tracks the keyboard on its cutoff; Growl's sweep LFO moves it in octaves.
        if (isDonk)
            cutoffHz = std::clamp(cutoffHz * std::exp2(kDonkKeyTrack * (static_cast<float>(pitch_) - 36.f) / 12.f),
                                  30.f, 0.24f * sampleRate_);
        else if (isGrowl)
            cutoffHz = std::clamp(cutoffHz * std::exp2(kGrowlLfoOctaves * lastGrowlLfo_), 30.f, 0.24f * sampleRate_);
        const float resonance = std::clamp(0.15f + (kMaxResonance - 0.15f) * lastResonance_, kMinResonance,
                                           kMaxResonance);
        const lab::dsp::LadderCoefs ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, resonance);
        const float ladderMakeup = 1.f + resonance;

        // Donk's resonant peak and Growl's vowel notch, and Growl's FM ratio and index.
        if (isDonk)
            ringSvf_.set(cutoffHz, sampleRate_, kDonkRingResonance);
        else if (isGrowl)
            vowelSvf_.set(std::clamp(cutoffHz * (1.8f + 2.4f * lastFormant_), 80.f, 0.4f * sampleRate_), sampleRate_,
                          kGrowlVowelResonance);
        const float growlRatio = 1.5f + 2.0f * lastFormant_;
        const float growlIndex = (0.55f + 2.4f * lastHarmonics_) * (0.7f - 0.3f * lastGrowlLfo_);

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
            } else if (isDonk) {
                // A sine body with an octave overbite that rings off the same pitch snap the 808
                // uses, its depth on Mode Mod and its octave (+12 to +24 semitones) on Formant.
                const float inc = std::min(centerInc * (1.f + kDonkPitchSnap * lastModeMod_ * pitchEnv_), 0.24f);
                mainPhase_ += inc;
                if (mainPhase_ >= 1.f)
                    mainPhase_ -= 1.f;
                const float bite12 = triangle(mainPhase_ * 2.f);
                const float bite24 = triangle(mainPhase_ * 4.f);
                const float overbite = bite12 + (bite24 - bite12) * lastFormant_;
                raw += std::sin(mainPhase_ * kTwoPi) * 0.92f;
                raw += overbite * lastHarmonics_ * kDonkOverbite;
            } else if (isGrowl) {
                // A tight saw pair with FM grit on top: the ratio comes from Formant, the index
                // moves against the sweep LFO so the grit and the filter never open together.
                const float incA = std::min(centerInc / growlDetune, 0.24f);
                const float incB = std::min(centerInc * growlDetune, 0.24f);
                const float stack = (sawA_.next(incA) + sawB_.next(incB)) * 0.36f;
                modPhase_ += centerInc * growlRatio;
                modPhase_ -= std::floor(modPhase_);
                const float carrier = std::sin(mainPhase_ * kTwoPi + growlIndex * std::sin(modPhase_ * kTwoPi));
                mainPhase_ += centerInc;
                if (mainPhase_ >= 1.f)
                    mainPhase_ -= 1.f;
                raw += stack + carrier * 0.42f;

                // Fold mixes a wavefold and the vowel notch into the clean tone; at zero it is
                // the clean tone, sample for sample.
                if (lastFold_ > 0.0001f) {
                    float low = 0.f;
                    float band = 0.f;
                    vowelSvf_.process(raw, low, band);
                    const float notched = raw - vowelSvf_.k * band;
                    const float folded = std::sin(raw * (2.2f + 5.0f * lastFold_));
                    raw += lastFold_ * (0.55f * folded + 0.45f * notched - raw);
                }
            } else {
                const float incB = std::min(centerInc * techDetune, 0.24f);
                const float incHigh = std::min(centerInc * 2.f, 0.24f);
                raw += sawA_.next(centerInc) * 0.62f;
                raw += sawB_.next(incB) * 0.32f;
                raw += sawHigh_.next(incHigh) * lastHarmonics_ * 0.46f;
            }

            subPhase_ += std::min(centerInc * lastSubRatio_, 0.24f);
            if (subPhase_ >= 1.f)
                subPhase_ -= 1.f;
            sub2Phase_ += std::min(centerInc * 0.5f * lastSub2Ratio_, 0.24f);
            if (sub2Phase_ >= 1.f)
                sub2Phase_ -= 1.f;
            if (!isGrowl) {
                raw += std::sin(subPhase_ * kTwoPi) * lastSub_ * 0.80f;
                raw += std::sin(sub2Phase_ * kTwoPi) * lastSub2_ * 0.90f;
            }
            raw *= pEnv * velocity_;

            const float clickNoise = noise_.bipolar() * clickEnv_ * lastClick_ * 0.55f;
            const float drive = 1.f + 7.f * lastDrive_;
            const float driveComp = 1.f / (1.f + 2.0f * lastDrive_);
            const float driven = lab::dsp::tanhPade((raw + clickNoise) * drive) * driveComp;
            float filtered = filter_.process(driven, ladder) * ladderMakeup;
            if (isDonk) {
                // Fold opens a resonant peak beside the ladder, taken from the driven signal so
                // the ladder has not already cut it down.
                if (lastFold_ > 0.0001f) {
                    float low = 0.f;
                    float band = 0.f;
                    ringSvf_.process(driven, low, band);
                    filtered += band * lastFold_ * kDonkRingMix;
                }
            } else if (isGrowl) {
                // Growl's subs bypass the fold, the notch, the drive and the ladder: a clean
                // anchor under the voice, blended by Sub Split.
                const float anchor = std::sin(subPhase_ * kTwoPi) * lastSub_ * 0.80f
                                   + std::sin(sub2Phase_ * kTwoPi) * lastSub2_ * 0.90f;
                filtered += anchor * lastSubSplit_ * pEnv * velocity_;
            }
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
                        ringSvf_.reset();
                        vowelSvf_.reset();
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