#include "LowEndEngine.h"
#include "LowEndParams.h"

#include "dsp/Denormals.h"
#include "vst/ParamEffect.h"
#include "vst/State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <algorithm>
#include <cmath>

#if defined(__linux__)
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <sys/mman.h>
#include <unistd.h>
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace lowend {

const FUID kClassId(0xC9A4D3E2, 0x5F7B6C92, 0x7E2D8A53, 0x7B8F4E36);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "LowEnd";

constexpr uint32_t kStateMagic = lab::vst::stateMagic('L', 'O', 'W', 'E');
constexpr uint32_t kStateVersion = 7;

#if defined(__linux__)
namespace {

const char *mappingPath(const char *line, char *path, size_t pathSize)
{
    const char *p = line;
    for (int field = 0; field < 5; ++field) {
        while (*p == ' ' || *p == '\t')
            ++p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n')
            ++p;
    }
    while (*p == ' ' || *p == '\t')
        ++p;
    if (!*p || *p == '\n')
        return nullptr;
    const size_t length = std::min(std::strcspn(p, "\r\n"), pathSize - 1);
    std::memcpy(path, p, length);
    path[length] = '\0';
    return path;
}

// Maschine+ stores plug-ins on the SD card, and a long idle lets its clean executable pages be
// reclaimed. The first note then faults code back in on the audio thread and overruns the buffer.
// Lock the library's own pages once per load so that never becomes a disk read.
void lockLibraryPages()
{
    static std::once_flag once;
    std::call_once(once, [] {
        const uintptr_t anchor = reinterpret_cast<uintptr_t>(&kClassId);
        FILE *maps = std::fopen("/proc/self/maps", "r");
        if (!maps)
            return;
        char line[1024];
        char libraryPath[512] = {};
        while (std::fgets(line, sizeof(line), maps)) {
            unsigned long start = 0;
            unsigned long end = 0;
            if (std::sscanf(line, "%lx-%lx", &start, &end) != 2)
                continue;
            if (anchor < start || anchor >= end)
                continue;
            mappingPath(line, libraryPath, sizeof(libraryPath));
            break;
        }
        auto lockMappings = [&](int pass) {
            if (!libraryPath[0])
                return;
            std::rewind(maps);
            while (std::fgets(line, sizeof(line), maps)) {
                unsigned long start = 0;
                unsigned long end = 0;
                unsigned long offset = 0;
                char perms[5] = {};
                if (std::sscanf(line, "%lx-%lx %4s %lx", &start, &end, perms, &offset) != 4 || perms[0] != 'r')
                    continue;
                char path[512];
                if (!mappingPath(line, path, sizeof(path)) || std::strcmp(path, libraryPath) != 0)
                    continue;
                const bool executable = perms[2] == 'x';
                const bool writable = perms[1] == 'w';
                // Code first, then relocations and data; the ELF header mapping is never read again.
                bool selected = false;
                if (pass == 0)
                    selected = executable;
                else if (pass == 1)
                    selected = writable && !executable;
                else
                    selected = !executable && !writable && offset != 0;
                if (!selected)
                    continue;
                ::mlock(reinterpret_cast<const void *>(start), static_cast<size_t>(end - start));
            }
        };
        lockMappings(0);
        lockMappings(1);
        lockMappings(2);
        std::fclose(maps);
    });
}

} // namespace
#endif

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
#if defined(__linux__)
        lockLibraryPages();
#endif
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

#if defined(__linux__)
    void lockInstance()
    {
        const long page = ::sysconf(_SC_PAGESIZE);
        if (page <= 0)
            return;
        const uintptr_t base = reinterpret_cast<uintptr_t>(this) & ~(static_cast<uintptr_t>(page) - 1);
        const uintptr_t end =
            (reinterpret_cast<uintptr_t>(this) + sizeof(*this) + page - 1) & ~(static_cast<uintptr_t>(page) - 1);
        if (::mlock(reinterpret_cast<const void *>(base), static_cast<size_t>(end - base)) == 0)
            instanceLocked_ = true;
    }

    void unlockInstance()
    {
        if (!instanceLocked_)
            return;
        const long page = ::sysconf(_SC_PAGESIZE);
        if (page <= 0)
            return;
        const uintptr_t base = reinterpret_cast<uintptr_t>(this) & ~(static_cast<uintptr_t>(page) - 1);
        const uintptr_t end =
            (reinterpret_cast<uintptr_t>(this) + sizeof(*this) + page - 1) & ~(static_cast<uintptr_t>(page) - 1);
        ::munlock(reinterpret_cast<const void *>(base), static_cast<size_t>(end - base));
    }

    bool instanceLocked_ = false;
#else
    void lockInstance() {}
    void unlockInstance() {}
#endif

    Engine engine_;
};

} // namespace lowend

BEGIN_FACTORY_DEF(lowend::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(lowend::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, lowend::kName, 0,
           "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, lowend::Plugin::createInstance)

END_FACTORY
