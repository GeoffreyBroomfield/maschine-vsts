#include "SnarlWavetable.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace snarl {

namespace {

constexpr int kMaxHarmonics = kMipHarmonics[0];
constexpr float kTwoPi = 2.f * 3.14159265358979323846f;

struct TrigTable
{
    std::array<float, kTableSize> cos{};
    std::array<float, kTableSize> sin{};
};

const TrigTable &trig()
{
    static const TrigTable table = [] {
        TrigTable t;
        for (int i = 0; i < kTableSize; ++i) {
            const float angle = kTwoPi * static_cast<float>(i) / static_cast<float>(kTableSize);
            t.cos[i] = std::cos(angle);
            t.sin[i] = std::sin(angle);
        }
        return t;
    }();
    return table;
}

float frac(float x) { return x - std::floor(x); }

float saw(float t, float phase, float ratio = 1.f) { return 2.f * frac(ratio * t + phase) - 1.f; }

float triangle(float t)
{
    const float p = frac(t);
    return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
}

float pulse(float t, float duty)
{
    const float p = frac(t);
    return p < duty ? 1.f : -1.f;
}

float fold(float x)
{
    while (x > 1.f)
        x = 2.f - x;
    while (x < -1.f)
        x = -2.f - x;
    return x;
}

float basicWave(int frame, float t)
{
    switch (frame) {
    case 0: return std::sin(kTwoPi * t);
    case 1: return triangle(t);
    case 2: return saw(t, 0.f);
    case 3: return pulse(t, 0.50f);
    case 4: return pulse(t, 0.35f);
    case 5: return pulse(t, 0.22f);
    case 6: return pulse(t, 0.12f);
    default: return pulse(t, 0.05f);
    }
}

float pulseWave(int frame, float t)
{
    static constexpr float kDuties[kNumFrames] = {0.50f, 0.42f, 0.34f, 0.27f, 0.21f, 0.15f, 0.10f, 0.05f};
    return pulse(t, kDuties[frame]);
}

float syncWave(int frame, float t)
{
    static constexpr float kRatios[kNumFrames] = {1.0f, 1.37f, 1.83f, 2.41f, 3.13f, 4.07f, 5.23f, 6.71f};
    return 2.f * frac(kRatios[frame] * t) - 1.f;
}

float sawWaveBank(int frame, float t)
{
    const int layers = frame + 1;
    float sum = 0.f;
    float norm = 0.f;
    for (int ratio = 1; ratio <= layers; ++ratio) {
        const float gain = 1.f / std::sqrt(static_cast<float>(ratio));
        sum += gain * saw(t, 0.f, static_cast<float>(ratio));
        norm += gain;
    }
    return sum / norm;
}

float formantWave(int frame, float t)
{
    struct Vowel
    {
        float f1;
        float f2;
        float f3;
    };
    static constexpr Vowel kVowels[kNumFrames] = {
        {10.8f, 18.5f, 35.8f}, {9.4f, 23.4f, 37.0f}, {8.2f, 28.3f, 38.2f}, {6.4f, 31.7f, 42.2f},
        {4.6f, 35.2f, 46.3f}, {6.7f, 24.0f, 41.7f}, {8.8f, 12.9f, 37.1f}, {4.6f, 13.4f, 34.5f},
    };
    const Vowel &v = kVowels[frame];
    float sum = 0.f;
    for (int n = 1; n <= kMaxHarmonics; ++n) {
        const float fn = static_cast<float>(n);
        const float p1 = std::exp(-0.5f * ((fn - v.f1) / 2.0f) * ((fn - v.f1) / 2.0f));
        const float p2 = 0.75f * std::exp(-0.5f * ((fn - v.f2) / 3.0f) * ((fn - v.f2) / 3.0f));
        const float p3 = 0.50f * std::exp(-0.5f * ((fn - v.f3) / 3.8f) * ((fn - v.f3) / 3.8f));
        const float amp = 0.10f / fn + p1 + p2 + p3;
        sum += amp * std::sin(kTwoPi * fn * t + 0.37f * fn * fn);
    }
    return sum;
}

float growlWave(int frame, float t)
{
    static constexpr float kIndex[kNumFrames] = {0.0f, 0.8f, 1.8f, 3.0f, 4.5f, 6.2f, 8.2f, 10.5f};
    const float fm = std::sin(kTwoPi * t + kIndex[frame] * std::sin(kTwoPi * 3.f * t));
    return 0.65f * saw(t, 0.f) + 0.55f * fm;
}

float foldWaveBank(int frame, float t)
{
    static constexpr float kGain[kNumFrames] = {1.0f, 1.8f, 2.8f, 4.0f, 5.5f, 7.5f, 10.0f, 13.0f};
    return 0.55f * fold(kGain[frame] * std::sin(kTwoPi * t)) + 0.45f * saw(t, 0.f);
}

float characterBasic(int frame, float t)
{
    static constexpr float kDuties[kNumFrames] = {0.50f, 0.46f, 0.40f, 0.34f, 0.27f, 0.20f, 0.13f, 0.06f};
    switch (frame) {
    case 0: return std::sin(kTwoPi * t);
    case 1: return triangle(t);
    case 2: return 0.58f * triangle(t) + 0.42f * saw(t, 0.f);
    case 3: return saw(t, 0.f);
    case 4: return fold(1.65f * std::sin(kTwoPi * t));
    case 5: return pulse(t, kDuties[5]);
    case 6: return pulse(t, kDuties[6]);
    default: return 0.62f * saw(t, 0.f) + 0.38f * std::sin(kTwoPi * 4.f * t + 0.7f);
    }
}

float characterPulse(int frame, float t)
{
    static constexpr float kDuties[kNumFrames] = {0.48f, 0.40f, 0.32f, 0.25f, 0.18f, 0.12f, 0.08f, 0.04f};
    const float p = pulse(t, kDuties[frame]);
    const float p2 = pulse(frac(t + 0.25f), std::max(0.03f, kDuties[frame] * 0.5f));
    return 0.76f * p + 0.24f * p2;
}

float characterSync(int frame, float t)
{
    static constexpr float kRatios[kNumFrames] = {1.0f, 1.50f, 2.50f, 3.80f, 5.50f, 8.00f, 12.00f, 18.0f};
    return 0.82f * saw(t, 0.f, kRatios[frame]) + 0.18f * saw(t, 0.13f, kRatios[frame] * 0.5f);
}

float characterSaw(int frame, float t)
{
    static constexpr float kRatios[kNumFrames] = {1.0f, 2.0f, 3.0f, 6.0f, 8.0f, 11.0f, 15.0f, 22.0f};
    float sum = 0.f;
    float norm = 0.f;
    for (int i = 0; i <= frame; ++i) {
        const float gain = 1.f / std::sqrt(static_cast<float>(i + 1));
        sum += gain * saw(t, 0.07f * static_cast<float>(i), kRatios[i]);
        norm += gain;
    }
    return sum / norm;
}

float characterFormant(int frame, float t)
{
    struct Vowel
    {
        float f1;
        float f2;
        float f3;
    };
    static constexpr Vowel kVowels[kNumFrames] = {
        {3.0f, 9.0f, 19.0f}, {5.0f, 15.0f, 27.0f}, {7.0f, 22.0f, 33.0f}, {9.0f, 29.0f, 38.0f},
        {11.0f, 35.0f, 45.0f}, {6.0f, 17.0f, 31.0f}, {4.0f, 11.0f, 25.0f}, {2.0f, 7.0f, 17.0f},
    };
    const Vowel &v = kVowels[frame];
    float sum = 0.f;
    for (int n = 1; n <= kMaxHarmonics; ++n) {
        const float fn = static_cast<float>(n);
        const float p1 = std::exp(-0.5f * ((fn - v.f1) / 1.25f) * ((fn - v.f1) / 1.25f));
        const float p2 = 0.85f * std::exp(-0.5f * ((fn - v.f2) / 1.9f) * ((fn - v.f2) / 1.9f));
        const float p3 = 0.65f * std::exp(-0.5f * ((fn - v.f3) / 2.5f) * ((fn - v.f3) / 2.5f));
        const float amp = 0.16f / fn + p1 + p2 + p3;
        sum += amp * std::sin(kTwoPi * fn * t + 0.23f * fn * fn);
    }
    return sum;
}

float characterGrowl(int frame, float t)
{
    static constexpr float kRatios[kNumFrames] = {1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f};
    static constexpr float kIndex[kNumFrames] = {0.25f, 0.9f, 1.8f, 3.0f, 4.4f, 6.2f, 8.4f, 11.0f};
    const float fm = std::sin(kTwoPi * t + kIndex[frame] * std::sin(kTwoPi * kRatios[frame] * t));
    return 0.48f * saw(t, 0.f) + 0.52f * fm;
}

float characterFold(int frame, float t)
{
    static constexpr float kGain[kNumFrames] = {1.4f, 2.2f, 3.4f, 5.0f, 7.2f, 10.0f, 14.0f, 19.0f};
    const float carrier = std::sin(kTwoPi * t) + 0.16f * static_cast<float>(frame % 3 - 1);
    return 0.62f * fold(kGain[frame] * carrier) + 0.38f * triangle(t);
}

float characterWave(int bank, int frame, float t)
{
    switch (bank) {
    case 0: return characterBasic(frame, t);
    case 1: return characterPulse(frame, t);
    case 2: return characterSync(frame, t);
    case 3: return characterSaw(frame, t);
    case 4: return characterFormant(frame, t);
    case 5: return characterGrowl(frame, t);
    default: return characterFold(frame, t);
    }
}

float sourceSample(int bank, int frame, float t)
{
    switch (bank) {
    case 0: return basicWave(frame, t);
    case 1: return pulseWave(frame, t);
    case 2: return syncWave(frame, t);
    case 3: return sawWaveBank(frame, t);
    case 4: return formantWave(frame, t);
    case 5: return growlWave(frame, t);
    case 6: return foldWaveBank(frame, t);
    default: return characterWave(bank - kNumBanks, frame, t);
    }
}

std::size_t tableIndex(int bank, int frame, int mip)
{
    return (((static_cast<std::size_t>(bank) * kNumFrames + static_cast<std::size_t>(frame)) * kNumMips
             + static_cast<std::size_t>(mip))
            * (kTableSize + 1));
}

} // namespace

WavetableSet::WavetableSet()
{
    const TrigTable &t = trig();
    constexpr float kNormalize = 2.f / static_cast<float>(kTableSize);

    std::array<float, kTableSize> source{};
    std::array<float, kMaxHarmonics + 1> cosine{};
    std::array<float, kMaxHarmonics + 1> sine{};

    for (int bank = 0; bank < kNumTableBanks; ++bank) {
        for (int frame = 0; frame < kNumFrames; ++frame) {
            for (int i = 0; i < kTableSize; ++i)
                source[i] = sourceSample(bank, frame, static_cast<float>(i) / static_cast<float>(kTableSize));

            cosine.fill(0.f);
            sine.fill(0.f);
            for (int n = 1; n <= kMaxHarmonics; ++n) {
                double c = 0.0;
                double s = 0.0;
                for (int i = 0; i < kTableSize; ++i) {
                    const int k = (n * i) % kTableSize;
                    c += static_cast<double>(source[i]) * t.cos[k];
                    s += static_cast<double>(source[i]) * t.sin[k];
                }
                cosine[n] = static_cast<float>(c * kNormalize);
                sine[n] = static_cast<float>(s * kNormalize);
            }

            for (int mip = 0; mip < kNumMips; ++mip) {
                float *out = data_.data() + tableIndex(bank, frame, mip);
                std::fill(out, out + kTableSize, 0.f);
                const int harmonics = kMipHarmonics[mip];
                for (int n = 1; n <= harmonics; ++n) {
                    const float c = cosine[n];
                    const float s = sine[n];
                    for (int i = 0; i < kTableSize; ++i) {
                        const int k = (n * i) % kTableSize;
                        out[i] += c * t.cos[k] + s * t.sin[k];
                    }
                }
                float peak = 0.f;
                for (int i = 0; i < kTableSize; ++i)
                    peak = std::max(peak, std::fabs(out[i]));
                const float scale = peak > 1e-6f ? 0.9f / peak : 1.f;
                for (int i = 0; i < kTableSize; ++i)
                    out[i] *= scale;
                out[kTableSize] = out[0];
            }
        }
    }
}

const float *WavetableSet::table(int bank, int frame, int mip) const
{
    return data_.data() + tableIndex(bank, frame, mip);
}

const WavetableSet &wavetables()
{
    static const WavetableSet set;
    return set;
}

int mipForIncrement(float inc)
{
    if (!(inc > 0.f))
        return kNumMips - 1;
    const int maxHarmonic = static_cast<int>(0.45f / inc);
    for (int mip = 0; mip < kNumMips; ++mip) {
        if (kMipHarmonics[mip] <= maxHarmonic)
            return mip;
    }
    return kNumMips - 1;
}

} // namespace snarl
