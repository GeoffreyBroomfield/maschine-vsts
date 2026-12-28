#pragma once

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace rumble {

enum Param : Steinberg::Vst::ParamID {
    kSize,
    kDecay,
    kTone,
    kPredelay,
    kDrive,
    kWidth,
    kMix,
    kLevel,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Size"), STR16("Size"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.40},
    {STR16("Decay"), STR16("Decay"), STR16("%"), Scale::Linear, Display::Percent, 0.20, 0.97, 0.62},
    {STR16("Tone"), STR16("Tone"), STR16(""), Scale::Exponential, Display::Frequency, 200.0, 9000.0, 1800.0},
    {STR16("Predelay"), STR16("Pre"), STR16(""), Scale::Linear, Display::Milliseconds, 0.0, 80.0, 12.0},
    {STR16("Drive"), STR16("Drive"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.30},
    {STR16("Width"), STR16("Width"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.60},
    {STR16("Mix"), STR16("Mix"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Level"), STR16("Level"), STR16("dB"), Scale::Squared, Display::Decibels, 0.0, 1.0, 0.85},
}};

} // namespace rumble
