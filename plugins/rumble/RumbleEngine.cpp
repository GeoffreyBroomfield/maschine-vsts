#include "RumbleEngine.h"

#include "dsp/Math.h"
#include "dsp/Saturation.h"

#include <algorithm>
#include <cmath>

namespace rumble {

namespace {

constexpr float kSmoothingSeconds = 0.03f;
constexpr float kOutputTrim = 1.0f;
constexpr float kLineFactors[4] = {1.0f, 1.31f, 1.63f, 1.97f};
constexpr float kDiffuserWeights[2] = {0.55f, 0.55f};

} // namespace

void Engine::prepare(double sampleRate)
{
    sampleRate_ = static_cast<float>(sampleRate);
    controlRate_ = sampleRate_ / kControlSamples;

    for (lab::dsp::Smoother *smoother : {&size_, &decay_, &toneOctaves_, &predelay_, &drive_, &width_, &mix_, &level_})
        smoother->setTime(kSmoothingSeconds, controlRate_);

    predelayLine_.prepare(static_cast<size_t>(0.10f * sampleRate_) + 4);
    diffuserA_.prepare(static_cast<size_t>(0.015f * sampleRate_) + 4);
    diffuserB_.prepare(static_cast<size_t>(0.020f * sampleRate_) + 4);
    for (lab::dsp::DelayLine &line : lines_)
        line.prepare(static_cast<size_t>(0.12f * sampleRate_) + 4);

    reset();
}

void Engine::reset()
{
    predelayLine_.clear();
    diffuserA_.clear();
    diffuserB_.clear();
    for (lab::dsp::DelayLine &line : lines_)
        line.clear();
    for (lab::dsp::OnePole &damper : dampers_)
        damper.reset();
    framesToControl_ = 0;
}

void Engine::setSettings(const Settings &settings)
{
    settings_ = settings;
}

void Engine::updateControl(bool snap)
{
    const float toneTarget = std::log2(std::clamp(settings_.toneHz, 120.f, 16000.f));
    if (snap) {
        size_.reset(settings_.size);
        decay_.reset(settings_.decay);
        toneOctaves_.reset(toneTarget);
        predelay_.reset(settings_.predelayMs);
        drive_.reset(settings_.drive);
        width_.reset(settings_.width);
        mix_.reset(settings_.mix);
        level_.reset(settings_.level);
    }
    lastSize_ = size_.next(settings_.size);
    lastDecay_ = decay_.next(settings_.decay);
    lastToneOctaves_ = toneOctaves_.next(toneTarget);
    lastPredelay_ = predelay_.next(settings_.predelayMs);
    lastDrive_ = drive_.next(settings_.drive);
    lastWidth_ = width_.next(settings_.width);
    lastMix_ = mix_.next(settings_.mix);
    lastLevel_ = level_.next(settings_.level);

    const float cutoffHz = std::clamp(std::exp2(lastToneOctaves_), 120.f, 0.24f * sampleRate_);
    for (lab::dsp::OnePole &damper : dampers_)
        damper.setCutoff(cutoffHz, sampleRate_);
}

void Engine::process(const float *inLeft, const float *inRight, float *outLeft, float *outRight, int frames)
{
    while (frames > 0) {
        if (framesToControl_ == 0) {
            updateControl(false);
            framesToControl_ = kControlSamples;
        }
        const int count = std::min(frames, framesToControl_);

        const float baseSeconds = 0.008f + 0.040f * lastSize_;
        const float decayGain = 0.25f + 0.72f * std::clamp(lastDecay_, 0.2f, 0.97f);
        const float predelaySamples = std::max(1.f, lastPredelay_ * 0.001f * sampleRate_);
        const int predelayWhole = static_cast<int>(predelaySamples);
        const float predelayFrac = predelaySamples - static_cast<float>(predelayWhole);
        const int diffuserADelay = static_cast<int>(0.0047f * sampleRate_);
        const int diffuserBDelay = static_cast<int>(0.0103f * sampleRate_);

        for (int i = 0; i < count; ++i) {
            const float dryLeft = inLeft[i];
            const float dryRight = inRight[i];
            const float input = 0.5f * (dryLeft + dryRight);

            predelayLine_.write(input);
            const float predelayed = predelayWhole >= 1 ? predelayLine_.read(predelayWhole, predelayFrac) : input;
            float diffused = diffuserA_.process(predelayed, kDiffuserWeights[0], diffuserADelay);
            diffused = diffuserB_.process(diffused, kDiffuserWeights[1], diffuserBDelay);

            float out[4] = {};
            for (int line = 0; line < 4; ++line) {
                const float seconds = baseSeconds * kLineFactors[line];
                const float delay = std::max(1.f, seconds * sampleRate_);
                const int whole = static_cast<int>(delay);
                out[line] = lines_[line].read(whole, delay - static_cast<float>(whole));
            }
            for (int line = 0; line < 4; ++line)
                out[line] = dampers_[line].lowpass(out[line]);

            const float sum = out[0] + out[1] + out[2] + out[3];
            for (int line = 0; line < 4; ++line) {
                const float feedback = (out[line] - 0.5f * sum) * decayGain;
                lines_[line].write(diffused * 0.35f + feedback);
            }

            const float a = 0.5f * (out[0] + out[2]);
            const float b = 0.5f * (out[1] + out[3]);
            const float mid = 0.5f * (a + b);
            const float side = 0.5f * (a - b) * lastWidth_;
            float wetLeft = mid + side;
            float wetRight = mid - side;

            const float drive = 1.f + 4.f * lastDrive_;
            const float driveComp = 1.f / (1.f + 1.5f * lastDrive_);
            wetLeft = lab::dsp::tanhPade(wetLeft * drive) * driveComp;
            wetRight = lab::dsp::tanhPade(wetRight * drive) * driveComp;

            const float mix = lastMix_;
            const float level = lastLevel_ * kOutputTrim;
            float resultLeft = (dryLeft * (1.f - mix) + wetLeft * mix) * level;
            float resultRight = (dryRight * (1.f - mix) + wetRight * mix) * level;
            outLeft[i] = lab::dsp::softClip(resultLeft, 0.65f, 0.95f);
            outRight[i] = lab::dsp::softClip(resultRight, 0.65f, 0.95f);
        }

        inLeft += count;
        inRight += count;
        outLeft += count;
        outRight += count;
        frames -= count;
        framesToControl_ -= count;
    }
}

} // namespace rumble
