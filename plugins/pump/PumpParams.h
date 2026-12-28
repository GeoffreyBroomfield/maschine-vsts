#pragma once

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace pump {

enum Param : Steinberg::Vst::ParamID {
    kRate,
    kDepth,
    kShape,
    kOffset,
    kRelease,
    kMix,
    kMakeup,
    kSmooth,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kRateLabels[] = {"1/1", "1/2", "1/4", "1/8", "1/16", "1/32"};
inline constexpr double kBeatsPerCycle[] = {4.0, 2.0, 1.0, 0.5, 0.25, 0.125};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Rate"), STR16("Rate"), STR16(""), Scale::Linear, Display::Choice, 0.0, 5.0, 2.0, kRateLabels, 6},
    {STR16("Depth"), STR16("Depth"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.80},
    {STR16("Shape"), STR16("Shape"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.50},
    {STR16("Offset"), STR16("Offset"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Release"), STR16("Release"), STR16("%"), Scale::Linear, Display::Percent, 0.02, 1.0, 0.45},
    {STR16("Mix"), STR16("Mix"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 1.0},
    {STR16("Makeup"), STR16("Makeup"), STR16("dB"), Scale::Exponential, Display::Decibels, 0.25, 4.0, 1.0},
    {STR16("Smooth"), STR16("Smooth"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.20},
}};

} // namespace pump
