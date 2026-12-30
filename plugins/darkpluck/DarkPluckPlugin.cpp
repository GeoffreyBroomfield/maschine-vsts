#include "DarkPluckEngine.h"
#include "DarkPluckParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace darkpluck {

const FUID kClassId(0xB8F3C2D1, 0x4E6A5B81, 0x8D1C9F42, 0x6A7E3D25);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "DarkPluck";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('D', 'R', 'K', 'P');
constexpr uint32_t kStateVersion = 1;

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
        settings.mod = static_cast<float>(plain(kMod));
        settings.decaySeconds = static_cast<float>(plain(kDecay));
        settings.toneHz = static_cast<float>(plain(kTone));
        settings.drive = static_cast<float>(plain(kDrive));
        settings.sub = static_cast<float>(plain(kSub));
        settings.width = static_cast<float>(plain(kWidth));
        settings.attackSeconds = static_cast<float>(plain(kAttack));
        settings.level = static_cast<float>(plain(kLevel));
        settings.subRoot = static_cast<float>(plain(kSubRoot));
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
    Engine engine_;
};

} // namespace darkpluck

BEGIN_FACTORY_DEF(darkpluck::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(darkpluck::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, darkpluck::kName,
           0, "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, darkpluck::Plugin::createInstance)

END_FACTORY
