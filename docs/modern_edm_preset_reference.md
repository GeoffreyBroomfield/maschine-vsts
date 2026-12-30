# Modern EDM wavetable preset reference

Use this when generating, modifying, or reviewing wavetable-synth presets
(Vital, Serum, Phase Plant, or abstract patch descriptions) across Bass House,
Tech House, Space House, Future Funk, UKG (2-Step), and related genres.

## Global conventions and guardrails

- **Pitch & octave:** basses play in F0–C2 (MIDI 29–48); leads and chords play
  in C3–G5.
- **Mono/legato:** always enable Mono + Legato with 20–60 ms glide for bass
  leads and reeses (40–90 ms for Future Funk glossy leads; 25–55 ms for UKG
  skippy plucks).
- **Sub hygiene:** keep frequencies below 100–120 Hz strictly mono (0% stereo
  spread). Route the sub layer (`osc_3` or dedicated sine) to Direct Out or
  bypass distortion/FX so harmonics do not muddy the fundamental.
- **Phase locking:** never leave `osc_X_phase` randomized on FM basses (causes
  inconsistent low-end transients). Set `osc_X_random_phase = 0.0`.
- **Transient knock:** for percussive bass-house and UKG patches, always pair
  a 10–30 ms (or 40–90 ms) pitch envelope (+12 to +24 st) with the amp
  envelope for punch.
- **FX ordering:** Distortion/Waveshaping → Multiband Compression → EQ →
  Time-based FX (Delay/Reverb). Vital allows reordering — verify
  `effect_chain_order` in a real preset.

## Genre-specific macro and mix rules

### Tech / Space House

- Macro 1 = Filter Cutoff
- Macro 2 = Resonance/Drive
- Macro 3 = Reverb/Delay Throw
- Macro 4 = Decay Length

### Future Funk

- Macro 1 = Master Filter Cutoff (French-house sweeps)
- Macro 2 = Phaser/Flanger Mix
- Macro 3 = Attack/Swell
- Macro 4 = Compression/Brightness
- Mix priority: mid-high sheen (2–6 kHz) and snappy transient control over
  sub-heavy distortion. Use aggressive sidechain ducking (60–80%) on chords
  and stabs.

### UKG (UK Garage / 2-Step)

- Macro 1 = Filter Cutoff/Sweep
- Macro 2 = FM/Warp Amount
- Macro 3 = Reverb/Delay Throw
- Macro 4 = Release/Groove Tail
- Mix priority: sub-weight in the 40–90 Hz pocket, crisp 2–5 kHz transient
  knock for skippy syncopation, and tight stereo spread on mids/highs so
  2-step percussion breathes.

## Preset archetypes

### Bass House & modern EDM

#### 1. Bass House / Tech House FM Pluck

- **Osc 1 (Carrier):** Basic Shapes (sine/triangle), octave -2, level 100%,
  phase random 0%.
- **Osc 2 (Modulator):** sine/square, octave -1 or +1 (ratio 2:1 or 3:1),
  level 0% (routed only to FM), phase random 0%.
- **Warp:** Osc 1 set to “FM from Osc 2” at 35–65%.
- **Env 1 (Amp):** Attack 0 ms, Hold 0 ms, Decay 220–400 ms (exp curve),
  Sustain 0%, Release 30–60 ms.
- **Env 2 (Mod):** Attack 0 ms, Decay 120–220 ms, Sustain 0%. Route to:
  Osc 1 FM Amount (+25–45%), Filter Cutoff (+3–5 octaves).
- **Filter:** Ladder or Dirty 24 dB/oct, cutoff 120–250 Hz, resonance 10–25%,
  drive +6 dB.
- **FX:** Multiband Compressor (OTT style, 35–55% mix) → Soft Clip/Linear Fold
  distortion → short room reverb (10% mix, high-passed >300 Hz).

#### 2. Reese Bass (Wide / Rolling)

- **Osc 1:** sawtooth, octave -2, unison 5–7 voices, detune 15–25%, stereo
  spread 80–100%.
- **Osc 2:** sub sine, octave -2, unison 1 voice, routed Direct Out (bypass
  filter/FX) OR high-pass Osc 1 at 100 Hz.
- **Filter:** 24 dB/oct low-pass, cutoff 350–800 Hz (modulated slowly by
  LFO 1), resonance 15%.
- **Modulation:** LFO 1 (1/2 or 1 bar, sine/triangle) → filter cutoff and
  Osc 1 detune (subtle ±3%).
- **FX:** Chorus (slow rate, 25% mix) → Soft Clip / tape distortion → EQ cut
  250–350 Hz by -3 dB to clear mud.

#### 3. Donk / Hollow Bass House Lead

- **Osc 1:** sine or Basic Shapes (triangle-ish), octave -1, level 100%.
- **Osc 2:** sine, octave +1 (2 octaves up, or +19 semitones for a
  fifth/hollow tone), level 0%, FM source.
- **Warp:** Osc 1 “FM from Osc 2” at 45–75%.
- **Env 1:** Attack 0 ms, Decay 180–280 ms, Sustain 0%, Release 25 ms.
- **Env 2:** very snappy (Decay 60–110 ms, Sustain 0%) → FM Amount and Pitch
  (+12 semitones over 15 ms for transient click).
- **Filter:** 12 dB/oct low-pass, cutoff 600–1200 Hz, resonance 10–20%.

#### 4. Vocal / Formant Growl

- **Osc 1:** complex spectral/harmonic wavetable (Harmonic Series, Vowel,
  Whirr, etc.) or saw, octave -2, level 100%.
- **Osc 2:** formant/vowel wavetable or sine, octave +1, level 0%, FM
  source; FM amount 30–60%.
- **Filter 1:** Formant (The Mouth) or high-resonance band-pass (resonance
  60–80%), cutoff/formant position swept by LFO 1 at 1/8 or 1/16
  retriggered.
- **Filter 2:** 24 dB/oct low-pass at 110–250 Hz for the second layer or sub.
- **FX:** Fold/Hard Clip → Multiband Compressor (OTT) → presence EQ +6–10 dB
  at 2–4 kHz → short room reverb 8–15% wet, high-passed >300 Hz.
