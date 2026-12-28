#include "SoulChordsEngine.h"

#include "SoulChordsData.h"

#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include <algorithm>
#include <cmath>

namespace soulchords {

namespace {

constexpr float kSmoothingSeconds = 0.025f;
constexpr float kVoiceGain = 0.27f;
constexpr float kOutputTrim = 0.72f;
constexpr float kLadderResonance = 0.32f;
constexpr float kLadderMakeup = 1.f + kLadderResonance;
constexpr float kTwoPi = 2.f * lab::dsp::kPi;
constexpr float kBaseNote = 48.f;   // C3
constexpr float kChorusBaseSeconds = 0.015f;
constexpr float kChorusDepthSeconds = 0.0026f;

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / kControlSamples;
    tailFrames_ = static_cast<int>(0.55f * sampleRate_);

    toneOctaves_.setTime(kSmoothingSeconds, controlRate_);
    chorus_.setTime(kSmoothingSeconds, controlRate_);
    const size_t chorusDelay = static_cast<size_t>(0.04f * sampleRate_);
    chorusLeft_.prepare(chorusDelay);
    chorusRight_.prepare(chorusDelay);

    for (Voice &voice : voices_)
        voice = Voice{};
    reset();
}

void Engine::reset()
{
    for (Voice &voice : voices_) {
        voice = Voice{};
        voice.env.reset();
    }
    filterLeft_.reset();
    filterRight_.reset();
    chorusLeft_.clear();
    chorusRight_.clear();
    chorusPhase_ = 0.f;
    idleFrames_ = 0;
    framesToControl_ = 0;
    sleeping_ = true;
    envelope_.decay = lab::dsp::Adsr::fallCoef(0.9f, sampleRate_);
    envelope_.sustain = 0.68f;
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
    envelope_.attack = lab::dsp::Adsr::attackCoef(settings.attackSeconds, sampleRate_);
    envelope_.release = lab::dsp::Adsr::fallCoef(settings.releaseSeconds, sampleRate_);
}

void Engine::updateControl(bool snap)
{
    const float toneTarget = std::log2(std::clamp(settings_.toneHz, 150.f, 14000.f));
    if (snap) {
        toneOctaves_.reset(toneTarget);
        chorus_.reset(settings_.chorus);
    }
    lastToneOctaves_ = toneOctaves_.next(toneTarget);
    lastChorus_ = chorus_.next(settings_.chorus);
}

int Engine::slotForPitch(int pitch) const
{
    int p = pitch;
    if (p >= 36 && p <= 51)
        p += 24;
    int slot = (p - 60) % 16;
    if (slot < 0)
        slot += 16;
    return slot;
}

int Engine::allocateVoice()
{
    for (int i = 0; i < kNumVoices; ++i) {
        if (!voices_[i].active())
            return i;
    }
    int chosen = 0;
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
    return chosen;
}

void Engine::releaseSlot(int slot)
{
    for (Voice &voice : voices_) {
        if (voice.triggerSlot != slot)
            continue;
        if (voice.pending) {
            voice.pending = false;
            voice.held = false;
            voice.env.reset();
        } else if (voice.held) {
            voice.held = false;
            voice.env.gateOff();
        }
    }
}

void Engine::startVoice(int slotIndex, int pitch, int triggerSlot, float velocity, int delaySamples,
                        uint64_t serial)
{
    Voice &voice = voices_[slotIndex];
    voice = Voice{};
    voice.held = true;
    voice.pending = delaySamples > 0;
    voice.delaySamples = delaySamples;
    voice.pitch = pitch;
    voice.triggerSlot = triggerSlot;
    voice.serial = serial;
    voice.velocity = std::clamp(velocity, 0.f, 1.f);
    voice.phase = 0.07f + 0.19f * static_cast<float>(slotIndex % 7);
    voice.inc = std::min(lab::dsp::noteToHz(static_cast<float>(pitch)) / sampleRate_, 0.24f);
    voice.env.reset();
    if (!voice.pending)
        voice.env.gateOn();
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

    const int triggerSlot = slotForPitch(pitch);
    releaseSlot(triggerSlot);

    const int bank = std::clamp(static_cast<int>(std::lround(settings_.bank)), 0, kNumBanks - 1);
    const int key = std::clamp(static_cast<int>(std::lround(settings_.key)), 0, 11);
    const int voicing = std::clamp(static_cast<int>(std::lround(settings_.voicing)), 0, 2);
    const Chord &chord = kChords[bank][triggerSlot];

    int notes[6] = {};
    int count = chord.count;
    if (count < 1)
        return;
    for (int i = 0; i < count; ++i)
        notes[i] = static_cast<int>(kBaseNote) + key + chord.note[i];

    if (voicing == 1 && count >= 3) {
        notes[count - 2] -= 12;
        std::sort(notes, notes + count);
    } else if (voicing == 2 && count >= 2) {
        notes[0] -= 12;
        notes[count - 1] += 12;
        std::sort(notes, notes + count);
    }

    const float strumSamples = std::max(0.f, settings_.strumSeconds) * sampleRate_;
    const float spread = 0.28f + 0.48f * lastChorus_;
    for (int i = 0; i < count; ++i) {
        const int delay = count > 1 ? static_cast<int>(std::lround(strumSamples * i / (count - 1))) : 0;
        const int slotIndex = allocateVoice();
        startVoice(slotIndex, notes[i], triggerSlot, velocity, delay, ++serial_);
        const float position = count > 1 ? (2.f * i / (count - 1) - 1.f) * spread : 0.f;
        const float angle = (position + 1.f) * 0.25f * lab::dsp::kPi;
        voices_[slotIndex].panL = std::cos(angle);
        voices_[slotIndex].panR = std::sin(angle);
    }
}

void Engine::noteOff(int pitch, int noteId)
{
    (void)noteId;
    releaseSlot(slotForPitch(pitch));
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
        const float cutoffHz = std::clamp(std::exp2(lastToneOctaves_), 150.f, 0.24f * sampleRate_);
        const lab::dsp::LadderCoefs ladder = lab::dsp::LadderCoefs::make(cutoffHz, sampleRate_, kLadderResonance);

        bool sounding = false;
        for (int i = 0; i < count; ++i) {
            float sumLeft = 0.f;
            float sumRight = 0.f;
            for (Voice &voice : voices_) {
                if (voice.pending) {
                    if (--voice.delaySamples > 0) {
                        sounding = true;
                        continue;
                    }
                    voice.pending = false;
                    if (voice.held)
                        voice.env.gateOn();
                    else
                        voice.env.reset();
                }
                if (!voice.active())
                    continue;
                const float amp = voice.env.next(envelope_);
                if (amp < 1e-4f && voice.env.releasing()) {
                    voice.env.reset();
                    voice.held = false;
                    continue;
                }
                voice.phase += voice.inc * kTwoPi;
                if (voice.phase >= kTwoPi)
                    voice.phase -= kTwoPi;
                const float body = std::sin(voice.phase) + 0.22f * std::sin(2.f * voice.phase + 0.6f);
                const float sample = body * amp * voice.velocity * kVoiceGain;
                sumLeft += sample * voice.panL;
                sumRight += sample * voice.panR;
                sounding = true;
            }

            float filteredLeft = filterLeft_.process(sumLeft, ladder) * kLadderMakeup;
            float filteredRight = filterRight_.process(sumRight, ladder) * kLadderMakeup;

            chorusPhase_ += kTwoPi * 0.31f / sampleRate_;
            if (chorusPhase_ >= kTwoPi)
                chorusPhase_ -= kTwoPi;
            const float base = kChorusBaseSeconds * sampleRate_;
            const float depth = kChorusDepthSeconds * sampleRate_;
            const float delayL = base + depth * (0.5f + 0.5f * std::sin(chorusPhase_));
            const float delayR = base + depth * (0.5f + 0.5f * std::sin(chorusPhase_ + 2.1f));
            const float wetL = chorusLeft_.read(delayL);
            const float wetR = chorusRight_.read(delayR);
            chorusLeft_.write(filteredLeft);
            chorusRight_.write(filteredRight);
            const float wet = lastChorus_ * 0.50f;
            const float dry = 1.f - lastChorus_ * 0.25f;
            float outL = filteredLeft * dry + wetL * wet;
            float outR = filteredRight * dry + wetR * wet;
            const float trim = kOutputTrim;
            left[i] = lab::dsp::softClip(outL * trim, 0.62f, 0.95f);
            right[i] = lab::dsp::softClip(outR * trim, 0.62f, 0.95f);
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

} // namespace soulchords
