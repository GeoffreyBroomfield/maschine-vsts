# Vital `.vital` preset schema — working map

Grounded against `mtytel/vital` at commit `636ca0ef517a4db087a6a08a6a8a5e704e21f836`
and the real CC0 presets in [`../ref_presets/`](../ref_presets/).
Vital 1.5.5 files are still plain JSON.

## Top level

```json
{
  "author": "...",
  "comments": "...",
  "macro1": "MACRO 1",
  "macro2": "MACRO 2",
  "macro3": "MACRO 3",
  "macro4": "MACRO 4",
  "preset_name": "Bass Hypergrowl",
  "preset_style": "Bass",
  "settings": { "...": "781 flat parameters" },
  "synth_version": "1.5.5"
}
```

`settings` is flat, not nested by module. Key names are the parameter path with
underscores: `osc_1_distortion_type`, `filter_2_cutoff`, `compressor_low_gain`,
and so on. `settings.wavetables` and `settings.lfos` are arrays; they are not
flat keys.

## Oscillators

Each oscillator is a 30-key block (`osc_1_*` through `osc_3_*`).

- `osc_N_waveform` does not exist as a separate field. The selected wavetable
  is the entry at index `N - 1` of `settings.wavetables`; its `name` is the
  table name. `osc_N_wave_frame` is a position from 0 to 256 across that
  wavetable.
- `osc_N_transpose` is semitones (-48..48) and is indexed (integer steps).
  `osc_N_level` is 0..1 (quadratic in the UI, default `0.70710678`).
- `osc_N_destination` selects where the level-processed oscillator goes:
  `0 Filter 1`, `1 Filter 2`, `2 Filter 1+2`, `3 Effects`, `4 Direct Out`.
  The raw output is separate and is what FM/RM uses as a modulator.
- `osc_N_distortion_type` values:
  `0 None`, `1 Sync`, `2 Formant`, `3 Quantize`, `4 Bend`, `5 Squeeze`,
  `6 Pulse`, `7 FM <- OSC` (first modulator), `8 FM <- OSC` (second
  modulator), `9 FM <- Sample`, `10 RM <- OSC`, `11 RM <- OSC`, `12 RM <- Sample`.
- `osc_N_distortion_amount` is 0..1. For FM/RM types Vital squares it in
  `SynthOscillator::setDistortionValues` before using it as modulation depth.
- FM source wiring in `ProducersModule`:
  - Osc 1 type 7 uses Osc 2; type 8 uses Osc 3.
  - Osc 2 type 7 uses Osc 1; type 8 uses Osc 3.
  - Osc 3 type 7 uses Osc 1; type 8 uses Osc 2.
- `osc_N_spectral_morph_type` is the separate frequency-domain morph:
  `0 None`, `1 Vocode`, `2 Formant Scale`, `3 Harmonic Stretch`,
  `4 Inharmonic Stretch`, `5 Smear`, `6 Random Amplitudes`, `7 Low Pass`,
  `8 High Pass`, `9 Phase Disperse`, `10 Shepard Tone`,
  `11 Spectral Time Skew`. (The 2022 source enum ends at 11; later Vital
  versions can write higher values, e.g. 14 in Bass Hypergrowl.)
- `osc_N_stack_style` changes unison stacking: Normal, Center Drop Octave,
  Center Drop Octave 2, Octave, Octave 2, Power Chord, Power Chord 2,
  Major Chord, Minor Chord, Harmonics, Odd Harmonics.

## Filters

Each filter block has `filter_N_*`.

- `filter_N_model`: `0 Analog`, `1 Dirty`, `2 Ladder`, `3 Digital`, `4 Diode`,
  `5 Formant`, `6 Comb`, `7 Phaser`.
- Analog/Dirty/Ladder/Digital `filter_N_style`:
  `0 12dB`, `1 24dB`, `2 Notch Blend`, `3 Notch Spread`, `4 B/P/N`.
  Diode: `0 Low Shelf`, `1 Low Cut`. Formant: `0 The Mouth`, `1 AIUO`
  (plus AOIE in the UI). Comb: six low/high and band-spread comb/flange
  variants. Phaser: `0 Positive`, `1 Negative`.
- `filter_N_cutoff` is a MIDI note number (8..136), not Hz. Convert with
  `8.1757989156 * 2^(note / 12)`. Example: `33.79` is 57.6 Hz.
- `filter_N_blend` is 0..2. With 0 = low-pass, 1 = band-pass, 2 = high-pass
  for the standard 12/24 dB styles.
- `filter_N_drive` is 0..20 dB; `filter_N_resonance` is 0..1.
- `filter_N_mix` is wet/dry; `filter_N_filter_input` is 0 or 1; keytrack is 0
  or 1.

## Modulation

`settings.modulations` is a 64-entry list. Entry `i` (1-based) pairs with
`modulation_i_amount`. The pairs are:

```json
"modulations": [
  { "source": "lfo_1", "destination": "filter_1_cutoff" },
  { "source": "lfo_1", "destination": "osc_1_level" }
],
"modulation_1_amount": 0.33374989,
"modulation_2_amount": 0.7
```

The amount is normalized and then multiplied by the destination parameter's
full range. So a 0.3337 amount on `filter_1_cutoff` is 0.3337 × 128 semitones
≈ 42.7 semitones; 0.08 on `eq_band_gain` is 0.08 × 30 dB = 2.4 dB; 0.1 on
`distortion_drive` is 0.1 × 60 dB = 6 dB. Empty entries have empty
`source`/`destination` and amount 0.

Modulators live in `lfo_1_*`..`lfo_8_*` and `env_1_*`..`env_4_*`.

- `lfo_N_tempo` is an index: `0 Freeze`, `1 32/1`, `2 16/1`, `3 8/1`,
  `4 4/1`, `5 2/1`, `6 1/1`, `7 1/2`, `8 1/4`, `9 1/8`, `10 1/16`,
  `11 1/32`, `12 1/64`.
- `lfo_N_sync` is `0 Seconds`, `1 Tempo`, `2 Tempo Dotted`,
  `3 Tempo Triplets`, `4 Keytrack`.
- `lfo_N_sync_type` is `0 Trigger`, `1 Sync`, `2 Envelope`,
  `3 Sustain Envelope`, `4 Loop Point`, `5 Loop Hold`.
- LFO shapes are in `settings.lfos`, not the flat map. Each entry has `name`,
  `num_points`, `points` (x,y pairs), `powers`, `smooth`.

## Effects and chain order

Every effect is a flat prefix: `chorus_`, `compressor_`, `delay_`,
`distortion_`, `eq_`, `filter_fx_`, `flanger_`, `phaser_`, `reverb_`.

`settings.effect_chain_order` is a factorial-encoded permutation of nine
effects. The enum order used to encode/decode is:
`chorus, compressor, delay, distortion, eq, filter_fx, flanger, phaser, reverb`.
Vital's `utils::encodeOrderToFloat` / `decodeFloatToOrder` is the exact
algorithm. For Bass Hypergrowl the value is `127`, which decodes to
`chorus, delay, distortion, eq, filter_fx, reverb, flanger, compressor, phaser`.
Only `chorus`, `distortion`, `eq`, `reverb`, and `compressor` have `*_on = 1`.

FX distortion types (`distortion_type`): `0 Soft Clip` (tanh), `1 Hard Clip`,
`2 Linear Fold`, `3 Sine Fold`, `4 Bit Crush`, `5 Down Sample`. `drive` is
-30..+30 dB.

The compressor is a multiband upward/downward compressor. Its crossovers are
fixed in `MultibandCompressor` at **120 Hz** (low/mid) and **2500 Hz**
(mid/high). `compressor_enabled_bands` is `0 Multiband`, `1 Low Band`,
`2 High Band`, `3 Single Band`. Each band has a gain, upper/lower threshold
and upper/lower ratio; negative thresholds plus `lower_ratio` > 0 give the
OTT-style upward lift.

## Wavetables

`settings.wavetables` has one entry per oscillator (three entries). Each entry
has `name`, `author`, `version`, and `groups`; each group has `components`.
`Wave Source` components carry keyframes; `Audio File Source` components carry
the encoded sample data. The table names in Bass Hypergrowl are `Whirr`,
`Basic Shapes`, `Basic Shapes`.
