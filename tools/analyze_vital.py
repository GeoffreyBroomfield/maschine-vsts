#!/usr/bin/env python3
"""Diff two .vital presets and print non-default differences by module.

Usage:
    python tools/analyze_vital.py ref_presets/polite.vital ref_presets/aggressive.vital
"""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Any


# Defaults from Vital's parameter table. Unknown keys fall back to the
# neutral value (0 / empty), which keeps the script self-contained.
_OSC_BASE = {
    "detune_power": 1.5,
    "detune_range": 2.0,
    "distortion_amount": 0.5,
    "distortion_phase": 0.5,
    "distortion_spread": 0.0,
    "distortion_type": 0.0,
    "frame_spread": 0.0,
    "level": 0.70710678119,
    "midi_track": 1.0,
    "pan": 0.0,
    "phase": 0.5,
    "random_phase": 1.0,
    "smooth_interpolation": 0.0,
    "spectral_morph_amount": 0.5,
    "spectral_morph_phase": 0.5,
    "spectral_morph_spread": 0.0,
    "spectral_morph_type": 0.0,
    "spectral_unison": 1.0,
    "stack_style": 0.0,
    "stereo_spread": 1.0,
    "transpose": 0.0,
    "transpose_quantize": 0.0,
    "tune": 0.0,
    "unison_blend": 0.8,
    "unison_detune": 4.472135955,
    "unison_voices": 1.0,
    "view_2d": 1.0,
    "wave_frame": 0.0,
}
_FILTER_BASE = {
    "blend": 0.0,
    "blend_transpose": 42.0,
    "cutoff": 60.0,
    "drive": 0.0,
    "filter_input": 0.0,
    "formant_resonance": 0.85,
    "formant_spread": 0.0,
    "formant_transpose": 0.0,
    "formant_x": 0.5,
    "formant_y": 0.5,
    "keytrack": 0.0,
    "mix": 1.0,
    "model": 0.0,
    "on": 0.0,
    "resonance": 0.5,
    "style": 0.0,
}
_LFO_BASE = {
    "delay_time": 0.0,
    "fade_time": 0.0,
    "frequency": 1.0,
    "keytrack_transpose": -12.0,
    "keytrack_tune": 0.0,
    "phase": 0.0,
    "smooth_mode": 1.0,
    "smooth_time": -7.5,
    "stereo": 0.0,
    "sync": 1.0,
    "sync_type": 0.0,
    "tempo": 7.0,
}
_ENV_BASE = {
    "attack": 0.1495,
    "attack_power": 0.0,
    "decay": 1.0,
    "decay_power": -2.0,
    "delay": 0.0,
    "hold": 0.0,
    "release": 0.5476,
    "release_power": -2.0,
    "sustain": 1.0,
}

DEFAULTS: dict[str, float] = {}
for _i, (_dest, _on) in enumerate(((0.0, 1.0), (1.0, 0.0), (3.0, 0.0)), start=1):
    for _k, _v in _OSC_BASE.items():
        DEFAULTS[f"osc_{_i}_{_k}"] = _v
    DEFAULTS[f"osc_{_i}_destination"] = _dest
    DEFAULTS[f"osc_{_i}_on"] = _on
for _i in (1, 2):
    for _k, _v in _FILTER_BASE.items():
        DEFAULTS[f"filter_{_i}_{_k}"] = _v
for _i in range(1, 4):
    for _k, _v in _LFO_BASE.items():
        DEFAULTS[f"lfo_{_i}_{_k}"] = _v
for _i in range(1, 3):
    for _k, _v in _ENV_BASE.items():
        DEFAULTS[f"env_{_i}_{_k}"] = _v

DEFAULTS.update({
    "distortion_drive": 0.0,
    "distortion_filter_blend": 0.0,
    "distortion_filter_cutoff": 80.0,
    "distortion_filter_order": 0.0,
    "distortion_filter_resonance": 0.5,
    "distortion_mix": 1.0,
    "distortion_on": 0.0,
    "distortion_type": 0.0,
    "compressor_attack": 0.5,
    "compressor_band_gain": 11.7,
    "compressor_band_lower_ratio": 0.8,
    "compressor_band_lower_threshold": -36.0,
    "compressor_band_upper_ratio": 0.857,
    "compressor_band_upper_threshold": -25.0,
    "compressor_enabled_bands": 0.0,
    "compressor_high_gain": 16.3,
    "compressor_high_lower_ratio": 0.8,
    "compressor_high_lower_threshold": -35.0,
    "compressor_high_upper_ratio": 1.0,
    "compressor_high_upper_threshold": -30.0,
    "compressor_low_gain": 16.3,
    "compressor_low_lower_ratio": 0.8,
    "compressor_low_lower_threshold": -35.0,
    "compressor_low_upper_ratio": 0.9,
    "compressor_low_upper_threshold": -28.0,
    "compressor_mix": 1.0,
    "compressor_on": 0.0,
    "compressor_release": 0.5,
    "eq_band_cutoff": 80.0,
    "eq_band_gain": 0.0,
    "eq_band_mode": 0.0,
    "eq_band_resonance": 0.4473,
    "eq_high_cutoff": 100.0,
    "eq_high_gain": 0.0,
    "eq_high_mode": 0.0,
    "eq_high_resonance": 0.3163,
    "eq_low_cutoff": 40.0,
    "eq_low_gain": 0.0,
    "eq_low_mode": 0.0,
    "eq_low_resonance": 0.3163,
    "eq_on": 0.0,
    "chorus_cutoff": 60.0,
    "chorus_delay_1": -9.0,
    "chorus_delay_2": -7.0,
    "chorus_dry_wet": 0.5,
    "chorus_feedback": 0.4,
    "chorus_frequency": -3.0,
    "chorus_mod_depth": 0.5,
    "chorus_on": 0.0,
    "chorus_spread": 1.0,
    "chorus_sync": 1.0,
    "chorus_tempo": 4.0,
    "chorus_voices": 4.0,
    "reverb_chorus_amount": 0.223607,
    "reverb_chorus_frequency": -2.0,
    "reverb_decay_time": 0.0,
    "reverb_delay": 0.0,
    "reverb_dry_wet": 0.25,
    "reverb_high_shelf_cutoff": 90.0,
    "reverb_high_shelf_gain": -1.0,
    "reverb_low_shelf_cutoff": 0.0,
    "reverb_low_shelf_gain": 0.0,
    "reverb_on": 0.0,
    "reverb_pre_high_cutoff": 110.0,
    "reverb_pre_low_cutoff": 0.0,
    "reverb_size": 0.5,
    "delay_aux_frequency": 2.0,
    "delay_aux_sync": 1.0,
    "delay_aux_tempo": 9.0,
    "delay_dry_wet": 0.3334,
    "delay_feedback": 0.5,
    "delay_filter_cutoff": 60.0,
    "delay_filter_spread": 1.0,
    "delay_frequency": 2.0,
    "delay_on": 0.0,
    "delay_style": 0.0,
    "delay_sync": 1.0,
    "delay_tempo": 9.0,
    "flanger_center": 64.0,
    "flanger_dry_wet": 0.5,
    "flanger_feedback": 0.5,
    "flanger_frequency": 2.0,
    "flanger_mod_depth": 0.5,
    "flanger_on": 0.0,
    "flanger_phase_offset": 0.33333333,
    "flanger_sync": 1.0,
    "flanger_tempo": 4.0,
    "phaser_blend": 1.0,
    "phaser_center": 80.0,
    "phaser_dry_wet": 1.0,
    "phaser_feedback": 0.5,
    "phaser_frequency": -3.0,
    "phaser_mod_depth": 24.0,
    "phaser_on": 0.0,
    "phaser_phase_offset": 0.33333333,
    "phaser_sync": 1.0,
    "phaser_tempo": 3.0,
    "filter_fx_blend": 0.0,
    "filter_fx_blend_transpose": 42.0,
    "filter_fx_cutoff": 60.0,
    "filter_fx_drive": 0.0,
    "filter_fx_formant_resonance": 0.85,
    "filter_fx_formant_spread": 0.0,
    "filter_fx_formant_transpose": 0.0,
    "filter_fx_formant_x": 0.5,
    "filter_fx_formant_y": 0.5,
    "filter_fx_keytrack": 0.0,
    "filter_fx_mix": 1.0,
    "filter_fx_model": 0.0,
    "filter_fx_on": 0.0,
    "filter_fx_resonance": 0.5,
    "filter_fx_style": 0.0,
})

DESTINATIONS = ["Filter 1", "Filter 2", "Filter 1+2", "Effects", "Direct Out"]
DISTORTION_TYPES = [
    "None", "Sync", "Formant", "Quantize", "Bend", "Squeeze", "Pulse",
    "FM <- OSC", "FM <- OSC", "FM <- Sample", "RM <- OSC", "RM <- OSC", "RM <- Sample",
]
FILTER_MODELS = ["Analog", "Dirty", "Ladder", "Digital", "Diode", "Formant", "Comb", "Phaser"]
FILTER_STYLES = ["12dB", "24dB", "Notch Blend", "Notch Spread", "B/P/N"]
SPECTRAL_MORPHS = [
    "None", "Vocode", "Formant Scale", "Harmonic Stretch", "Inharmonic Stretch",
    "Smear", "Random Amplitudes", "Low Pass", "High Pass", "Phase Disperse",
    "Shepard Tone", "Spectral Time Skew",
]
LFO_TEMPOS = ["Freeze", "32/1", "16/1", "8/1", "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64"]
LFO_SYNC_TYPES = ["Trigger", "Sync", "Envelope", "Sustain Envelope", "Loop Point", "Loop Hold"]
LFO_SYNCS = ["Seconds", "Tempo", "Tempo Dotted", "Tempo Triplets", "Keytrack"]
FX_DISTORTION_TYPES = ["Soft Clip", "Hard Clip", "Linear Fold", "Sine Fold", "Bit Crush", "Down Sample"]
COMPRESSOR_BANDS = ["Multiband", "Low Band", "High Band", "Single Band"]
EQ_MODES = {
    "eq_low_mode": ["Shelf", "High Pass"],
    "eq_band_mode": ["Shelf", "Notch"],
    "eq_high_mode": ["Shelf", "Low Pass"],
}
EFFECT_ORDER = ["chorus", "compressor", "delay", "distortion", "eq", "filter_fx", "flanger", "phaser", "reverb"]
EFFECT_LABELS = {
    "chorus": "Chorus", "compressor": "Compressor", "delay": "Delay", "distortion": "Distortion",
    "eq": "EQ", "filter_fx": "FX Filter", "flanger": "Flanger", "phaser": "Phaser", "reverb": "Reverb",
}


def load_preset(path: Path) -> dict[str, Any]:
    with path.open(encoding="utf-8") as handle:
        data = json.load(handle)
    # .vital files put the synth state under "settings"; accept a flat map too.
    settings = dict(data.get("settings", data))
    settings["_preset_name"] = data.get("preset_name", path.stem)
    settings["_author"] = data.get("author", "")
    return settings


def is_default(key: str, value: Any) -> bool:
    if key not in DEFAULTS:
        return value in (None, "", 0, 0.0, False)
    try:
        return math.isclose(float(value), float(DEFAULTS[key]), rel_tol=0.0, abs_tol=1e-4)
    except (TypeError, ValueError):
        return value == DEFAULTS[key]


def fmt_num(value: Any) -> str:
    if isinstance(value, bool):
        return "on" if value else "off"
    if isinstance(value, (int, float)):
        if math.isclose(value, round(value), abs_tol=1e-6):
            return str(int(round(value)))
        return f"{value:.4g}"
    return str(value)


def note_to_hz(note: float) -> float:
    return 8.1757989156 * (2.0 ** (float(note) / 12.0))


def label_for(key: str, value: Any, settings: dict[str, Any]) -> str:
    raw = fmt_num(value)
    try:
        index = int(round(float(value)))
    except (TypeError, ValueError):
        return raw

    if key.startswith("osc_") and key.endswith("_destination") and 0 <= index < len(DESTINATIONS):
        return f"{raw} ({DESTINATIONS[index]})"
    if key.startswith("osc_") and key.endswith("_distortion_type") and 0 <= index < len(DISTORTION_TYPES):
        return f"{raw} ({DISTORTION_TYPES[index]})"
    if key.startswith("osc_") and key.endswith("_spectral_morph_type"):
        if 0 <= index < len(SPECTRAL_MORPHS):
            return f"{raw} ({SPECTRAL_MORPHS[index]})"
        return f"{raw} (newer Vital morph mode)"
    if key.startswith("filter_") and key.endswith("_model") and 0 <= index < len(FILTER_MODELS):
        return f"{raw} ({FILTER_MODELS[index]})"
    if key.startswith("filter_") and key.endswith("_style"):
        model_key = key[:-len("_style")] + "_model"
        model = int(round(float(settings.get(model_key, 0.0))))
        if model in (0, 1, 2, 3) and 0 <= index < len(FILTER_STYLES):
            return f"{raw} ({FILTER_STYLES[index]})"
    if key.startswith("lfo_") and key.endswith("_tempo") and 0 <= index < len(LFO_TEMPOS):
        return f"{raw} ({LFO_TEMPOS[index]})"
    if key.startswith("lfo_") and key.endswith("_sync_type") and 0 <= index < len(LFO_SYNC_TYPES):
        return f"{raw} ({LFO_SYNC_TYPES[index]})"
    if key.startswith("lfo_") and key.endswith("_sync") and 0 <= index < len(LFO_SYNCS):
        return f"{raw} ({LFO_SYNCS[index]})"
    if key == "distortion_type" and 0 <= index < len(FX_DISTORTION_TYPES):
        return f"{raw} ({FX_DISTORTION_TYPES[index]})"
    if key == "compressor_enabled_bands" and 0 <= index < len(COMPRESSOR_BANDS):
        return f"{raw} ({COMPRESSOR_BANDS[index]})"
    if key in EQ_MODES and 0 <= index < len(EQ_MODES[key]):
        return f"{raw} ({EQ_MODES[key][index]})"
    if key.endswith("_cutoff") and ("filter_" in key or key.startswith("eq_") or key.startswith("distortion_")):
        return f"{raw} ({note_to_hz(float(value)):.1f} Hz)"
    return raw


def group_for(key: str) -> str | None:
    if key.startswith("osc_"):
        return "_".join(key.split("_")[:2])
    if key.startswith("filter_fx_"):
        return "filter_fx"
    if key.startswith("filter_"):
        return "_".join(key.split("_")[:2])
    if key.startswith("lfo_"):
        return "_".join(key.split("_")[:2])
    if key.startswith("env_"):
        return "_".join(key.split("_")[:2])
    for prefix in ("distortion", "compressor", "eq", "chorus", "delay", "flanger", "phaser", "reverb"):
        if key.startswith(prefix + "_"):
            return prefix
    if key == "effect_chain_order":
        return "fx_chain"
    return None


def active_routes(settings: dict[str, Any]) -> dict[str, float]:
    routes: dict[str, float] = {}
    modulations = settings.get("modulations", [])
    if not isinstance(modulations, list):
        return routes
    for index, route in enumerate(modulations, start=1):
        if not isinstance(route, dict):
            continue
        source = route.get("source", "")
        destination = route.get("destination", "")
        amount = float(settings.get(f"modulation_{index}_amount", 0.0) or 0.0)
        if source and destination and not math.isclose(amount, 0.0, abs_tol=1e-9):
            routes[f"{source} -> {destination}"] = amount
    return routes


def decode_effect_order(code: float, size: int = 9) -> list[str]:
    order = list(range(size))
    value = int(round(code))
    for i in range(size):
        remaining = size - i
        index = remaining - 1
        inversions = value % remaining
        value //= remaining
        placement = order[index - inversions]
        for j in range(index - inversions, index):
            order[j] = order[j + 1]
        order[index] = placement
    return [EFFECT_ORDER[i] for i in order]


def active_fx(settings: dict[str, Any]) -> list[str]:
    order = decode_effect_order(float(settings.get("effect_chain_order", 0.0)))
    return [name for name in order if float(settings.get(f"{name}_on", 0.0)) > 0.5]


def wavetable_names(settings: dict[str, Any]) -> list[str | None]:
    tables = settings.get("wavetables", [])
    names = [table.get("name") for table in tables if isinstance(table, dict)]
    return names + [None] * max(0, 3 - len(names))


def compare(a: dict[str, Any], b: dict[str, Any]) -> int:
    modules: dict[str, list[str]] = {}
    keys = sorted((set(a) | set(b)) - {k for k in (set(a) | set(b)) if k.startswith("modulation_")})
    for key in keys:
        if key in ("wavetables", "modulations", "lfos"):
            continue
        group = group_for(key)
        if group is None:
            continue
        av = a.get(key, DEFAULTS.get(key))
        bv = b.get(key, DEFAULTS.get(key))
        if av is None and bv is None:
            continue
        try:
            equal = math.isclose(float(av), float(bv), rel_tol=0.0, abs_tol=1e-4)
        except (TypeError, ValueError):
            equal = av == bv
        if equal:
            continue
        if is_default(key, av) and is_default(key, bv):
            continue
        a_text = label_for(key, av, a) if av is not None else "-"
        b_text = label_for(key, bv, b) if bv is not None else "-"
        if av is not None and is_default(key, av):
            a_text += " [default]"
        if bv is not None and is_default(key, bv):
            b_text += " [default]"
        modules.setdefault(group, []).append(f"  {key:<34} {a_text} -> {b_text}")

    # Wavetable names are stored at the preset level, one entry per oscillator.
    a_tables, b_tables = wavetable_names(a), wavetable_names(b)
    for i, (at, bt) in enumerate(zip(a_tables, b_tables), start=1):
        if at != bt:
            modules.setdefault(f"osc_{i}", []).append(f"  {'wavetable':<34} {at or '-'} -> {bt or '-'}")

    # Modulation routes: compare the live source -> destination pairs and amounts.
    a_routes, b_routes = active_routes(a), active_routes(b)
    route_lines: list[str] = []
    for route in sorted(set(a_routes) | set(b_routes)):
        av, bv = a_routes.get(route), b_routes.get(route)
        if av is None:
            route_lines.append(f"  {route:<40} aggressive only: {fmt_num(bv)}")
        elif bv is None:
            route_lines.append(f"  {route:<40} polite only: {fmt_num(av)}")
        elif not math.isclose(av, bv, abs_tol=1e-6):
            route_lines.append(f"  {route:<40} {fmt_num(av)} -> {fmt_num(bv)}")
    if route_lines:
        modules["modulation"] = route_lines

    # LFO shapes live in the "lfos" list rather than the flat settings map.
    a_lfos, b_lfos = a.get("lfos", []), b.get("lfos", [])
    lfo_shape_lines: list[str] = []
    for i, (al, bl) in enumerate(zip(a_lfos, b_lfos), start=1):
        if not isinstance(al, dict) or not isinstance(bl, dict):
            continue
        an, bn = al.get("name"), bl.get("name")
        if an != bn:
            lfo_shape_lines.append(f"  lfo_{i} shape{'':<25} {an} -> {bn}")
    if lfo_shape_lines:
        modules.setdefault("modulation", []).extend(lfo_shape_lines)

    # FX chain order and the active chain are more useful than raw order values.
    a_order = float(a.get("effect_chain_order", 0.0))
    b_order = float(b.get("effect_chain_order", 0.0))
    a_fx, b_fx = active_fx(a), active_fx(b)
    if not math.isclose(a_order, b_order, abs_tol=1e-6) or a_fx != b_fx:
        a_chain = " -> ".join(EFFECT_LABELS[name] for name in a_fx) if a_fx else "(no FX enabled)"
        b_chain = " -> ".join(EFFECT_LABELS[name] for name in b_fx) if b_fx else "(no FX enabled)"
        lines = [
            f"  active chain (polite)              {a_chain}",
            f"  active chain (aggressive)          {b_chain}",
        ]
        if not math.isclose(a_order, b_order, abs_tol=1e-6):
            lines.append(f"  effect_chain_order{'':<19} {fmt_num(a_order)} -> {fmt_num(b_order)}")
            lines.append("  decoded order (polite)             " + " -> ".join(EFFECT_LABELS[n] for n in decode_effect_order(a_order)))
            lines.append("  decoded order (aggressive)         " + " -> ".join(EFFECT_LABELS[n] for n in decode_effect_order(b_order)))
        modules["fx_chain"] = lines

    module_order = [
        ("osc_1", "Oscillator 1"), ("osc_2", "Oscillator 2"), ("osc_3", "Oscillator 3"),
        ("filter_1", "Filter 1"), ("filter_2", "Filter 2"),
        ("modulation", "Modulation"),
        ("lfo_1", "LFO 1"), ("lfo_2", "LFO 2"), ("lfo_3", "LFO 3"),
        ("env_1", "Envelope 1"), ("env_2", "Envelope 2"),
        ("fx_chain", "FX Chain"),
        ("distortion", "Distortion"), ("compressor", "Compressor / OTT"), ("eq", "EQ"),
        ("chorus", "Chorus"), ("delay", "Delay"), ("filter_fx", "FX Filter"),
        ("flanger", "Flanger"), ("phaser", "Phaser"), ("reverb", "Reverb"),
    ]

    print(f"{a.get('_preset_name', 'preset A')} vs {b.get('_preset_name', 'preset B')}")
    print("non-default differences only\n")
    wrote = False
    for key, title in module_order:
        if key not in modules:
            continue
        wrote = True
        print(f"[{title}]")
        for line in modules[key]:
            print(line)
        print()
    if not wrote:
        print("No non-default differences.")
        return 0
    return 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("polite", nargs="?", default="ref_presets/polite.vital")
    parser.add_argument("aggressive", nargs="?", default="ref_presets/aggressive.vital")
    args = parser.parse_args()
    compare(load_preset(Path(args.polite)), load_preset(Path(args.aggressive)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
