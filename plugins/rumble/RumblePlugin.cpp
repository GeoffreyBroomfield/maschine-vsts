#include "RumbleEngine.h"
#include "RumbleParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <vector>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace rumble {

const FUID kClassId(0xF3D7E605, 0x8C0E9F25, 0x4B5A1D86, 0x0EBC7B69);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "Rumble";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('R', 'M', 'B', 'L');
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
        silence_.assign(static_cast<size_t>(std::max<int32>(setup.maxSamplesPerBlock, 1)), 0.f);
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
        settings.size = static_cast<float>(plain(kSize));
        settings.decay = static_cast<float>(plain(kDecay));
        settings.toneHz = static_cast<float>(plain(kTone));
        settings.predelayMs = static_cast<float>(plain(kPredelay));
        settings.drive = static_cast<float>(plain(kDrive));
        settings.width = static_cast<float>(plain(kWidth));
        settings.mix = static_cast<float>(plain(kMix));
        settings.level = static_cast<float>(plain(kLevel));
        engine_.setSettings(settings);

        float *outLeft = data.outputs[0].channelBuffers32[0];
        float *outRight = data.outputs[0].channelBuffers32[1];
        const bool hasInput = data.numInputs >= 1 && data.inputs[0].numChannels >= 1;
        if (hasInput) {
            const float *inLeft = data.inputs[0].channelBuffers32[0];
            const float *inRight = data.inputs[0].numChannels >= 2 ? data.inputs[0].channelBuffers32[1] : inLeft;
            engine_.process(inLeft, inRight, outLeft, outRight, data.numSamples);
        } else {
            const int32 piece = static_cast<int32>(silence_.size());
            for (int32 position = 0; position < data.numSamples; position += piece) {
                const int32 count = std::min(piece, data.numSamples - position);
                engine_.process(silence_.data(), silence_.data(), outLeft + position, outRight + position, count);
            }
        }
        data.outputs[0].silenceFlags = 0;
        return kResultOk;
    }

private:
    Engine engine_;
    std::vector<float> silence_;
};

} // namespace rumble

BEGIN_FACTORY_DEF(rumble::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(rumble::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, rumble::kName, 0,
           "Fx|Reverb", LAB_PLUGIN_VERSION, kVstVersionString, rumble::Plugin::createInstance)

END_FACTORY
