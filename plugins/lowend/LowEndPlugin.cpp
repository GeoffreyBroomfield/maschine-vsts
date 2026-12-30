#include "LowEndEngine.h"
#include "LowEndParams.h"

#include "dsp/Denormals.h"
#include "vst/PageLock.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <cmath>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace lowend {

const FUID kClassId(0xC9A4D3E2, 0x5F7B6C92, 0x7E2D8A53, 0x7B8F4E36);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "LowEnd";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('L', 'O', 'W', 'E');
constexpr uint32_t kStateVersion = 7;

class alignas(4096) Plugin : public lab::vst::ParamEffect
{
public:
    Plugin() : ParamEffect(kParams, kStateMagic, kStateVersion) { lockInstance(); }
    ~Plugin() override { unlockInstance(); }

    static FUnknown *createInstance(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

    tresult PLUGIN_API initialize(FUnknown *context) override
    {
        const tresult result = ParamEffect::initialize(context);
        if (result != kResultOk)
            return result;
        addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
        addEventInput(STR16("Event In"), 1);
        return kResultOk;
    }

    tresult PLUGIN_API setBusArrangements(SpeakerArrangement *, int32 numIns, SpeakerArrangement *outputs,
                                          int32 numOuts) override
    {
        if (numIns == 0 && numOuts == 1 && outputs[0] == SpeakerArr::kStereo)
            return ParamEffect::setBusArrangements(nullptr, 0, outputs, 1);
        return kResultFalse;
    }

    tresult PLUGIN_API canProcessSampleSize(int32 size) override
    {
        return size == kSample32 ? kResultTrue : kResultFalse;
    }

    tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override
    {
        engine_.prepare(setup.sampleRate);
        return ParamEffect::setupProcessing(setup);
    }

    tresult PLUGIN_API setActive(TBool state) override
    {
        engine_.reset();
        return ParamEffect::setActive(state);
    }

    tresult PLUGIN_API process(ProcessData &data) override
    {
        const lab::dsp::ScopedFlushDenormals flushDenormals;
        applyParameterChanges(data.inputParameterChanges);
        if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2)
            return kResultOk;

        Settings settings;
        settings.mode = static_cast<float>(plain(kMode));
        settings.cutoffHz = static_cast<float>(plain(kCutoff));
        settings.attackSeconds = static_cast<float>(plain(kAttack));
        settings.decaySeconds = static_cast<float>(plain(kDecay));
        settings.sustain = static_cast<float>(plain(kSustain));
        settings.releaseSeconds = static_cast<float>(plain(kRelease));
        settings.glideSeconds = static_cast<float>(plain(kGlide)) * 0.001f;
        settings.drive = static_cast<float>(plain(kDrive));
        settings.sub = static_cast<float>(plain(kSub));
        settings.sub2 = static_cast<float>(plain(kSub2));
        settings.harmonics = static_cast<float>(plain(kHarmonics));
        settings.filterEg = static_cast<float>(plain(kFilterEg));
        settings.filterDecaySeconds = static_cast<float>(plain(kFilterDecay));
        settings.resonance = static_cast<float>(plain(kResonance));
        settings.click = static_cast<float>(plain(kClick));
        settings.level = static_cast<float>(plain(kLevel));
        settings.pitchEgSemitones = static_cast<float>(plain(kPitchEg));
        settings.pitchDecaySeconds = static_cast<float>(plain(kPitchDecay));
        settings.pitchVel = static_cast<float>(plain(kPitchVel));
        settings.filterEgVel = static_cast<float>(plain(kFilterEgVel));
        settings.modeMod = static_cast<float>(plain(kModeMod));
        settings.formant = static_cast<float>(plain(kFormant));
        settings.fold = static_cast<float>(plain(kFold));
        settings.subSplit = static_cast<float>(plain(kSubSplit));
        settings.subRoot = static_cast<float>(plain(kSubRoot));
        settings.sub2Root = static_cast<float>(plain(kSub2Root));
        engine_.setSettings(settings);

        float *left = data.outputs[0].channelBuffers32[0];
        float *right = data.outputs[0].channelBuffers32[1];
        IEventList *events = data.inputEvents;
        const int32 numEvents = events ? events->getEventCount() : 0;
        int32 position = 0;
        bool silent = true;
        for (int32 i = 0; i <= numEvents; ++i) {
            Event event{};
            int32 until = data.numSamples;
            if (i < numEvents) {
                if (events->getEvent(i, event) != kResultOk)
                    continue;
                until = std::clamp(event.sampleOffset, position, data.numSamples);
            }
            if (until > position)
                silent = engine_.render(left + position, right + position, until - position) && silent;
            position = until;
            if (i < numEvents) {
                if (event.type == Event::kNoteOnEvent) {
                    if (event.noteOn.velocity > 0.f)
                        engine_.noteOn(event.noteOn.pitch, event.noteOn.noteId, event.noteOn.velocity);
                    else
                        engine_.noteOff(event.noteOn.pitch, event.noteOn.noteId);
                } else if (event.type == Event::kNoteOffEvent) {
                    engine_.noteOff(event.noteOff.pitch, event.noteOff.noteId);
                }
            }
        }
        data.outputs[0].silenceFlags = silent ? 0x3 : 0;
        return kResultOk;
    }

private:
    bool migrateState(uint32_t fromVersion, std::span<double> values) override
    {
        // v5 added parameters 16-19 and left 0-15 unchanged, so those values load directly.
        // v6 made Filter EG and Pitch EG bipolar. Map the old unipolar normalized values into
        // the new -1..1 / -24..24 ranges, preserving their plain values. Pitch EG did not
        // exist before v5, so a v4 state leaves its new default (0 semitones) alone.
        if (fromVersion < 6) {
            values[kFilterEg] = values[kFilterEg] * 0.5 + 0.5;
            if (fromVersion >= 5)
                values[kPitchEg] = values[kPitchEg] * 0.5 + 0.5;
        }
        // v7 added Donk and Growl at the end of the Mode choices, so Mode went from a range of
        // two steps to four. Put an old Mode on the new range as the choice it was: Tech Bass,
        // 808 or Reese rather than the two steps it would otherwise land on.
        if (fromVersion < 7) {
            const double choice = std::clamp(std::round(values[kMode] * 2.0), 0.0, 2.0);
            values[kMode] = choice / 4.0;
        }
        return true;
    }

    void lockInstance()
    {
        instanceLocked_ = lab::vst::lockInstance(this, sizeof(*this));
    }

    void unlockInstance()
    {
        if (!instanceLocked_)
            return;
        lab::vst::unlockInstance(this, sizeof(*this));
        instanceLocked_ = false;
    }

    bool instanceLocked_ = false;

    Engine engine_;
};

} // namespace lowend

BEGIN_FACTORY_DEF(lowend::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(lowend::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, lowend::kName, 0,
           "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, lowend::Plugin::createInstance)

END_FACTORY
