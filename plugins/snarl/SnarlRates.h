#pragma once

namespace snarl {

inline constexpr int kLfoRateCount = 8;
inline constexpr double kBeatsPerCycle[kLfoRateCount] = {4.0, 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125};

inline constexpr int kLfoShapeCount = 4;

} // namespace snarl
