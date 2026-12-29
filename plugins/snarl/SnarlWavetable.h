#pragma once

#include <array>
#include <cstddef>

namespace snarl {

inline constexpr int kNumBanks = 7;
inline constexpr int kNumFrames = 8;
inline constexpr int kNumMips = 8;
inline constexpr int kTableSize = 1024;

// Harmonic ceilings for the band-limited tables, from the brightest to the safest.
inline constexpr int kMipHarmonics[kNumMips] = {128, 64, 32, 16, 8, 4, 2, 1};

class WavetableSet
{
public:
    WavetableSet();

    const float *table(int bank, int frame, int mip) const;

private:
    std::array<float, kNumBanks * kNumFrames * kNumMips * (kTableSize + 1)> data_{};
};

// Built once per process and shared by every instance: the tables do not depend on the sample rate.
const WavetableSet &wavetables();

// The brightest mip whose highest harmonic stays below a safe fraction of Nyquist.
int mipForIncrement(float inc);

} // namespace snarl
