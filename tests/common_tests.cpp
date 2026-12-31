// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH

// Tests of the common code. No test framework: each CHECK that fails prints its line, and the
// exit status is the number of failures.

#include "AfterglowEngine.h"
#include "AfterglowWaves.h"
#include "DarkPluckEngine.h"
#include "LowEndEngine.h"
#include "SnarlEngine.h"
#include "SnarlPlugin.h"
#include "SnarlPresets.h"
#include "SnarlRates.h"
#include "SnarlWavetable.h"

#include "dsp/Allpass.h"
#include "dsp/DelayLine.h"
#include "dsp/Envelope.h"
#include "dsp/EnvelopeFollower.h"
#include "dsp/Halfband.h"
#include "dsp/LadderFilter.h"
#include "dsp/Random.h"
#include "dsp/Saw.h"
#include "dsp/SlowRandom.h"
#include "vst/ParamTable.h"
#include "vst/State.h"

#include "pluginterfaces/base/fstrdefs.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/common/memorystream.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace {

int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace lab;

std::string format(const vst::ParamSpec &spec, double plain)
{
    char text[32];
    vst::formatValue(spec, vst::toNormalized(spec, plain), text, sizeof(text));
    return text;
}

void testParamTable()
{
    using vst::Display;
    using vst::Scale;
    const vst::ParamSpec percent = {STR16("P"), STR16("P"), STR16("%"), Scale::Linear, Display::Percent, 0, 1, 0.5};
    const vst::ParamSpec hertz = {STR16("F"), STR16("F"), STR16(""), Scale::Exponential, Display::Frequency,
                                  20, 20000, 1000};
    const vst::ParamSpec lfo = {STR16("L"), STR16("L"), STR16(""), Scale::Exponential, Display::Frequency,
                                0.05, 4, 0.12};
    const vst::ParamSpec time = {STR16("T"), STR16("T"), STR16(""), Scale::Exponential, Display::Time, 0.001, 5, 0.1};
    const vst::ParamSpec gain = {STR16("G"), STR16("G"), STR16("dB"), Scale::Squared, Display::Decibels, 0, 1, 0.5};

    CHECK(format(percent, 0.35) == "35 %");
    CHECK(format(hertz, 250) == "250 Hz");
    CHECK(format(hertz, 1200) == "1.2 kHz");
    CHECK(format(lfo, 0.12) == "0.12 Hz");
    CHECK(format(lfo, 4.0) == "4.00 Hz");
    // The boundary between the two units must not print "1000 Hz".
    CHECK(format(hertz, 999.7) == "1.0 kHz");
    const vst::ParamSpec millis = {STR16("M"), STR16("M"), STR16("ms"), Scale::Exponential, Display::Milliseconds,
                                   20, 2000, 320};
    CHECK(format(millis, 320) == "320 ms");
    CHECK(format(millis, 2000) == "2000 ms");
    CHECK(format(time, 0.0012) == "1.2 ms");
    CHECK(format(time, 0.012) == "12 ms");
    CHECK(format(time, 0.9996) == "1.00 s");
    CHECK(format(time, 1.2) == "1.20 s");
    CHECK(format(gain, 0.5) == "-6.0 dB");
    CHECK(format(gain, 0.0) == "-inf dB");
    CHECK(std::isfinite(vst::toNormalized(percent, std::numeric_limits<double>::quiet_NaN())));
    CHECK(vst::toPlain(percent, std::numeric_limits<double>::quiet_NaN()) == 0.0);

    double v = 0;
    static const char *const choices[] = {"Close", "Drop 2", "Open"};
    const vst::ParamSpec number = {STR16("N"), STR16("N"), STR16(""), Scale::Linear, Display::Number, 0, 4, 2};
    const vst::ParamSpec note = {STR16("K"), STR16("K"), STR16(""), Scale::Linear, Display::Note, 0, 11, 0};
    const vst::ParamSpec choice = {STR16("V"), STR16("V"), STR16(""), Scale::Linear, Display::Choice,
                                   0, 2, 0, choices, 3};
    CHECK(format(number, 3) == "3");
    CHECK(format(note, 1) == "C#");
    CHECK(format(note, 11) == "B");
    CHECK(format(choice, 1) == "Drop 2");
    CHECK(vst::parseValue(note, "F#", v) && std::fabs(vst::toPlain(note, v) - 6) < 1e-9);
    CHECK(vst::parseValue(choice, "Open", v) && std::fabs(vst::toPlain(choice, v) - 2) < 1e-9);
    CHECK(vst::parseValue(choice, "1", v) && std::fabs(vst::toPlain(choice, v) - 1) < 1e-9);

    // Each scale must invert exactly, or a state would change a little on each save.
    for (const vst::ParamSpec *spec : {&percent, &hertz, &time, &gain})
        for (double v = 0.0; v <= 1.0; v += 0.125)
            CHECK(std::fabs(vst::toNormalized(*spec, vst::toPlain(*spec, v)) - v) < 1e-12);

    CHECK(vst::parseValue(hertz, "1.2 kHz", v) && std::fabs(vst::toPlain(hertz, v) - 1200) < 1e-6);
    CHECK(vst::parseValue(hertz, "350", v) && std::fabs(vst::toPlain(hertz, v) - 350) < 1e-6);
    CHECK(vst::parseValue(time, "12ms", v) && std::fabs(vst::toPlain(time, v) - 0.012) < 1e-9);
    CHECK(vst::parseValue(time, "1.5 s", v) && std::fabs(vst::toPlain(time, v) - 1.5) < 1e-9);
    CHECK(vst::parseValue(gain, "-inf dB", v) && v == 0.0);
    CHECK(vst::parseValue(percent, "35 %", v) && std::fabs(v - 0.35) < 1e-12);
    CHECK(!vst::parseValue(percent, "loud", v));

    const vst::ParamSpec octaves = {STR16("O"), STR16("O"), STR16("oct"), Scale::Linear, Display::Number,
                                    -2, 2, 0, nullptr, 0, 1.0};
    CHECK(vst::toPlain(octaves, 0.3) == -1.0);
    CHECK(vst::toNormalized(octaves, 0.6) == 0.75);
    CHECK(std::fabs(vst::toNormalized(octaves, vst::toPlain(octaves, 0.3)) - 0.25) < 1e-12);
}

void testState()
{
    using Steinberg::MemoryStream;
    constexpr uint32_t magic = vst::stateMagic('T', 'E', 'S', 'T');
    const double written[3] = {0.25, 0.5, 1.0};

    MemoryStream stream;
    CHECK(vst::writeState(&stream, magic, 3, written));
    CHECK(stream.getSize() == 12 + 3 * 12);
    CHECK(memcmp(stream.getData(), "TEST", 4) == 0);

    uint32_t version = 0;
    double values[3] = {};
    stream.seek(0, Steinberg::IBStream::kIBSeekSet, nullptr);
    CHECK(vst::readState(&stream, magic, version, values));
    CHECK(version == 3 && values[0] == 0.25 && values[1] == 0.5 && values[2] == 1.0);

    // A reader with fewer parameters skips the IDs it does not know. A reader with more keeps
    // its defaults for the IDs that the state does not have.
    double fewer[2] = {};
    stream.seek(0, Steinberg::IBStream::kIBSeekSet, nullptr);
    CHECK(vst::readState(&stream, magic, version, fewer) && fewer[1] == 0.5);
    double more[4] = {0.1, 0.1, 0.1, 0.1};
    stream.seek(0, Steinberg::IBStream::kIBSeekSet, nullptr);
    CHECK(vst::readState(&stream, magic, version, more) && more[2] == 1.0 && more[3] == 0.1);

    stream.seek(0, Steinberg::IBStream::kIBSeekSet, nullptr);
    CHECK(!vst::readState(&stream, vst::stateMagic('O', 'T', 'H', 'R'), version, values));

    MemoryStream truncated(stream.getData(), 30);
    CHECK(!vst::readState(&truncated, magic, version, values));
    MemoryStream empty;
    CHECK(!vst::readState(&empty, magic, version, values));
}

void testSaw()
{
    dsp::Saw saw;
    saw.reset(0.f);
    double sum = 0, peak = 0;
    const int count = 96000;
    for (int i = 0; i < count; ++i) {
        const float y = saw.next(1000.37f / 96000.f);
        sum += y;
        peak = std::max(peak, static_cast<double>(std::fabs(y)));
    }
    CHECK(std::fabs(sum / count) < 1e-3);
    CHECK(peak > 0.9 && peak < 1.1);
}

void testLadder()
{
    // The worst case for stability: the highest cutoff, the feedback past self-oscillation, and
    // an input far above the level a plug-in sends.
    dsp::LadderFilter<float> filter;
    dsp::Random random;
    const dsp::LadderCoefs harsh = dsp::LadderCoefs::make(20000.f, 88200.f, 4.5f);
    float peak = 0;
    for (int i = 0; i < 200000; ++i)
        peak = std::max(peak, std::fabs(filter.process(10.f * random.bipolar(), harsh)));
    CHECK(std::isfinite(peak) && peak < 2.f);

    // The passband gain is 1 / (1 + k), for a signal small enough to stay linear.
    filter.reset();
    const dsp::LadderCoefs coefs = dsp::LadderCoefs::make(1000.f, 96000.f, 2.f);
    float y = 0;
    for (int i = 0; i < 96000; ++i)
        y = filter.process(0.01f, coefs);
    CHECK(std::fabs(y - 0.01f / 3.f) < 1e-5f);

    // The Float4 filter is four float filters.
    dsp::LadderFilter<dsp::Float4> wide;
    filter.reset();
    random = dsp::Random();
    bool same = true;
    for (int i = 0; i < 1000; ++i) {
        const float x = random.bipolar();
        const dsp::Float4 out = wide.process(dsp::Float4{x, -x, 0.f, 0.f}, coefs);
        const float expected = filter.process(x, coefs);
        same = same && std::fabs(out[0] - expected) < 1e-6f && std::fabs(out[1] + expected) < 1e-6f && out[2] == 0.f;
    }
    CHECK(same);
}

void testAdsr()
{
    const float rate = 48000.f;
    dsp::Adsr::Coefs coefs;
    coefs.attack = dsp::Adsr::attackCoef(0.1f, rate);
    coefs.decay = dsp::Adsr::fallCoef(0.2f, rate);
    coefs.release = dsp::Adsr::fallCoef(0.5f, rate);
    coefs.sustain = 0.5f;

    dsp::Adsr envelope;
    CHECK(envelope.idle());
    envelope.gateOn();
    int attackSamples = 0;
    while (envelope.next(coefs) < 1.f && attackSamples < 100000)
        ++attackSamples;
    CHECK(std::fabs(attackSamples / rate - 0.1f) < 0.002f);

    for (int i = 0; i < 48000; ++i)
        envelope.next(coefs);
    CHECK(std::fabs(envelope.level() - 0.5f) < 1e-3f);

    envelope.gateOff();
    for (int i = 0; i < 24000; ++i)
        envelope.next(coefs);
    CHECK(std::fabs(20.f * std::log10(envelope.level() / 0.5f) + 60.f) < 0.5f);
    for (int i = 0; i < 24000; ++i)
        envelope.next(coefs);
    CHECK(envelope.idle() && envelope.level() == 0.f);
}

// The gain of the decimator for a sine at `frequency`, a fraction of the input rate.
double decimatorGain(double frequency)
{
    dsp::HalfbandDecimator decimator;
    double peak = 0;
    for (int i = 0; i < 4000; ++i) {
        const float a = static_cast<float>(std::sin(2 * M_PI * frequency * (2 * i)));
        const float b = static_cast<float>(std::sin(2 * M_PI * frequency * (2 * i + 1)));
        const float y = decimator.process(a, b);
        if (i > 200)
            peak = std::max(peak, static_cast<double>(std::fabs(y)));
    }
    return peak;
}

void testHalfband()
{
    CHECK(std::fabs(decimatorGain(0.0513) - 1.0) < 1e-3);
    CHECK(std::fabs(decimatorGain(0.2017) - 1.0) < 1e-3);
    CHECK(decimatorGain(0.3) < 1e-4);
    CHECK(decimatorGain(0.45) < 1e-4);
}

void testDelayLine()
{
    dsp::DelayLine line;
    line.prepare(100);
    // A slow sine, read at a fractional delay, must match the sine at that delay.
    double worst = 0;
    for (int i = 0; i < 2000; ++i) {
        line.write(static_cast<float>(std::sin(0.05 * i)));
        if (i > 200) {
            worst = std::max(worst, std::fabs(line.read(1.f) - std::sin(0.05 * (i - 1))));
            worst = std::max(worst, std::fabs(line.read(37.25f) - std::sin(0.05 * (i - 37.25))));
            worst = std::max(worst, std::fabs(line.read(100.f) - std::sin(0.05 * (i - 100))));
        }
    }
    CHECK(worst < 1e-4);

    // A whole delay returns the stored sample itself, so a delay effect can repeat its input
    // exactly.
    CHECK(line.read(37.f) == line.at(37));
    CHECK(line.read(37, 0.25f) == line.read(37.25f));
}

void testAllpass()
{
    // The energy of the impulse response is the energy of the impulse, and the response starts
    // with -g and has 1 - g^2 at the delay.
    dsp::Allpass allpass;
    allpass.prepare(64);
    const float g = 0.5f;
    CHECK(allpass.process(0.75f, g, 0) == 0.75f);
    CHECK(allpass.process(0.75f, g, 0, 0, 0.5f) == 0.75f);
    double energy = 0;
    for (int i = 0; i < 4000; ++i) {
        const float y = allpass.process(i == 0 ? 1.f : 0.f, g, 50);
        energy += static_cast<double>(y) * y;
        if (i == 0)
            CHECK(y == -g);
        if (i == 50)
            CHECK(std::fabs(y - (1.f - g * g)) < 1e-6f);
    }
    CHECK(std::fabs(energy - 1.0) < 1e-6);

    // With g = 0 it is a delay.
    allpass.clear();
    for (int i = 0; i < 100; ++i)
        CHECK(allpass.process(i == 3 ? 1.f : 0.f, 0.f, 20) == (i == 23 ? 1.f : 0.f));

    // Halfway between two delays, it gives half of each.
    allpass.clear();
    for (int i = 0; i < 100; ++i) {
        const float expected = i == 20 || i == 30 ? 0.5f : 0.f;
        CHECK(allpass.process(i == 0 ? 1.f : 0.f, 0.f, 20, 30, 0.5f) == expected);
    }
}

void testEnvelopeFollower()
{
    dsp::EnvelopeFollower follower;
    follower.setTimes(0.01f, 0.25f, 48000.f);
    float level = 0;
    for (int i = 0; i < 480; ++i)
        level = follower.next(1.f);
    CHECK(std::fabs(level - (1.f - std::exp(-1.f))) < 1e-3f);   // one attack time constant
    for (int i = 0; i < 48000; ++i)
        level = follower.next(1.f);
    for (int i = 0; i < 12000; ++i)
        level = follower.next(0.f);
    CHECK(std::fabs(level - std::exp(-1.f)) < 1e-3f);           // one release time constant
}

void testSlowRandom()
{
    dsp::SlowRandom drift;
    drift.prepare(0.3f, 6000.f, 42);
    float peak = 0, step = 0, previous = drift.next();
    for (int i = 0; i < 6000 * 600; ++i) {
        const float y = drift.next();
        peak = std::max(peak, std::fabs(y));
        step = std::max(step, std::fabs(y - previous));
        previous = y;
    }
    CHECK(peak <= 1.f && peak > 0.3f);
    CHECK(step < 1e-3f);
}

void testLowEndRetrigger()
{
    for (int mode = 0; mode <= 4; ++mode) {
        lowend::Engine engine;
        lowend::Settings settings;
        settings.mode = static_cast<float>(mode);
        settings.attackSeconds = 0.001f;
        settings.decaySeconds = 0.02f;
        settings.sustain = 1.f;
        settings.releaseSeconds = 3.f;
        settings.glideSeconds = 0.f;
        engine.prepare(48000.0);
        engine.setSettings(settings);

        float left[6000], right[6000];
        engine.noteOn(36, -1, 1.f);
        engine.render(left, right, 6000);
        engine.noteOff(36, -1);
        engine.render(left, right, 6000);
        float tail = 0;
        for (int i = 5900; i < 6000; ++i)
            tail = std::max(tail, std::fabs(left[i]));
        CHECK(tail > 0.1f);

        // Cut itself: a new note replaces the previous one. The switch starts at the level the
        // last note left and fades it out over a couple of milliseconds, so the cut has no step
        // and does not click; the envelope, the ladder filter that sits after the VCA, and the
        // oscillators all start over, so nothing of the last note rings into this one.
        const float last = left[5999];
        // How far one sample of the tail moves on its own: a saw or an FM tone changes more from
        // one sample to the next than the sine of the first test mode.
        float naturalStep = 0;
        for (int i = 5800; i < 6000; ++i)
            naturalStep = std::max(naturalStep, std::fabs(left[i] - left[i - 1]));
        engine.noteOn(36, -1, 1.f);
        engine.render(left, right, 2000);
        CHECK(std::fabs(left[0] - last) < naturalStep * 1.5f + 1e-3f);
        float fadeStep = 0;
        for (int i = 1; i < 90; ++i)
            fadeStep = std::max(fadeStep, std::fabs(left[i] - left[i - 1]));
        CHECK(fadeStep < 0.02f);
        float dip = 1.f;
        for (int i = 0; i + 5 < 200; ++i) {
            float peak5 = 0;
            for (int j = 0; j < 5; ++j)
                peak5 = std::max(peak5, std::fabs(left[i + j]));
            dip = std::min(dip, peak5);
        }
        CHECK(dip < 0.005f);
        float peak = 0;
        for (int i = 0; i < 2000; ++i)
            peak = std::max(peak, std::fabs(left[i]));
        CHECK(peak > 0.1f);
    }
}

// Renders one held note through LowEnd with `settings` and returns the left channel.
std::vector<float> renderLowEnd(const lowend::Settings &settings, int frames)
{
    lowend::Engine engine;
    engine.prepare(48000.0);
    engine.setSettings(settings);
    std::vector<float> left(frames, 0.f);
    std::vector<float> right(frames, 0.f);
    engine.noteOn(36, -1, 0.9f);
    for (int done = 0; done < frames;) {
        const int count = std::min(frames - done, 512);
        engine.render(left.data() + done, right.data() + done, count);
        done += count;
    }
    return left;
}

void testLowEndModes()
{
    // The two later modes' controls leave the first three modes alone, sample for sample.
    for (int mode = 0; mode <= 2; ++mode) {
        lowend::Settings base;
        base.mode = static_cast<float>(mode);
        const std::vector<float> plain = renderLowEnd(base, 12000);
        lowend::Settings moved = base;
        moved.modeMod = 1.f;
        moved.formant = 1.f;
        moved.fold = 1.f;
        moved.subSplit = 0.f;
        const std::vector<float> changed = renderLowEnd(moved, 12000);
        CHECK(plain.size() == changed.size());
        CHECK(std::memcmp(plain.data(), changed.data(), plain.size() * sizeof(float)) == 0);
    }

    auto peakOf = [](const std::vector<float> &x) {
        float peak = 0.f;
        for (float v : x) {
            CHECK(std::isfinite(v));
            peak = std::max(peak, std::fabs(v));
        }
        return peak;
    };

    // Donk and Growl make sound, stay under the limiter, and each of their controls moves it.
    for (int mode : {3, 4}) {
        lowend::Settings settings;
        settings.mode = static_cast<float>(mode);
        const std::vector<float> plain = renderLowEnd(settings, 12000);
        const float peak = peakOf(plain);
        CHECK(peak > 0.05f && peak <= 1.f);

        lowend::Settings mod = settings;
        mod.modeMod = 1.f;
        lowend::Settings formant = settings;
        formant.formant = 1.f;
        lowend::Settings fold = settings;
        fold.fold = 1.f;
        CHECK(renderLowEnd(mod, 12000) != plain);
        CHECK(renderLowEnd(formant, 12000) != plain);
        CHECK(renderLowEnd(fold, 12000) != plain);
    }

    // Sub Split is Growl's clean sub anchor only: it changes Growl and leaves Donk alone.
    lowend::Settings growl;
    growl.mode = 4.f;
    lowend::Settings noAnchor = growl;
    noAnchor.subSplit = 0.f;
    CHECK(renderLowEnd(noAnchor, 12000) != renderLowEnd(growl, 12000));

    lowend::Settings donk;
    donk.mode = 3.f;
    lowend::Settings donkNoSplit = donk;
    donkNoSplit.subSplit = 0.f;
    CHECK(renderLowEnd(donkNoSplit, 12000) == renderLowEnd(donk, 12000));
}

void testAfterglowWaves()
{
    auto render = [](const afterglow::Settings &settings, int frames) {
        afterglow::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(settings);
        engine.beginBlock();
        std::vector<float> left(frames, 0.f);
        std::vector<float> right(frames, 0.f);
        engine.noteOn(60, 1, 0.9f);
        for (int done = 0; done < frames;) {
            const int count = std::min(frames - done, 512);
            engine.render(left.data() + done, right.data() + done, count);
            done += count;
        }
        return left;
    };

    for (int wave = 0; wave < afterglow::kWaveCount; ++wave) {
        afterglow::Settings settings;
        settings.wave = static_cast<float>(wave);
        settings.attackSeconds = 0.01f;
        settings.releaseSeconds = 0.1f;
        const std::vector<float> output = render(settings, 2048);
        float peak = 0.f;
        for (float sample : output) {
            CHECK(std::isfinite(sample));
            peak = std::max(peak, std::fabs(sample));
        }
        CHECK(peak > 0.01f);
    }

    // Sub Trim moves the four sub pairs only; the other pairs ignore it sample for sample.
    for (int wave = 0; wave < afterglow::kWaveCount; ++wave) {
        afterglow::Settings dry;
        dry.wave = static_cast<float>(wave);
        dry.attackSeconds = 0.01f;
        afterglow::Settings wet = dry;
        wet.subTrim = 1.f;
        const bool different = render(dry, 2048) != render(wet, 2048);
        CHECK(different == afterglow::isSubWave(wave));
    }
}

void testAfterglowVoiceSteal()
{
    afterglow::Engine engine;
    afterglow::Settings settings;
    settings.wave = static_cast<float>(afterglow::kSineSine);
    settings.attackSeconds = 0.005f;
    settings.releaseSeconds = 2.f;
    settings.chorus = 0.f;
    settings.spread = 0.f;
    settings.detune = 0.f;
    settings.movement = 0.f;
    engine.prepare(48000.0);
    engine.setSettings(settings);
    engine.beginBlock();

    std::vector<float> left(4096, 0.f);
    std::vector<float> right(4096, 0.f);
    for (int note = 0; note < afterglow::kNumVoices; ++note)
        engine.noteOn(48 + note * 2, note, 0.9f);
    engine.render(left.data(), right.data(), 1024);

    engine.beginBlock();
    engine.noteOn(72, 99, 0.9f);
    engine.render(left.data() + 1024, right.data() + 1024, 1024);

    float peak = 0.f;
    for (int i = 0; i < 2048; ++i) {
        CHECK(std::isfinite(left[i]));
        peak = std::max(peak, std::fabs(left[i]));
    }
    CHECK(peak > 0.01f);
}

void testSnarl()
{
    const snarl::WavetableSet &tables = snarl::wavetables();
    bool finiteTables = true;
    float tablePeak = 0.f;
    for (int bank = 0; bank < snarl::kNumBanks; ++bank) {
        for (int frame = 0; frame < snarl::kNumFrames; ++frame) {
            for (int mip = 0; mip < snarl::kNumMips; ++mip) {
                const float *table = tables.table(bank, frame, mip);
                for (int i = 0; i <= snarl::kTableSize; ++i) {
                    finiteTables = finiteTables && std::isfinite(table[i]);
                    tablePeak = std::max(tablePeak, std::fabs(table[i]));
                }
            }
        }
    }
    CHECK(finiteTables);
    CHECK(tablePeak > 0.8f && tablePeak < 0.95f);
    CHECK(snarl::mipForIncrement(0.001f) == 0);
    CHECK(snarl::mipForIncrement(0.45f) == snarl::kNumMips - 1);

    std::vector<float> left(512), right(512);
    for (int bank = 0; bank < snarl::kNumBanks; ++bank) {
        snarl::Engine engine;
        engine.prepare(48000.0);
        snarl::Settings settings;
        settings.wave = static_cast<float>(bank);
        settings.morph = 0.5f;
        settings.cutoffHz = 2800.f;
        settings.drive = 0.5f;
        settings.unison = 0.6f;
        settings.lfoDepth = 0.6f;
        settings.attackSeconds = 0.002f;
        settings.decaySeconds = 0.25f;
        settings.sustain = 0.5f;
        settings.releaseSeconds = 0.1f;
        engine.setSettings(settings);
        engine.noteOn(45, 1, 0.9f);

        float peak = 0.f;
        bool finite = true;
        bool any = false;
        for (int block = 0; block < 8; ++block) {
            engine.render(left.data(), right.data(), 256);
            for (int i = 0; i < 256; ++i) {
                finite = finite && std::isfinite(left[i]) && std::isfinite(right[i]);
                peak = std::max(peak, std::max(std::fabs(left[i]), std::fabs(right[i])));
                any = any || std::fabs(left[i]) > 1e-4f;
            }
        }
        CHECK(finite);
        CHECK(any);
        CHECK(peak > 0.01f && peak < 1.f);

        engine.noteOff(45, 1);
        bool slept = false;
        for (int block = 0; block < 300 && !slept; ++block)
            slept = engine.render(left.data(), right.data(), 512);
        CHECK(slept);
        std::fill(left.begin(), left.end(), 1.f);
        std::fill(right.begin(), right.end(), 1.f);
        CHECK(engine.render(left.data(), right.data(), 512));
        bool zeros = true;
        for (int i = 0; i < 512; ++i)
            zeros = zeros && left[i] == 0.f && right[i] == 0.f;
        CHECK(zeros);
    }

    for (int bank = 0; bank < snarl::kNumBanks; ++bank) {
        for (int frame = 0; frame < snarl::kNumFrames; ++frame) {
            for (int mip = 0; mip < snarl::kNumMips; ++mip) {
                const float *table = tables.table(bank, frame, mip);
                CHECK(table[snarl::kTableSize] == table[0]);
            }
        }
    }

    // Extremes: top of the keyboard, full resonance and drive, full LFO depth.
    snarl::Engine extreme;
    extreme.prepare(48000.0);
    snarl::Settings hot;
    hot.wave = 5.f;
    hot.morph = 0.85f;
    hot.cutoffHz = 12000.f;
    hot.resonance = 1.f;
    hot.drive = 1.f;
    hot.unison = 1.f;
    hot.sub = 1.f;
    hot.lfoDepth = 1.f;
    hot.lfoRate = 5.f;
    hot.lfoShape = 3.f;
    hot.filterEg = 1.f;
    hot.attackSeconds = 0.001f;
    hot.decaySeconds = 0.01f;
    hot.sustain = 1.f;
    hot.releaseSeconds = 0.02f;
    hot.shape = 1.f;
    hot.glue = 1.f;
    hot.presence = 1.f;
    hot.chorus = 1.f;
    hot.chord = 3.f;
    hot.waveSet = 1.f;
    hot.filterType = 2.f;
    hot.pitchEg = 24.f;
    hot.pitchDecaySeconds = 0.05f;
    hot.modDrive = 1.f;
    hot.modPresence = 1.f;
    hot.modUnison = 1.f;
    hot.lfoPitch = 12.f;
    extreme.setSettings(hot);
    extreme.setTransport(174.f, true, 12.5, true);
    extreme.noteOn(96, 1, 1.f);
    extreme.noteOn(60, 2, 1.f);
    bool extremeFinite = true;
    bool stereoDifferent = false;
    for (int block = 0; block < 30; ++block) {
        extreme.render(left.data(), right.data(), 512);
        for (int i = 0; i < 512; ++i) {
            extremeFinite = extremeFinite && std::isfinite(left[i]) && std::isfinite(right[i]);
            stereoDifferent = stereoDifferent || std::fabs(left[i] - right[i]) > 1e-5f;
            CHECK(std::fabs(left[i]) <= 1.f && std::fabs(right[i]) <= 1.f);
        }
    }
    CHECK(extremeFinite);
    CHECK(stereoDifferent);

    CHECK(static_cast<int>(snarl::kPresets.size()) == snarl::kPresetCount);
    for (int i = 0; i < snarl::kPresetCount; ++i) {
        const snarl::Settings &s = snarl::kPresets[i].settings;
        CHECK(std::string(snarl::kPresets[i].name) == snarl::kPresetNames[i]);
        CHECK(s.wave >= 0.f && s.wave <= static_cast<float>(snarl::kNumBanks - 1));
        CHECK(s.morph >= 0.f && s.morph <= 1.f);
        CHECK(s.cutoffHz >= 80.f && s.cutoffHz <= 16000.f);
        CHECK(s.resonance >= 0.f && s.resonance <= 1.f);
        CHECK(s.drive >= 0.f && s.drive <= 1.f);
        CHECK(s.unison >= 0.f && s.unison <= 1.f);
        CHECK(s.sub >= 0.f && s.sub <= 1.f);
        CHECK(s.level >= 0.f && s.level <= 1.f);
        CHECK(s.lfoRate >= 0.f && s.lfoRate <= static_cast<float>(snarl::kLfoRateCount - 1));
        CHECK(s.lfoDepth >= 0.f && s.lfoDepth <= 1.f);
        CHECK(s.lfoShape >= 0.f && s.lfoShape <= static_cast<float>(snarl::kLfoShapeCount - 1));
        CHECK(s.filterEg >= -1.f && s.filterEg <= 1.f);
        CHECK(s.attackSeconds >= 0.001f && s.attackSeconds <= 2.f);
        CHECK(s.decaySeconds >= 0.005f && s.decaySeconds <= 4.f);
        CHECK(s.sustain >= 0.f && s.sustain <= 1.f);
        CHECK(s.releaseSeconds >= 0.01f && s.releaseSeconds <= 5.f);
        CHECK(s.shape >= 0.f && s.shape <= 2.f);
        CHECK(s.glue >= 0.f && s.glue <= 1.f);
        CHECK(s.presence >= 0.f && s.presence <= 1.f);
        CHECK(s.chorus >= 0.f && s.chorus <= 1.f);
        CHECK(s.chord >= 0.f && s.chord <= 7.f);
        CHECK(s.subRoot >= -24.f && s.subRoot <= 24.f);
        CHECK(s.warp >= 0.f && s.warp <= 9.f);
        CHECK(s.warpAmount >= 0.f && s.warpAmount <= 1.f);
        CHECK(s.subShape >= 0.f && s.subShape <= 3.f);
        CHECK(s.noiseType >= 0.f && s.noiseType <= 4.f);
        CHECK(s.noiseLevel >= 0.f && s.noiseLevel <= 1.f);
        CHECK(s.noisePitch >= 100.f && s.noisePitch <= 16000.f);
        CHECK(s.noiseWidth >= 0.f && s.noiseWidth <= 1.f);
        CHECK(s.oscOct >= -2.f && s.oscOct <= 2.f);
        CHECK(s.oscFine >= -100.f && s.oscFine <= 100.f);
        CHECK(s.waveSet >= 0.f && s.waveSet <= 1.f);
        CHECK(s.filterType >= 0.f && s.filterType <= 4.f);
        CHECK(s.pitchEg >= -24.f && s.pitchEg <= 24.f);
        CHECK(s.pitchDecaySeconds >= 0.001f && s.pitchDecaySeconds <= 2.f);
        CHECK(s.modDrive >= 0.f && s.modDrive <= 1.f);
        CHECK(s.modPresence >= 0.f && s.modPresence <= 1.f);
        CHECK(s.modUnison >= 0.f && s.modUnison <= 1.f);
        CHECK(s.lfoPitch >= 0.f && s.lfoPitch <= 12.f);
    }
}

void testSnarlV2()
{
    auto render = [](const snarl::Settings &settings) {
        snarl::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(settings);
        std::vector<float> left(4096, 0.f);
        std::vector<float> right(4096, 0.f);
        engine.noteOn(48, 1, 0.9f);
        for (int done = 0; done < 4096;) {
            const int count = std::min(4096 - done, 512);
            engine.render(left.data() + done, right.data() + done, count);
            done += count;
        }
        return left;
    };

    snarl::Settings base;
    base.wave = 3.f;
    base.morph = 0.3f;
    base.cutoffHz = 6000.f;
    base.attackSeconds = 0.001f;
    base.decaySeconds = 0.2f;
    base.sustain = 0.8f;
    base.releaseSeconds = 0.1f;

    const std::vector<float> plain = render(base);
    for (int mode = 1; mode <= 9; ++mode) {
        snarl::Settings off = base;
        off.warp = static_cast<float>(mode);
        off.warpAmount = 0.f;
        CHECK(render(off) == plain);
        snarl::Settings wet = off;
        wet.warpAmount = 0.65f;
        CHECK(render(wet) != plain);
    }
    snarl::Settings mirror = base;
    mirror.warp = 4.f;
    mirror.warpAmount = 0.65f;
    snarl::Settings peak = mirror;
    peak.warp = 9.f;
    CHECK(render(mirror) != render(peak));

    snarl::Settings sub = base;
    sub.wave = 0.f;
    sub.sub = 1.f;
    sub.morph = 0.f;
    sub.cutoffHz = 12000.f;
    const std::vector<float> subSine = render(sub);
    for (int shape = 1; shape <= 3; ++shape) {
        snarl::Settings s = sub;
        s.subShape = static_cast<float>(shape);
        CHECK(render(s) != subSine);
    }

    snarl::Settings noise = base;
    noise.wave = 0.f;
    noise.morph = 0.f;
    noise.noiseLevel = 0.6f;
    const std::vector<float> white = render(noise);
    for (int type = 1; type <= 4; ++type) {
        snarl::Settings s = noise;
        s.noiseType = static_cast<float>(type);
        CHECK(render(s) != white);
    }
    snarl::Settings noNoise = noise;
    noNoise.noiseLevel = 0.f;
    CHECK(render(noise) != render(noNoise));
    snarl::Settings noiseLow = noise;
    noiseLow.noisePitch = 300.f;
    CHECK(render(noiseLow) != render(noise));
    snarl::Settings noiseWide = noise;
    noiseWide.noiseWidth = 1.f;
    CHECK(render(noiseWide) != render(noise));

    snarl::Settings octave = base;
    octave.oscOct = 1.f;
    CHECK(render(octave) != plain);
    snarl::Settings fine = base;
    fine.oscFine = 40.f;
    CHECK(render(fine) != plain);

    snarl::Settings character = base;
    character.waveSet = 1.f;
    CHECK(render(character) != plain);
    for (int filterType = 1; filterType <= 4; ++filterType) {
        snarl::Settings shaped = base;
        shaped.filterType = static_cast<float>(filterType);
        CHECK(render(shaped) != plain);
    }
    snarl::Settings knock = base;
    knock.pitchEg = 12.f;
    knock.pitchDecaySeconds = 0.02f;
    CHECK(render(knock) != plain);
    for (int send = 0; send < 4; ++send) {
        snarl::Settings moved = base;
        moved.lfoDepth = 0.7f;
        if (send == 0)
            moved.modDrive = 0.6f;
        else if (send == 1)
            moved.modPresence = 0.6f;
        else if (send == 2)
            moved.modUnison = 0.6f;
        else
            moved.lfoPitch = 5.f;
        snarl::Settings still = base;
        still.lfoDepth = 0.7f;
        CHECK(render(moved) != render(still));
    }
}

float renderSnarlWindow(snarl::Engine &engine, int frames, bool &finite)
{
    std::vector<float> left(512, 0.f);
    std::vector<float> right(512, 0.f);
    float peak = 0.f;
    finite = true;
    for (int done = 0; done < frames;) {
        const int count = std::min(frames - done, 512);
        engine.render(left.data(), right.data(), count);
        for (int i = 0; i < count; ++i) {
            finite = finite && std::isfinite(left[i]) && std::isfinite(right[i]);
            peak = std::max(peak, std::max(std::fabs(left[i]), std::fabs(right[i])));
        }
        done += count;
    }
    return peak;
}

bool renderSnarlUntilSleep(snarl::Engine &engine, int maxBlocks)
{
    std::vector<float> left(512, 0.f);
    std::vector<float> right(512, 0.f);
    for (int block = 0; block < maxBlocks; ++block)
        if (engine.render(left.data(), right.data(), 512))
            return true;
    return false;
}

struct TestParamQueue final : Steinberg::Vst::IParamValueQueue
{
    Steinberg::Vst::ParamID id = 0;
    Steinberg::Vst::ParamValue value = 0.0;

    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID, void **obj) override
    {
        if (obj)
            *obj = nullptr;
        return Steinberg::kNoInterface;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return 1; }
    Steinberg::uint32 PLUGIN_API release() override { return 1; }
    Steinberg::Vst::ParamID PLUGIN_API getParameterId() override { return id; }
    Steinberg::int32 PLUGIN_API getPointCount() override { return 1; }
    Steinberg::tresult PLUGIN_API getPoint(Steinberg::int32 index, Steinberg::int32 &offset,
                                           Steinberg::Vst::ParamValue &out) override
    {
        if (index != 0)
            return Steinberg::kInvalidArgument;
        offset = 0;
        out = value;
        return Steinberg::kResultOk;
    }
    Steinberg::tresult PLUGIN_API addPoint(Steinberg::int32, Steinberg::Vst::ParamValue,
                                           Steinberg::int32 &) override
    {
        return Steinberg::kResultFalse;
    }
};

struct TestParamChanges final : Steinberg::Vst::IParameterChanges
{
    TestParamQueue *queue = nullptr;

    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID, void **obj) override
    {
        if (obj)
            *obj = nullptr;
        return Steinberg::kNoInterface;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return 1; }
    Steinberg::uint32 PLUGIN_API release() override { return 1; }
    Steinberg::int32 PLUGIN_API getParameterCount() override { return queue ? 1 : 0; }
    Steinberg::Vst::IParamValueQueue *PLUGIN_API getParameterData(Steinberg::int32 index) override
    {
        return index == 0 ? queue : nullptr;
    }
    Steinberg::Vst::IParamValueQueue *PLUGIN_API addParameterData(const Steinberg::Vst::ParamID &,
                                                                   Steinberg::int32 &) override
    {
        return nullptr;
    }
};

struct TestComponentHandler final : Steinberg::Vst::IComponentHandler
{
    int performCount = 0;

    Steinberg::tresult PLUGIN_API queryInterface(const Steinberg::TUID, void **obj) override
    {
        if (obj)
            *obj = nullptr;
        return Steinberg::kNoInterface;
    }
    Steinberg::uint32 PLUGIN_API addRef() override { return 1; }
    Steinberg::uint32 PLUGIN_API release() override { return 1; }
    Steinberg::tresult PLUGIN_API beginEdit(Steinberg::Vst::ParamID) override { return Steinberg::kResultOk; }
    Steinberg::tresult PLUGIN_API performEdit(Steinberg::Vst::ParamID,
                                               Steinberg::Vst::ParamValue) override
    {
        ++performCount;
        return Steinberg::kResultOk;
    }
    Steinberg::tresult PLUGIN_API endEdit(Steinberg::Vst::ParamID) override { return Steinberg::kResultOk; }
    Steinberg::tresult PLUGIN_API restartComponent(Steinberg::int32) override { return Steinberg::kResultOk; }
};

void testSnarlProcessPresetQueue()
{
    auto normOf = [](snarl::Param id, double plain) {
        return vst::toNormalized(snarl::kParams[id], plain);
    };
    snarl::Plugin plugin;
    CHECK(plugin.initialize(nullptr) == Steinberg::kResultOk);
    TestComponentHandler handler;
    plugin.setComponentHandler(&handler);

    Steinberg::Vst::ProcessSetup setup{};
    setup.processMode = Steinberg::Vst::kRealtime;
    setup.symbolicSampleSize = Steinberg::Vst::kSample32;
    setup.maxSamplesPerBlock = 512;
    setup.sampleRate = 48000.0;
    CHECK(plugin.setupProcessing(setup) == Steinberg::kResultOk);

    std::vector<float> left(512, 0.f);
    std::vector<float> right(512, 0.f);
    float *channelPtrs[2] = {left.data(), right.data()};
    Steinberg::Vst::AudioBusBuffers output{};
    output.numChannels = 2;
    output.channelBuffers32 = channelPtrs;
    TestParamQueue queue;
    TestParamChanges changes;
    changes.queue = &queue;
    Steinberg::Vst::ProcessData data{};
    data.symbolicSampleSize = Steinberg::Vst::kSample32;
    data.numSamples = 512;
    data.numOutputs = 1;
    data.outputs = &output;
    data.inputParameterChanges = &changes;

    queue.id = snarl::kPreset;
    queue.value = normOf(snarl::kPreset, 1.0);
    CHECK(plugin.process(data) == Steinberg::kResultOk);
    CHECK(handler.performCount == 0);
    CHECK(std::fabs(plugin.getParamNormalized(snarl::kMorph)
                    - normOf(snarl::kMorph, snarl::kPresets[1].settings.morph))
          < 1e-12);

    // A non-finite queue value leaves the current value alone, and an out-of-range value is
    // clamped before it reaches the DSP.
    queue.id = snarl::kMorph;
    queue.value = std::numeric_limits<double>::quiet_NaN();
    CHECK(plugin.process(data) == Steinberg::kResultOk);
    CHECK(std::fabs(plugin.getParamNormalized(snarl::kMorph)
                    - normOf(snarl::kMorph, snarl::kPresets[1].settings.morph))
          < 1e-12);
    queue.id = snarl::kCutoff;
    queue.value = 5.0;
    CHECK(plugin.process(data) == Steinberg::kResultOk);
    CHECK(std::fabs(plugin.getParamNormalized(snarl::kCutoff) - 1.0) < 1e-12);
    CHECK(handler.performCount == 0);
}

void testSnarlPluginState()
{
    using Steinberg::MemoryStream;
    using Steinberg::Vst::ParamID;
    using Steinberg::Vst::ParamValue;

    auto normOf = [](snarl::Param id, double plain) {
        return vst::toNormalized(snarl::kParams[id], plain);
    };

    snarl::Plugin source;
    CHECK(source.initialize(nullptr) == Steinberg::kResultOk);
    CHECK(source.setParamNormalized(snarl::kPreset, normOf(snarl::kPreset, 1.0)) == Steinberg::kResultOk);
    CHECK(std::fabs(source.getParamNormalized(snarl::kMorph)
                    - normOf(snarl::kMorph, snarl::kPresets[1].settings.morph))
          < 1e-12);

    const double editedMorph = normOf(snarl::kMorph, 0.123);
    CHECK(source.setParamNormalized(snarl::kMorph, editedMorph) == Steinberg::kResultOk);

    MemoryStream stream;
    CHECK(source.getState(&stream) == Steinberg::kResultOk);

    snarl::Plugin restored;
    CHECK(restored.initialize(nullptr) == Steinberg::kResultOk);
    stream.seek(0, Steinberg::IBStream::kIBSeekSet, nullptr);
    CHECK(restored.setState(&stream) == Steinberg::kResultOk);
    for (int id = 0; id < snarl::kNumParams; ++id) {
        const ParamValue expected = source.getParamNormalized(static_cast<ParamID>(id));
        CHECK(std::fabs(restored.getParamNormalized(static_cast<ParamID>(id)) - expected) < 1e-12);
    }
    CHECK(std::fabs(restored.getParamNormalized(snarl::kMorph) - editedMorph) < 1e-12);

    // The stored preset selector still names preset 1, but the saved edit must survive a
    // repeated host notification of that same selector value.
    CHECK(std::fabs(restored.getParamNormalized(snarl::kPreset) - normOf(snarl::kPreset, 1.0)) < 1e-12);
    restored.setParamNormalized(snarl::kPreset, normOf(snarl::kPreset, 1.0));
    CHECK(std::fabs(restored.getParamNormalized(snarl::kMorph) - editedMorph) < 1e-12);

    restored.setParamNormalized(snarl::kPreset, normOf(snarl::kPreset, 2.0));
    CHECK(std::fabs(restored.getParamNormalized(snarl::kMorph)
                    - normOf(snarl::kMorph, snarl::kPresets[2].settings.morph))
          < 1e-12);

    CHECK(source.setParamNormalized(snarl::kCutoff, std::numeric_limits<double>::quiet_NaN())
          == Steinberg::kResultFalse);
    CHECK(source.setParamNormalized(snarl::kCutoff, 2.0) == Steinberg::kResultOk);
    CHECK(std::fabs(source.getParamNormalized(snarl::kCutoff) - 1.0) < 1e-12);
    CHECK(source.getParamNormalized(static_cast<ParamID>(snarl::kNumParams)) == 0.0);

    // A v1 state has parameter IDs 0..22 only. Later IDs must load with their defaults.
    std::array<double, 23> oldValues{};
    oldValues.fill(0.25);
    oldValues[snarl::kWave] = normOf(snarl::kWave, 2.0);
    oldValues[snarl::kPreset] = normOf(snarl::kPreset, 3.0);
    MemoryStream v1;
    CHECK(vst::writeState(&v1, snarl::kStateMagic, 1,
                          std::span<const double>(oldValues.data(), oldValues.size())));
    snarl::Plugin migrated;
    CHECK(migrated.initialize(nullptr) == Steinberg::kResultOk);
    v1.seek(0, Steinberg::IBStream::kIBSeekSet, nullptr);
    CHECK(migrated.setState(&v1) == Steinberg::kResultOk);
    CHECK(std::fabs(migrated.getParamNormalized(snarl::kWave) - oldValues[snarl::kWave]) < 1e-12);
    for (int id = snarl::kWarp; id <= snarl::kLfoPitch; ++id) {
        const ParamID param = static_cast<ParamID>(id);
        const double expected = vst::toNormalized(snarl::kParams[id], snarl::kParams[id].defaultPlain);
        CHECK(std::fabs(migrated.getParamNormalized(param) - expected) < 1e-12);
    }
}

void testSnarlVoices()
{
    snarl::Settings base;
    base.attackSeconds = 0.001f;
    base.decaySeconds = 0.1f;
    base.sustain = 0.9f;
    base.releaseSeconds = 0.02f;
    base.cutoffHz = 12000.f;
    base.sub = 0.f;

    bool finite = true;
    {
        snarl::Engine engine;
        engine.prepare(48000.0);
        snarl::Settings chord = base;
        chord.chord = 3.f; // Major: three voices for one note.
        engine.setSettings(chord);
        engine.noteOn(60, 1, 0.9f);
        CHECK(renderSnarlWindow(engine, 512, finite) > 0.01f && finite);
        engine.noteOff(60, 1);
        CHECK(renderSnarlUntilSleep(engine, 200));
    }
    {
        // Same noteId, overlapping different root pitch: one noteOff must not cut both.
        snarl::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(base);
        engine.noteOn(60, 1, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOn(64, 1, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOff(60, 1);
        renderSnarlWindow(engine, 16000, finite);
        const float remaining = renderSnarlWindow(engine, 2048, finite);
        CHECK(finite && remaining > 0.01f);
        engine.noteOff(64, 1);
        CHECK(renderSnarlUntilSleep(engine, 200));
    }
    {
        // Same pitch and noteId retriggered: noteOff releases the oldest event only.
        snarl::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(base);
        engine.noteOn(60, 1, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOn(60, 1, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOff(60, 1);
        renderSnarlWindow(engine, 16000, finite);
        const float remaining = renderSnarlWindow(engine, 2048, finite);
        CHECK(finite && remaining > 0.01f);
        engine.noteOff(60, 1);
        CHECK(renderSnarlUntilSleep(engine, 200));
    }
    {
        // Two four-note chords fill all eight voices; the third steals the oldest chord.
        snarl::Engine engine;
        engine.prepare(48000.0);
        snarl::Settings chord = base;
        chord.chord = 7.f; // Maj7: four voices.
        engine.setSettings(chord);
        engine.noteOn(60, 1, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOn(64, 2, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOn(67, 3, 0.9f);
        renderSnarlWindow(engine, 256, finite);
        engine.noteOff(60, 1);
        engine.noteOff(64, 2);
        renderSnarlWindow(engine, 16000, finite);
        const float remaining = renderSnarlWindow(engine, 2048, finite);
        CHECK(finite && remaining > 0.01f);
        engine.noteOff(67, 3);
        CHECK(renderSnarlUntilSleep(engine, 200));
    }
}

void testSnarlEdgeCases()
{
    std::vector<float> left(4096, 0.f);
    std::vector<float> right(4096, 0.f);
    snarl::Engine engine;
    CHECK(engine.render(left.data(), right.data(), 0));
    CHECK(engine.render(nullptr, nullptr, 16));

    engine.prepare(48000.0);
    snarl::Settings settings;
    settings.attackSeconds = 0.002f;
    settings.releaseSeconds = 0.02f;
    engine.setSettings(settings);
    engine.noteOn(60, 1, 0.8f);
    engine.render(left.data(), right.data(), 0);
    std::fill(left.begin(), left.end(), 1.f);
    std::fill(right.begin(), right.end(), 1.f);
    engine.render(left.data(), right.data(), 1);
    CHECK(std::isfinite(left[0]) && std::isfinite(right[0]));
    engine.render(left.data(), right.data(), 4096);
    bool finite = true;
    for (int i = 0; i < 4096; ++i)
        finite = finite && std::isfinite(left[i]) && std::isfinite(right[i]);
    CHECK(finite);

    engine.prepare(96000.0);
    engine.noteOn(60, 1, 0.8f);
    bool rateFinite = true;
    renderSnarlWindow(engine, 2048, rateFinite);
    CHECK(rateFinite);
    engine.prepare(44100.0);
    engine.noteOn(60, 1, 0.8f);
    renderSnarlWindow(engine, 2048, rateFinite);
    CHECK(rateFinite);

    snarl::Engine bad;
    bad.prepare(std::numeric_limits<double>::quiet_NaN());
    snarl::Settings wild;
    wild.wave = std::numeric_limits<float>::quiet_NaN();
    wild.morph = std::numeric_limits<float>::infinity();
    wild.cutoffHz = -500.f;
    wild.resonance = 9.f;
    wild.drive = -4.f;
    wild.unison = std::numeric_limits<float>::infinity();
    wild.sub = -2.f;
    wild.level = 5.f;
    wild.lfoRate = 100.f;
    wild.lfoDepth = std::numeric_limits<float>::quiet_NaN();
    wild.lfoShape = -10.f;
    wild.filterEg = std::numeric_limits<float>::infinity();
    wild.attackSeconds = -1.f;
    wild.decaySeconds = std::numeric_limits<float>::quiet_NaN();
    wild.sustain = std::numeric_limits<float>::infinity();
    wild.releaseSeconds = 100.f;
    wild.shape = 9.f;
    wild.glue = -3.f;
    wild.presence = std::numeric_limits<float>::infinity();
    wild.chorus = 5.f;
    wild.chord = 99.f;
    wild.subRoot = 100.f;
    wild.warp = -5.f;
    wild.warpAmount = 7.f;
    wild.subShape = std::numeric_limits<float>::infinity();
    wild.noiseType = 20.f;
    wild.noiseLevel = std::numeric_limits<float>::quiet_NaN();
    wild.noisePitch = -5.f;
    wild.noiseWidth = std::numeric_limits<float>::infinity();
    wild.oscOct = 50.f;
    wild.oscFine = -500.f;
    bad.setSettings(wild);
    bad.setTransport(std::numeric_limits<float>::quiet_NaN(), true,
                     std::numeric_limits<double>::quiet_NaN(), true);
    bad.noteOn(60, 1, std::numeric_limits<float>::quiet_NaN());
    bad.noteOn(1000, 2, 0.8f);
    bad.noteOn(-100, 3, 0.8f);
    bool wildFinite = true;
    renderSnarlWindow(bad, 4096, wildFinite);
    CHECK(wildFinite);
    bad.render(left.data(), right.data(), -5);
}

void testSubRootTuning()
{
    auto renderLowEnd = [](const lowend::Settings &settings) {
        lowend::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(settings);
        std::vector<float> left(12000, 0.f);
        std::vector<float> right(12000, 0.f);
        engine.noteOn(36, -1, 0.9f);
        for (int done = 0; done < 12000;) {
            const int count = std::min(12000 - done, 512);
            engine.render(left.data() + done, right.data() + done, count);
            done += count;
        }
        return left;
    };

    lowend::Settings lowEnd;
    lowEnd.sub = 1.f;
    lowEnd.sub2 = 0.f;
    lowend::Settings lowEndOff = lowEnd;
    lowEndOff.sub = 0.f;
    lowend::Settings lowEndUp = lowEnd;
    lowEndUp.subRoot = 12.f;
    lowend::Settings lowEndOffUp = lowEndOff;
    lowEndOffUp.subRoot = -12.f;
    CHECK(renderLowEnd(lowEnd) != renderLowEnd(lowEndUp));
    CHECK(renderLowEnd(lowEndOff) == renderLowEnd(lowEndOffUp));

    lowEnd.sub = 0.f;
    lowEnd.sub2 = 1.f;
    lowEndUp = lowEnd;
    lowEndUp.sub2Root = 12.f;
    lowEndOff = lowEnd;
    lowEndOff.sub2 = 0.f;
    lowEndOffUp = lowEndOff;
    lowEndOffUp.sub2Root = -12.f;
    CHECK(renderLowEnd(lowEnd) != renderLowEnd(lowEndUp));
    CHECK(renderLowEnd(lowEndOff) == renderLowEnd(lowEndOffUp));

    auto renderDarkPluck = [](const darkpluck::Settings &settings) {
        darkpluck::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(settings);
        std::vector<float> left(4096, 0.f);
        std::vector<float> right(4096, 0.f);
        engine.noteOn(48, 1, 0.9f);
        for (int done = 0; done < 4096;) {
            const int count = std::min(4096 - done, 512);
            engine.render(left.data() + done, right.data() + done, count);
            done += count;
        }
        return left;
    };

    darkpluck::Settings dark;
    dark.sub = 1.f;
    darkpluck::Settings darkUp = dark;
    darkUp.subRoot = 12.f;
    darkpluck::Settings darkOff = dark;
    darkOff.sub = 0.f;
    darkpluck::Settings darkOffUp = darkOff;
    darkOffUp.subRoot = -12.f;
    CHECK(renderDarkPluck(dark) != renderDarkPluck(darkUp));
    CHECK(renderDarkPluck(darkOff) == renderDarkPluck(darkOffUp));

    auto renderSnarl = [](const snarl::Settings &settings) {
        snarl::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(settings);
        std::vector<float> left(4096, 0.f);
        std::vector<float> right(4096, 0.f);
        engine.noteOn(48, 1, 0.9f);
        for (int done = 0; done < 4096;) {
            const int count = std::min(4096 - done, 512);
            engine.render(left.data() + done, right.data() + done, count);
            done += count;
        }
        return left;
    };

    snarl::Settings snarl;
    snarl.wave = 0.f;
    snarl.morph = 0.f;
    snarl.cutoffHz = 8000.f;
    snarl.sub = 1.f;
    snarl.attackSeconds = 0.001f;
    snarl.decaySeconds = 0.1f;
    snarl.sustain = 0.8f;
    snarl.releaseSeconds = 0.1f;
    snarl::Settings snarlUp = snarl;
    snarlUp.subRoot = 12.f;
    snarl::Settings snarlOff = snarl;
    snarlOff.sub = 0.f;
    snarl::Settings snarlOffUp = snarlOff;
    snarlOffUp.subRoot = -12.f;
    CHECK(renderSnarl(snarl) != renderSnarl(snarlUp));
    CHECK(renderSnarl(snarlOff) == renderSnarl(snarlOffUp));

    auto renderAfterglow = [](const afterglow::Settings &settings) {
        afterglow::Engine engine;
        engine.prepare(48000.0);
        engine.setSettings(settings);
        engine.beginBlock();
        std::vector<float> left(4096, 0.f);
        std::vector<float> right(4096, 0.f);
        engine.noteOn(60, 1, 0.9f);
        for (int done = 0; done < 4096;) {
            const int count = std::min(4096 - done, 512);
            engine.render(left.data() + done, right.data() + done, count);
            done += count;
        }
        return left;
    };

    afterglow::Settings glow;
    glow.wave = static_cast<float>(afterglow::kSineSub);
    glow.attackSeconds = 0.01f;
    glow.releaseSeconds = 0.1f;
    glow.chorus = 0.f;
    afterglow::Settings glowUp = glow;
    glowUp.subRoot = 12.f;
    CHECK(renderAfterglow(glow) != renderAfterglow(glowUp));
    afterglow::Settings glowPlain = glow;
    glowPlain.wave = static_cast<float>(afterglow::kSineSine);
    afterglow::Settings glowPlainUp = glowPlain;
    glowPlainUp.subRoot = 12.f;
    CHECK(renderAfterglow(glowPlain) == renderAfterglow(glowPlainUp));
}

} // namespace

int main()
{
    testParamTable();
    testState();
    testSaw();
    testLadder();
    testAdsr();
    testHalfband();
    testDelayLine();
    testAllpass();
    testEnvelopeFollower();
    testSlowRandom();
    testLowEndRetrigger();
    testLowEndModes();
    testAfterglowWaves();
    testAfterglowVoiceSteal();
    testSnarl();
    testSnarlV2();
    testSnarlProcessPresetQueue();
    testSnarlPluginState();
    testSnarlVoices();
    testSnarlEdgeCases();
    testSubRootTuning();
    printf(failures ? "%d CHECK(s) failed\n" : "all tests passed\n", failures);
    return failures;
}
