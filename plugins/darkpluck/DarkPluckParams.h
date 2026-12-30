#pragma once

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace darkpluck {

enum Param : Steinberg::Vst::ParamID {
    kMod,
    kDecay,
    kTone,
    kDrive,
    kSub,
    kWidth,
    kAttack,
    kLevel,
    kSubRoot,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Mod"), STR16("Mod"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Decay"), STR16("Decay"), STR16(""), Scale::Exponential, Display::Time, 0.04, 2.5, 0.35},
    {STR16("Tone"), STR16("Tone"), STR16(""), Scale::Exponential, Display::Frequency, 200.0, 10000.0, 2200.0},
    {STR16("Drive"), STR16("Drive"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.30},
    {STR16("Sub"), STR16("Sub"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.20},
    {STR16("Width"), STR16("Width"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.50},
    {STR16("Attack"), STR16("Attack"), STR16(""), Scale::Exponential, Display::Time, 0.001, 0.25, 0.002},
    {STR16("Level"), STR16("Level"), STR16("dB"), Scale::Squared, Display::Decibels, 0.0, 1.0, 0.78},
    {STR16("Sub Root"), STR16("Sub Root"), STR16("st"), Scale::Linear, Display::Number, -24.0, 24.0, 0.0},
}};

} // namespace darkpluck
