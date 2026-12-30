#include "SnarlEngine.h"

#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include "SnarlRates.h"

#include <algorithm>
#include <cmath>

namespace snarl {

namespace {

constexpr float kTwoPi = 2.f * lab::dsp::kPi;
constexpr float kDefaultTempo = 120.f;
constexpr float kFilterInputGain = 0.55f;
constexpr float kVoiceGain = 1.0f;
constexpr float kOutputTrim = 1.6f;
constexpr float kSmoothingSeconds = 0.02f;
constexpr float kMaxDetuneCents = 14.f;
constexpr float kLfoMorphDepth = 0.5f;
constexpr float kLfoCutoffOctaves = 2.2f;
constexpr float kFilterEgOctaves = 4.0f;
constexpr float kLadderMaxResonance = 3.4f;
constexpr float kLadderMakeupScale = 1.05f;
constexpr float kSubGain = 0.75f;

constexpr float kPanSpread[kNumVoices] = {0.f, 0.65f, -0.65f, 0.35f, -0.35f, 0.85f, -0.85f, 0.f};

float lfoShapeValue(int shape, float phase)
{
    const float p = phase - std::floor(phase);
    switch (shape) {
    case 1: // triangle: 0 at phase 0, +1 at 1/4, -1 at 3/4
        if (p < 0.25f)
            return 4.f * p;
        if (p < 0.75f)
            return 2.f - 4.f * p;
        return 4.f * p - 4.f;
    case 2: return 2.f * p - 1.f;
    case 3: return p < 0.5f ? 1.f : -1.f;
    default: return std::sin(kTwoPi * p);
    }
}

float tableRead(const WavetableSet &tables, int bank, int frame0, int frame1, float blend, int mip, float phase)
{
    const float x = phase * static_cast<float>(kTableSize);
    int i = static_cast<int>(x);
    if (i < 0)
        i = 0;
    else if (i >= kTableSize)
        i = kTableSize - 1;
    const float f = x - static_cast<float>(i);
    const float *a = tables.table(bank, frame0, mip);
    const float y0 = a[i] + (a[i + 1] - a[i]) * f;
    if (frame0 == frame1)
        return y0;
    const float *b = tables.table(bank, frame1, mip);
    const float y1 = b[i] + (b[i + 1] - b[i]) * f;
    return y0 + (y1 - y0) * blend;
}

} // namespace

void Engine::updateEnvelope()
{
    const float attack = std::clamp(settings_.attackSeconds, 0.0005f, 5.f);
    const float decay = std::clamp(settings_.decaySeconds, 0.001f, 8.f);
    const float release = std::clamp(settings_.releaseSeconds, 0.002f, 8.f);
    envelope_.attack = lab::dsp::Adsr::attackCoef(attack, sampleRate_);
    envelope_.decay = lab::dsp::Adsr::fallCoef(decay, sampleRate_);
    envelope_.sustain = std::clamp(settings_.sustain, 0.f, 1.f);
    envelope_.release = lab::dsp::Adsr::fallCoef(release, sampleRate_);
}

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / static_cast<float>(kControlSamples);
    tailFrames_ = static_cast<int>(0.5f * sampleRate_);
    tables_ = &wavetables();

    for (lab::dsp::Smoother *smoother : {&morph_, &cutoffOctaves_, &resonance_, &drive_, &unison_, &sub_, &level_,
                                         &lfoDepth_, &filterEg_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

    reset();
    setSettings(settings_);
}

void Engine::reset()
{
    for (Voice &voice : voices_) {
        voice = Voice{};
        voice.filter.reset();
        voice.env.reset();
        voice.filterEnv.reset();
    }
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
    lfoPhase_ = 0.f;
    lastWave_ = std::clamp(static_cast<int>(std::lround(settings_.wave)), 0, kNumBanks - 1);
    lastLfoRate_ = std::clamp(static_cast<int>(std::lround(settings_.lfoRate)), 0, kLfoRateCount - 1);
    lastLfoShape_ = std::clamp(static_cast<int>(std::lround(settings_.lfoShape)), 0, kLfoShapeCount - 1);
    lastMorph_ = std::clamp(settings_.morph, 0.f, 1.f);
    lastCutoffOctaves_ = std::log2(std::clamp(settings_.cutoffHz, 40.f, 16000.f));
    lastResonance_ = std::clamp(settings_.resonance, 0.f, 1.f);
    lastDrive_ = std::clamp(settings_.drive, 0.f, 1.f);
    lastUnison_ = std::clamp(settings_.unison, 0.f, 1.f);
    lastSub_ = std::clamp(settings_.sub, 0.f, 1.f);
    lastLevel_ = std::clamp(settings_.level, 0.f, 1.f);
    lastLfoDepth_ = std::clamp(settings_.lfoDepth, 0.f, 1.f);
    lastFilterEg_ = std::clamp(settings_.filterEg, -1.f, 1.f);
    lastMorphMod_ = lastMorph_;
    lastCutoffModOctaves_ = lastCutoffOctaves_;
    lastSideGain_ = std::min(1.f, lastUnison_ * 2.f) * 0.70f;
    lastOscNorm_ = 1.f / (1.f + 2.f * lastSideGain_);
    driveActive_ = lastDrive_ > 0.001f;
    driveGain_ = 1.f + 7.f * lastDrive_;
    driveComp_ = 1.f / (1.f + 2.2f * lastDrive_);
    updateEnvelope();
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
    updateEnvelope();
}

void Engine::setTransport(float tempoBpm, bool tempoValid, double projectTimeMusic, bool timeValid)
{
    tempo_ = (tempoValid && tempoBpm > 1.f) ? tempoBpm : kDefaultTempo;
    if (timeValid) {
        const int rate = std::clamp(static_cast<int>(std::lround(settings_.lfoRate)), 0, kLfoRateCount - 1);
        const double beats = kBeatsPerCycle[rate];
        const double phase = projectTimeMusic / beats;
        lfoPhase_ = static_cast<float>(phase - std::floor(phase));
    }
}

void Engine::startVoice(int slot, int pitch, int noteId, float velocity, uint64_t serial)
{
    Voice &voice = voices_[slot];
    voice = Voice{};
    voice.held = true;
    voice.pitch = pitch;
    voice.noteId = noteId;
    voice.serial = serial;
    voice.velocity = std::clamp(velocity, 0.f, 1.f);
    voice.baseInc = std::min(lab::dsp::noteToHz(static_cast<float>(pitch)) / sampleRate_, 0.30f);

    const float cents = kMaxDetuneCents * lastUnison_;
    voice.inc[0] = voice.baseInc;
    voice.inc[1] = std::min(voice.baseInc * std::exp2(-cents / 1200.f), 0.45f);
    voice.inc[2] = std::min(voice.baseInc * std::exp2(cents / 1200.f), 0.45f);
    voice.phase[0] = 0.f;
    voice.phase[1] = 0.31f;
    voice.phase[2] = 0.67f;
    voice.subPhase = 0.f;
    voice.mip = mipForIncrement(voice.baseInc);

    const float pos = kPanSpread[slot] * lastUnison_;
    const float angle = (pos + 1.f) * 0.25f * lab::dsp::kPi;
    voice.panL = std::cos(angle);
    voice.panR = std::sin(angle);

    voice.env.reset();
    voice.env.gateOn();
    voice.filterEnv.reset();
    voice.filterEnv.gateOn();
    voice.filter.reset();
    voice.ladderMakeup = 1.f;
}

void Engine::noteOn(int pitch, int noteId, float velocity)
{
    if (sleeping_) {
        sleeping_ = false;
        idleFrames_ = 0;
        framesToControl_ = 0;
        updateControl(true);
        framesToControl_ = kControlSamples;
    }
    int chosen = -1;
    for (int i = 0; i < kNumVoices; ++i) {
        if (!voices_[i].active()) {
            chosen = i;
            break;
        }
    }
    if (chosen < 0) {
        chosen = 0;
        for (int i = 1; i < kNumVoices; ++i) {
            const Voice &voice = voices_[i];
            const Voice &best = voices_[chosen];
            if (voice.held != best.held) {
                if (!voice.held)
                    chosen = i;
            } else if (voice.held ? voice.serial < best.serial : voice.env.level() < best.env.level()) {
                chosen = i;
            }
        }
    }
    startVoice(chosen, pitch, noteId, velocity, ++serial_);
    framesToControl_ = 0;
}

void Engine::noteOff(int pitch, int noteId)
{
    bool found = false;
    if (noteId != -1) {
        for (Voice &voice : voices_) {
            if (voice.held && voice.noteId == noteId) {
                voice.held = false;
                voice.env.gateOff();
                voice.filterEnv.gateOff();
                found = true;
            }
        }
    }
    if (found)
        return;
    Voice *oldest = nullptr;
    for (Voice &voice : voices_) {
        if (voice.held && voice.pitch == pitch && (!oldest || voice.serial < oldest->serial))
            oldest = &voice;
    }
    if (oldest) {
        oldest->held = false;
        oldest->env.gateOff();
        oldest->filterEnv.gateOff();
    }
}

void Engine::updateControl(bool snap)
{
    const float morphTarget = std::clamp(settings_.morph, 0.f, 1.f);
    const float cutoffTarget = std::log2(std::clamp(settings_.cutoffHz, 40.f, 16000.f));
    const float resonanceTarget = std::clamp(settings_.resonance, 0.f, 1.f);
    const float driveTarget = std::clamp(settings_.drive, 0.f, 1.f);
    const float unisonTarget = std::clamp(settings_.unison, 0.f, 1.f);
    const float subTarget = std::clamp(settings_.sub, 0.f, 1.f);
    const float levelTarget = std::clamp(settings_.level, 0.f, 1.f);
    const float lfoDepthTarget = std::clamp(settings_.lfoDepth, 0.f, 1.f);
    const float filterEgTarget = std::clamp(settings_.filterEg, -1.f, 1.f);

    if (snap) {
        morph_.reset(morphTarget);
        cutoffOctaves_.reset(cutoffTarget);
        resonance_.reset(resonanceTarget);
        drive_.reset(driveTarget);
        unison_.reset(unisonTarget);
        sub_.reset(subTarget);
        level_.reset(levelTarget);
        lfoDepth_.reset(lfoDepthTarget);
        filterEg_.reset(filterEgTarget);
    }

    lastMorph_ = morph_.next(morphTarget);
    lastCutoffOctaves_ = cutoffOctaves_.next(cutoffTarget);
    lastResonance_ = resonance_.next(resonanceTarget);
    lastDrive_ = drive_.next(driveTarget);
    lastUnison_ = unison_.next(unisonTarget);
    lastSub_ = sub_.next(subTarget);
    lastLevel_ = level_.next(levelTarget);
    lastLfoDepth_ = lfoDepth_.next(lfoDepthTarget);
    lastFilterEg_ = filterEg_.next(filterEgTarget);

    lastWave_ = std::clamp(static_cast<int>(std::lround(settings_.wave)), 0, kNumBanks - 1);
    lastLfoRate_ = std::clamp(static_cast<int>(std::lround(settings_.lfoRate)), 0, kLfoRateCount - 1);
    lastLfoShape_ = std::clamp(static_cast<int>(std::lround(settings_.lfoShape)), 0, kLfoShapeCount - 1);

    const float lfo = lfoShapeValue(lastLfoShape_, lfoPhase_);
    const float beats = static_cast<float>(kBeatsPerCycle[lastLfoRate_]);
    const float cyclesPerQuarter = 1.f / beats;
    const float advance =
        (tempo_ / 60.f / sampleRate_) * cyclesPerQuarter * static_cast<float>(kControlSamples);
    lfoPhase_ += advance;
    lfoPhase_ -= std::floor(lfoPhase_);

    lastMorphMod_ = std::clamp(lastMorph_ + lfo * lastLfoDepth_ * kLfoMorphDepth, 0.f, 1.f);
    lastCutoffModOctaves_ = lastCutoffOctaves_ + lfo * lastLfoDepth_ * kLfoCutoffOctaves;

    driveActive_ = lastDrive_ > 0.001f;
    driveGain_ = 1.f + 7.f * lastDrive_;
    driveComp_ = 1.f / (1.f + 2.2f * lastDrive_);
    lastSideGain_ = std::min(1.f, lastUnison_ * 2.f) * 0.70f;
    lastOscNorm_ = 1.f / (1.f + 2.f * lastSideGain_);

    const float resonance = lastResonance_ * kLadderMaxResonance;
    const float makeup = 1.f + kLadderMakeupScale * std::sqrt(resonance);
    const float cents = kMaxDetuneCents * lastUnison_;

    for (int slot = 0; slot < kNumVoices; ++slot) {
        Voice &voice = voices_[slot];
        if (!voice.active())
            continue;

        float octaves = lastCutoffModOctaves_ + lastFilterEg_ * voice.filterEnv.level() * kFilterEgOctaves;
        octaves = std::clamp(octaves, 4.9f, 15.0f);
        const float rawCutoffHz = std::exp2(octaves);
        const float cutoffHz = std::clamp(rawCutoffHz, 30.f, 0.24f * sampleRate_);
        voice.ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, resonance);
        voice.ladderMakeup = makeup;
        voice.openMix = lab::dsp::smoothstep((rawCutoffHz - 9000.f) / 5000.f);
        voice.openGain = kFilterInputGain * makeup / (1.f + resonance);

        voice.inc[0] = voice.baseInc;
        voice.inc[1] = std::min(voice.baseInc * std::exp2(-cents / 1200.f), 0.45f);
        voice.inc[2] = std::min(voice.baseInc * std::exp2(cents / 1200.f), 0.45f);
        voice.mip = mipForIncrement(voice.baseInc);

        const float pos = kPanSpread[slot] * lastUnison_;
        const float angle = (pos + 1.f) * 0.25f * lab::dsp::kPi;
        voice.panL = std::cos(angle);
        voice.panR = std::sin(angle);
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

        const float framePos = lastMorphMod_ * static_cast<float>(kNumFrames - 1);
        int frame0 = 0;
        int frame1 = 0;
        float frameBlend = 0.f;
        if (framePos >= static_cast<float>(kNumFrames - 1)) {
            frame0 = frame1 = kNumFrames - 1;
        } else {
            frame0 = static_cast<int>(framePos);
            frame1 = frame0 + 1;
            frameBlend = framePos - static_cast<float>(frame0);
        }

        bool sounding = false;
        for (int i = 0; i < count; ++i) {
            float sumLeft = 0.f;
            float sumRight = 0.f;
            for (Voice &voice : voices_) {
                if (!voice.active())
                    continue;
                const float amp = voice.env.next(envelope_);
                voice.filterEnv.next(envelope_);
                if (amp < 1e-4f) {
                    voice.env.reset();
                    voice.filterEnv.reset();
                    voice.held = false;
                    voice.filter.reset();
                    continue;
                }

                voice.phase[0] += voice.inc[0];
                if (voice.phase[0] >= 1.f)
                    voice.phase[0] -= 1.f;
                voice.phase[1] += voice.inc[1];
                if (voice.phase[1] >= 1.f)
                    voice.phase[1] -= 1.f;
                voice.phase[2] += voice.inc[2];
                if (voice.phase[2] >= 1.f)
                    voice.phase[2] -= 1.f;

                float osc = tableRead(*tables_, lastWave_, frame0, frame1, frameBlend, voice.mip, voice.phase[0]);
                if (lastSideGain_ > 0.001f) {
                    const float side1 =
                        tableRead(*tables_, lastWave_, frame0, frame1, frameBlend, voice.mip, voice.phase[1]);
                    const float side2 =
                        tableRead(*tables_, lastWave_, frame0, frame1, frameBlend, voice.mip, voice.phase[2]);
                    osc = (osc + lastSideGain_ * (side1 + side2)) * lastOscNorm_;
                }

                const float wet = voice.filter.process(osc * kFilterInputGain, voice.ladder) * voice.ladderMakeup;
                const float dry = osc * voice.openGain;
                float filtered = wet + (dry - wet) * voice.openMix;
                if (driveActive_)
                    filtered = lab::dsp::tanhPade(filtered * driveGain_) * driveComp_;

                voice.subPhase += voice.baseInc * 0.5f;
                if (voice.subPhase >= 1.f)
                    voice.subPhase -= 1.f;
                filtered += std::sin(kTwoPi * voice.subPhase) * lastSub_ * kSubGain;

                const float sample = filtered * amp * voice.velocity * kVoiceGain;
                sumLeft += sample * voice.panL;
                sumRight += sample * voice.panR;
                sounding = true;
            }

            const float trim = lastLevel_ * kOutputTrim;
            left[i] = lab::dsp::softClip(sumLeft * trim, 0.62f, 0.95f);
            right[i] = lab::dsp::softClip(sumRight * trim, 0.62f, 0.95f);
        }

        idleFrames_ = sounding ? 0 : idleFrames_ + count;
        left += count;
        right += count;
        frames -= count;
        framesToControl_ -= count;
    }

    if (idleFrames_ > tailFrames_) {
        sleeping_ = true;
        for (Voice &voice : voices_)
            voice.filter.reset();
        return true;
    }
    return false;
}

} // namespace snarl
