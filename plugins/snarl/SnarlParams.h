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
    // Page 3: factory preset selector, FX and chord mode
    kPreset,
    kShape,
    kGlue,
    kPresence,
    kChorus,
    kChord,
    kSubRoot,
    // Appended v2 controls: warp, sub shape, noise and oscillator tuning
    kWarp,
    kWarpAmount,
    kSubShape,
    kNoiseType,
    kNoiseLevel,
    kNoisePitch,
    kNoiseWidth,
    kOscOct,
    kOscFine,
    // Page 5: character controls
    kWaveSet,
    kFilterType,
    kPitchEg,
    kPitchDecay,
    kModDrive,
    kModPresence,
    kModUnison,
    kLfoPitch,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kWaveLabels[] = {"Basic", "Pulse", "Sync", "Saw", "Formant", "Growl", "Fold"};
inline constexpr int kWaveCount = 7;

inline const char *const kLfoRateLabels[] = {"1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};

inline const char *const kLfoShapeLabels[] = {"Sine", "Tri", "Saw", "Square"};

inline const char *const kShapeLabels[] = {"Soft", "Fold", "Hard"};
inline constexpr int kShapeCount = 3;

inline const char *const kChordLabels[] = {"Off", "Octave", "Fifth", "Major", "Minor", "Sus2", "Min7", "Maj7"};
inline constexpr int kChordCount = 8;

inline const char *const kWarpLabels[] = {"Off", "Sync", "Bend +", "Bend -", "Mirror", "Quantize", "FM", "AM",
                                            "4 Saw", "Peak"};
inline constexpr int kWarpCount = 10;
inline const char *const kSubShapeLabels[] = {"Sine", "Tri", "Square", "Saw"};
inline constexpr int kSubShapeCount = 4;
inline const char *const kNoiseTypeLabels[] = {"White", "Pink", "Brown", "Blue", "Crush"};
inline constexpr int kNoiseTypeCount = 5;
inline const char *const kWaveSetLabels[] = {"Classic", "Character"};
inline constexpr int kWaveSetCount = 2;
inline const char *const kFilterTypeLabels[] = {"LP 24", "LP 12", "BP 12", "HP 12", "Notch"};
inline constexpr int kFilterTypeCount = 5;

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Wave"), STR16("Wave"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kWaveCount - 1), 3.0, kWaveLabels, kWaveCount},
    {STR16("Morph"), STR16("Morph"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
    {STR16("Cutoff"), STR16("Cutoff"), STR16(""), Scale::Exponential, Display::Frequency, 80.0, 16000.0, 5000.0},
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
    {STR16("Shape"), STR16("Shape"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kShapeCount - 1), 0.0, kShapeLabels, kShapeCount},
    {STR16("Glue"), STR16("Glue"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Presence"), STR16("Presence"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Chorus"), STR16("Chorus"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Chord"), STR16("Chord"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kChordCount - 1), 0.0, kChordLabels, kChordCount},
    {STR16("Sub Root"), STR16("Sub Root"), STR16("st"), Scale::Linear, Display::Number, -24.0, 24.0, 0.0},
    {STR16("Warp"), STR16("Warp"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kWarpCount - 1), 0.0, kWarpLabels, kWarpCount},
    {STR16("Warp Amt"), STR16("Warp Amt"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Sub Shape"), STR16("Sub Shape"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kSubShapeCount - 1), 0.0, kSubShapeLabels, kSubShapeCount},
    {STR16("Noise Type"), STR16("Noise"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kNoiseTypeCount - 1), 0.0, kNoiseTypeLabels, kNoiseTypeCount},
    {STR16("Noise Level"), STR16("Noise Lvl"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Noise Pitch"), STR16("Noise Pitch"), STR16(""), Scale::Exponential, Display::Frequency, 100.0, 16000.0, 16000.0},
    {STR16("Noise Width"), STR16("Noise Width"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Osc Oct"), STR16("Osc Oct"), STR16("oct"), Scale::Linear, Display::Number, -2.0, 2.0, 0.0,
     nullptr, 0, 1.0},
    {STR16("Osc Fine"), STR16("Osc Fine"), STR16("ct"), Scale::Linear, Display::Number, -100.0, 100.0, 0.0,
     nullptr, 0, 1.0},
    // Page 5: character controls
    {STR16("Wave Set"), STR16("Wave Set"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kWaveSetCount - 1), 0.0, kWaveSetLabels, kWaveSetCount},
    {STR16("Filter Type"), STR16("Filter"), STR16(""), Scale::Linear, Display::Choice, 0.0,
     static_cast<double>(kFilterTypeCount - 1), 0.0, kFilterTypeLabels, kFilterTypeCount},
    {STR16("Pitch EG"), STR16("Pitch EG"), STR16("st"), Scale::Linear, Display::Number, -24.0, 24.0, 0.0,
     nullptr, 0, 1.0},
    {STR16("Pitch Decay"), STR16("Pitch Dcy"), STR16(""), Scale::Exponential, Display::Time, 0.001, 2.0, 0.04},
    {STR16("Mod Drive"), STR16("Mod Drive"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Mod Presence"), STR16("Mod Pres"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("Mod Unison"), STR16("Mod Uni"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.0},
    {STR16("LFO Pitch"), STR16("LFO Pitch"), STR16("st"), Scale::Linear, Display::Number, 0.0, 12.0, 0.0,
     nullptr, 0, 1.0},
}};

} // namespace snarl
