// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH

#include "ParamEffect.h"

#include "PageLock.h"
#include "State.h"

#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace lab::vst {

using namespace Steinberg;
using namespace Steinberg::Vst;

ParamEffect::ParamEffect(std::span<const ParamSpec> params, uint32_t stateMagic, uint32_t stateVersion)
    : params_(params), stateMagic_(stateMagic), stateVersion_(stateVersion)
{
    assert(params_.size() <= kMaxParams);
    for (size_t id = 0; id < params_.size(); ++id)
        values_[id].store(toNormalized(params_[id], params_[id].defaultPlain), std::memory_order_relaxed);
}

tresult PLUGIN_API ParamEffect::initialize(FUnknown *context)
{
    const tresult result = SingleComponentEffect::initialize(context);
    if (result != kResultOk)
        return result;
    lockLibraryPages();
    for (size_t id = 0; id < params_.size(); ++id) {
        const ParamSpec &spec = params_[id];
        parameters.addParameter(spec.title, spec.units, 0, toNormalized(spec, spec.defaultPlain),
                                ParameterInfo::kCanAutomate, static_cast<ParamID>(id), kRootUnitId, spec.shortTitle);
    }
    return kResultOk;
}

tresult PLUGIN_API ParamEffect::getParamStringByValue(ParamID id, ParamValue value, String128 string)
{
    if (id >= params_.size())
        return kResultFalse;
    char text[32];
    formatValue(params_[id], value, text, sizeof(text));
    UString(string, 128).fromAscii(text);
    return kResultOk;
}

tresult PLUGIN_API ParamEffect::getParamValueByString(ParamID id, TChar *string, ParamValue &value)
{
    if (id >= params_.size() || !string)
        return kResultFalse;
    char text[32];
    UString(string, 128).toAscii(text, sizeof(text));
    return parseValue(params_[id], text, value) ? kResultOk : kResultFalse;
}

tresult PLUGIN_API ParamEffect::setParamNormalized(ParamID id, ParamValue value)
{
    if (id >= params_.size() || !std::isfinite(value))
        return kResultFalse;
    const ParamValue clamped = std::clamp(value, 0.0, 1.0);
    values_[id].store(clamped, std::memory_order_relaxed);
    return SingleComponentEffect::setParamNormalized(id, clamped);
}

ParamValue PLUGIN_API ParamEffect::getParamNormalized(ParamID id)
{
    if (id >= params_.size())
        return 0.0;
    return normalized(id);
}

tresult PLUGIN_API ParamEffect::setState(IBStream *state)
{
    // Read into a copy: a state that turns out to be unusable must leave the plug-in as it was.
    std::array<double, kMaxParams> values{};
    const std::span<double> loaded(values.data(), params_.size());
    for (size_t id = 0; id < params_.size(); ++id)
        loaded[id] = toNormalized(params_[id], params_[id].defaultPlain);

    uint32_t version = 0;
    if (!readState(state, stateMagic_, version, loaded))
        return kResultFalse;
    // A newer version of the plug-in wrote this state, and what its values mean is unknown here.
    if (version == 0 || version > stateVersion_)
        return kResultFalse;
    if (version < stateVersion_ && !migrateState(version, loaded))
        return kResultFalse;

    for (size_t id = 0; id < params_.size(); ++id) {
        values_[id].store(loaded[id], std::memory_order_relaxed);
        setParamNormalized(static_cast<ParamID>(id), loaded[id]);
    }
    return kResultOk;
}

tresult PLUGIN_API ParamEffect::getState(IBStream *state)
{
    std::array<double, kMaxParams> values{};
    for (size_t id = 0; id < params_.size(); ++id)
        values[id] = normalized(static_cast<ParamID>(id));
    return writeState(state, stateMagic_, stateVersion_, {values.data(), params_.size()}) ? kResultOk : kResultFalse;
}

void ParamEffect::applyParameterChanges(IParameterChanges *changes)
{
    if (!changes)
        return;
    const int32 count = changes->getParameterCount();
    for (int32 i = 0; i < count; ++i) {
        IParamValueQueue *queue = changes->getParameterData(i);
        if (!queue || queue->getParameterId() >= params_.size() || queue->getPointCount() <= 0)
            continue;
        int32 offset = 0;
        ParamValue value = 0.0;
        if (queue->getPoint(queue->getPointCount() - 1, offset, value) != kResultOk || !std::isfinite(value))
            continue;
        values_[queue->getParameterId()].store(std::clamp(value, 0.0, 1.0), std::memory_order_relaxed);
    }
}

void ParamEffect::setPlainValueRaw(ParamID id, double plain)
{
    if (id >= params_.size())
        return;
    const double norm = toNormalized(params_[id], plain);
    if (std::isfinite(norm))
        values_[id].store(norm, std::memory_order_relaxed);
}

void ParamEffect::setPlainValue(ParamID id, double plain)
{
    if (id >= params_.size())
        return;
    const double norm = toNormalized(params_[id], plain);
    if (!std::isfinite(norm))
        return;
    setParamNormalized(id, norm);
    performEdit(id, norm);
}

bool ParamEffect::migrateState(uint32_t, std::span<double>)
{
    return true;
}

} // namespace lab::vst
