#pragma once

#include "AfterglowWaves.h"
#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace afterglow {

enum Param : Steinberg::Vst::ParamID {
    kAttack,
    kRelease,
    kCutoff,
    kMovement,
    kDetune,
    kChorus,
    kWave,
    kLevel,
    // Page 2: seedy / tape / space-fit controls
    kDrive,
    kDrift,
    kResonance,
    kHighpass,
    kTilt,
    kCrush,
    kSpread,
    kRate,
    // Page 3: motion, expression and voicing
    kFilterEg,
    kEgAttack,
    kEgDecay,
    kKeytrack,
    kVelSens,
    kGlide,
    kAgeDrop,
    kSubTrim,
    kSubRoot,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kWaveLabels[kWaveCount] = {
    "Saw+Saw", "Saw+Sqr", "Pulse",     "Tri+Saw", "Sine+Sine", "Saw+Sub",  "Saw+Tri",  "Sqr+Sqr",
    "Sqr+Sub", "Sqr+Oct", "Tri+Tri",   "Tri+Sub", "Sine+Tri",  "Sine+Saw", "Sine+Sub", "Saw+Oct",
};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Attack"), STR16("Attack"), STR16(""), Scale::Exponential, Display::Time, 0.05, 4.0, 1.2},
    {STR16("Release"), STR16("Release"), STR16(""), Scale::Exponential, Display::Time, 0.1, 8.0, 2.5},
    {STR16("Cutoff"), STR16("Cutoff"), STR16(""), Scale::Exponential, Display::Frequency, 100.0, 12000.0, 1400.0},
    {STR16("Movement"), STR16("Move"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.45},
    {STR16("Detune"), STR16("Detune"), STR16(""), Scale::Linear, Display::Percent, 0.0, 1.0, 0.30},
    {STR16("Chorus"), STR16("Chorus"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.40},
    {STR16("Wave"), STR16("Wave"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kWaveCount - 1), 0.0, kWaveLabels, kWaveCount},
    {STR16("Level"), STR16("Level"), STR16("dB"), Scale::Squared, Display::Decibels, 0.0, 1.0, 0.75},
    {STR16("Drive"), STR16("Drive"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Drift"), STR16("Drift"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Resonance"), STR16("Reso"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.30},
    {STR16("Highpass"), STR16("Highpass"), STR16(""), Scale::Exponential, Display::Frequency, 20.0, 600.0, 20.0},
    {STR16("Tilt"), STR16("Tilt"), STR16("%"), Scale::Linear, Display::Percent, -1.0, 1.0, 0.0},
    {STR16("Crush"), STR16("Crush"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Spread"), STR16("Spread"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 1.0},
    {STR16("Rate"), STR16("Rate"), STR16(""), Scale::Exponential, Display::Frequency, 0.05, 4.0, 0.12},
    {STR16("Filter EG"), STR16("Filt EG"), STR16("%"), Scale::Linear, Display::Percent, -1.0, 1.0, 0.0},
    {STR16("EG Attack"), STR16("EG Atk"), STR16(""), Scale::Exponential, Display::Time, 0.01, 4.0, 0.35},
    {STR16("EG Decay"), STR16("EG Dcy"), STR16(""), Scale::Exponential, Display::Time, 0.05, 6.0, 1.2},
    {STR16("Keytrack"), STR16("Keytrack"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Vel Sens"), STR16("Vel Sens"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 1.0},
    {STR16("Glide"), STR16("Glide"), STR16(""), Scale::Linear, Display::Milliseconds, 0.0, 400.0, 0.0},
    {STR16("Age / Drop"), STR16("Age"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Sub Trim"), STR16("Sub Trim"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.5},
    {STR16("Sub Root"), STR16("Sub Root"), STR16("st"), Scale::Linear, Display::Number, -24.0, 24.0, 0.0},
}};

} // namespace afterglow
