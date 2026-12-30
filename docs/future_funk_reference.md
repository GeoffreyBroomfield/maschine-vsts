# Future Funk / city pop production reference

Production blueprint for the Future Funk family: city pop, disco and funk sources filtered through
French house and vaporwave. The listening anchor is Zero Smoke's *SPARKLING CITY (Future Funk Mix)*:
<https://www.youtube.com/watch?v=lpdsIxRqNa8>. The mix description names the palette directly:
"funky bass and synths so bright", "retro-futuristic dance groove".

The tracklist is a reference map, not a claim about any individual track's exact processing. Numbers
below are starting points.

## Reference tracks

| Time | Track |
| --- | --- |
| 0:00 | Vantage - 50//50 |
| 3:43 | Night Tempo - Lovely! |
| 6:18 | Iden Kai - Galatica Airlines |
| 10:10 | Luanmer - Burnin' Up (feat. Mélonade) |
| 11:57 | マクロスMACROSS 82-99, Vantage - Selfish Earrings |
| 15:33 | Remlarr - Rainbow Highway |
| 19:37 | Iden Kai - Marquesa Sunrise |
| 22:17 | Night Tempo - Reversible Love |
| 25:53 | Amherst - Collision Course (feat. Rollergirl!) |
| 28:52 | ADRIANWAVE, Aesthetics Please - Stand Up!! |
| 33:00 | Engelwood - Gilligan's Island |
| 35:04 | Naokii - kill 'em with kindness |
| 37:30 | OPTML - How It Feels |
| 42:53 | Future Otaku - Clap Clap 先輩 idol from the funk |
| 47:00 | Vercetti - Office Party |
| 50:35 | Yuni Wa - Easy |
| 52:05 | UNI DELUXE - Together |
| 56:10 | HATENA - Midas |
| 59:58 | Brayan Rojitas - Mono & Asterio |
| 1:03:10 | Hiro Tadomatsu - Tokyo Disco Machine (feat. UniBe@t) |
| 1:06:27 | Dan Mason ダン·メイソン x Aritus - Kensaku Love |
| 1:09:00 | Vantage - Happiness Deluxe |
| 1:12:27 | Sondder & ULISESTEXUS - My Love |
| 1:16:04 | Mélonade - Hear What They Say (feat. Tsundere Alley) |

## Global conventions

- Tempo: 100–128 BPM, usually 108–122. Four-on-the-floor with a half-time or laid-back snare feel.
- Key: bright major and minor keys; heavy use of maj7, maj9, m9, 11, 13 and dominant 9 chords.
- Low end: mono below 100 Hz. Electric bass or synth bass carries the groove; a clean sine sub sits
  underneath and is not sent through drive or stereo effects.
- Tape/vinyl character is deliberate: gentle saturation, high-frequency roll-off, wow/flutter and
  noise, but the kick and bass still need a clean centre.
- FX ordering: source filtering -> saturation -> chorus/phaser/modulation -> sidechain -> EQ ->
  reverb/delay returns high-passed around 300 Hz.

## 1. Drums and rhythm

### 1.1 Four-on-the-floor with a dusty break underneath

```
Kick:     909/808-style electronic kick, four on the floor, 50–70 ms decay, short click.
          Layer a low-passed acoustic kick or break kick for weight; keep the electronic transient.
Break:    70s/80s funk or disco break, high-passed around 100–150 Hz if it is only a texture layer,
          or kept full-range as the main groove.
Snare:    Acoustic snare or clap on 2 and 4; 10–30 ms room, occasional gated/reverb tail 100–250 ms.
Hats:     Closed 16ths with velocity movement; open hat on off-beats; shaker or tambourine 8ths.
Perc:     Congas, bongos, cowbell, woodblock and vinyl/tape noise, 10–25% behind the grid.
Sidechain: Kick-keyed ducking on pads/chords/bass bus, 2–5 dB, 45 ms hold, 120 ms release.
```

The groove should feel like a chopped record first and an electronic track second: keep some swing,
let the break breathe, and use the electronic kick to make the four-on-the-floor readable on a
club system.

### 1.2 Break chops and fills

- Cut the source break at transients, not at bar lines, then quantize the slices to a 1/16 or 1/8
  grid.
- Use 1–2 beat repeats and stutters as fills into a section change.
- Tape-stop or filter-close the last 1/4 beat before a drop; reverse a cymbal or noise sweep into
  the downbeat.
- Keep the main break and the fill in separate sounds/groups so a filter or stutter on the fill
  does not disturb the main groove.

## 2. Bass

### 2.1 Fingerstyle / slap electric bass

```
Source:   Electric bass DI or clean bass sample, 1–4 bar phrase.
Filter:   Clean low-pass around 4–6 kHz; optional envelope filter (auto-wah) 200–2 kHz,
          resonance 25–40%, slow attack 10–20 ms.
Drive:    Console/tape saturation 10–25%, or a bass amp sim with light grit.
Modulation: Chorus 10–20% wet, 0.4–0.8 Hz; keep below 150 Hz dry and mono.
Envelope: Short note decay 120–300 ms for plucks/slaps; long notes for sustained fills.
```

Play around the root with octave pops, fifth approaches and syncopated 16th-note passing tones.
Leave gaps for the kick; sidechain the bass gently (1–3 dB) rather than crushing it.

### 2.2 Synth bass layer

```
Osc 1: Saw or pulse 35–50% width, octave -1, level 100%.
Osc 2: Pulse or saw, octave -1, level 60–80%, ±5–10 cents.
Sub:   Sine, octave -2, level 40–60%, mono, direct.
Filter: ZDF ladder LP, 24 dB/oct, cutoff 300–1.2 kHz, resonance 20–35%, drive +3 to +8 dB.
Amp env: A 1–2 ms, D 180–320 ms, S 20–40%, R 80–120 ms.
Filter env: A 0 ms, D 140–260 ms, S 10–20%, R 90 ms; amount +2.0 to +3.0 oct.
FX: Soft clip 20–35% -> glue 30–40% -> presence +2 dB at 2.4 kHz -> chorus 5–10%.
```

Layer this under or alongside the electric bass for weight; do not let both occupy the same mid
range. Use one for the finger/slap detail and one for the sub body.

### 2.3 Short bass pluck / sequence

```
Osc: Saw or pulse, octave -1; filter cutoff 500–1.8 kHz, resonance 22–30%.
Amp env: A 1 ms, D 100–160 ms, S 0%, R 60–80 ms.
Filter env: D 90–140 ms, amount +3.0 to +3.8 oct.
FX: Soft clip 25–35%, short room 8–12%, high-passed >300 Hz.
```

Good for 16th-note octave sequences and the pre-chorus lift.

## 3. Chords, keys and pads

### 3.1 City pop electric piano

```
Source: Rhodes/Wurlitzer sample or FM/wavetable electric piano.
Tone:    Low-pass 3.5–6 kHz, bell attack frame sweeping to a hollow body over 150–300 ms.
Tremolo: 4.5–6 Hz, 15–25% depth, stereo phase offset 90–180°.
Chorus: 20–30% wet; phaser 0.25–0.4 Hz, 35–45% mix for the wobble.
Amp env: A 1–3 ms, D 600–900 ms, S 18–30%, R 500–800 ms.
```

Voice chords in the upper mid range (C3–G4); leave the low end to the bass. Double the top note
with a bell or FM pluck for sparkle.

### 3.2 Juno-style pad and strings

```
Osc 1: Saw, octave 0, level 100%.
Osc 2: Saw/pulse, octave 0, level 75–85%, +8 to +16 cents; unison 5–7 voices,
       detune ±10–18 cents, spread 85–100%.
Filter: Ladder LP 24 dB/oct, cutoff 2.2–4.8 kHz, resonance 8–15%, drive 0–2 dB.
Amp env: A 350–900 ms, D 800–1500 ms, S 78–88%, R 1.2–2.2 s.
Filter env: A 300–700 ms, D 900–1600 ms, S 50–70%, R 1.2 s; amount +0.5 to +1.0 oct.
Modulation: Slow triangle 1/1 or 1/2 -> cutoff 8–16%; BBD-style chorus 70–90% wet.
Reverb: Plate 1.2–1.8 s, 18–25% wet, high-passed at 350 Hz.
```

### 3.3 Brass stabs and orchestral hits

```
Osc 1: Saw, octave 0; Osc 2: Saw, +8 to +12 cents; unison 3–5 voices, spread 60–80%.
Filter: Ladder LP 2.8–5.2 kHz, resonance 15–22%, drive +3 dB.
Amp env: A 8–20 ms, D 180–300 ms, S 25–45%, R 200–300 ms.
Filter env: A 8–15 ms, D 180–320 ms, S 25–40%, R 200 ms; amount +1.2 to +1.8 oct.
FX: Chorus 50–70% -> soft saturation 15–25% -> plate 10–18% high-passed.
```

For an orchestral hit, layer a brass stab with a short noise/cymbal attack and a low timpani-like
thump on the downbeat. Keep hits sparse so they mark section changes.

### 3.4 Attack plucks, bells and arps

```
Pluck: Saw or sync wave, cutoff 3–8 kHz, resonance 15–30%, amp decay 120–250 ms,
       filter decay 100–220 ms, sustain 0–10%.
Bell:  Sync/saw frame sweeping from bright harmonic to hollow; decay 350–700 ms, sustain 0–15%;
       chorus 20–30%, small plate 8–12%.
Arp:   Mono or thin poly, 1/16 or 1/8T gated, cutoff motion via LFO 1/2–1 bar, delay 1/8 or 1/8T
       15–25% wet, high-passed at 300 Hz.
```

## 4. Leads, talkbox and vocal chops

### 4.1 Future Funk glide lead

```
Osc 1: Saw, octave 0, level 100%; Osc 2: Saw, +7 cents; unison 3–5 voices, detune ±6–10 cents.
Filter: Ladder LP 4.5–8 kHz, resonance 14–20%, drive +4 to +6 dB.
Amp env: A 2–4 ms, D 300–420 ms, S 70–80%, R 260–340 ms.
Filter env: A 0 ms, D 220–380 ms, S 45–60%, R 260 ms; amount +1.0 to +1.6 oct.
Modulation: Mono legato glide 40–90 ms; vibrato 5–6 Hz, 250–450 ms delay, 5–10 cents;
            pitch bend ±2 semitones.
FX: Soft saturation 20–35% -> glue 40–50% -> presence +2 dB -> chorus 15–25% ->
    tempo delay 1/8 or 1/8T 18–25% wet, feedback 25–35%, high-passed at 300 Hz.
```

### 4.2 Talkbox / formant lead

```
Source: Formant/vowel wavetable or parallel band-pass formant bank.
F1: 500–800 Hz, Q 6–10; F2: 1000–1600 Hz, Q 8–12; F3: 2400–3000 Hz, Q 10–14.
Morph: Envelope or LFO 1/8T–1/8 moves vowel position 20–35%.
Amp env: A 4–8 ms, D 350–500 ms, S 72–82%, R 250–320 ms.
FX: Soft saturation 20% -> glue 40–50% -> presence +2–3 dB -> chorus 15–25% -> short plate 10–15%.
```

### 4.3 Vocal chop treatment

- Pitch vowel phrases up or down 2–12 semitones; keep formant control separate where available.
- Cut on vowels/consonants, not arbitrary zero crossings; reverse some hits into downbeats.
- Use 1/16 or 1/8 stutters, a short fade at each slice, and a high-pass around 200–300 Hz.
- Spread doubles left/right with a 10–25 ms offset; keep the primary chop mono-compatible.

## 5. Sample and chop workflow

Future Funk is sample-led; the synth patches support the record rather than define it.

1. Find a 2–4 bar phrase with a clear chord, bass and vocal hook. Prefer clean audio; keep the
   source sample rate high until the final export.
2. Trim to the groove, warp to project tempo (0–8% is enough for most sources), then cut at
   transients on a 1/16 grid.
3. High-pass the opening and sweeps to expose the filter; automate cutoff up into the chorus.
4. Layer electronic kick/snare and a clean sine sub under the sample for weight; sidechain pads
   and chords against the kick.
5. Chop the vocal phrase into 1–2 beat hits; pitch, reverse and stutter individual slices.
6. Resample the finished loop if you want fixed effects, then arrange in 4/8/16-bar blocks.

## 6. Mix glue and FX

- **Tape/vinyl**: wow/flutter ±3–8 cents, high-frequency roll-off around 10–14 kHz, crackle/noise
  5–15% wet; keep the sub dry.
- **Chorus**: 0.4–0.8 Hz, 2–5 ms delay, 30–70% wet on keys, pads and leads; keep bass mono below
  150 Hz.
- **Phaser**: 0.25–0.4 Hz, 35–45% mix on electric piano and sample loops.
- **Filter sweeps**: one control moving cutoff 200 Hz–6 kHz while resonance rises 10–28%;
  compensate level with a soft clip or output trim.
- **Delay**: 1/8 or 1/8T, 18–25% wet, feedback 25–35%, high-passed at 300 Hz.
- **Reverb**: plate 1.2–1.8 s, 15–25% wet, high-passed at 350 Hz; keep the low end out.
- **Sidechain**: 3630-style RMS compressor or 1/4-note ducking; 2–5 dB on chords/pads, 1–3 dB on
  bass, never on the sub alone without a split.

## 7. Snarl and existing VST mapping

Snarl is a single wavetable oscillator with three unison voices and a sine sub; these presets are
starting points, not emulations.

| Future Funk role | Existing Snarl preset |
| --- | --- |
| Glide / bright lead | Future Funk Lead, Super Lead, French Glide Lead |
| Slap / electric-style bass | French Slap Bass |
| Driven synth bass | French Drive Bass |
| Short bass / disco pluck | Disco Pluck Seq, Saw Pluck, Sync Pluck |
| Brass / synth stab | Disco Brass Stab, Synth Brass, Rave Stab |
| Strings / pad | Juno Strings, Nu-Disco Pad |
| Electric piano / bell keys | DX EP Keys |
| Formant / talkbox lead | Talkbox Lead |
| Chord instrument | Future Chords, Chord Organ |

Pair Snarl with Afterglow for slow pads, DarkPluck for bells, LowEnd for sub and SoulChords for
chord banks. Known Snarl limits against this reference: one oscillator, one ladder filter, no
velocity-to-cutoff, no separate amp/filter ADSR, no pitch modulation (glide/vibrato), fixed chorus
and no delay, phaser or reverb. Those belong to the sample layer, the other plug-ins or the host.

## 8. Gaps to hunt

- City pop/disco/funk drum breaks and one-shot kicks, snares, claps, hats, tambourine, congas.
- Electric bass DI/slap phrases and one-shots; Rhodes and Wurlitzer chords/one-shots.
- Brass stabs, orchestral hits, synth flute, talkbox/vocoder phrases.
- Pitched-up/down soulful or Japanese city pop vocal chops, ad-libs and short vocal phrases.
- Vinyl crackle, tape hiss, wow/flutter, reverse cymbals, noise risers, tape-stop effects.

The synth side is mostly covered by the current plug-ins; the sample source and chop workflow will
do more for the genre than another preset.
