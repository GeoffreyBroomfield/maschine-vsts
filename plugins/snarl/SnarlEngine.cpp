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
constexpr float kNoiseGain = 0.55f;

constexpr float kGlueLowThreshold[3] = {0.03f, 0.015f, 0.008f};
constexpr float kGlueHighThreshold[3] = {0.35f, 0.25f, 0.18f};

struct ChordShape
{
    int count;
    int intervals[4];
};

constexpr ChordShape kChordShapes[8] = {
    {1, {0, 0, 0, 0}},
    {2, {0, 12, 0, 0}},
    {2, {0, 7, 0, 0}},
    {3, {0, 4, 7, 0}},
    {3, {0, 3, 7, 0}},
    {3, {0, 2, 7, 0}},
    {4, {0, 3, 7, 10}},
    {4, {0, 4, 7, 11}},
};

constexpr float kPanSpread[kNumVoices] = {0.f, 0.65f, -0.65f, 0.35f, -0.35f, 0.85f, -0.85f, 0.f};

float foldSample(float x)
{
    while (x > 1.f)
        x = 2.f - x;
    while (x < -1.f)
        x = -2.f - x;
    return x;
}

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

float fract(float x) { return x - std::floor(x); }

float warpPhase(int mode, float amount, float phase)
{
    const float a = std::clamp(amount, 0.f, 1.f);
    const float p = fract(phase);
    if (a <= 0.f || mode <= 0)
        return p;
    switch (mode) {
    case 1: return fract(p * (1.f + 7.f * a)); // Sync
    case 2: return std::pow(p, 1.f + 3.f * a); // Bend+
    case 3: return 1.f - std::pow(1.f - p, 1.f + 3.f * a); // Bend-
    case 4: return p + ((1.f - std::fabs(2.f * p - 1.f)) - p) * a; // Mirror
    case 5: return p + (std::floor(p * 8.f) / 8.f - p) * a; // Quantize
    case 6: return fract(p + a * 0.30f * std::sin(kTwoPi * 2.f * p)); // FM
    case 7: return p; // AM applies gain only
    case 8: return p + (fract(p * 4.f) - p) * a; // 4 Saw
    case 9: return p + ((1.f - std::fabs(2.f * p - 1.f)) - p) * a; // Peak
    default: return p;
    }
}

float warpGain(int mode, float amount, float phase)
{
    if (mode != 7 || amount <= 0.f)
        return 1.f;
    const float a = std::clamp(amount, 0.f, 1.f);
    const float p = fract(phase);
    return (1.f - a) + a * std::sin(kTwoPi * 2.f * p);
}

float warpHarmonicFactor(int mode, float amount)
{
    const float a = std::clamp(amount, 0.f, 1.f);
    switch (mode) {
    case 1: return 1.f + 7.f * a;
    case 4: case 9: return 1.f + a;
    case 5: return 1.f + 2.f * a;
    case 6: case 8: return 1.f + 3.f * a;
    case 7: return 1.f + 2.f * a;
    default: return 1.f;
    }
}

float subShapeValue(int shape, float phase)
{
    const float p = fract(phase);
    switch (shape) {
    case 1: return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
    case 2: return p < 0.5f ? 0.8f : -0.8f;
    case 3: return 2.f * p - 1.f;
    default: return std::sin(kTwoPi * p);
    }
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

float Engine::noiseSample(Voice &voice, int channel, int type, float coef)
{
    uint32_t &state = voice.noiseState[channel];
    state = state * 1664525u + 1013904223u;
    const float white = static_cast<float>((state >> 8) & 0x00FFFFFFu) / 8388607.5f - 1.f;
    float value = white;
    switch (type) {
    case 1: { // pink
        float *p = voice.noisePink[channel];
        p[0] = 0.99765f * p[0] + white * 0.0990460f;
        p[1] = 0.96300f * p[1] + white * 0.2965164f;
        p[2] = 0.57000f * p[2] + white * 1.0526913f;
        value = (p[0] + p[1] + p[2] + white * 0.1848f) * 0.25f;
        break;
    }
    case 2: { // brown
        float &b = voice.noiseBrown[channel];
        b = std::clamp(b + white * 0.05f, -1.f, 1.f) * 0.996f;
        value = b;
        break;
    }
    case 3: { // blue
        const float diff = (white - voice.noiseLast[channel]) * 0.5f;
        voice.noiseLast[channel] = white;
        value = diff;
        break;
    }
    case 4: { // crush
        voice.noiseClock[channel] += 1u;
        if ((voice.noiseClock[channel] & 31u) == 0u)
            voice.noiseCrush[channel] = std::floor(white * 6.f) / 6.f;
        value = voice.noiseCrush[channel];
        break;
    }
    default: break;
    }
    float &lp = voice.noiseLp[channel];
    lp += coef * (value - lp);
    return lp;
}

void Engine::Biquad::setPeaking(float hz, float q, float gainDb, float sampleRate)
{
    if (std::fabs(gainDb) < 0.01f) {
        b0 = 1.f;
        b1 = b2 = a1 = a2 = 0.f;
        return;
    }
    const float a = std::pow(10.f, gainDb / 40.f);
    const float w0 = 2.f * static_cast<float>(lab::dsp::kPi) * hz / sampleRate;
    const float alpha = std::sin(w0) / (2.f * q);
    const float a0 = 1.f + alpha / a;
    b0 = (1.f + alpha * a) / a0;
    b1 = (-2.f * std::cos(w0)) / a0;
    b2 = (1.f - alpha * a) / a0;
    a1 = b1;
    a2 = (1.f - alpha / a) / a0;
}

float Engine::Biquad::process(float x)
{
    const float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

void Engine::GlueState::prepare(float sampleRate)
{
    lpLowL.setCutoff(120.f, sampleRate);
    lpLowR.setCutoff(120.f, sampleRate);
    lpMidL.setCutoff(2500.f, sampleRate);
    lpMidR.setCutoff(2500.f, sampleRate);
    for (lab::dsp::EnvelopeFollower &follower : env)
        follower.setTimes(0.003f, 0.08f, sampleRate);
    reset();
}

void Engine::GlueState::reset()
{
    lpLowL.reset();
    lpLowR.reset();
    lpMidL.reset();
    lpMidR.reset();
    for (lab::dsp::EnvelopeFollower &follower : env)
        follower.reset();
}

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / static_cast<float>(kControlSamples);
    tailFrames_ = static_cast<int>(0.5f * sampleRate_);
    tables_ = &wavetables();

    for (lab::dsp::Smoother *smoother : {&morph_, &cutoffOctaves_, &resonance_, &drive_, &unison_, &sub_, &level_,
                                         &lfoDepth_, &filterEg_, &glue_, &presence_, &chorus_, &subRoot_,
                                         &warpAmount_, &noise_, &noiseWidth_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

    glueState_.prepare(sampleRate_);
    const size_t maxChorusDelay = static_cast<size_t>(sampleRate_ * 0.06f) + 8;
    chorusDelayL_.prepare(maxChorusDelay);
    chorusDelayR_.prepare(maxChorusDelay);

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
    lastShape_ = static_cast<float>(std::clamp(static_cast<int>(std::lround(settings_.shape)), 0, 2));
    lastGlue_ = std::clamp(settings_.glue, 0.f, 1.f);
    lastPresence_ = std::clamp(settings_.presence, 0.f, 1.f);
    lastChorus_ = std::clamp(settings_.chorus, 0.f, 1.f);
    glue_.reset(lastGlue_);
    presence_.reset(lastPresence_);
    chorus_.reset(lastChorus_);
    lastPresenceGainDb_ = -100.f;
    lastSubRoot_ = std::clamp(settings_.subRoot, -24.f, 24.f);
    lastSubRatio_ = std::exp2(lastSubRoot_ / 12.f);
    subRoot_.reset(lastSubRoot_);
    lastWarp_ = std::clamp(static_cast<float>(std::lround(settings_.warp)), 0.f, 9.f);
    lastWarpAmount_ = std::clamp(settings_.warpAmount, 0.f, 1.f);
    lastWarpFactor_ = warpHarmonicFactor(static_cast<int>(lastWarp_), lastWarpAmount_);
    warpAmount_.reset(lastWarpAmount_);
    lastSubShape_ = std::clamp(static_cast<float>(std::lround(settings_.subShape)), 0.f, 3.f);
    lastNoiseType_ = std::clamp(static_cast<float>(std::lround(settings_.noiseType)), 0.f, 4.f);
    lastNoise_ = std::clamp(settings_.noiseLevel, 0.f, 1.f);
    lastNoisePitch_ = std::clamp(settings_.noisePitch, 100.f, 16000.f);
    lastNoiseCoef_ = std::clamp(1.f - std::exp(-kTwoPi * lastNoisePitch_ / sampleRate_), 0.005f, 1.f);
    lastNoiseWidth_ = std::clamp(settings_.noiseWidth, 0.f, 1.f);
    noise_.reset(lastNoise_);
    noiseWidth_.reset(lastNoiseWidth_);
    lastOscRatio_ = std::exp2(std::clamp(settings_.oscOct, -2.f, 2.f)
                              + std::clamp(settings_.oscFine, -100.f, 100.f) / 1200.f);
    chorusPhase_ = 0.f;
    presenceL_.reset();
    presenceR_.reset();
    glueState_.reset();
    chorusDelayL_.clear();
    chorusDelayR_.clear();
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
    if (lastShape_ == 1.f) {
        driveGain_ = 1.f + 5.f * lastDrive_;
        driveComp_ = 1.f / (1.f + 2.6f * lastDrive_);
    } else if (lastShape_ == 2.f) {
        driveGain_ = 1.f + 10.f * lastDrive_;
        driveComp_ = 1.f / (1.f + 2.0f * lastDrive_);
    } else {
        driveGain_ = 1.f + 7.f * lastDrive_;
        driveComp_ = 1.f / (1.f + 2.2f * lastDrive_);
    }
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
    for (int channel = 0; channel < 2; ++channel) {
        voice.noiseState[channel] = 0x9e3779b9u
            ^ (static_cast<uint32_t>(slot + 1) * 0x85ebca6bu)
            ^ (static_cast<uint32_t>(serial) * 0xc2b2ae35u)
            ^ (channel ? 0xa5a5a5a5u : 0u);
        voice.noiseClock[channel] = static_cast<uint32_t>(slot * 131 + channel * 17);
    }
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

int Engine::chooseVoice()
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
        } else if (voice.held ? voice.serial < best.serial : voice.env.level() < best.env.level()) {
            chosen = i;
        }
    }
    return chosen;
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
    const int chord = std::clamp(static_cast<int>(std::lround(settings_.chord)), 0, 7);
    const ChordShape &shape = kChordShapes[chord];
    for (int note = 0; note < shape.count; ++note) {
        const int slot = chooseVoice();
        startVoice(slot, pitch + shape.intervals[note], noteId, velocity, ++serial_);
        voices_[slot].rootPitch = pitch;
    }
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
    if (noteId == -1) {
        bool released = false;
        for (Voice &voice : voices_) {
            if (voice.held && (voice.rootPitch == pitch || (voice.rootPitch < 0 && voice.pitch == pitch))) {
                voice.held = false;
                voice.env.gateOff();
                voice.filterEnv.gateOff();
                released = true;
            }
        }
        if (released)
            return;
    }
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
    const float glueTarget = std::clamp(settings_.glue, 0.f, 1.f);
    const float presenceTarget = std::clamp(settings_.presence, 0.f, 1.f);
    const float chorusTarget = std::clamp(settings_.chorus, 0.f, 1.f);
    const float subRootTarget = std::clamp(settings_.subRoot, -24.f, 24.f);
    const float warpAmountTarget = std::clamp(settings_.warpAmount, 0.f, 1.f);
    const float noiseTarget = std::clamp(settings_.noiseLevel, 0.f, 1.f);
    const float noiseWidthTarget = std::clamp(settings_.noiseWidth, 0.f, 1.f);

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
        glue_.reset(glueTarget);
        presence_.reset(presenceTarget);
        chorus_.reset(chorusTarget);
        subRoot_.reset(subRootTarget);
        warpAmount_.reset(warpAmountTarget);
        noise_.reset(noiseTarget);
        noiseWidth_.reset(noiseWidthTarget);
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
    lastGlue_ = glue_.next(glueTarget);
    lastPresence_ = presence_.next(presenceTarget);
    lastChorus_ = chorus_.next(chorusTarget);
    lastSubRoot_ = subRoot_.next(subRootTarget);
    lastSubRatio_ = std::exp2(lastSubRoot_ / 12.f);
    lastWarpAmount_ = warpAmount_.next(warpAmountTarget);
    lastNoise_ = noise_.next(noiseTarget);
    lastNoiseWidth_ = noiseWidth_.next(noiseWidthTarget);
    lastWarp_ = std::clamp(static_cast<float>(std::lround(settings_.warp)), 0.f, 9.f);
    lastWarpFactor_ = warpHarmonicFactor(static_cast<int>(lastWarp_), lastWarpAmount_);
    lastSubShape_ = std::clamp(static_cast<float>(std::lround(settings_.subShape)), 0.f, 3.f);
    lastNoiseType_ = std::clamp(static_cast<float>(std::lround(settings_.noiseType)), 0.f, 4.f);
    lastNoisePitch_ = std::clamp(settings_.noisePitch, 100.f, 16000.f);
    lastNoiseCoef_ = std::clamp(1.f - std::exp(-kTwoPi * lastNoisePitch_ / sampleRate_), 0.005f, 1.f);
    lastOscRatio_ = std::exp2(std::clamp(settings_.oscOct, -2.f, 2.f)
                              + std::clamp(settings_.oscFine, -100.f, 100.f) / 1200.f);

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

    lastShape_ = static_cast<float>(std::clamp(static_cast<int>(std::lround(settings_.shape)), 0, 2));
    driveActive_ = lastDrive_ > 0.001f;
    if (lastShape_ == 1.f) {
        driveGain_ = 1.f + 5.f * lastDrive_;
        driveComp_ = 1.f / (1.f + 2.6f * lastDrive_);
    } else if (lastShape_ == 2.f) {
        driveGain_ = 1.f + 10.f * lastDrive_;
        driveComp_ = 1.f / (1.f + 2.0f * lastDrive_);
    } else {
        driveGain_ = 1.f + 7.f * lastDrive_;
        driveComp_ = 1.f / (1.f + 2.2f * lastDrive_);
    }
    const float presenceGainDb = lastPresence_ * 10.f;
    if (std::fabs(presenceGainDb - lastPresenceGainDb_) > 0.05f) {
        presenceL_.setPeaking(2400.f, 1.2f, presenceGainDb, sampleRate_);
        presenceR_.setPeaking(2400.f, 1.2f, presenceGainDb, sampleRate_);
        lastPresenceGainDb_ = presenceGainDb;
    }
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

        const float oscInc = std::min(voice.baseInc * lastOscRatio_, 0.45f);
        voice.inc[0] = oscInc;
        voice.inc[1] = std::min(oscInc * std::exp2(-cents / 1200.f), 0.45f);
        voice.inc[2] = std::min(oscInc * std::exp2(cents / 1200.f), 0.45f);
        voice.mip = mipForIncrement(std::min(oscInc * lastWarpFactor_, 0.45f));

        const float pos = kPanSpread[slot] * lastUnison_;
        const float angle = (pos + 1.f) * 0.25f * lab::dsp::kPi;
        voice.panL = std::cos(angle);
        voice.panR = std::sin(angle);
    }
}

void Engine::applyGlue(float &left, float &right)
{
    const float glue = lastGlue_;
    const float lowL = glueState_.lpLowL.lowpass(left);
    const float lowR = glueState_.lpLowR.lowpass(right);
    const float midLpL = glueState_.lpMidL.lowpass(left);
    const float midLpR = glueState_.lpMidR.lowpass(right);
    const float midL = midLpL - lowL;
    const float midR = midLpR - lowR;
    const float highL = left - midLpL;
    const float highR = right - midLpR;

    const float bandsL[3] = {lowL, midL, highL};
    const float bandsR[3] = {lowR, midR, highR};
    float wetL = 0.f;
    float wetR = 0.f;
    for (int band = 0; band < 3; ++band) {
        const float level = std::max(std::fabs(bandsL[band]), std::fabs(bandsR[band]));
        const float envelope = glueState_.env[band].next(level);
        float gain = 1.f;
        if (envelope < kGlueLowThreshold[band]) {
            const float ratio = kGlueLowThreshold[band] / std::max(envelope, 1e-4f);
            gain = 1.f + glue * 0.8f * (ratio - 1.f);
        } else if (envelope > kGlueHighThreshold[band]) {
            const float ratio = envelope / kGlueHighThreshold[band];
            gain = 1.f / (1.f + glue * 0.8f * (ratio - 1.f));
        }
        gain = std::clamp(gain, 0.25f, 3.5f);
        wetL += bandsL[band] * gain;
        wetR += bandsR[band] * gain;
    }
    left += (wetL - left) * glue;
    right += (wetR - right) * glue;
}

void Engine::applyChorus(float &left, float &right)
{
    chorusPhase_ += 0.35f / sampleRate_;
    if (chorusPhase_ >= 1.f)
        chorusPhase_ -= 1.f;
    const float base = 0.011f * sampleRate_;
    const float depth = 0.003f * sampleRate_;
    const float modL = std::sin(kTwoPi * chorusPhase_);
    const float modR = std::sin(kTwoPi * (chorusPhase_ + 0.25f));
    const float delayL = std::clamp(base + depth * (0.5f + 0.5f * modL), 2.f, 0.059f * sampleRate_);
    const float delayR = std::clamp(base + depth * (0.5f + 0.5f * modR), 2.f, 0.059f * sampleRate_);
    const float wetL = chorusDelayL_.read(delayL);
    const float wetR = chorusDelayR_.read(delayR);
    chorusDelayL_.write(left);
    chorusDelayR_.write(right);
    const float mix = 0.5f * lastChorus_;
    left += (wetL - left) * mix;
    right += (wetR - right) * mix;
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

                const int warpMode = static_cast<int>(lastWarp_);
                auto readOsc = [&](float phase) {
                    const float warped = warpPhase(warpMode, lastWarpAmount_, phase);
                    const float sample =
                        tableRead(*tables_, lastWave_, frame0, frame1, frameBlend, voice.mip, warped);
                    return sample * warpGain(warpMode, lastWarpAmount_, phase);
                };
                float osc = readOsc(voice.phase[0]);
                if (lastSideGain_ > 0.001f) {
                    const float side1 = readOsc(voice.phase[1]);
                    const float side2 = readOsc(voice.phase[2]);
                    osc = (osc + lastSideGain_ * (side1 + side2)) * lastOscNorm_;
                }

                const float wet = voice.filter.process(osc * kFilterInputGain, voice.ladder) * voice.ladderMakeup;
                const float dry = osc * voice.openGain;
                float filtered = wet + (dry - wet) * voice.openMix;
                if (driveActive_) {
                    const float driven = filtered * driveGain_;
                    if (lastShape_ == 1.f)
                        filtered = foldSample(driven) * driveComp_;
                    else if (lastShape_ == 2.f)
                        filtered = std::clamp(driven, -1.f, 1.f) * driveComp_;
                    else
                        filtered = lab::dsp::tanhPade(driven) * driveComp_;
                }

                voice.subPhase += voice.baseInc * 0.5f * lastSubRatio_;
                if (voice.subPhase >= 1.f)
                    voice.subPhase -= 1.f;
                filtered += subShapeValue(static_cast<int>(lastSubShape_), voice.subPhase) * lastSub_ * kSubGain;

                float noiseL = 0.f;
                float noiseR = 0.f;
                if (lastNoise_ > 0.001f) {
                    const int noiseType = static_cast<int>(lastNoiseType_);
                    const float n0 = noiseSample(voice, 0, noiseType, lastNoiseCoef_);
                    const float n1 = noiseSample(voice, 1, noiseType, lastNoiseCoef_);
                    const float mid = 0.5f * (n0 + n1);
                    noiseL = (mid + (n0 - mid) * lastNoiseWidth_) * lastNoise_ * kNoiseGain;
                    noiseR = (mid + (n1 - mid) * lastNoiseWidth_) * lastNoise_ * kNoiseGain;
                }

                const float voiceAmp = amp * voice.velocity * kVoiceGain;
                sumLeft += (filtered * voiceAmp + noiseL * voiceAmp) * voice.panL;
                sumRight += (filtered * voiceAmp + noiseR * voiceAmp) * voice.panR;
                sounding = true;
            }

            const float trim = lastLevel_ * kOutputTrim;
            float outLeft = sumLeft * trim;
            float outRight = sumRight * trim;
            if (lastGlue_ > 0.001f)
                applyGlue(outLeft, outRight);
            if (lastPresence_ > 0.001f) {
                outLeft = presenceL_.process(outLeft);
                outRight = presenceR_.process(outRight);
            }
            if (lastChorus_ > 0.001f)
                applyChorus(outLeft, outRight);
            left[i] = lab::dsp::softClip(outLeft, 0.62f, 0.95f);
            right[i] = lab::dsp::softClip(outRight, 0.62f, 0.95f);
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
