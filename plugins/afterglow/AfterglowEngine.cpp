#include "AfterglowEngine.h"

#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include <algorithm>
#include <cmath>

namespace afterglow {

namespace {

constexpr float kLadderResonance = 1.1f;
constexpr float kLadderMakeup = 1.f + kLadderResonance;
constexpr float kVoiceGain = 0.42f;
constexpr float kOutputTrim = 1.10f;
constexpr float kMaxDetuneCents = 13.f;
constexpr float kChorusBaseSeconds = 0.018f;
constexpr float kChorusDepthSeconds = 0.0032f;
constexpr float kSmoothingSeconds = 0.035f;

constexpr float kPans[kNumVoices][2] = {{0.78f, 0.62f}, {0.62f, 0.78f}, {0.82f, 0.57f},
                                        {0.57f, 0.82f}, {0.70f, 0.70f}, {0.70f, 0.70f}};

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

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / kControlSamples;
    tailFrames_ = static_cast<int>(0.6f * sampleRate_);

    for (lab::dsp::Smoother *smoother : {&cutoffOctaves_, &movement_, &detune_, &chorus_, &level_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

    const size_t chorusDelay = static_cast<size_t>(0.045f * sampleRate_);
    chorusLeft_.prepare(chorusDelay);
    chorusRight_.prepare(chorusDelay);

    for (Voice &voice : voices_)
        voice = Voice{};
    reset();
}

void Engine::reset()
{
    for (Voice &voice : voices_) {
        voice.held = false;
        voice.pitch = -1;
        voice.noteId = -1;
        voice.serial = 0;
        voice.env.reset();
        voice.phase1 = 0.f;
        voice.phase2 = 0.f;
    }
    filterLeft_.reset();
    filterRight_.reset();
    chorusLeft_.clear();
    chorusRight_.clear();
    lfoPhase_ = 0.f;
    chorusPhase_ = 0.f;
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
    envelope_.decay = lab::dsp::Adsr::fallCoef(1.4f, sampleRate_);
    envelope_.sustain = 0.78f;
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
    envelope_.attack = lab::dsp::Adsr::attackCoef(settings.attackSeconds, sampleRate_);
    envelope_.release = lab::dsp::Adsr::fallCoef(settings.releaseSeconds, sampleRate_);
}

void Engine::updateControl(bool snap)
{
    const float cutoffTarget = std::log2(std::clamp(settings_.cutoffHz, 40.f, 18000.f));
    if (snap) {
        cutoffOctaves_.reset(cutoffTarget);
        movement_.reset(settings_.movement);
        detune_.reset(settings_.detune);
        chorus_.reset(settings_.chorus);
        level_.reset(settings_.level);
    }
    lastCutoffOctaves_ = cutoffOctaves_.next(cutoffTarget);
    lastMovement_ = movement_.next(settings_.movement);
    lastDetune_ = detune_.next(settings_.detune);
    lastChorus_ = chorus_.next(settings_.chorus);
    lastLevel_ = level_.next(settings_.level);
    lastWave_ = std::clamp(static_cast<int>(std::lround(settings_.wave)), 0, 6);

    lfoRate_ = 0.07f + 0.13f * lastMovement_;
    const float controlSeconds = 1.f / controlRate_;
    lfoPhase_ += 2.f * lab::dsp::kPi * lfoRate_ * controlSeconds;
    if (lfoPhase_ >= 2.f * lab::dsp::kPi)
        lfoPhase_ -= 2.f * lab::dsp::kPi;

    const float detuneCents = kMaxDetuneCents * lastDetune_;
    const float detuneRatio = std::exp2(detuneCents / 1200.f);
    for (Voice &voice : voices_) {
        if (!voice.active())
            continue;
        const float hz = lab::dsp::noteToHz(static_cast<float>(voice.pitch));
        const float inc1 = hz / detuneRatio / sampleRate_;
        const float inc2 = lastWave_ == 5 ? hz * 0.5f / sampleRate_ : hz * detuneRatio / sampleRate_;
        voice.inc1 = inc1 > 0.24f ? 0.24f : inc1;
        voice.inc2 = inc2 > 0.24f ? 0.24f : inc2;
    }
}

void Engine::startVoice(int slot, int pitch, int noteId, float velocity, uint64_t serial)
{
    Voice &voice = voices_[slot];
    voice.held = true;
    voice.pitch = pitch;
    voice.noteId = noteId;
    voice.serial = serial;
    voice.velocity = std::clamp(velocity, 0.f, 1.f);
    voice.panL = kPans[slot][0];
    voice.panR = kPans[slot][1];
    voice.env.reset();
    voice.env.gateOn();
    voice.phase1 = 0.11f + 0.13f * static_cast<float>(slot);
    voice.phase2 = 0.37f + 0.17f * static_cast<float>(slot);
    const float detuneRatio = std::exp2(kMaxDetuneCents * lastDetune_ / 1200.f);
    const float hz = lab::dsp::noteToHz(static_cast<float>(pitch));
    voice.inc1 = std::min(hz / detuneRatio / sampleRate_, 0.24f);
    voice.inc2 = std::min((lastWave_ == 5 ? hz * 0.5f : hz * detuneRatio) / sampleRate_, 0.24f);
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
            } else if (voice.held ? voice.serial < best.serial : voice.level() < best.level()) {
                chosen = i;
            }
        }
    }
    startVoice(chosen, pitch, noteId, velocity, ++serial_);
}

void Engine::noteOff(int pitch, int noteId)
{
    bool found = false;
    if (noteId != -1) {
        for (Voice &voice : voices_) {
            if (voice.held && voice.noteId == noteId) {
                voice.held = false;
                voice.env.gateOff();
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

        const float lfo = std::sin(lfoPhase_);
        float cutoffOctaves = lastCutoffOctaves_ + lastMovement_ * 1.65f * lfo;
        cutoffOctaves = std::clamp(cutoffOctaves, 5.3f, 14.1f);
        const float cutoffHz = std::clamp(std::exp2(cutoffOctaves), 40.f, 0.24f * sampleRate_);
        const lab::dsp::LadderCoefs ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, kLadderResonance);

        bool sounding = false;
        for (int i = 0; i < count; ++i) {
            float sumLeft = 0.f;
            float sumRight = 0.f;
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
                switch (lastWave_) {
                case 1:
                    osc1 = sawWave(voice.phase1, voice.inc1);
                    osc2 = pulseWave(voice.phase2, voice.inc2, 0.5f);
                    break;
                case 2:
                    osc1 = pulseWave(voice.phase1, voice.inc1, 0.42f);
                    osc2 = pulseWave(voice.phase2, voice.inc2, 0.58f);
                    break;
                case 3:
                    osc1 = triangleWave(voice.phase1);
                    osc2 = sawWave(voice.phase2, voice.inc2);
                    break;
                case 4:
                    osc1 = sineWave(voice.phase1);
                    osc2 = sineWave(voice.phase2);
                    break;
                case 5:
                    osc1 = sawWave(voice.phase1, voice.inc1);
                    osc2 = sineWave(voice.phase2);
                    break;
                case 6:
                    osc1 = sawWave(voice.phase1, voice.inc1);
                    osc2 = triangleWave(voice.phase2);
                    break;
                default:
                    osc1 = sawWave(voice.phase1, voice.inc1);
                    osc2 = sawWave(voice.phase2, voice.inc2);
                    break;
                }
                const float mixed = 0.5f * (osc1 + osc2);
                const float sample = mixed * env * voice.velocity * kVoiceGain;
                sumLeft += sample * voice.panL;
                sumRight += sample * voice.panR;
                sounding = true;
            }
            float filteredLeft = filterLeft_.process(sumLeft, ladder) * kLadderMakeup;
            float filteredRight = filterRight_.process(sumRight, ladder) * kLadderMakeup;

            chorusPhase_ += 2.f * lab::dsp::kPi * 0.23f / sampleRate_;
            if (chorusPhase_ >= 2.f * lab::dsp::kPi)
                chorusPhase_ -= 2.f * lab::dsp::kPi;
            const float base = kChorusBaseSeconds * sampleRate_;
            const float depth = kChorusDepthSeconds * sampleRate_;
            const float delayL = base + depth * (0.5f + 0.5f * std::sin(chorusPhase_));
            const float delayR = base + depth * (0.5f + 0.5f * std::sin(chorusPhase_ + 1.9f));
            const float wetL = chorusLeft_.read(delayL);
            const float wetR = chorusRight_.read(delayR);
            chorusLeft_.write(filteredLeft);
            chorusRight_.write(filteredRight);
            const float wet = lastChorus_ * 0.55f;
            const float dry = 1.f - lastChorus_ * 0.30f;
            float outL = filteredLeft * dry + wetL * wet;
            float outR = filteredRight * dry + wetR * wet;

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
        filterLeft_.reset();
        filterRight_.reset();
        return true;
    }
    return false;
}

} // namespace afterglow
