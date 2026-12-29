#pragma once

#include "SnarlPresets.h"
#include "SnarlRates.h"
#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace snarl {

enum Param : Steinberg::Vst::ParamID {
    kWave,
    kMorph,
    kCutoff,
    kResonance,
    kDrive,
    kUnison,
    kSub,
    kLevel,
    // Page 2: motion and envelope
    kLfoRate,
    kLfoDepth,
    kLfoShape,
    kFilterEg,
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    // Page 3: factory preset selector
    kPreset,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kWaveLabels[] = {"Basic", "Pulse", "Sync", "Saw", "Formant", "Growl", "Fold"};
inline constexpr int kWaveCount = 7;

inline const char *const kLfoRateLabels[] = {"1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};

inline const char *const kLfoShapeLabels[] = {"Sine", "Tri", "Saw", "Square"};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Wave"), STR16("Wave"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kWaveCount - 1), 3.0, kWaveLabels, kWaveCount},
    {STR16("Morph"), STR16("Morph"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Cutoff"), STR16("Cutoff"), STR16(""), Scale::Exponential, Display::Frequency, 80.0, 14000.0, 3500.0},
    {STR16("Resonance"), STR16("Reso"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.15},
    {STR16("Drive"), STR16("Drive"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.15},
    {STR16("Unison"), STR16("Unison"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Sub"), STR16("Sub"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.15},
    {STR16("Level"), STR16("Level"), STR16("dB"), Scale::Squared, Display::Decibels, 0.0, 1.0, 0.78},
    {STR16("LFO Rate"), STR16("LFO Rate"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kLfoRateCount - 1), 3.0, kLfoRateLabels, kLfoRateCount},
    {STR16("LFO Depth"), STR16("LFO Depth"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("LFO Shape"), STR16("LFO Shape"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kLfoShapeCount - 1), 0.0, kLfoShapeLabels, kLfoShapeCount},
    {STR16("Filter EG"), STR16("Filter EG"), STR16("%"), Scale::Linear, Display::Percent, -1.0, 1.0, 0.25},
    {STR16("Attack"), STR16("Attack"), STR16(""), Scale::Exponential, Display::Time, 0.001, 2.0, 0.004},
    {STR16("Decay"), STR16("Decay"), STR16(""), Scale::Exponential, Display::Time, 0.005, 4.0, 0.4},
    {STR16("Sustain"), STR16("Sustain"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.55},
    {STR16("Release"), STR16("Release"), STR16(""), Scale::Exponential, Display::Time, 0.01, 5.0, 0.25},
    {STR16("Preset"), STR16("Preset"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kPresetCount - 1), 0.0, kPresetNames, kPresetCount},
}};

} // namespace snarl
