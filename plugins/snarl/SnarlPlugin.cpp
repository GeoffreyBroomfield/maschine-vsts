#include "SnarlEngine.h"
#include "SnarlParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <cmath>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace snarl {

const FUID kClassId(0xA7E4B9C2, 0x5D3F4A61, 0x9C2E7B14, 0x3F6D8A52);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "Snarl";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('S', 'N', 'R', 'L');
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

    tresult PLUGIN_API setState(IBStream *state) override
    {
        const tresult result = ParamEffect::setState(state);
        if (result == kResultOk)
            activePreset_ = std::clamp(static_cast<int>(std::lround(plain(kPreset))), 0, kPresetCount - 1);
        return result;
    }

    tresult PLUGIN_API process(ProcessData &data) override
    {
        const lab::dsp::ScopedFlushDenormals flushDenormals;
        applyParameterChanges(data.inputParameterChanges);
        if (data.numSamples <= 0 || data.numOutputs < 1 || data.outputs[0].numChannels < 2)
            return kResultOk;

        const int preset = std::clamp(static_cast<int>(std::lround(plain(kPreset))), 0, kPresetCount - 1);
        if (preset != activePreset_)
            applyPreset(preset);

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
        engine_.setSettings(settings);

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
        engine_.setTransport(static_cast<float>(tempo), tempoValid, projectTimeMusic, timeValid);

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
    void applyPreset(int index)
    {
        const Settings &s = kPresets[index].settings;
        setPlainValue(kWave, s.wave);
        setPlainValue(kMorph, s.morph);
        setPlainValue(kCutoff, s.cutoffHz);
        setPlainValue(kResonance, s.resonance);
        setPlainValue(kDrive, s.drive);
        setPlainValue(kUnison, s.unison);
        setPlainValue(kSub, s.sub);
        setPlainValue(kLevel, s.level);
        setPlainValue(kLfoRate, s.lfoRate);
        setPlainValue(kLfoDepth, s.lfoDepth);
        setPlainValue(kLfoShape, s.lfoShape);
        setPlainValue(kFilterEg, s.filterEg);
        setPlainValue(kAttack, s.attackSeconds);
        setPlainValue(kDecay, s.decaySeconds);
        setPlainValue(kSustain, s.sustain);
        setPlainValue(kRelease, s.releaseSeconds);
        setPlainValue(kShape, s.shape);
        setPlainValue(kGlue, s.glue);
        setPlainValue(kPresence, s.presence);
        setPlainValue(kChorus, s.chorus);
        setPlainValue(kChord, s.chord);
        setPlainValue(kSubRoot, s.subRoot);
        setPlainValue(kWarp, s.warp);
        setPlainValue(kWarpAmount, s.warpAmount);
        setPlainValue(kSubShape, s.subShape);
        setPlainValue(kNoiseType, s.noiseType);
        setPlainValue(kNoiseLevel, s.noiseLevel);
        setPlainValue(kNoisePitch, s.noisePitch);
        setPlainValue(kNoiseWidth, s.noiseWidth);
        setPlainValue(kOscOct, s.oscOct);
        setPlainValue(kOscFine, s.oscFine);
        activePreset_ = index;
    }

    Engine engine_;
    int activePreset_ = 0;
};

} // namespace snarl

BEGIN_FACTORY_DEF(snarl::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(snarl::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, snarl::kName, 0,
           "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, snarl::Plugin::createInstance)

END_FACTORY
