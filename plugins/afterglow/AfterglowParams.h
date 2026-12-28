#pragma once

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
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kWaveLabels[] = {"Saw+Saw", "Saw+Sqr", "Pulse", "Tri+Saw", "Sine+Sine", "Saw+Sub", "Saw+Tri"};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Attack"), STR16("Attack"), STR16(""), Scale::Exponential, Display::Time, 0.05, 4.0, 1.2},
    {STR16("Release"), STR16("Release"), STR16(""), Scale::Exponential, Display::Time, 0.1, 8.0, 2.5},
    {STR16("Cutoff"), STR16("Cutoff"), STR16(""), Scale::Exponential, Display::Frequency, 100.0, 12000.0, 1400.0},
    {STR16("Movement"), STR16("Move"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.45},
    {STR16("Detune"), STR16("Detune"), STR16(""), Scale::Linear, Display::Percent, 0.0, 1.0, 0.30},
    {STR16("Chorus"), STR16("Chorus"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.40},
    {STR16("Wave"), STR16("Wave"), STR16(""), Scale::Linear, Display::Choice, 0.0, 6.0, 0.0, kWaveLabels, 7},
    {STR16("Level"), STR16("Level"), STR16("dB"), Scale::Squared, Display::Decibels, 0.0, 1.0, 0.75},
}};

} // namespace afterglow
