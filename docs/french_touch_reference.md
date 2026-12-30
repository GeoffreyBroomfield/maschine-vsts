# French Touch / Nu-Disco synthesis reference

Technical blueprint for dual-oscillator wavetable patches in the French Touch / Nu-Disco family:
Breakbot, Chromeo, Daft Punk (Homework through Alive), and the Juno/Jupiter/DX7 heritage they draw on.
Numbers are starting points, not measurements of any particular record. Oscillator phases assume
free-running analog drift unless stated; all sub layers are mono below 100 Hz.

Classic hardware behaviours referenced:

- Juno-106: DCOs with per-voice phase reset, BBD chorus Mode I around 0.5 Hz and Mode II around
  0.8 Hz, nominal 1.5-5 ms delay line, inverted-triangle LFOs sweeping the two delay taps in
  opposition.
- Minimoog Model D ladder: 24 dB/oct transistor ladder, input overdrive adds even/odd harmonics
  before the four poles; resonance loss of low end is part of the sound.
- DX7/Rhodes: fast transient partials, envelope-driven timbre, and a short pitch settle on attack.
- ZDF/OTA filters: trapezoidal integration with prewarped cutoff and saturated feedback path;
  cutoff and resonance interact instead of moving independently.
- Mutronics Mutator: resonant filter sweep where one control moves cutoff and resonance together.
- Alesis 3630: RMS sidechain compressor associated with French house pumping; a tempo-locked
  ducking curve is the cleaner modern equivalent.

## Global conventions

- Bass pitch range: F0-C2 (MIDI 29-48). Chords and pads: C3-G5. Leads: C3-C5.
- Bass mono/legato: 20-50 ms portamento; 40-90 ms for glossy future-funk leads.
- Sub: sine, 0% stereo spread, direct path after filter or post-distortion blend. Never feed
  the sub through a wavefolder or hard clip.
- Phase: `rand_phase = 0` for bass and FM-style transients; modest random phase for pads only.
- Envelope times: A/D/R in ms unless seconds stated. Filter envelope amount is in octaves or
  percent of full range; amp sustain is 0-100%.
- FX ordering: waveshape/distortion -> EQ shaping -> multiband glue -> time/chorus effects.
  Reverb returns high-passed around 300 Hz; low end stays dry and mono.

## 1. Basses and plucks

### 1.1 Rubber/Slap Funk Bass (Chromeo / Breakbot)

```
Osc 1: Saw, octave -1, level 100%, phase rand 0%, 0 cents
Osc 2: Pulse 35% width, octave -1, level 72%, +7 cents; unison 3 voices, detune +/-4 cents,
       spread 25%
Sub:   Sine, octave -2, level 55%, direct post-filter
Filter: ZDF ladder LP, 24 dB/oct, cutoff 180-900 Hz (envelope peak 1.4 kHz), resonance 18-24%,
        input drive +4 to +7 dB (pre-filter), ladder feedback saturation tanh
Amp env: A 1 ms, D 220-300 ms, S 12-20%, R 80-120 ms; velocity -> level 40%
Filter env: A 0 ms, D 150-260 ms, S 8-15%, R 90 ms; amount +2.2 to +3.0 oct;
            velocity -> cutoff +25 to +40%
Modulation: none for the core slap; optional LFO 1/8 sine -> cutoff 0-5% for slow movement
FX: hard/soft clip after filter (drive 30-45%), then 3-band glue 30-40%, presence
    +2.0 dB at 2.4 kHz, tiny room 5% high-passed
Macros: 1 Cutoff/Res, 2 Decay/Snappiness, 3 Drive/Color, 4 Sub/Punch
```

Use a short filter decay and low sustain; the pitch must be locked to the sub. The snappy
character comes from the filter envelope and velocity-to-cutoff, not from a long amp release.

### 1.2 Driven French House Bass (Daft Punk "Human After All" / Alive)

```
Osc 1: Saw (asymmetric), octave -1, phase rand 0%, 0 cents
Osc 2: Square/Pulse 45%, octave -1, level 80%, -9 cents; unison 2 voices, detune +/-6 cents,
       spread 15%
Sub:   Sine, octave -2, level 40%, parallel blend after distortion
Filter: ZDF ladder LP, 24 dB/oct, cutoff 240-1.2 kHz, resonance 28-36%, input drive +8 to
        +12 dB; optional parallel resonant BP at 700-1.2 kHz, Q 4-6, 25% mix
Amp env: A 1-2 ms, D 280-400 ms, S 35-48%, R 120-160 ms
Filter env: A 0 ms, D 250-380 ms, S 20%, R 120 ms; amount +1.8 to +2.4 oct
Modulation: 1/4 or 1/8 triangle -> cutoff +/-8-12%; no pitch modulation
FX: diode/hard clip pre-filter or post-filter (try both; post-filter is brighter and more
    consistent), glue 45-55%, presence +3 dB, chorus 5-10%
Macros: 1 Cutoff/Res, 2 Drive/Color, 3 Envelope Snappiness, 4 Sub/Punch
```

The drive gain and filter resonance must track together; at high resonance a diode clip after
the filter keeps the peak from dominating. Asymmetric pulse width gives the mid-range grind.

### 1.3 Short Disco Pluck / Bass Sequence

```
Osc 1: Saw, octave -1, level 100%, phase rand 0%, 0 cents
Osc 2: Pulse 30%, octave -1, level 65%, +5 cents; unison 3 voices, detune +/-5 cents,
       spread 30%
Sub:   Sine, octave -2, level 35%, direct
Filter: ZDF ladder LP, 24 dB/oct, cutoff 500-1.8 kHz, resonance 22-30%, drive +3 to +5 dB
Amp env: A 0.5-1 ms, D 110-160 ms, S 0%, R 60-80 ms; velocity -> cutoff 30%
Filter env: A 0 ms, D 90-140 ms, S 0%, R 60 ms; amount +3.0 to +3.8 oct
Modulation: optional 1/16 triangle -> cutoff 6-12%, or 16th-note gate from host
FX: soft clip 25-35%, glue 30-40%, short plate/room 8-12% high-passed >300 Hz
Macros: 1 Cutoff, 2 Decay/Snappiness, 3 Drive, 4 Delay/Reverb send
```

The amp decays to zero before the next 16th at 110-130 BPM; leave release short enough that
the pluck re-triggers cleanly. Small +/-2-5 cent detune and a little LFO drift keep it from
sounding like a static sample.

## 2. Chords, stabs, keys and pads

### 2.1 Disco Brass / Synth Stabs (Juno-106 / Jupiter heritage)

```
Osc 1: Saw, octave 0, level 100%, 0 cents
Osc 2: Saw, octave 0, level 85%, +8 to +12 cents; unison 3-5 voices, detune spread +/-8 to
       +/-14 cents, stereo spread 60-80%
Sub:   Square/Sine, octave -1, level 10-15%, mono
Filter: ZDF ladder LP, 24 dB/oct, cutoff 2.8-5.2 kHz, resonance 15-22%, drive +3 dB
Amp env: A 10-25 ms, D 300-450 ms, S 55-68%, R 220-300 ms; velocity -> cutoff 25%
Filter env: A 8-15 ms, D 220-380 ms, S 30-45%, R 220 ms; amount +1.2 to +1.8 oct
Modulation: Juno-106 BBD chorus, LFO triangle inverted; Mode I 0.5 Hz, delay 2-3 ms,
            depth 2.5 ms, 55-70% wet; Mode II 0.8 Hz, delay 3-5 ms, depth 3.5 ms, 65-80%
FX: chorus (BBD) before glue -> soft tanh 15-25% -> glue 35-45% -> presence +2 dB ->
    plate 12-18% high-passed
Macros: 1 Cutoff/Res, 2 Attack/Decay, 3 Chorus/Width, 4 Reverb
```

For the stab envelope, use a faster amp/filter decay (180-260 ms) and S 25-40%. The BBD chorus
is the width; keep the sub and 150-300 Hz dry and mono.

### 2.2 Lush Nu-Disco Pads and Strings

```
Osc 1: Saw, octave 0, level 100%, 0 cents
Osc 2: Saw/Pulse blend, octave 0, level 80%, +10 to +16 cents; unison 5-7 voices, detune
       +/-10 to +/-18 cents, spread 85-100%
Sub:   Sine, octave -1, level 0-5%, mono
Filter: ZDF ladder LP, 24 dB/oct, cutoff 2.2-4.8 kHz, resonance 8-15%, drive 0-2 dB
Amp env: A 350-900 ms, D 800-1500 ms, S 78-88%, R 1.2-2.2 s
Filter env: A 300-700 ms, D 900-1600 ms, S 50-70%, R 1.2 s; amount +0.5 to +1.0 oct
Modulation: slow triangle 1/1 or 1/2 -> cutoff 8-16% (and pitch drift +/-2-4 cents if the
            oscillator supports it); chorus 1 Mode I or II
FX: BBD chorus 70-90% -> soft saturation 10% -> glue 30-40% -> presence +1-2 dB ->
    plate reverb 1.2-1.8 s, 18-25% wet high-passed at 350 Hz -> high-shelf +1 dB at 8 kHz
Macros: 1 Cutoff, 2 Attack/Release, 3 Width/Chorus, 4 Reverb throw
```

Keep stereo spread on the oscillators and chorus; keep everything below 150 Hz mono or
high-passed out of the reverb.

### 2.3 Vintage EP / Bell Keys (DX7 / Rhodes hybrid)

```
Osc 1: Sync/Saw hybrid table, octave 0, level 100%, phase rand 0%, 0 cents; morph sweeps
       from a bright harmonic frame to a hollow bell frame
Osc 2: Sine/triangle at +12 semitones, level 35-45%, +3 cents; optional short pitch envelope
       +20 to +40 cents decaying over 25-45 ms
Sub:   None (or sine octave -1 at 0-8% for weight)
Filter: ZDF ladder LP, 24 dB/oct, cutoff 3.8-6.5 kHz, resonance 8-12%, drive +2 dB;
        key tracking 50-70%
Amp env: A 1-3 ms, D 600-900 ms, S 18-30%, R 500-800 ms; velocity -> level 60%
Filter env: A 0 ms, D 180-350 ms, S 25-35%, R 350 ms; amount +1.5 to +2.5 oct
Modulation: 1/4 sine or triangle -> morph/cutoff 8-12% for tine shimmer; tremolo 4.5-6 Hz
            (amp or filter) 15-25% depth; phaser 0.25-0.4 Hz, depth 40%, 40% mix
FX: phaser 35-45% -> chorus 20-30% -> glue 25-35% -> presence +2 dB -> small plate 10%
Macros: 1 Cutoff/Tone, 2 Decay, 3 Phaser/Chorus, 4 Reverb
```

The bell transient is the frame sweep plus the fast decay; the DX-style metallic edge comes
from sync/higher partials, not from raising cutoff to maximum.

## 3. Leads, talkbox and formant patches

### 3.1 Talkbox / Formant Synth Lead

```
Osc 1: Formant/vowel wavetable, octave 0, level 100%, 0 cents; morph moves between vowel
       frames
Osc 2: Saw, octave 0, level 30-40%, +5 cents; unison 2 voices, detune +/-4 cents
Sub:   Sine, octave -1, level 0-5%
Filter: parallel band-pass formant bank, 2-3 bands; F1 500-800 Hz Q 6-10, F2 1000-1600 Hz
        Q 8-12, F3 2400-3000 Hz Q 10-14; or formant wavetable morph driven by envelope
Amp env: A 4-8 ms, D 350-500 ms, S 72-82%, R 250-320 ms
Filter env: A 0 ms, D 300-500 ms, S 55-70%, R 260 ms; amount maps vowel morph 0.2-0.4
Modulation: 1/8T or 1/8 sine -> morph/cutoff 20-35%; velocity -> formant depth 25-40%
FX: soft saturation 20% -> glue 40-50% -> presence +2-3 dB -> chorus 15-25% ->
    short plate 10-15%
Macros: 1 Vowel/Morph, 2 Cutoff, 3 Drive, 4 Vibrato/Formant depth
```

The formant peak is a narrow resonance, not a low-pass opening. On a wavetable synth, automate
the formant frame and keep a modest saw layer underneath for consonant definition.

### 3.2 Classic Glide Mono Lead

```
Osc 1: Saw, octave 0, level 100%, 0 cents
Osc 2: Saw, octave 0, level 75%, +7 cents; unison 3 voices, detune +/-6 cents, spread 45%
Sub:   Sine, octave -1, level 0-10%
Filter: ZDF ladder LP, 24 dB/oct, cutoff 4.5-8 kHz, resonance 14-20%, drive +4 to +6 dB
Amp env: A 2-4 ms, D 300-420 ms, S 70-80%, R 260-340 ms
Filter env: A 0 ms, D 220-380 ms, S 45-60%, R 260 ms; amount +1.0 to +1.6 oct
Modulation: mono legato glide 30-80 ms; pitch bend +/-2 semitones (or +/-12 switchable);
            LFO 5-6 Hz sine -> pitch 5-10 cents; vibrato delay 250-450 ms;
            LFO 1/8 -> cutoff 6-10%
FX: soft/hard saturation 20-35% -> glue 40-50% -> presence +2 dB -> stereo chorus 15-25% ->
    tempo delay 1/8 or 1/8T, 18-25% mix, feedback 25-35%, high-passed at 300 Hz
Macros: 1 Cutoff/Res, 2 Glide/Vibrato, 3 Drive, 4 Delay/Reverb
```

The glide must be legato-only and slower for future-funk leads (40-90 ms); the vibrato LFO
should not start until after the attack unless the patch is a slow solo lead.

## 4. Post-synth processing and macro layout

### 4.1 Sidechain / pumping

- Alesis 3630-style RMS compressor: threshold -18 to -24 dBFS, ratio 4:1 to 8:1, attack
  10-20 ms (slow enough to leave the transient), release 120-240 ms, soft knee 6-10 dB,
  sidechain high-passed around 80-120 Hz.
- Tempo-locked alternative: 1/4-note ducking curve, 0-4 dB residual gain at maximum duck,
  ~45 ms hold, ~120 ms release, smooth cosine/shaper curve. Apply to chords/pads/bass bus
  after the synth, not inside the oscillator.
- Do not duck the sub independently of the kick unless the bass is split; a mono sub with a
  clean envelope is more reliable than a broadband ducker on the bass.

### 4.2 Filter sweeps

Mutronics Mutator-style resonant sweep: one knob moves cutoff 200 Hz to 6 kHz while
resonance rises from 10% to 28% and input drive rises from 0 to +6 dB. Keep the Q peak
compensated with a gentle output trim or soft clip so the sweep gets brighter without a
volume jump. The sweep is post-oscillator and pre-glue.

### 4.3 Eight-macro performance template

| Macro | Controls | Range |
| --- | --- | --- |
| 1 | Filter Cutoff / Resonance | 80 Hz-16 kHz / 0-35% |
| 2 | Envelope Snappiness / Decay | Attack 0-25 ms, Decay 40-800 ms |
| 3 | Analog Drive / Color | Drive 0-100%, Shape Soft -> Fold/Hard |
| 4 | Chorus / Width | 0-100% wet, stereo spread 0-100% |
| 5 | Reverb | 0-35% mix, plate/room size |
| 6 | Delay | 0-35% mix, 1/8 or 1/8T, feedback 0-40% |
| 7 | Vibrato / Pitch Drift | 0-12 cents, 4.5-6.5 Hz |
| 8 | Sub / Punch | Sub 0-70%, amp decay 80-400 ms |

## Snarl translation

Snarl is a single wavetable oscillator with three unison voices and a sine sub, not a true
dual-oscillator synth. The following presets use the existing parameters; they are starting
points for the archetypes above, not exact emulations:

| Reference archetype | Snarl preset |
| --- | --- |
| Rubber/Slap Funk Bass | French Slap Bass |
| Driven French House Bass | French Drive Bass |
| Short Disco Pluck | Disco Pluck Seq |
| Disco Brass / Synth Stab | Disco Brass Stab |
| Lush Pad / Strings | Juno Strings, Nu-Disco Pad |
| Vintage EP / Bell Keys | DX EP Keys |
| Talkbox / Formant Lead | Talkbox Lead |
| Classic Glide Lead | French Glide Lead |

Known Snarl limits against the reference: no second oscillator or FM operator, no independent
filter topology selection beyond the single 24 dB ladder, no velocity-to-cutoff routing, no
separate amp/filter ADSR, no pitch modulation (vibrato/glide), a fixed-rate chorus rather than
Juno BBD modes I/II, and no delay, phaser or reverb. Those are the next engine features if
these blueprints become hard requirements.
