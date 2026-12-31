// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH

#include "ParamTable.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace lab::vst {

namespace {

double quantizePlain(const ParamSpec &spec, double plain)
{
    double p = std::clamp(plain, spec.min, spec.max);
    if (spec.step > 0.0) {
        p = spec.min + std::round((p - spec.min) / spec.step) * spec.step;
        p = std::clamp(p, spec.min, spec.max);
    }
    return p;
}

} // namespace

double toPlain(const ParamSpec &spec, double normalized)
{
    const double v = std::isfinite(normalized) ? std::clamp(normalized, 0.0, 1.0) : 0.0;
    double plain = 0.0;
    switch (spec.scale) {
    case Scale::Exponential: plain = spec.min * std::pow(spec.max / spec.min, v); break;
    case Scale::Squared: plain = spec.min + v * v * (spec.max - spec.min); break;
    case Scale::Linear: plain = spec.min + v * (spec.max - spec.min); break;
    }
    return quantizePlain(spec, plain);
}

double toNormalized(const ParamSpec &spec, double plain)
{
    const double raw = std::isfinite(plain) ? plain : spec.defaultPlain;
    const double p = quantizePlain(spec, raw);
    switch (spec.scale) {
    case Scale::Exponential: return std::log(p / spec.min) / std::log(spec.max / spec.min);
    case Scale::Squared: return std::sqrt((p - spec.min) / (spec.max - spec.min));
    case Scale::Linear: break;
    }
    return (p - spec.min) / (spec.max - spec.min);
}

void formatValue(const ParamSpec &spec, double normalized, char *text, size_t size)
{
    const double plain = toPlain(spec, normalized);
    switch (spec.display) {
    case Display::Percent: snprintf(text, size, "%.0f %%", plain * 100.0); break;
    case Display::Frequency:
        // Two decimals below 10 Hz, so slow LFO rates do not read "0 Hz".
        if (plain < 9.995)
            snprintf(text, size, "%.2f Hz", plain);
        // Round first, so that 999.6 Hz reads "1.0 kHz" and not "1000 Hz".
        else if (std::round(plain) < 1000.0)
            snprintf(text, size, "%.0f Hz", plain);
        else
            snprintf(text, size, "%.1f kHz", plain / 1000.0);
        break;
    case Display::Time: {
        const double ms = plain * 1000.0;
        if (ms < 9.95)
            snprintf(text, size, "%.1f ms", ms);
        else if (std::round(ms) < 1000.0)
            snprintf(text, size, "%.0f ms", ms);
        else
            snprintf(text, size, "%.2f s", plain);
        break;
    }
    case Display::Milliseconds: snprintf(text, size, "%.0f ms", plain); break;
    case Display::Decibels:
        if (plain < 1e-5)
            snprintf(text, size, "-inf dB");
        else
            snprintf(text, size, "%.1f dB", 20.0 * std::log10(plain));
        break;
    case Display::Number: snprintf(text, size, "%.0f", plain); break;
    case Display::Note: {
        static const char *const names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const int index = ((static_cast<int>(std::lround(plain)) % 12) + 12) % 12;
        snprintf(text, size, "%s", names[index]);
        break;
    }
    case Display::Choice: {
        const int index = static_cast<int>(std::lround(plain));
        if (spec.labels && index >= 0 && static_cast<size_t>(index) < spec.labelCount)
            snprintf(text, size, "%s", spec.labels[index]);
        else
            snprintf(text, size, "%.0f", plain);
        break;
    }
    }
}

namespace {

bool startsWithIgnoreCase(const char *text, const char *prefix)
{
    while (*prefix) {
        char a = *text++;
        char b = *prefix++;
        if (a >= 'a' && a <= 'z')
            a = static_cast<char>(a - 'a' + 'A');
        if (b >= 'a' && b <= 'z')
            b = static_cast<char>(b - 'a' + 'A');
        if (a != b)
            return false;
    }
    return true;
}

int parseNoteName(const char *text)
{
    int note = -1;
    switch (text[0]) {
    case 'C': case 'c': note = 0; break;
    case 'D': case 'd': note = 2; break;
    case 'E': case 'e': note = 4; break;
    case 'F': case 'f': note = 5; break;
    case 'G': case 'g': note = 7; break;
    case 'A': case 'a': note = 9; break;
    case 'B': case 'b': note = 11; break;
    default: return -1;
    }
    if (text[1] == '#')
        note = (note + 1) % 12;
    else if (text[1] == 'b')
        note = (note + 11) % 12;
    return note;
}

} // namespace

bool parseValue(const ParamSpec &spec, const char *text, double &normalized)
{
    while (*text == ' ')
        ++text;
    double plain = 0.0;
    const char *unit = text;
    if (spec.display == Display::Decibels && strncmp(text, "-inf", 4) == 0) {
        normalized = toNormalized(spec, 0.0);
        return true;
    }
    if (spec.display == Display::Note) {
        const int note = parseNoteName(text);
        if (note < 0)
            return false;
        normalized = toNormalized(spec, note);
        return true;
    }
    if (spec.display == Display::Choice && spec.labels) {
        for (size_t i = 0; i < spec.labelCount; ++i) {
            if (startsWithIgnoreCase(text, spec.labels[i])) {
                normalized = toNormalized(spec, static_cast<double>(i));
                return true;
            }
        }
    }
    char *end = nullptr;
    const double number = strtod(text, &end);
    if (end == text || !std::isfinite(number))
        return false;
    unit = end;
    while (*unit == ' ')
        ++unit;

    switch (spec.display) {
    case Display::Percent: plain = number / 100.0; break;
    case Display::Frequency: plain = (*unit == 'k' || *unit == 'K') ? number * 1000.0 : number; break;
    case Display::Time: plain = (*unit == 's' || *unit == 'S') ? number : number / 1000.0; break;
    case Display::Milliseconds: plain = (*unit == 's' || *unit == 'S') ? number * 1000.0 : number; break;
    case Display::Decibels: plain = std::pow(10.0, number / 20.0); break;
    case Display::Number: plain = number; break;
    case Display::Note: break;      // handled above
    case Display::Choice: plain = number; break;
    }
    normalized = toNormalized(spec, plain);
    return true;
}

} // namespace lab::vst
