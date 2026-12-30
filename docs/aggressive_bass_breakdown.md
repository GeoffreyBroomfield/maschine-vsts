# Bass Hypergrowl (aggressive.vital) — mechanical breakdown

Source: [`../ref_presets/aggressive.vital`](../ref_presets/aggressive.vital),
originally `Bass Hypergrowl.vital` by PäGg from the CC0-1.0 repository
`aquanodemusic/aquanode-soundscapes` at commit
`c050fabf402a60f1e8946b1bdc62bfb8ac2a6e92`. Vital version 1.5.5.
Preset comment: “Play with LFO2 for speed changes and Compression knobs to
change the sound.”

## 1. Signal flow at a glance

```
Osc 1 (Whirr, -36 st) ──FM from Osc 2──► Filter 1 (12 dB high-pass, driven) ─┐
Osc 2 (Basic Shapes, -24 st, level 0.005) ──► Effects (dry path) ────────────┤
Osc 3 (Basic Shapes frame 179, -36 st) ──► Filter 2 (24 dB low-pass) ────────┤
                                                                              ▼
Chorus → Distortion (Linear Fold) → EQ → Reverb (dry) → Compressor (multiband/OTT) → out
```

`effect_chain_order = 127` decodes to
`chorus, delay, distortion, eq, filter_fx, reverb, flanger, compressor, phaser`.
Only `chorus`, `distortion`, `eq`, `reverb`, and `compressor` are on.
Delay, FX Filter, Flanger and Phaser are off. Reverb is on but its dry/wet is
0.0, so it passes the signal dry.

## 2. Oscillators

| Oscillator | Wavetable | `wave_frame` | Transpose | Level (base + mod) | Destination | Distortion / warp |
| --- | --- | ---: | ---: | --- | --- | --- |
| Osc 1 | `Whirr` | 0 | -36 st | `0.0` + LFO1 × 0.700 | Filter 1 | `distortion_type = 7` (FM <- OSC), `amount = 0.14` + LFO1 × 0.055 + LFO3 × 0.025 |
| Osc 2 | `Basic Shapes` | 0 | -24 st | `0.005` (no modulation) | Effects | none (`type = 0`) |
| Osc 3 | `Basic Shapes` | 179.386 / 256 (≈70%) | -36 st | `0.0` + LFO1 × 0.7229 | Filter 2 | none (`type = 0`) |

Other oscillator settings: all three have `unison_voices = 1`, `tune = 0`,
`random_phase = 1` on Osc 1 and Osc 3, `random_phase = 0` on Osc 2,
`stereo_spread = 1`.

- **Pitch relationship:** Osc 1 is at -36 semitones; Osc 2 is at -24
  semitones. Osc 2 is **+12 semitones (2:1)** relative to the carrier.
- **Osc 2 is the modulator:** `osc_1_distortion_type = 7` is Vital's first
  FM source, which for Osc 1 is Osc 2. Osc 2's own output level is 0.005, so
  it is nearly silent as an audible layer but its raw signal still feeds the
  FM input. Its destination is Effects, so the tiny 0.5% copy joins the FX
  path.
- **FM amount:** base 0.14 plus LFO1 (0.055) and LFO3 (0.025), worst-case
  ≈0.22. Vital squares FM amounts before phase modulation, so the phase
  index scales from ~0.0196 to ~0.0484.
- **Spectral morph:** `osc_1_spectral_morph_type = 14`,
  `osc_1_spectral_morph_amount = 0.7072`. The 2022 open-source Vital enum
  ends at 11; 14 is a newer Vital morph mode, not one of the open-source
  names. The raw value and amount matter here; map it on a 1.5.5 install if
  reproducing exactly.
- **Osc 3** is a second audible layer into Filter 2. It is not FM'd; its
  level is gated by the same LFO1 that gates Osc 1. Its static frame 179.386
  is near the end of the Basic Shapes table.

## 3. Modulation matrix

The route order is `settings.modulations[i]` paired with
`modulation_{i+1}_amount`. Amount is normalized and multiplied by the
destination range.

| # | Source | Destination | Amount | Effective scale |
| ---: | --- | --- | ---: | --- |
| 1 | LFO 1 | `filter_1_cutoff` | +0.33375 | +42.72 st across the 128-st cutoff range |
| 2 | LFO 1 | `filter_1_resonance` | +0.12762 | +12.76% resonance |
| 3 | LFO 1 | `osc_1_level` | +0.7000 | 0 → 0.70 |
| 4 | LFO 1 | `osc_3_level` | +0.72289 | 0 → 0.72 |
| 5 | LFO 1 | `osc_1_distortion_amount` | +0.0550 | +0.055 FM amount |
| 6 | LFO 1 | `distortion_drive` | +0.1000 | +6.0 dB across the 60 dB drive range |
| 7 | LFO 1 | `eq_band_cutoff` | -0.19635 | -25.13 st across the 128-st cutoff range |
| 8 | LFO 1 | `eq_band_gain` | +0.0800 | +2.4 dB across the 30 dB EQ range |
| 9 | LFO 2 | `lfo_1_tempo` | +0.58333 | +7 tempo-index steps |
| 10 | LFO 3 | `osc_1_distortion_amount` | +0.0250 | +0.025 FM amount |

**One LFO drives eight destinations.** LFO 1 is the main growl: it gates both
carrier levels, sweeps Filter 1 cutoff and resonance, modulates Osc 1's FM
depth, drives the FX distortion, and moves the EQ band cutoff and gain.
LFO 2 changes LFO 1's tempo. LFO 3 adds a second, slower modulation to FM
depth.

### LFO settings

| LFO | Shape | Tempo | Sync / retrigger | What it drives |
| --- | --- | --- | --- | --- |
| LFO 1 | Custom 3-point “Triangle”: `(0,1) → (0.25,0) → (1,1)`, powers `-1.747, 1.853` | index 7 = **1/2** | `sync = 1` (Tempo), `sync_type = 0` (Trigger) | 8 routes above |
| LFO 2 | Custom 5-point “Side Chain 2”, powers `-3.402, -3.241` | index 5 = **2/1** | Tempo, Trigger | LFO 1 tempo (+0.5833) |
| LFO 3 | Custom 4-point “Triangle”: `(0,1) → (0.5,0) → (1,1)` | index 5 = **2/1** | Tempo, Trigger | Osc 1 FM amount (+0.025) |

LFO 1's shape is not a symmetric sine: it starts high at phase 0, falls to
zero at phase 0.25, then rises back to 1 by phase 1, with asymmetric shaping
powers. That is the fast “open-to-closed-to-open” growl motion.

## 4. Filters

| Filter | Model / style | Cutoff | Resonance | Drive | Blend | Routing |
| --- | --- | --- | ---: | ---: | ---: | --- |
| Filter 1 | Analog, `style = 0` (12 dB) | `33.79` semitone note = **57.6 Hz** base; LFO1 adds up to +42.7 st → ≈679 Hz | `0.6524` (65.2%) + LFO1 × 0.1276 | `6.4` dB | `2.0` = **high-pass** | Osc 1 |
| Filter 2 | Analog, `style = 1` (24 dB) | `44.99` semitone note = **109.9 Hz** | `0.0` | `0` dB | `0.0` = low-pass | Osc 3 |

Filter 1 is a **driven resonant high-pass**, not a low-pass. Its cutoff and
resonance are both swept by LFO 1. Filter 2 is a static 24 dB low-pass gate on
the second oscillator at ~110 Hz. The bass fundamental comes from the low
oscillator transposes plus the filtered layers; the midrange growl comes from
Filter 1's resonant high-pass sweep, then distortion and EQ.

## 5. FX chain

Actual decoded order: **Chorus → Distortion → EQ → Reverb → Compressor**
(the rest of the chain is off).

### Chorus

| Parameter | Value |
| --- | ---: |
| `chorus_on` | 1 |
| `chorus_dry_wet` | 0.09 (9%) |
| `chorus_voices` | 4 |
| `chorus_feedback` | 0.40 |
| `chorus_mod_depth` | 0.50 |
| `chorus_frequency` | -3.0 |
| `chorus_spread` | 1.0 |
| `chorus_cutoff` | 60 (≈261.6 Hz) |
| `chorus_sync` / `chorus_tempo` | 1 (Tempo) / 4 |
| `chorus_delay_1` / `delay_2` | -9.0 / -7.0 |

Light widening only; the wet mix is 9%.

### Distortion

| Parameter | Value |
| --- | ---: |
| `distortion_on` | 1 |
| `distortion_type` | `2` = **Linear Fold** |
| `distortion_drive` | `0.0` dB base, LFO1 adds up to +6.0 dB |
| `distortion_mix` | 1.0 (100%) |
| `distortion_filter_order` | 0 = None |
| `distortion_filter_cutoff` / resonance | 80 / 0.5 (unused while order is None) |

This is post-oscillator wavefolding, not a soft-clip. It is placed after
Chorus and before EQ. The LFO moves drive from 0 dB toward +6 dB, so the fold
depth pumps with the growl cycle.

### EQ

| Band | Mode | Cutoff | Gain | Resonance |
| --- | --- | --- | ---: | ---: |
| Low | `0` = Shelf | `40` semitone note = **82.4 Hz** | 0 dB | 0.4513 |
| Band | `0` = Shelf | `98.41` semitone note = **2.406 kHz**; LFO1 moves it down to ≈563 Hz | **+8.71 dB**; LFO1 adds up to +2.4 dB | **0.8100** |
| High | `1` = Low Pass | `128.38` semitone note = **13.585 kHz** | -2.805 dB | 0.3163 |

The band shelf at 2.4 kHz with +8.7 dB and 81% resonance is the vocal/nasal
presence lift. LFO1 sweeps that band downward by up to 25 semitones and lifts
its gain, so the resonant midrange moves with the growl. The high band is a
low-pass at 13.6 kHz, not a boost.

### Reverb

`reverb_on = 1`, but `reverb_dry_wet = 0.0`, so it is fully dry and does not
add audible tail. Other values: `reverb_size = 0.5`,
`reverb_chorus_amount = 0.2236`, `reverb_low_shelf_gain = -6.0`,
`reverb_low_shelf_cutoff = 42.33` (a MIDI-note cutoff, not Hz).

### Compressor / OTT

| Parameter | Low band | Band (mid) | High band |
| --- | ---: | ---: | ---: |
| Gain | **+21.9 dB** | **+22.5 dB** | **+17.8 dB** |
| Upper threshold | -28 dB | -25 dB | -30 dB |
| Upper ratio | 0.90 | 0.857 | 1.00 |
| Lower threshold | -35 dB | -36 dB | -35 dB |
| Lower ratio | 0.80 | 0.80 | 0.80 |

- `compressor_on = 1`, `compressor_enabled_bands = 0` = **Multiband**
  (all three bands).
- `compressor_attack = 0.80` (80%), `compressor_release = 0.50` (50%),
  `compressor_mix = 1.0`.
- Vital's multiband crossovers are fixed at **120 Hz** and **2500 Hz**.
- The positive lower ratios and negative lower thresholds are the upward
  compression half; the upper ratios and upper thresholds are the downward
  half. The large per-band gains are what slam quiet upper harmonics up toward
  the level of the low end.

## 6. What makes it aggressive

1. **FM with a 2:1 modulator ratio.** Osc 1's carrier is at -36 st; the
   Osc 2 modulator is at -24 st, an octave above. An FM modulator at exactly
   2× the carrier frequency puts sidebands at the carrier plus/minus even
   multiples of the carrier, which reinforces odd harmonics and gives a
   hollow, square-ish growl. Osc 2 is almost silent as an output (0.005) and
   exists to modulate.
2. **A fast shape driving many destinations at once.** LFO 1 is tempo-synced
   to 1/2 and retriggered, and it moves carrier levels, high-pass cutoff,
   resonance, FM depth, distortion drive and EQ band frequency/gain together.
3. **Resonant driven high-pass, not a low-pass.** Filter 1 is 12 dB high-pass
   at 57.6 Hz with 65% resonance and 6.4 dB drive, swept up to ~679 Hz. The
   resonant peak is what makes the vowel-like “bark”.
4. **Wavefolding after the filter.** Linear Fold at 0 → +6 dB drive adds upper
   harmonics that the resonant filter left behind.
5. **Midrange EQ boost with movement.** +8.7 dB at 2.4 kHz, 81% resonance,
   swept downward by the same LFO.
6. **Multiband upward/downward compression with huge makeup gains.** +21.9 /
   +22.5 / +17.8 dB across the three bands, 100% mix, after the distortion and
   EQ. This is the OTT-style leveling that makes the quiet metallic harmonics
   as loud as the sub.

## 7. Polite baseline difference (analyze_vital.py)

`ref_presets/polite.vital` (FM Analog Bass) is the clean reference:

- One active carrier: Osc 1 at 0 st, level 0.7071, FM from Osc 2 at -5 st
  (ratio 4:3, not an octave), FM amount 0.298.
- Osc 2 level 0 and destination Filter 2; Filter 2 is off.
- Filter 1: Analog 12 dB low-pass at 151.7 Hz, 69.6% resonance, 0 dB drive,
  blend 0 (low-pass).
- One modulation route: LFO 1 → Filter 1 cutoff (0.3742); LFO 1 is 1/8 and
  envelope-synced.
- **No FX enabled at all.**

The aggressive preset adds: a second +12 st FM ratio, a second gated
oscillator layer, a driven high-pass filter, a wavefolder, a resonant moving
EQ, and a three-band OTT compressor with +18..23 dB per-band makeup.
