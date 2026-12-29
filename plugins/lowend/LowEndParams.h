#pragma once

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace lowend {

enum Param : Steinberg::Vst::ParamID {
    // Page 1: the original bass voice, with amp ADSR kept in place
    kMode,
    kCutoff,
    kAttack,
    kDecay,
    kSustain,
    kRelease,
    kGlide,
    kDrive,
    // Page 2: sub oscillators, harmonics, filter EG and extra tone controls
    kSub,
    kSub2,
    kHarmonics,
    kFilterEg,
    kFilterDecay,
    kResonance,
    kClick,
    kLevel,
    // Page 3: pitch EG and envelope velocity
    kPitchEg,
    kPitchDecay,
    kPitchVel,
    kFilterEgVel,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kModeLabels[] = {"Tech Bass", "808", "Reese"};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Mode"), STR16("Mode"), STR16(""), Scale::Linear, Display::Choice, 0.0, 2.0, 0.0, kModeLabels, 3},
    {STR16("Cutoff"), STR16("Cutoff"), STR16(""), Scale::Exponential, Display::Frequency, 60.0, 6000.0, 400.0},
    {STR16("Attack"), STR16("Attack"), STR16(""), Scale::Exponential, Display::Time, 0.001, 2.0, 0.004},
    {STR16("Decay"), STR16("Decay"), STR16(""), Scale::Exponential, Display::Time, 0.02, 3.0, 0.35},
    {STR16("Sustain"), STR16("Sustain"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Release"), STR16("Release"), STR16(""), Scale::Exponential, Display::Time, 0.01, 3.0, 0.25},
    {STR16("Glide"), STR16("Glide"), STR16(""), Scale::Linear, Display::Milliseconds, 0.0, 300.0, 15.0},
    {STR16("Drive"), STR16("Drive"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Sub"), STR16("Sub"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.55},
    {STR16("Sub 2"), STR16("Sub 2"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.40},
    {STR16("Harmonics"), STR16("Harm"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.25},
    {STR16("Filter EG"), STR16("Filt EG"), STR16("%"), Scale::Linear, Display::Percent, -1.0, 1.0, 0.55},
    {STR16("EG Decay"), STR16("EG Dcy"), STR16(""), Scale::Exponential, Display::Time, 0.01, 2.0, 0.25},
    {STR16("Resonance"), STR16("Reso"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Click"), STR16("Click"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.20},
    {STR16("Level"), STR16("Level"), STR16("dB"), Scale::Squared, Display::Decibels, 0.0, 1.0, 0.85},
    {STR16("Pitch EG"), STR16("Pitch EG"), STR16("st"), Scale::Linear, Display::Number, -24.0, 24.0, 0.0},
    {STR16("Pitch Decay"), STR16("Pitch Dcy"), STR16(""), Scale::Exponential, Display::Time, 0.001, 1.0, 0.06},
    {STR16("Pitch Vel"), STR16("Pitch Vel"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.50},
    {STR16("Filter EG Vel"), STR16("Filt EG Vel"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.50},
}};

} // namespace lowend
