# Reference links kept with the repo

These are bookmarks and provenance for the Snarl sound-design work. They are
not vendored into the MIT-licensed repository; consult them at the pinned
commits (or newer) when extending the analysis.

## Vital itself

- **mtytel/vital** — https://github.com/mtytel/vital
  - Pinned for this work: `636ca0ef517a4db087a6a08a6a8a5e704e21f836`.
  - `src/common/synth_parameters.cpp` — 781 parameters with min, max,
    default, scale, and index names. This is the source of the defaults used
    by [`../tools/analyze_vital.py`](../tools/analyze_vital.py).
  - `src/common/load_save.cpp` — version migration and how `modulations`
    pairs with `modulation_N_amount`.
  - `src/common/synth_base.cpp` — modulation destination scaling
    (`getParameterRange`).
  - `src/synthesis/producers/synth_oscillator.{h,cpp}` — warp/FM/RM enum
    names and FM phase math.
  - `src/synthesis/modules/producers_module.cpp` — which oscillator is the
    FM source for each oscillator.
  - `src/synthesis/modules/reorderable_effect_chain.cpp` — effect chain order
    and the `utils::decodeFloatToOrder` data.
  - `src/synthesis/effects/compressor.cpp` — multiband crossovers at 120 Hz
    and 2500 Hz and the OTT-style upward/downward compressor.
  - `src/interface/look_and_feel/synth_strings.h` — UI names for filter
    models/styles, distortion types, spectral morph types, and LFO sync.
  - `src/interface/editor_sections/oscillator_section.cpp` — spectral morph
    and oscillator distortion labels.
  - `src/common/wavetable/` — wavetable source components and keyframes.
  - Vital is GPL-3.0. Read it for facts; do not copy its code into this
    MIT repository.

## Open-source `.vital` preset repositories

- **aquanodemusic/aquanode-soundscapes** —
  https://github.com/aquanodemusic/aquanode-soundscapes (CC0-1.0)
  - Pin: `c050fabf402a60f1e8946b1bdc62bfb8ac2a6e92`
  - Source of [`../ref_presets/`](../ref_presets/): `Bass FM Analog`,
    `Bass Hypergrowl`, `Bass Vocal`, `Bass Sub` under
    `vital/Aquanode Soundscapes/Presets/Presets - Bass/`.
- **abstractionmage/Vital-Presets** —
  https://github.com/abstractionmage/Vital-Presets (CC0-1.0)
  - Useful for more clean/utility patches; includes `Curious Bass`,
    `Low-mid Simplicity`, `Stereo Destructor`.
- **christ-offer/vitalium-presets** —
  https://github.com/christ-offer/vitalium-presets (CC0-1.0)
  - Small pack with `808ish Bass`, `Rhodesy`, `Very Strange Piano`.
- **Miserlou/VitalPresets** —
  https://github.com/Miserlou/VitalPresets
  - Large bass/wub/wobble archive, but **no declared licence**. Inspect
    locally only; do not commit those presets.
- **ArcerionDev/vital_discord_preset_archive** —
  https://github.com/ArcerionDev/vital_discord_preset_archive
  - No declared licence and the repo explicitly disclaims ownership. Inspect
    only.

## Serum conversion references

- **KennethWussmann/serum-preset-packager** —
  https://github.com/KennethWussmann/serum-preset-packager
  - Imports/exports Serum 2 `.SerumPreset` files as JSON. Useful when
    inspecting purchased/free Serum 2 patches later. Check its own licence
    before vendoring anything.
- **btesser/serum2vital** —
  https://github.com/btesser/serum2vital (GPL-3.0)
  - Good reading for the Serum warp → Vital distortion map: Vital type 7 is
    FM from osc A (for Osc 1 that is Osc 2) and type 8 is FM from osc B (Osc
    3). Also maps Serum filters, FX, and OTT onto Vital parameters.
  - The `serum2vital/vital_defaults.py` file is a generated parameter table
    we cross-checked against Vital's `synth_parameters.cpp`.

## Synth-DSP concepts

- **MusicDSP.org** — https://www.musicdsp.org/
  - Short reference snippets for phase modulation, wavefolders, combo filters,
    and waveshaper transfer functions.
- **The Audio Programmer** — https://www.theaudioprogrammer.com/
  - DSP/C++ explainers and talks on FM, filters, and non-linear processing.

## Local files

- [`../ref_presets/`](../ref_presets/) — CC0 reference presets.
- [`vital_preset_schema.md`](vital_preset_schema.md) — key-by-key schema map.
- [`aggressive_bass_breakdown.md`](aggressive_bass_breakdown.md) — mechanical
  breakdown of `aggressive.vital`.
- [`wavetable_mechanics.md`](wavetable_mechanics.md) — FM, filters, fold, OTT,
  and genre guardrails.
- [`modern_edm_preset_reference.md`](modern_edm_preset_reference.md) — genre
  macro, mix, and archetype rules supplied for the preset pass.
- [`polite_vs_aggressive_diff.txt`](polite_vs_aggressive_diff.txt) — saved
  output of the analyzer on the two reference bass presets.
- [`../tools/analyze_vital.py`](../tools/analyze_vital.py) — diff tool for two
  `.vital` files.
