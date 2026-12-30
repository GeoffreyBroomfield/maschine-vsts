# Wavetable mechanics for aggressive bass, electro, and dubstep patches

A practical DSP reference for the sounds in Serum, Massive, and Vital. The
numbers below are Vital parameter ranges unless stated otherwise; the same
mechanisms apply in Serum and Massive with different names.

## 1. FM / phase modulation

### The sideband rule

A carrier at `f_c` phase-modulated by a modulator at `f_m` with index `I`
produces sidebands:

```
f_side = f_c ± n * f_m        n = 0, 1, 2, ...
amplitude = J_n(I)
```

When `f_m / f_c` is an integer ratio, every sideband lands on a harmonic of
the carrier. When it is a simple rational, the sidebands land on a sparse
harmonic series. When it is irrational or detuned, the sidebands are
inharmonic and the result reads as metallic, bell-like, or woody.

| Modulator ratio | Transpose relative to carrier | Sideband pattern | Usual sound |
| --- | ---: | --- | --- |
| 1:1 | +0 st | `f_c ± n f_c` = every harmonic | Dense, saw-like, aggressive at high index |
| 2:1 | **+12 st** | `f_c ± 2n f_c` = odd harmonics (f_c, 3f_c, 5f_c...) | Hollow, square-ish growl; classic dubstep/reese |
| 3:1 | **+19 st** | `f_c ± 3n f_c` | Sparse, metallic, ringy; “hollow metal” |
| 4:1 | **+24 st** | `f_c ± 4n f_c` | Glassy, piercing, less dense |
| 4:3 | +5 st (≈498 cents) | Every 4th harmonic cluster | Woody/bell-like; polite FM bass |
| 3:2 | +7 st (≈702 cents) | Every 3rd/2nd harmonic | Hollow fifth; donk/lead bark |
| detuned ratio | any slight offset | Inharmonic clusters | Growl/wobble with beating |

`+12`, `+19`, and `+24` semitones are therefore not arbitrary “brightness”
settings. They choose which carrier harmonics survive. `+12` (2:1) is the
hollow growl; `+19` (3:1) is the metallic one; `+24` (4:1) is the glassy one.

### Vital's oscillator warp implementation

- Warp selector: `osc_N_distortion_type`.
  - `7` = FM from the first modulation oscillator.
  - `8` = FM from the second modulation oscillator.
  - `9` = FM from the sample oscillator.
- Wiring (`ProducersModule`):
  - Osc 1 type 7 uses **Osc 2**; type 8 uses **Osc 3**.
  - Osc 2 type 7 uses **Osc 1**; type 8 uses **Osc 3**.
  - Osc 3 type 7 uses **Osc 1**; type 8 uses **Osc 2**.
- `osc_N_distortion_amount` is 0..1. Vital squares it for FM types in
  `SynthOscillator::setDistortionValues`, so `0.14` is an index around `0.02`,
  not `0.14`. Audible growl is usually in the **0.15–0.45** range before
  squaring; extreme screams go to 0.6–0.8.
- `osc_N_distortion_phase` is 0..1. Phase offset between carrier and
  modulator changes the waveform symmetry; for hard, consistent low-end
  timbres keep `osc_N_random_phase = 0.0` on both carrier and modulator.
- Pitch ranges: `osc_N_transpose` is -48..+48 semitones (indexed);
  `osc_N_tune` is -1..+1 (cents). For basses keep the carrier in F0–C2
  (MIDI 29–48) by using transpose -2 or -3 octaves when playing higher.
- A modulator used only for FM should have `osc_N_level` at `0.0` (or a tiny
  value such as `0.005` if a trace of it is wanted in the mix). Its raw output
  still reaches the FM input; the level only controls how much reaches the
  audio/FX path.

### Typical FM-bass ranges

| Parameter | Typical value |
| --- | --- |
| Carrier transpose | -24 to -36 st |
| Modulator transpose | carrier +12, +19, or +24 st |
| Modulator level | 0.0 (silent modulator) or 0.005 |
| FM amount (`distortion_amount`) | 0.15–0.45 (or 0.5–0.8 for harsh screams) |
| `random_phase` | 0.0 on carrier and modulator |
| Unison (for reese width) | 3–7 voices, detune 15–30%, only on the carrier |
| Amp envelope | A 0 ms, D 180–400 ms, S 0–0.7, R 25–80 ms |
| Pitch knock (optional) | +12 to +24 st over 10–30 ms, then decay to 0 |

### LFO shapes and rates for FM basses

- **Clock:** `lfo_N_sync = 1` (Tempo), `lfo_N_sync_type = 0` (Trigger) so each
  note restarts the motion. `lfo_N_tempo`: 9 = 1/8, 10 = 1/16, 6 = 1/1,
  7 = 1/2; dotted/triplet variants come from `sync = 2/3`.
- **Shape:** a retriggered triangle or a custom 3–5 point ramp. A common
  growl is `(0,1) → (0.25,0) → (1,1)` with asymmetric powers: fast fall, slower
  rise. A square or stepped LFO gives on/off “wub” rather than a continuous
  growl.
- **Depth:** for `osc_N_distortion_amount`, 0.03–0.15; for filter cutoff,
  0.20–0.40 normalized (26–51 semitones across the 128-semitone range);
  for amp level gating, 0.5–0.8. One LFO often hits all of them together.
- **Slow layer:** a second LFO at 1/2 or 2/1 can move the first LFO's tempo or
  filter offset, giving a 2-bar or 4-bar shape without more routes.

## 2. Filters that carve a vocal “bark”

A bark is a resonant peak in the 600–2500 Hz region being swept quickly while
the low end stays solid. Two filter families do most of the work.

### High-resonance band-pass

- Model: Analog or Digital, `filter_N_style = 0` (12 dB) or `1` (24 dB).
- `filter_N_blend = 1.0` selects band-pass (0 = low-pass, 2 = high-pass).
- Cutoff: 100–800 Hz base, swept 500–3000 Hz. In Vital `filter_N_cutoff` is a
  MIDI-note value: 8..136; use `8.1758 * 2^(note/12)` for Hz.
- Resonance: **55–85%** (`0.55–0.85`). Below ~40% it is too polite; above
  ~85% it can whistle.
- Drive: **6–12 dB** (`filter_N_drive = 6..12`). Envelope or LFO modulation
  of cutoff and resonance makes the peak move like a vowel.
- LFO: triangle/ramp retriggered at 1/8 or 1/16, cutoff depth 0.20–0.40
  normalized, resonance +0.05–0.15. A fast square gives rhythmic “bark”
  instead of a sweep.

### Formant filter

- Model `5` (Formant), styles: `0` The Mouth (vocal tract), `1` AIUO,
  `2` AOIE.
- Controls: `filter_N_formant_x` and `_y` (0..1) move the vowel formants;
  `formant_resonance` 0.5–0.95 (Vital defaults to 0.85); `formant_transpose`
  -12..+12 st; `formant_spread` -1..+1.
- Typical use: base at a mid vowel, LFO1 moves `filter_N_formant_x` and
  `filter_N_formant_y` in opposite directions, producing an “ow-ah-eh”
  movement. Pair with a resonant band-pass before it for more bite.
- Formant filters are band-limited by design; they will not give you the
  high-frequency energy of a fold or hard clip. That must come after them.

### Comb filter

- Model `6` (Comb); styles 0–5: low/high comb, low/high flange +/-,
  band-spread comb/flange +/-. `filter_N_blend` shifts the comb; resonance
  sets feedback; cutoff sets the delay length.
- A short comb at 50–300 Hz with 50–85% resonance gives a pitched, metallic,
  nasal resonance. Sweeping the comb cutoff with a fast LFO creates a
  talking/“screaming” bark without needing a formant table.
- Keep the sub layer out of the comb: a comb's notches will cancel the
  fundamental at some settings. Route the sub sine to Direct Out or bypass
  the filter.

### Filter-envelope vs LFO

- **Amp/filter envelope** shapes the note: A 0 ms, D 120–300 ms, S 0 for a
  pluck; A 0 ms, D 100–250 ms, S 0.6 for a sustained growl.
- **LFO** shapes the inside of the note: 1/8, 1/16, or 1/8T retriggered.
- For bass-house/UKG punch, add a 10–30 ms pitch envelope (+12 to +24 st)
  alongside the amp envelope. That is the transient knock, separate from the
  filter sweep.

## 3. Waveshaping and OTT: bringing the harmonics out

### Post-oscillator waveshapers

Vital's FX `distortion_type` values and their transfer functions:

| Type | Formula | Character | Typical drive |
| --- | --- | --- | --- |
| `0` Soft Clip | `tanh(x * drive)` | Odd harmonics, rounded | 3–12 dB |
| `1` Hard Clip | `clamp(x * drive, -1, 1)` | Odd harmonics, square, jagged | 6–18 dB |
| `2` Linear Fold | triangle-fold reflection | Dense upper harmonics, “fold” scream | 6–18 dB |
| `3` Sine Fold | `sin()` fold | Metallic, sideband-heavy | 6–18 dB |
| `4` Bit Crush | `round(x / drive) * drive` | Quantization grit | 6–18 dB |
| `5` Down Sample | sample-and-hold decimation | Aliased grit | 6–18 dB |

`distortion_drive` is **-30..+30 dB**, `distortion_mix` is 0..1, and
`distortion_filter_order` lets you place a filter before or after the shaper:
`0 None`, `1 Pre`, `2 Post`. For a growl, the useful chain is usually:

```
resonant filter (tone/peak) → fold or hard clip → OTT → EQ
```

The shaper adds harmonics the filter left behind; OTT then lifts the quiet
upper band. Distorting before the filter and then low-passing it undoes the
upper harmonics, so do not put a low-pass after the shaper unless it is only
a gentle 13–14 kHz de-harsher.

### Why OTT is not optional on a clean wavetable

A wavefolder or hard clipper creates upper harmonics at much lower amplitude
than the fundamental. Without leveling, the patch sounds like a quiet low
note with a thin fizz. Vital's multiband compressor is an OTT-style
upward/downward compressor:

- Fixed crossovers: **120 Hz** low/mid and **2500 Hz** mid/high.
- `compressor_enabled_bands`: `0 Multiband`, `1 Low Band`, `2 High Band`,
  `3 Single Band`.
- Per-band controls: gain -30..+30 dB, upper threshold -80..0 dB, upper ratio
  0..1, lower threshold -80..0 dB, lower ratio -1..1.
- `compressor_attack` and `compressor_release` are 0..1 (UI percentages);
  `compressor_mix` 0..1.

Why it sounds louder without clipping: the **lower threshold + positive lower
ratio** is upward compression - quiet signals below the threshold are boosted,
so the low-level harmonics in the upper band are pulled up toward the
fundamental. The **upper threshold + upper ratio** compresses transients and
loud peaks downward. Heavy per-band makeup (low +16–22 dB, mid +12–23 dB,
high +16–18 dB) then lifts the whole result.

Typical aggressive settings:

| Control | Range used |
| --- | --- |
| Enabled bands | `0` Multiband (all 3) |
| Mix | 1.0 (100%, or 0.35–0.55 for a gentler OTT) |
| Attack / Release | 0.50–0.80 / 0.40–0.60 |
| Low gain | +16 to +22 dB |
| Mid gain | +12 to +23 dB |
| High gain | +16 to +18 dB |
| Upper thresholds | -25 to -30 dB |
| Lower thresholds | -35 to -36 dB |
| Lower ratios | 0.8 |
| Upper ratios | 0.85–0.90 |

Place it **after** the waveshaper and filter. In the Bass Hypergrowl reference
it is the last enabled effect, after the EQ; the EQ gives the 2.4 kHz presence
lift first, then OTT slams all three bands to a comparable level.

### EQ after the shaper

- High-pass or low shelf cut below 80–120 Hz to keep the sub mono and clean
  (sub should be 0% stereo spread, usually a separate sine).
- Presence lift at 2–4 kHz: +6 to +10 dB, resonance 70–85% (Vital band shelf
  or bell). This is the nasal “bark” band.
- Gentle low-pass at 12–14 kHz to remove fold fizz. A 13.6 kHz low-pass is a
  typical de-harsher, not a tone control.
- If the EQ band is swept by the same LFO that sweeps the filter, the
  presence peak moves with the vowel → much more vocal.

## 4. FX ordering

The user-facing rule for clean, repeatable patches is:

```
Distortion/Waveshaping → Multiband Compression → EQ → Time-based FX
```

Vital's chain is reorderable; verify the actual order from
`effect_chain_order` rather than assuming the menu order. The Bass Hypergrowl
reference decodes to:

```
Chorus → Distortion (Linear Fold) → EQ → Reverb (dry) → Compressor (OTT)
```

The compressor is last there. Both arrangements work; what matters is that
nothing after the shaper low-passes the harmonics before the compressor has
leveled them. Keep the sub outside the distortion and multiband path when the
kick/bass needs a clean fundamental.

## 5. Genre guardrails

- **Pitch range:** basses F0–C2 (MIDI 29–48); leads and chords C3–G5.
- **Mono/legato:** enable for bass leads and reeses; 20–60 ms glide for bass
  leads/reeses, 40–90 ms for glossy future-funk leads, 25–55 ms for UKG
  skippy plucks.
- **Sub hygiene:** frequencies below 100–120 Hz stay mono (0% spread). Route
  the sub layer (Osc 3 or a dedicated sine) to Direct Out or bypass
  distortion/FX so harmonics do not muddy the fundamental.
- **Phase locking:** `osc_N_random_phase = 0.0` on FM basses. Random phase on
  the carrier/modulator makes every note's transient and low-end cancellation
  different.
- **Transient knock:** 10–30 ms (or 40–90 ms) pitch envelope (+12 to +24 st)
  for percussive bass-house and UKG patches.
- **Macros:**
  - Tech/Space House: 1 cutoff, 2 resonance/drive, 3 reverb/delay throw,
    4 decay length.
  - Future Funk: 1 master filter cutoff, 2 phaser/flanger mix, 3 attack/swell,
    4 compression/brightness. Prioritise 2–6 kHz sheen and transient control;
    use sidechain ducking (60–80%) on chords/stabs.
  - UKG/2-step: 1 filter cutoff/sweep, 2 FM/warp amount, 3 reverb/delay throw,
    4 release/groove tail. Prioritise 40–90 Hz sub weight and 2–5 kHz
    transient knock; keep stereo spread tight on mids/highs.

## 6. Preset archetypes

### Bass House / Tech House FM pluck

- Osc 1 carrier: Basic Shapes (sine/triangle), octave -2, level 100%,
  random phase 0%.
- Osc 2 modulator: sine/square, octave -1 or +1 (2:1 or 3:1), level 0%,
  random phase 0%, FM from Osc 2 at 35–65%.
- Amp envelope: A 0 ms, H 0 ms, D 220–400 ms exp, S 0%, R 30–60 ms.
- Mod envelope: A 0 ms, D 120–220 ms, S 0% → FM amount (+25–45%) and filter
  cutoff (+3–5 octaves).
- Filter: Ladder/Dirty 24 dB low-pass, cutoff 120–250 Hz, resonance 10–25%,
  drive +6 dB.
- FX: OTT multiband 35–55% mix → soft clip → short room reverb (10% mix,
  high-passed >300 Hz).

### Reese Bass (wide / rolling)

- Osc 1: sawtooth, octave -2, unison 5–7 voices, detune 15–25%, stereo
  spread 80–100%; random phase 0% for the mono/reese core if needed.
- Osc 2: sub sine, octave -2, 1 voice, Direct Out or high-pass Osc 1 at
  100 Hz.
- Filter: 24 dB low-pass, cutoff 350–800 Hz, resonance 15%, slow LFO 1/2 or
  1 bar sine/triangle → cutoff and subtle detune (±3%).
- FX: chorus (slow, 25% mix) → soft clip/tape → EQ cut 250–350 Hz by -3 dB.

### Donk / hollow bass-house lead

- Osc 1: sine/triangle, octave -1, level 100%.
- Osc 2: sine, octave +1 (2 octaves up) or +19 st (hollow fifth),
  level 0%, FM source.
- Warp: FM from Osc 2 at 45–75%.
- Amp envelope: A 0 ms, D 180–280 ms, S 0%, R 25 ms.
- Mod envelope: very snappy, D 60–110 ms, S 0% → FM amount and pitch
  (+12 st over 15 ms click).
- Filter: 12 dB low-pass, cut 600–1200 Hz, resonance 10–20%.

### Vocal / formant growl

- Osc 1: complex spectral/harmonic wavetable or saw, octave -2, level 100%.
- Osc 2: formant/vowel wavetable or sine, octave +1, level 0%, FM source;
  FM amount 30–60%.
- Filter 1: Formant (The Mouth) or high-resonance band-pass (60–80%);
  LFO1 1/8 or 1/16 retriggered → formant x/y, cutoff, FM amount.
- Filter 2: 24 dB low-pass around 110–250 Hz for the second layer/sub.
- FX: fold/hard clip → OTT multiband → presence EQ +6–10 dB at 2–4 kHz →
  short room reverb 8–15% wet (high-passed >300 Hz).

## 7. What this means for Snarl

The reference patch is not aggressive because of one magic wavetable. It is
aggressive because the signal path adds:

1. **FM with a 2:1 or 3:1 modulator**, with the modulator level at zero and
   phase randomized off. Snarl's Growl bank embeds a 3:1 FM-style waveform,
   but the engine still has no separate oscillator-to-oscillator FM amount
   control.
2. **A resonant, driven filter peak that moves** (high-pass for the growl;
   band-pass/formant/comb for the bark). Snarl's ladder is a low-pass; the
   bright/open-mix path covers the wide-open case, and the new Presence EQ
   adds the 2.4 kHz bark lift.
3. **A wavefolder/hard clip after the filter** for upper harmonics. Snarl now
   has Shape = Soft, Fold, Hard on the Drive stage.
4. **A three-band OTT compressor** with upward compression and large makeup
   to make those harmonics audible without raising the sub. Snarl's Glue
   parameter runs a 120 Hz / 2.5 kHz three-band compressor.
5. **A resonant mid EQ** (around 2.4 kHz) moving with the same LFO. Snarl's
   Presence is fixed at 2.4 kHz and is not yet LFO-modulated.
6. **A second oscillator/layer and a fast retriggered LFO** tying amplitude,
   FM depth, filter, distortion and EQ together. Snarl's LFO still moves only
   Morph and Cutoff; Glue and Presence are static.
7. **For chord/synth patches:** a chord mode plus a chorus/width stage.
   Snarl now has Chord (Off, Octave, Fifth, Major, Minor, Sus2, Min7, Maj7)
   and Chorus, with nine chord/synth presets in the factory list. It still
   has no delay or reverb; pair it with Rumble for space.
