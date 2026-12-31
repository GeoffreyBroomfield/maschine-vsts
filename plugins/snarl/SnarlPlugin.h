#pragma once

#include "SnarlEngine.h"
#include "SnarlParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace snarl {

inline constexpr uint32_t kStateMagic = lab::vst::stateMagic('S', 'N', 'R', 'L');
inline constexpr uint32_t kStateVersion = 2;

class Plugin : public lab::vst::ParamEffect
{
public:
    Plugin() : ParamEffect(kParams, kStateMagic, kStateVersion) {}

    static Steinberg::FUnknown *createInstance(void *)
    {
        return static_cast<Steinberg::Vst::IAudioProcessor *>(new Plugin);
    }

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown *context) override
    {
        const Steinberg::tresult result = ParamEffect::initialize(context);
        if (result != Steinberg::kResultOk)
            return result;
        addAudioOutput(STR16("Stereo Out"), Steinberg::Vst::SpeakerArr::kStereo);
        addEventInput(STR16("Event In"), 1);
        return Steinberg::kResultOk;
    }

    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement *,
                                                      Steinberg::int32 numIns,
                                                      Steinberg::Vst::SpeakerArrangement *outputs,
                                                      Steinberg::int32 numOuts) override
    {
        if (numIns == 0 && numOuts == 1 && outputs[0] == Steinberg::Vst::SpeakerArr::kStereo)
            return ParamEffect::setBusArrangements(nullptr, 0, outputs, 1);
        return Steinberg::kResultFalse;
    }

    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 size) override
    {
        return size == Steinberg::Vst::kSample32 ? Steinberg::kResultTrue : Steinberg::kResultFalse;
    }

    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup &setup) override
    {
        engine_.prepare(setup.sampleRate);
        return ParamEffect::setupProcessing(setup);
    }

    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) override
    {
        const Steinberg::tresult result = ParamEffect::setActive(state);
        if (result == Steinberg::kResultOk && !state)
            engine_.reset();
        return result;
    }

    Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID id,
                                                      Steinberg::Vst::ParamValue value) override
    {
        const Steinberg::tresult result = ParamEffect::setParamNormalized(id, value);
        if (result == Steinberg::kResultOk && id == kPreset && !suppressPreset_ && std::isfinite(value)) {
            const int index =
                std::clamp(static_cast<int>(std::lround(plain(kPreset))), 0, kPresetCount - 1);
            if (index != activePreset_.load(std::memory_order_relaxed))
                applyPreset(index, true);
        }
        return result;
    }

    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream *state) override
    {
        // Restoring a project must keep every stored edit, even when kPreset still names the
        // factory sound it came from. suppressPreset_ stops setParamNormalized() from treating
        // the state restore as a fresh preset selection.
        const bool previous = suppressPreset_;
        suppressPreset_ = true;
        const Steinberg::tresult result = ParamEffect::setState(state);
        suppressPreset_ = previous;
        if (result == Steinberg::kResultOk)
            activePreset_.store(std::clamp(static_cast<int>(std::lround(plain(kPreset))), 0, kPresetCount - 1),
                                std::memory_order_relaxed);
        return result;
    }

    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData &data) override
    {
        const lab::dsp::ScopedFlushDenormals flushDenormals;
        const double presetBefore = normalized(kPreset);
        applyParameterChanges(data.inputParameterChanges);
        const double presetAfter = normalized(kPreset);
        // A host can send the Preset parameter through the process queue instead of the edit
        // controller. Apply it here without performEdit: setPlainValue() belongs to the UI
        // thread, but the processor still needs the new values for this block.
        if (presetAfter != presetBefore && std::isfinite(presetAfter)) {
            const int index =
                std::clamp(static_cast<int>(std::lround(plain(kPreset))), 0, kPresetCount - 1);
            if (index != activePreset_.load(std::memory_order_relaxed))
                applyPreset(index, false);
        }
        if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2)
            return Steinberg::kResultOk;

        Settings settings;
        settings.wave = static_cast<float>(plain(kWave));
        settings.morph = static_cast<float>(plain(kMorph));
        settings.cutoffHz = static_cast<float>(plain(kCutoff));
        settings.resonance = static_cast<float>(plain(kResonance));
        settings.drive = static_cast<float>(plain(kDrive));
        settings.unison = static_cast<float>(plain(kUnison));
        settings.sub = static_cast<float>(plain(kSub));
        settings.level = static_cast<float>(plain(kLevel));
        settings.lfoRate = static_cast<float>(plain(kLfoRate));
        settings.lfoDepth = static_cast<float>(plain(kLfoDepth));
        settings.lfoShape = static_cast<float>(plain(kLfoShape));
        settings.filterEg = static_cast<float>(plain(kFilterEg));
        settings.attackSeconds = static_cast<float>(plain(kAttack));
        settings.decaySeconds = static_cast<float>(plain(kDecay));
        settings.sustain = static_cast<float>(plain(kSustain));
        settings.releaseSeconds = static_cast<float>(plain(kRelease));
        settings.shape = static_cast<float>(plain(kShape));
        settings.glue = static_cast<float>(plain(kGlue));
        settings.presence = static_cast<float>(plain(kPresence));
        settings.chorus = static_cast<float>(plain(kChorus));
        settings.chord = static_cast<float>(plain(kChord));
        settings.subRoot = static_cast<float>(plain(kSubRoot));
        settings.warp = static_cast<float>(plain(kWarp));
        settings.warpAmount = static_cast<float>(plain(kWarpAmount));
        settings.subShape = static_cast<float>(plain(kSubShape));
        settings.noiseType = static_cast<float>(plain(kNoiseType));
        settings.noiseLevel = static_cast<float>(plain(kNoiseLevel));
        settings.noisePitch = static_cast<float>(plain(kNoisePitch));
        settings.noiseWidth = static_cast<float>(plain(kNoiseWidth));
        settings.oscOct = static_cast<float>(plain(kOscOct));
        settings.oscFine = static_cast<float>(plain(kOscFine));
        settings.waveSet = static_cast<float>(plain(kWaveSet));
        settings.filterType = static_cast<float>(plain(kFilterType));
        settings.pitchEg = static_cast<float>(plain(kPitchEg));
        settings.pitchDecaySeconds = static_cast<float>(plain(kPitchDecay));
        settings.modDrive = static_cast<float>(plain(kModDrive));
        settings.modPresence = static_cast<float>(plain(kModPresence));
        settings.modUnison = static_cast<float>(plain(kModUnison));
        settings.lfoPitch = static_cast<float>(plain(kLfoPitch));
        engine_.setSettings(settings);

        double tempo = 0.0;
        double projectTimeMusic = 0.0;
        bool tempoValid = false;
        bool timeValid = false;
        if (data.processContext) {
            const Steinberg::Vst::ProcessContext &context = *data.processContext;
            tempoValid = (context.state & Steinberg::Vst::ProcessContext::kTempoValid) != 0;
            timeValid = (context.state & Steinberg::Vst::ProcessContext::kProjectTimeMusicValid) != 0;
            tempo = context.tempo;
            projectTimeMusic = context.projectTimeMusic;
        }
        engine_.setTransport(static_cast<float>(tempo), tempoValid, projectTimeMusic, timeValid);

        float *left = data.outputs[0].channelBuffers32[0];
        float *right = data.outputs[0].channelBuffers32[1];
        Steinberg::Vst::IEventList *events = data.inputEvents;
        const Steinberg::int32 numEvents = events ? events->getEventCount() : 0;
        Steinberg::int32 position = 0;
        bool silent = true;
        for (Steinberg::int32 i = 0; i <= numEvents; ++i) {
            Steinberg::Vst::Event event{};
            Steinberg::int32 until = data.numSamples;
            if (i < numEvents) {
                if (events->getEvent(i, event) != Steinberg::kResultOk)
                    continue;
                until = std::clamp(event.sampleOffset, position, data.numSamples);
            }
            if (until > position)
                silent = engine_.render(left + position, right + position, until - position) && silent;
            position = until;
            if (i < numEvents) {
                if (event.type == Steinberg::Vst::Event::kNoteOnEvent) {
                    if (event.noteOn.velocity > 0.f)
                        engine_.noteOn(event.noteOn.pitch, event.noteOn.noteId, event.noteOn.velocity);
                    else
                        engine_.noteOff(event.noteOn.pitch, event.noteOn.noteId);
                } else if (event.type == Steinberg::Vst::Event::kNoteOffEvent) {
                    engine_.noteOff(event.noteOff.pitch, event.noteOff.noteId);
                }
            }
        }
        data.outputs[0].silenceFlags = silent ? 0x3 : 0;
        return Steinberg::kResultOk;
    }

private:
    void applyPreset(int index, bool notifyHost)
    {
        if (index < 0 || index >= kPresetCount)
            return;
        const Settings &s = kPresets[index].settings;
        const bool previous = suppressPreset_;
        if (notifyHost)
            suppressPreset_ = true;
        auto put = [&](Steinberg::Vst::ParamID id, double plain) {
            if (notifyHost)
                setPlainValue(id, plain);
            else
                setPlainValueRaw(id, plain);
        };
        put(kWave, s.wave);
        put(kMorph, s.morph);
        put(kCutoff, s.cutoffHz);
        put(kResonance, s.resonance);
        put(kDrive, s.drive);
        put(kUnison, s.unison);
        put(kSub, s.sub);
        put(kLevel, s.level);
        put(kLfoRate, s.lfoRate);
        put(kLfoDepth, s.lfoDepth);
        put(kLfoShape, s.lfoShape);
        put(kFilterEg, s.filterEg);
        put(kAttack, s.attackSeconds);
        put(kDecay, s.decaySeconds);
        put(kSustain, s.sustain);
        put(kRelease, s.releaseSeconds);
        put(kShape, s.shape);
        put(kGlue, s.glue);
        put(kPresence, s.presence);
        put(kChorus, s.chorus);
        put(kChord, s.chord);
        put(kSubRoot, s.subRoot);
        put(kWarp, s.warp);
        put(kWarpAmount, s.warpAmount);
        put(kSubShape, s.subShape);
        put(kNoiseType, s.noiseType);
        put(kNoiseLevel, s.noiseLevel);
        put(kNoisePitch, s.noisePitch);
        put(kNoiseWidth, s.noiseWidth);
        put(kOscOct, s.oscOct);
        put(kOscFine, s.oscFine);
        put(kWaveSet, s.waveSet);
        put(kFilterType, s.filterType);
        put(kPitchEg, s.pitchEg);
        put(kPitchDecay, s.pitchDecaySeconds);
        put(kModDrive, s.modDrive);
        put(kModPresence, s.modPresence);
        put(kModUnison, s.modUnison);
        put(kLfoPitch, s.lfoPitch);
        put(kPreset, index);
        if (notifyHost)
            suppressPreset_ = previous;
        activePreset_.store(index, std::memory_order_relaxed);
    }

    Engine engine_;
    std::atomic<int> activePreset_{0};
    bool suppressPreset_ = false;
};

} // namespace snarl
