#include "SnarlPlugin.h"

#include "public.sdk/source/main/pluginfactory.h"

namespace snarl {

const Steinberg::FUID kClassId(0xA7E4B9C2, 0x5D3F4A61, 0x9C2E7B14, 0x3F6D8A52);
constexpr const char *kVendor = "Geoffrey Broomfield";
constexpr const char *kName = "Snarl";

} // namespace snarl

BEGIN_FACTORY_DEF(snarl::kVendor, "", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(snarl::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass, snarl::kName, 0,
           "Instrument|Synth", LAB_PLUGIN_VERSION, kVstVersionString, snarl::Plugin::createInstance)

END_FACTORY