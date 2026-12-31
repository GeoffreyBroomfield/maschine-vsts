#pragma once

#include "SnarlEngine.h"

#include <array>

namespace snarl {

struct Preset
{
    const char *name;
    Settings settings;
};

inline constexpr int kPresetCount = 45;

inline const char *const kPresetNames[kPresetCount] = {
    "Init",       "Wub 1/8",     "Wub 1/16",  "Dub Scream", "Optimus",     "Vowel Bass", "Vowel Lead",
    "Reese",      "Dirty Reese", "Fold Bass", "Bass House", "Donk Bass",   "Acid Pulse", "Saw Pluck",
    "Sync Pluck", "Super Lead",  "Electro Lead", "Rave Stab", "Electro Stab", "Hoover", "Siren",
    "Bass House Bark", "House Stab", "Future Chords", "Minor Pad", "UKG Pluck", "Future Funk Lead",
    "Synth Brass", "Chord Organ", "Saw Stack", "French Slap Bass", "French Drive Bass", "Disco Pluck Seq",
    "Disco Brass Stab", "Juno Strings", "Nu-Disco Pad", "DX EP Keys", "Talkbox Lead", "French Glide Lead",
    "Sync Lead", "Mirror Pad", "Quantize Pluck", "FM Bell", "Noise Wash", "Sync Funk Bass",
};

// Presets that stop before the appended warp, sub-shape, noise or oscillator fields
// intentionally take the neutral Settings defaults for those omitted trailing fields.
inline const std::array<Preset, kPresetCount> kPresets = {{
    {"Init", Settings{3.f, 0.35f, 5000.f, 0.15f, 0.20f, 0.35f, 0.12f, 0.78f, 3.f, 0.00f, 0.f, 0.25f,
                      0.004f, 0.400f, 0.55f, 0.25f}},
    {"Wub 1/8", Settings{5.f, 0.60f, 4800.f, 0.28f, 0.82f, 0.20f, 0.35f, 0.78f, 3.f, 0.78f, 0.f, 0.10f,
                         0.002f, 0.300f, 0.85f, 0.16f}},
    {"Wub 1/16", Settings{5.f, 0.75f, 6000.f, 0.35f, 0.90f, 0.15f, 0.25f, 0.76f, 5.f, 0.85f, 1.f, 0.08f,
                          0.001f, 0.220f, 0.90f, 0.12f}},
    {"Dub Scream", Settings{5.f, 0.90f, 7500.f, 0.30f, 0.95f, 0.10f, 0.20f, 0.76f, 6.f, 0.75f, 0.f, 0.05f,
                            0.001f, 0.200f, 0.92f, 0.10f}},
    {"Optimus", Settings{5.f, 0.50f, 2200.f, 0.38f, 0.62f, 0.55f, 0.28f, 0.72f, 5.f, 0.40f, 1.f, 0.28f, 0.004f, 0.340f, 0.70f, 0.22f, 0.f, 0.58f, 0.34f, 0.06f, 0.f, 0.f, 2.f, 0.12f, 2.f, 3.f, 0.06f, 8000.f, 0.50f, -1.f, 0.f, 1.f, 2.f, 12.f, 0.025f, 0.25f, 0.30f, 0.22f, 0.f}},
    {"Vowel Bass", Settings{4.f, 0.35f, 5000.f, 0.18f, 0.60f, 0.20f, 0.35f, 0.78f, 3.f, 0.60f, 0.f, 0.10f,
                            0.002f, 0.320f, 0.82f, 0.18f}},
    {"Vowel Lead", Settings{4.f, 0.58f, 10000.f, 0.20f, 0.65f, 0.35f, 0.05f, 0.76f, 4.f, 0.50f, 1.f, 0.15f,
                            0.003f, 0.350f, 0.80f, 0.22f}},
    {"Reese", Settings{3.f, 0.55f, 4000.f, 0.32f, 0.65f, 0.75f, 0.35f, 0.78f, 3.f, 0.00f, 0.f, 0.20f,
                       0.004f, 0.500f, 0.82f, 0.28f}},
    {"Dirty Reese", Settings{3.f, 0.40f, 1100.f, 0.34f, 0.30f, 0.80f, 0.42f, 0.74f, 4.f, 0.14f, 0.f, 0.24f, 0.004f, 0.450f, 0.80f, 0.26f, 0.f, 0.42f, 0.25f, 0.10f, 0.f, -12.f, 0.f, 0.f, 3.f, 0.f, 0.f, 16000.f, 0.f, -1.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.15f, 0.20f, 0.25f, 0.f}},
    {"Fold Bass", Settings{6.f, 0.55f, 4500.f, 0.35f, 0.72f, 0.20f, 0.45f, 0.80f, 3.f, 0.30f, 1.f, 0.40f,
                           0.002f, 0.280f, 0.60f, 0.16f}},
    {"Bass House", Settings{1.f, 0.55f, 6500.f, 0.30f, 0.55f, 0.10f, 0.45f, 0.80f, 3.f, 0.00f, 0.f, 0.45f,
                            0.001f, 0.220f, 0.10f, 0.12f}},
    {"Donk Bass", Settings{1.f, 0.35f, 4200.f, 0.55f, 0.50f, 0.00f, 0.50f, 0.80f, 3.f, 0.00f, 0.f, 0.65f,
                           0.001f, 0.140f, 0.00f, 0.10f}},
    {"Acid Pulse", Settings{1.f, 0.60f, 3200.f, 0.80f, 0.60f, 0.00f, 0.20f, 0.78f, 3.f, 0.00f, 0.f, 0.75f,
                            0.001f, 0.180f, 0.15f, 0.12f}},
    {"Saw Pluck", Settings{3.f, 0.35f, 11000.f, 0.18f, 0.25f, 0.55f, 0.05f, 0.78f, 3.f, 0.00f, 0.f, 0.50f,
                           0.001f, 0.180f, 0.05f, 0.12f}},
    {"Sync Pluck", Settings{2.f, 0.55f, 11500.f, 0.22f, 0.38f, 0.42f, 0.03f, 0.76f, 3.f, 0.00f, 0.f, 0.55f,
                            0.001f, 0.200f, 0.05f, 0.12f}},
    {"Super Lead", Settings{3.f, 0.85f, 14000.f, 0.12f, 0.30f, 0.95f, 0.00f, 0.75f, 3.f, 0.00f, 0.f, 0.15f,
                            0.010f, 0.400f, 0.80f, 0.35f}},
    {"Electro Lead", Settings{2.f, 0.45f, 11000.f, 0.25f, 0.50f, 0.55f, 0.00f, 0.76f, 3.f, 0.00f, 0.f, 0.25f,
                              0.002f, 0.350f, 0.70f, 0.25f}},
    {"Rave Stab", Settings{2.f, 0.35f, 12000.f, 0.28f, 0.55f, 0.65f, 0.05f, 0.78f, 3.f, 0.00f, 0.f, 0.40f,
                           0.001f, 0.220f, 0.00f, 0.16f}},
    {"Electro Stab", Settings{3.f, 0.28f, 1600.f, 0.48f, 0.34f, 0.22f, 0.18f, 0.74f, 3.f, 0.10f, 1.f, 0.40f, 0.001f, 0.220f, 0.12f, 0.14f, 2.f, 0.46f, 0.38f, 0.05f, 0.f, -12.f, 2.f, 0.05f, 0.f, 0.f, 0.f, 16000.f, 0.f, -1.f, 0.f, 1.f, 2.f, 12.f, 0.015f, 0.15f, 0.20f, 0.05f, 0.f}},
    {"Hoover", Settings{3.f, 0.70f, 12000.f, 0.20f, 0.45f, 0.90f, 0.00f, 0.75f, 3.f, 0.00f, 0.f, 0.30f,
                        0.004f, 0.500f, 0.80f, 0.25f}},
    {"Siren", Settings{2.f, 0.40f, 12000.f, 0.40f, 0.45f, 0.50f, 0.00f, 0.76f, 2.f, 0.55f, 0.f, 0.20f,
                       0.004f, 0.350f, 0.80f, 0.25f}},
    {"Bass House Bark", Settings{5.f, 0.42f, 1500.f, 0.30f, 0.52f, 0.26f, 0.52f, 0.74f, 4.f, 0.32f, 1.f, 0.30f, 0.002f, 0.280f, 0.62f, 0.18f, 0.f, 0.46f, 0.32f, 0.04f, 0.f, 0.f, 2.f, 0.06f, 2.f, 0.f, 0.08f, 9000.f, 0.30f, -1.f, 0.f, 1.f, 2.f, 12.f, 0.030f, 0.20f, 0.25f, 0.10f, 0.f}},
    {"House Stab", Settings{1.f, 0.50f, 7200.f, 0.22f, 0.42f, 0.45f, 0.10f, 0.78f, 3.f, 0.00f, 0.f, 0.35f,
                            0.001f, 0.200f, 0.00f, 0.14f, 2.f, 0.48f, 0.58f, 0.28f, 3.f}},
    {"Future Chords", Settings{3.f, 0.55f, 6500.f, 0.16f, 0.32f, 0.72f, 0.00f, 0.74f, 3.f, 0.08f, 0.f, 0.22f,
                               0.018f, 0.800f, 0.68f, 0.85f, 0.f, 0.36f, 0.32f, 0.62f, 7.f}},
    {"Minor Pad", Settings{3.f, 0.45f, 3800.f, 0.18f, 0.18f, 0.88f, 0.00f, 0.72f, 1.f, 0.25f, 0.f, 0.12f,
                           0.120f, 1.200f, 0.82f, 1.60f, 0.f, 0.28f, 0.16f, 0.72f, 4.f}},
    {"UKG Pluck", Settings{1.f, 0.42f, 7600.f, 0.30f, 0.48f, 0.25f, 0.22f, 0.78f, 5.f, 0.20f, 1.f, 0.55f,
                           0.001f, 0.160f, 0.00f, 0.10f, 1.f, 0.52f, 0.60f, 0.18f, 5.f}},
    {"Future Funk Lead", Settings{3.f, 0.38f, 2400.f, 0.18f, 0.30f, 0.38f, 0.12f, 0.74f, 3.f, 0.16f, 1.f, 0.34f, 0.006f, 0.350f, 0.68f, 0.18f, 0.f, 0.32f, 0.22f, 0.22f, 0.f, 0.f, 2.f, 0.07f, 0.f, 0.f, 0.04f, 12000.f, 0.20f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.18f, 0.20f, 0.12f, 0.f}},
    {"Synth Brass", Settings{3.f, 0.50f, 5200.f, 0.22f, 0.35f, 0.58f, 0.00f, 0.76f, 3.f, 0.12f, 1.f, 0.45f,
                             0.025f, 0.550f, 0.72f, 0.38f, 0.f, 0.38f, 0.50f, 0.22f, 3.f}},
    {"Chord Organ", Settings{1.f, 0.32f, 9000.f, 0.15f, 0.25f, 0.35f, 0.12f, 0.78f, 3.f, 0.05f, 0.f, 0.10f,
                             0.001f, 0.300f, 0.55f, 0.25f, 0.f, 0.30f, 0.45f, 0.38f, 3.f}},
    {"Saw Stack", Settings{3.f, 0.95f, 13000.f, 0.10f, 0.45f, 0.95f, 0.00f, 0.74f, 3.f, 0.10f, 1.f, 0.25f,
                           0.004f, 0.550f, 0.80f, 0.45f, 0.f, 0.42f, 0.42f, 0.52f, 1.f}},
    {"French Slap Bass", Settings{3.f, 0.34f, 900.f, 0.28f, 0.38f, 0.35f, 0.42f, 0.74f, 3.f, 0.08f, 1.f, 0.42f, 0.002f, 0.320f, 0.35f, 0.16f, 0.f, 0.42f, 0.28f, 0.06f, 0.f, -12.f, 2.f, 0.06f, 3.f, 1.f, 0.03f, 7000.f, 0.10f, -1.f, 0.f, 1.f, 1.f, 12.f, 0.020f, 0.15f, 0.25f, 0.10f, 0.f}},
    {"French Drive Bass", Settings{3.f, 0.42f, 1200.f, 0.36f, 0.58f, 0.28f, 0.40f, 0.70f, 3.f, 0.06f, 1.f, 0.46f, 0.003f, 0.380f, 0.42f, 0.16f, 0.f, 0.48f, 0.48f, 0.04f, 0.f, -12.f, 2.f, 0.08f, 3.f, 0.f, 0.f, 6000.f, 0.f, -1.f, 0.f, 1.f, 2.f, 12.f, 0.015f, 0.25f, 0.30f, 0.08f, 0.f}},
    {"Disco Pluck Seq", Settings{1.f, 0.32f, 2600.f, 0.30f, 0.28f, 0.20f, 0.10f, 0.76f, 3.f, 0.12f, 1.f, 0.48f, 0.002f, 0.200f, 0.08f, 0.14f, 0.f, 0.32f, 0.18f, 0.25f, 0.f, 0.f, 2.f, 0.08f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 1.f, 12.f, 0.018f, 0.10f, 0.15f, 0.10f, 0.f}},
    {"Disco Brass Stab", Settings{3.f, 0.30f, 2000.f, 0.16f, 0.22f, 0.42f, 0.06f, 0.74f, 3.f, 0.08f, 0.f, 0.42f, 0.015f, 0.360f, 0.60f, 0.24f, 0.f, 0.38f, 0.16f, 0.30f, 3.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.f, 0.15f, 0.10f, 0.f}},
    {"Juno Strings", Settings{3.f, 0.72f, 4800.f, 0.10f, 0.10f, 0.90f, 0.04f, 0.74f, 1.f, 0.10f, 0.f,
                              0.12f, 0.380f, 0.800f, 0.82f, 0.90f, 0.f, 0.36f, 0.12f, 0.88f, 0.f, 0.f}},
    {"Nu-Disco Pad", Settings{3.f, 0.48f, 2800.f, 0.12f, 0.15f, 0.58f, 0.10f, 0.72f, 2.f, 0.12f, 0.f, 0.12f, 0.280f, 1.100f, 0.82f, 1.250f, 0.f, 0.34f, 0.12f, 0.48f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.05f, 8000.f, 0.50f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.05f, 0.12f, 0.25f, 0.f}},
    {"DX EP Keys", Settings{2.f, 0.60f, 6200.f, 0.08f, 0.18f, 0.18f, 0.00f, 0.78f, 2.f, 0.10f, 0.f,
                            0.58f, 0.002f, 0.720f, 0.24f, 0.62f, 0.f, 0.30f, 0.34f, 0.30f, 0.f, 0.f}},
    {"Talkbox Lead", Settings{4.f, 0.48f, 7200.f, 0.30f, 0.36f, 0.24f, 0.04f, 0.76f, 4.f, 0.30f, 0.f, 0.18f, 0.006f, 0.400f, 0.78f, 0.28f, 0.f, 0.46f, 0.40f, 0.22f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 2.f, 0.f, 0.040f, 0.15f, 0.25f, 0.12f, 0.f}},
    {"French Glide Lead", Settings{3.f, 0.52f, 9500.f, 0.18f, 0.40f, 0.64f, 0.00f, 0.75f, 4.f, 0.16f, 1.f, 0.30f, 0.003f, 0.340f, 0.74f, 0.30f, 0.f, 0.46f, 0.32f, 0.20f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 4.f, 0.f, 0.040f, 0.15f, 0.20f, 0.20f, 1.f}},
    {"Sync Lead", Settings{2.f, 0.35f, 4200.f, 0.18f, 0.22f, 0.40f, 0.08f, 0.74f, 3.f, 0.12f, 1.f, 0.28f, 0.004f, 0.320f, 0.72f, 0.22f, 0.f, 0.28f, 0.20f, 0.18f, 0.f, 0.f, 1.f, 0.10f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 4.f, 7.f, 0.020f, 0.15f, 0.20f, 0.15f, 1.f}},
    {"Mirror Pad", Settings{3.f, 0.45f, 3000.f, 0.12f, 0.14f, 0.55f, 0.10f, 0.72f, 2.f, 0.10f, 0.f, 0.10f, 0.500f, 1.200f, 0.85f, 1.80f, 0.f, 0.34f, 0.12f, 0.50f, 0.f, 0.f, 4.f, 0.12f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.08f, 0.15f, 0.25f, 0.f}},
    {"Quantize Pluck", Settings{1.f, 0.40f, 2400.f, 0.30f, 0.20f, 0.35f, 0.15f, 0.78f, 4.f, 0.10f, 0.f, 0.50f, 0.001f, 0.160f, 0.05f, 0.12f, 0.f, 0.35f, 0.20f, 0.10f, 0.f, 0.f, 5.f, 0.10f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 2.f, 12.f, 0.012f, 0.12f, 0.15f, 0.10f, 0.f}},
    {"FM Bell", Settings{2.f, 0.65f, 9500.f, 0.12f, 0.10f, 0.20f, 0.10f, 0.75f, 3.f, 0.08f, 0.f, 0.35f, 0.001f, 0.720f, 0.20f, 0.65f, 0.f, 0.25f, 0.20f, 0.20f, 0.f, 0.f, 6.f, 0.22f, 0.f, 0.f, 0.f, 16000.f, 0.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.10f, 0.20f, 0.20f, 0.f}},
    {"Noise Wash", Settings{0.f, 0.30f, 4800.f, 0.18f, 0.15f, 0.80f, 0.10f, 0.72f, 2.f, 0.20f, 0.f, 0.10f, 0.700f, 1.300f, 0.80f, 1.80f, 0.f, 0.30f, 0.05f, 0.50f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.60f, 4200.f, 0.80f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.040f, 0.05f, 0.10f, 0.30f, 0.f}},
    {"Sync Funk Bass", Settings{3.f, 0.30f, 1000.f, 0.32f, 0.28f, 0.35f, 0.38f, 0.76f, 3.f, 0.08f, 1.f, 0.42f, 0.002f, 0.300f, 0.35f, 0.15f, 0.f, 0.42f, 0.24f, 0.05f, 0.f, -12.f, 1.f, 0.12f, 3.f, 1.f, 0.04f, 6500.f, 0.15f, -1.f, 0.f, 1.f, 2.f, 12.f, 0.020f, 0.15f, 0.25f, 0.10f, 0.f}},
}};

} // namespace snarl
