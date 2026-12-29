#include "AfterglowEngine.h"
#include "AfterglowParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace afterglow {

const FUID kClassId(0xA7E4B1C2, 0x3D5F4A90, 0x9C2B7E61, 0x5F8D2C14);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "Afterglow";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('A', 'F', 'G', 'L');
constexpr uint32_t kStateVersion = 2;

class Plugin : public lab::vst::ParamEffect
{
public:
    Plugin() : ParamEffect(kParams, kStateMagic, kStateVersion) {}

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
        settings.attackSeconds = static_cast<float>(plain(kAttack));
        settings.releaseSeconds = static_cast<float>(plain(kRelease));
        settings.cutoffHz = static_cast<float>(plain(kCutoff));
        settings.movement = static_cast<float>(plain(kMovement));
        settings.detune = static_cast<float>(plain(kDetune));
        settings.chorus = static_cast<float>(plain(kChorus));
        settings.wave = static_cast<float>(plain(kWave));
        settings.level = static_cast<float>(plain(kLevel));
        settings.drive = static_cast<float>(plain(kDrive));
        settings.drift = static_cast<float>(plain(kDrift));
        settings.resonance = static_cast<float>(plain(kResonance));
        settings.highpassHz = static_cast<float>(plain(kHighpass));
        settings.tilt = static_cast<float>(plain(kTilt));
        settings.crush = static_cast<float>(plain(kCrush));
        settings.spread = static_cast<float>(plain(kSpread));
        settings.rateHz = static_cast<float>(plain(kRate));
        settings.filterEg = static_cast<float>(plain(kFilterEg));
        settings.egAttackSeconds = static_cast<float>(plain(kEgAttack));
        settings.egDecaySeconds = static_cast<float>(plain(kEgDecay));
        settings.keytrack = static_cast<float>(plain(kKeytrack));
        settings.velocitySensitivity = static_cast<float>(plain(kVelSens));
        settings.glideSeconds = static_cast<float>(plain(kGlide) / 1000.0);
        settings.ageDrop = static_cast<float>(plain(kAgeDrop));
        settings.subTrim = static_cast<float>(plain(kSubTrim));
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
        if (fromVersion < 2)
            values[kWave] = lab::vst::toNormalized(kParams[kWave], kParams[kWave].defaultPlain);
        return true;
    }

    Engine engine_;
};

} // namespace afterglow

BEGIN_FACTORY_DEF(afterglow::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(afterglow::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, afterglow::kName,
           0, "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, afterglow::Plugin::createInstance)

END_FACTORY
