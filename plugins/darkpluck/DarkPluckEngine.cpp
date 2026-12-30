#include "DarkPluckEngine.h"

#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include <algorithm>
#include <cmath>

namespace darkpluck {

namespace {

constexpr float kVoiceGain = 0.52f;
constexpr float kOutputTrim = 1.0f;
constexpr float kSmoothingSeconds = 0.02f;
constexpr float kLadderResonance = 0.55f;
constexpr float kLadderMakeup = 1.f + kLadderResonance;
constexpr float kTwoPi = 2.f * lab::dsp::kPi;

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / kControlSamples;
    tailFrames_ = static_cast<int>(0.35f * sampleRate_);

    for (lab::dsp::Smoother *smoother : {&toneOctaves_, &mod_, &drive_, &sub_, &width_, &level_, &subRoot_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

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
        voice.phase = voice.modPhase = voice.subPhase = 0.f;
        voice.inc = 0.f;
    }
    filterLeft_.reset();
    filterRight_.reset();
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
    envelope_.decay = lab::dsp::Adsr::fallCoef(0.35f, sampleRate_);
    envelope_.sustain = 0.f;
    envelope_.release = lab::dsp::Adsr::fallCoef(0.18f, sampleRate_);
    lastSubRoot_ = std::clamp(settings_.subRoot, -24.f, 24.f);
    lastSubRatio_ = std::exp2(lastSubRoot_ / 12.f);
    subRoot_.reset(lastSubRoot_);
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
    envelope_.attack = lab::dsp::Adsr::attackCoef(settings.attackSeconds, sampleRate_);
    envelope_.decay = lab::dsp::Adsr::fallCoef(settings.decaySeconds, sampleRate_);
}

void Engine::updateControl(bool snap)
{
    const float toneTarget = std::log2(std::clamp(settings_.toneHz, 100.f, 16000.f));
    if (snap) {
        toneOctaves_.reset(toneTarget);
        mod_.reset(settings_.mod);
        drive_.reset(settings_.drive);
        sub_.reset(settings_.sub);
        width_.reset(settings_.width);
        level_.reset(settings_.level);
        subRoot_.reset(std::clamp(settings_.subRoot, -24.f, 24.f));
    }
    lastToneOctaves_ = toneOctaves_.next(toneTarget);
    lastMod_ = mod_.next(settings_.mod);
    lastDrive_ = drive_.next(settings_.drive);
    lastSub_ = sub_.next(settings_.sub);
    lastWidth_ = width_.next(settings_.width);
    lastLevel_ = level_.next(settings_.level);
    lastSubRoot_ = subRoot_.next(std::clamp(settings_.subRoot, -24.f, 24.f));
    lastSubRatio_ = std::exp2(lastSubRoot_ / 12.f);

    for (int i = 0; i < kNumVoices; ++i) {
        Voice &voice = voices_[i];
        const float side = (i & 1) ? 1.f : -1.f;
        const float pos = side * lastWidth_ * 0.72f;
        const float angle = (pos + 1.f) * 0.25f * lab::dsp::kPi;
        voice.panL = std::cos(angle);
        voice.panR = std::sin(angle);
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
    voice.phase = 0.13f + 0.07f * static_cast<float>(slot);
    voice.modPhase = 0.29f + 0.11f * static_cast<float>(slot);
    voice.subPhase = 0.41f + 0.05f * static_cast<float>(slot);
    voice.inc = std::min(lab::dsp::noteToHz(static_cast<float>(pitch)) / sampleRate_, 0.24f);
    const float side = (slot & 1) ? 1.f : -1.f;
    const float pos = side * lastWidth_ * 0.72f;
    const float angle = (pos + 1.f) * 0.25f * lab::dsp::kPi;
    voice.panL = std::cos(angle);
    voice.panR = std::sin(angle);
    voice.env.reset();
    voice.env.gateOn();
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
        const float cutoffHz = std::clamp(std::exp2(lastToneOctaves_), 100.f, 0.24f * sampleRate_);
        const lab::dsp::LadderCoefs ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, kLadderResonance);

        bool sounding = false;
        for (int i = 0; i < count; ++i) {
            float sumLeft = 0.f;
            float sumRight = 0.f;
            for (Voice &voice : voices_) {
                if (!voice.active())
                    continue;
                const float amp = voice.env.next(envelope_);
                if (amp < 1e-4f) {
                    voice.env.reset();
                    voice.held = false;
                    continue;
                }
                voice.phase += voice.inc;
                if (voice.phase >= kTwoPi)
                    voice.phase -= kTwoPi;
                voice.modPhase += voice.inc * 2.f;
                if (voice.modPhase >= kTwoPi)
                    voice.modPhase -= kTwoPi;
                voice.subPhase += voice.inc * 0.5f * lastSubRatio_;
                if (voice.subPhase >= kTwoPi)
                    voice.subPhase -= kTwoPi;

                const float index = lastMod_ * 5.2f * amp;
                const float fm = std::sin(voice.phase + index * std::sin(voice.modPhase));
                const float sub = lastSub_ > 0.001f ? std::sin(voice.subPhase) * lastSub_ * 0.8f : 0.f;
                const float sample = (fm + sub) * amp * voice.velocity * kVoiceGain;
                sumLeft += sample * voice.panL;
                sumRight += sample * voice.panR;
                sounding = true;
            }
            const float drive = 1.f + 5.f * lastDrive_;
            const float driveComp = 1.f / (1.f + 1.6f * lastDrive_);
            float preLeft = lab::dsp::tanhPade(sumLeft * drive) * driveComp;
            float preRight = lab::dsp::tanhPade(sumRight * drive) * driveComp;
            float filteredLeft = filterLeft_.process(preLeft, ladder) * kLadderMakeup;
            float filteredRight = filterRight_.process(preRight, ladder) * kLadderMakeup;
            const float trim = lastLevel_ * kOutputTrim;
            left[i] = lab::dsp::softClip(filteredLeft * trim, 0.62f, 0.95f);
            right[i] = lab::dsp::softClip(filteredRight * trim, 0.62f, 0.95f);
        }

        idleFrames_ = sounding ? 0 : idleFrames_ + count;
        left += count;
        right += count;
        frames -= count;
        framesToControl_ -= count;
    }

    if (idleFrames_ > tailFrames_) {
        sleeping_ = true;
        filterLeft_.reset();
        filterRight_.reset();
        return true;
    }
    return false;
}

} // namespace darkpluck
