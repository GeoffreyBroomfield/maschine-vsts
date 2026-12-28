#pragma once

#include "vst/ParamTable.h"

#include "pluginterfaces/base/fstrdefs.h"

#include <array>

namespace soulchords {

enum Param : Steinberg::Vst::ParamID {
    kKey,
    kBank,
    kVoicing,
    kStrum,
    kAttack,
    kRelease,
    kTone,
    kChorus,
    kNumParams
};

using lab::vst::Display;
using lab::vst::Scale;

inline const char *const kBankLabels[] = {"Neo Soul", "RnB", "J-Pop", "Dark"};
inline const char *const kVoicingLabels[] = {"Close", "Drop 2", "Open"};

inline const std::array<lab::vst::ParamSpec, kNumParams> kParams = {{
    {STR16("Key"), STR16("Key"), STR16(""), Scale::Linear, Display::Note, 0.0, 11.0, 0.0},
    {STR16("Bank"), STR16("Bank"), STR16(""), Scale::Linear, Display::Choice, 0.0, 3.0, 0.0, kBankLabels, 4},
    {STR16("Voicing"), STR16("Voicing"), STR16(""), Scale::Linear, Display::Choice, 0.0, 2.0, 0.0,
     kVoicingLabels, 3},
    {STR16("Strum"), STR16("Strum"), STR16(""), Scale::Linear, Display::Milliseconds, 0.0, 120.0, 18.0},
    {STR16("Attack"), STR16("Attack"), STR16(""), Scale::Exponential, Display::Time, 0.005, 2.0, 0.04},
    {STR16("Release"), STR16("Release"), STR16(""), Scale::Exponential, Display::Time, 0.1, 6.0, 1.2},
    {STR16("Tone"), STR16("Tone"), STR16(""), Scale::Exponential, Display::Frequency, 300.0, 9000.0, 2800.0},
    {STR16("Chorus"), STR16("Chorus"), STR16("%"), Scale::Linear, Display::Percent, 0.0, 1.0, 0.35},
}};

} // namespace soulchords
