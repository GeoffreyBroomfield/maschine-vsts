#pragma once

namespace afterglow {

enum Wave : int {
    kSawSaw = 0,
    kSawSqr,
    kPulse,
    kTriSaw,
    kSineSine,
    kSawSub,
    kSawTri,
    // Appended after the original seven choices so old state values keep their ids.
    kSqrSqr,
    kSqrSub,
    kSqrOct,
    kTriTri,
    kTriSub,
    kSineTri,
    kSineSaw,
    kSineSub,
    kSawOct,
    kWaveCount
};

inline constexpr bool isSubWave(int wave)
{
    return wave == kSawSub || wave == kSqrSub || wave == kTriSub || wave == kSineSub;
}

inline constexpr bool isOctaveWave(int wave)
{
    return wave == kSqrOct || wave == kSawOct;
}

} // namespace afterglow
