#include "PumpEngine.h"
#include "PumpParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace pump {

const FUID kClassId(0xE2C6D5F4, 0x7B9D8E14, 0x5A4F0C75, 0x9DAB6A58);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "Pump";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('P', 'U', 'M', 'P');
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
        addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
        addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
        return kResultOk;
    }

    tresult PLUGIN_API setBusArrangements(SpeakerArrangement *inputs, int32 numIns, SpeakerArrangement *outputs,
                                          int32 numOuts) override
    {
        if (numIns == 1 && numOuts == 1 && outputs[0] == SpeakerArr::kStereo
            && (inputs[0] == SpeakerArr::kStereo || inputs[0] == SpeakerArr::kMono))
            return ParamEffect::setBusArrangements(inputs, 1, outputs, 1);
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
        settings.rate = static_cast<float>(plain(kRate));
        settings.depth = static_cast<float>(plain(kDepth));
        settings.shape = static_cast<float>(plain(kShape));
        settings.offset = static_cast<float>(plain(kOffset));
        settings.release = static_cast<float>(plain(kRelease));
        settings.mix = static_cast<float>(plain(kMix));
        settings.makeup = static_cast<float>(plain(kMakeup));
        settings.smooth = static_cast<float>(plain(kSmooth));
        engine_.setSettings(settings);

        float *outLeft = data.outputs[0].channelBuffers32[0];
        float *outRight = data.outputs[0].channelBuffers32[1];
        const bool hasInput = data.numInputs >= 1 && data.inputs[0].numChannels >= 1;
        if (!hasInput) {
            for (int32 i = 0; i < data.numSamples; ++i) {
                outLeft[i] = 0.f;
                outRight[i] = 0.f;
            }
            data.outputs[0].silenceFlags = 0x3;
            return kResultOk;
        }
        const float *inLeft = data.inputs[0].channelBuffers32[0];
        const float *inRight = data.inputs[0].numChannels >= 2 ? data.inputs[0].channelBuffers32[1] : inLeft;
        double tempo = 0.0;
        double projectTimeMusic = 0.0;
        bool tempoValid = false;
        bool timeValid = false;
        if (data.processContext) {
            const ProcessContext &context = *data.processContext;
            tempoValid = (context.state & ProcessContext::kTempoValid) != 0;
            timeValid = (context.state & ProcessContext::kProjectTimeMusicValid) != 0;
            tempo = context.tempo;
            projectTimeMusic = context.projectTimeMusic;
        }
        engine_.process(inLeft, inRight, outLeft, outRight, data.numSamples, tempo, projectTimeMusic, tempoValid,
                        timeValid);
        data.outputs[0].silenceFlags = 0;
        return kResultOk;
    }

private:
    Engine engine_;
};

} // namespace pump

BEGIN_FACTORY_DEF(pump::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(pump::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, pump::kName, 0,
           "Fx|Modulation", LAB_PLUGIN_VERSION, kVstVersionString, pump::Plugin::createInstance)

END_FACTORY
