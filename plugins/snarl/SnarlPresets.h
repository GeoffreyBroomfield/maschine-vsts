#pragma once

#include "SnarlEngine.h"

#include <array>

namespace snarl {

struct Preset
{
    const char *name;
    Settings settings;
};

inline constexpr int kPresetCount = 16;

inline const char *const kPresetNames[kPresetCount] = {
    "Init",    "Wub 1/8",  "Wub 1/16",  "Optimus",      "Vowel Lead", "Reese",      "Fold Bass", "Acid Pulse",
    "Saw Pluck", "Sync Pluck", "Super Lead", "Rave Stab", "Electro Stab", "House Bass", "Siren", "Dirty Reese",
};

inline const std::array<Preset, kPresetCount> kPresets = {{
    {"Init", Settings{3.f, 0.35f, 3500.f, 0.15f, 0.15f, 0.35f, 0.15f, 0.78f, 3.f, 0.00f, 0.f, 0.25f,
                      0.004f, 0.400f, 0.55f, 0.25f}},
    {"Wub 1/8", Settings{5.f, 0.48f, 1600.f, 0.32f, 0.78f, 0.18f, 0.38f, 0.78f, 3.f, 0.78f, 0.f, 0.12f,
                         0.002f, 0.320f, 0.85f, 0.16f}},
    {"Wub 1/16", Settings{5.f, 0.62f, 2100.f, 0.40f, 0.88f, 0.12f, 0.30f, 0.76f, 5.f, 0.85f, 1.f, 0.10f,
                          0.001f, 0.220f, 0.90f, 0.12f}},
    {"Optimus", Settings{4.f, 0.52f, 2300.f, 0.28f, 0.92f, 0.10f, 0.32f, 0.78f, 6.f, 0.70f, 0.f, 0.08f,
                         0.001f, 0.250f, 0.92f, 0.12f}},
    {"Vowel Lead", Settings{4.f, 0.58f, 5200.f, 0.22f, 0.65f, 0.25f, 0.12f, 0.76f, 4.f, 0.52f, 1.f, 0.15f,
                            0.003f, 0.350f, 0.78f, 0.22f}},
    {"Reese", Settings{3.f, 0.55f, 1300.f, 0.35f, 0.62f, 0.72f, 0.42f, 0.78f, 3.f, 0.00f, 0.f, 0.28f,
                       0.004f, 0.500f, 0.82f, 0.28f}},
    {"Fold Bass", Settings{6.f, 0.55f, 1200.f, 0.38f, 0.68f, 0.20f, 0.52f, 0.80f, 3.f, 0.28f, 1.f, 0.50f,
                           0.003f, 0.280f, 0.62f, 0.18f}},
    {"Acid Pulse", Settings{1.f, 0.40f, 700.f, 0.78f, 0.58f, 0.00f, 0.28f, 0.78f, 3.f, 0.00f, 0.f, 0.75f,
                            0.001f, 0.180f, 0.15f, 0.12f}},
    {"Saw Pluck", Settings{3.f, 0.35f, 4200.f, 0.20f, 0.22f, 0.55f, 0.10f, 0.78f, 3.f, 0.00f, 0.f, 0.52f,
                           0.001f, 0.180f, 0.05f, 0.12f}},
    {"Sync Pluck", Settings{2.f, 0.55f, 5200.f, 0.25f, 0.35f, 0.42f, 0.05f, 0.76f, 3.f, 0.00f, 0.f, 0.58f,
                            0.001f, 0.200f, 0.05f, 0.12f}},
    {"Super Lead", Settings{3.f, 0.80f, 7000.f, 0.15f, 0.25f, 0.95f, 0.05f, 0.75f, 3.f, 0.00f, 0.f, 0.16f,
                            0.012f, 0.400f, 0.78f, 0.35f}},
    {"Rave Stab", Settings{2.f, 0.35f, 5000.f, 0.30f, 0.52f, 0.60f, 0.08f, 0.78f, 3.f, 0.00f, 0.f, 0.42f,
                           0.001f, 0.220f, 0.00f, 0.16f}},
    {"Electro Stab", Settings{1.f, 0.55f, 3600.f, 0.35f, 0.48f, 0.45f, 0.16f, 0.78f, 3.f, 0.00f, 0.f, 0.45f,
                              0.001f, 0.250f, 0.08f, 0.18f}},
    {"House Bass", Settings{1.f, 0.25f, 950.f, 0.25f, 0.36f, 0.12f, 0.55f, 0.80f, 3.f, 0.00f, 0.f, 0.38f,
                            0.002f, 0.300f, 0.55f, 0.15f}},
    {"Siren", Settings{2.f, 0.40f, 6000.f, 0.42f, 0.42f, 0.50f, 0.08f, 0.76f, 2.f, 0.55f, 0.f, 0.22f,
                       0.004f, 0.350f, 0.80f, 0.25f}},
    {"Dirty Reese", Settings{3.f, 0.65f, 1100.f, 0.38f, 0.74f, 0.82f, 0.45f, 0.78f, 0.f, 0.18f, 0.f, 0.25f,
                             0.003f, 0.500f, 0.84f, 0.26f}},
}};

} // namespace snarl
