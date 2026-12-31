# Maschine+ lightweight VSTs

Seven small VST3 plug-ins for the Native Instruments MASCHINE+: five instruments and two effects. They are built
for the unit itself — an Intel Atom E3940, 3.7 GB RAM, no AVX — and for the way MASCHINE+ hosts a plug-in: it puts
the parameters on its knobs and displays and never opens an editor. None of these has a GUI. Each one is a
single-component VST3 (processor and edit controller in one object) built from a parameter table, with a plain C++
DSP engine behind it.

The vendor name the unit lists them under is `Geoffrey Broomfield`; every bundle is version 1.0.0.

The [`panel/`](panel/README.md) folder puts the MASCHINE+ PANEL page — a native segmented face and audio level
bars in three modes — and the slot-stack icons on the unit for all seven.

The common VST helpers under `common/` and the build files under `cmake/`, `docker/`, `tools/` and `tests/` come
from Native Instruments' MIT-licensed `maschine-plus-sdk-examples` (see [LICENSE.txt](LICENSE.txt) and
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt)). The seven plug-ins and the additions to the parameter display
table are this repository's own.

## Screenshots

LowEnd on the MASCHINE+ displays:

![LowEnd's native PANEL face](screenshots/lowend-face.png)

Afterglow page 2:

![Afterglow's native PANEL face](screenshots/afterglow-face.png)

## The plug-ins

### Afterglow — instrument, 6 voices, four parameter pages

A two-oscillator pad. Each voice passes a high-pass, an optional drive stage and its own ladder filter; a slow LFO
sweeps the cutoff when Movement is up, the two oscillators are detuned, and a chorus sits across the output. The
Wave selector picks the pair of waves. Page 2 adds the seedy/tape controls; page 3 adds the filter envelope, glide
and expression controls; page 4 adds Sub Root. No reverb or noise layer: pair it with Rumble for space and LowEnd
for sub. The new controls were appended as parameter ids 8–24, so an older project or preset loads with the
original eight values and the new controls at their defaults.

| Page | Parameter | Range | Default |
| --- | --- | --- | --- |
| 1 | Attack | 0.05 – 4.0 s | 1.2 s |
| 1 | Release | 0.1 – 8.0 s | 2.5 s |
| 1 | Cutoff | 100 Hz – 12 kHz | 1.4 kHz |
| 1 | Movement | 0 – 100 % | 45 % |
| 1 | Detune | 0 – 100 % | 30 % |
| 1 | Chorus | 0 – 100 % | 40 % |
| 1 | Wave | Saw+Saw, Saw+Sqr, Pulse, Tri+Saw, Sine+Sine, Saw+Sub, Saw+Tri, Sqr+Sqr, Sqr+Sub, Sqr+Oct, Tri+Tri, Tri+Sub, Sine+Tri, Sine+Saw, Sine+Sub, Saw+Oct | Saw+Saw |
| 1 | Level | 0 – 1 gain, shown in dB | 0.75 |
| 2 | Drive | 0 – 100 % | 0 % |
| 2 | Drift | 0 – 100 % | 0 % |
| 2 | Resonance | 0 – 100 % | 30 % |
| 2 | Highpass | 20 – 600 Hz | 20 Hz |
| 2 | Tilt | −100 – +100 % | 0 % |
| 2 | Crush | 0 – 100 % | 0 % |
| 2 | Spread | 0 – 100 % | 100 % |
| 2 | Rate | 0.05 – 4.0 Hz | 0.12 Hz |
| 3 | Filter EG | −100 – +100 % | 0 % |
| 3 | EG Attack | 0.01 – 4.0 s | 350 ms |
| 3 | EG Decay | 0.05 – 6.0 s | 1.2 s |
| 3 | Keytrack | 0 – 100 % | 0 % |
| 3 | Vel Sens | 0 – 100 % | 100 % |
| 3 | Glide | 0 – 400 ms | 0 ms |
| 3 | Age / Drop | 0 – 100 % | 0 % |
| 3 | Sub Trim | 0 – 100 % | 50 % |
| 4 | Sub Root | −24 – +24 st | 0 st |

`Sub Trim` only changes the oscillator mix on the four sub waves (Saw+Sub, Sqr+Sub, Tri+Sub and Sine+Sub). `Sub Root`
offsets that sub oscillator in semitones without moving the main oscillator (0 st keeps the original octave-down
sub). Both are neutral on the other wave pairs. The two `+Oct` pairs put the second oscillator an octave above the
first.

### SoulChords — instrument, 16 voices

A chord-bank instrument: a note plays one chord of the selected bank — 16 per bank, four banks — transposed by
Key. The notes of the chord are spread over up to 120 ms by Strum and panned across the stereo field, each in
its own voice. Voicing re-voices the chord. Tone is a ladder low-pass and Chorus sits on the output.

A note picks its pad by pitch: 16 semitones upward from C3 (60) give the 16 chords in order, and pitches 36–51
are shifted up an octave into that range.

| Parameter | Range | Default |
| --- | --- | --- |
| Key | C – B | C |
| Bank | Neo Soul, RnB, J-Pop, Dark | Neo Soul |
| Voicing | Close, Drop 2, Open | Close |
| Strum | 0 – 120 ms | 18 ms |
| Attack | 0.005 – 2.0 s | 40 ms |
| Release | 0.1 – 6.0 s | 1.2 s |
| Tone | 300 Hz – 9 kHz | 2.8 kHz |
| Chorus | 0 – 100 % | 35 % |

### DarkPluck — instrument, 8 voices

A two-operator FM pluck and bell: a sine modulator at twice the carrier frequency, with Mod as the modulation
index, plus a sine sub an octave down. Sub Root offsets the sub by −24 to +24 semitones while it keeps tracking
the played note; 0 st is the original octave-down sub. Drive saturates the mix before the ladder low-pass (Tone),
Width spreads the voices across the stereo field, and a soft clip catches the output. The envelope is a fast
attack and a decaying tail.

| Parameter | Range | Default |
| --- | --- | --- |
| Mod | 0 – 100 % | 35 % |
| Decay | 0.04 – 2.5 s | 350 ms |
| Tone | 200 Hz – 10 kHz | 2.2 kHz |
| Drive | 0 – 100 % | 30 % |
| Sub | 0 – 100 % | 20 % |
| Width | 0 – 100 % | 50 % |
| Attack | 1 – 250 ms | 2 ms |
| Level | 0 – 1 gain, shown in dB | 0.78 |
| Sub Root | −24 – +24 st | 0 st |

### Snarl — instrument, 8 voices, five parameter pages

A wavetable synth built for the two-display problem: a small bank of bold tables, one shape/motion page, one
envelope page, a preset/FX page and a character page. Seven bank choices — Basic, Pulse, Sync, Saw, Formant,
Growl and Fold — each morph across eight frames with Morph. Wave Set selects the Classic tables or the more
aggressive Character tables (harder sync, denser folds, wider formants and FM growl ratios). The tables are
band-limited at 256 harmonics and shared across instances. Growl and Formant are the talking-bass end; Pulse,
Sync, Saw and Fold cover electro stabs, leads and gritty basses; Basic is the plain shapes.

Unison detunes three oscillators up to ±14 cents per voice and spreads polyphonic voices across the stereo field;
Sub adds a sub oscillator an octave below the note after the filter, with Sub Shape choosing Sine, Tri, Square or
Saw, and Sub Root offsets it by −24 to +24 semitones while it keeps tracking the played note (0 st is the original
octave-down sub). A separate noise layer offers White, Pink, Brown, Blue or Crush noise with Level, Pitch
(a 100 Hz–16 kHz low-pass) and stereo Width. Warp reshapes the wavetable phase with off, Sync, Bend+, Bend−,
Mirror, Quantize, FM, AM, 4 Saw and Peak; Warp Amt sets the depth, Peak is a one-cycle phase emphasis distinct from
Mirror, and AM stays unipolar so it does not invert the oscillator. Osc Oct and Osc Fine tune the main oscillator
in octaves and cents without moving the sub. Drive saturates after the filter, so the bite stays when the cutoff is
low. Shape picks the drive curve: Soft is the original tanh, Fold is a wavefolder for the growl/bark end, and Hard
is a hard clip; the gain compensation is matched across the three curves so high Drive keeps body instead of
collapsing. Glue is a three-band OTT-style compressor (120 Hz and 2.5 kHz crossovers) that lifts quiet harmonics
and tames peaks. Presence is a broad 2.4 kHz peaking EQ for the nasal bark band, and Chorus is a short stereo
chorus for width. Cutoff runs from 80 Hz to 16 kHz; above 9 kHz the ladder blends out and is fully bypassed at
14 kHz, so wide-open is actually open. The LFO is tempo-synced to the host (1/1 through 1/32, with triplets) and
moves Morph and Cutoff together, adding a smaller movement to Warp Amt when Warp is on; LFO Shape chooses sine,
triangle, saw or square. The ADSR drives the amplifier and, through Filter EG, the cutoff (±4 octaves). Chord maps
a single note to Off, Octave, Fifth, Major, Minor, Sus2, Min7 or Maj7; the chord notes are real voices, so four-note
chords use four of the eight voices. Page 5 adds Filter Type (LP 24, LP 12, BP 12, HP 12 and Notch), a per-note
Pitch EG with its own decay, and extra LFO sends for Drive, Presence, Unison and pitch. No delay or reverb: pair it
with Rumble.

Page 3 holds the preset selector and the FX/chord controls: Init, Wub 1/8, Wub 1/16, Dub Scream, Optimus, Vowel
Bass, Vowel Lead, Reese, Dirty Reese, Fold Bass, Bass House, Donk Bass, Acid Pulse, Saw Pluck, Sync Pluck, Super
Lead, Electro Lead, Rave Stab, Electro Stab, Hoover, Siren, Bass House Bark, House Stab, Future Chords, Minor Pad,
UKG Pluck, Future Funk Lead, Synth Brass, Chord Organ, Saw Stack, French Slap Bass, French Drive Bass, Disco Pluck
Seq, Disco Brass Stab, Juno Strings, Nu-Disco Pad, DX EP Keys, Talkbox Lead, French Glide Lead, Sync Lead,
Mirror Pad, Quantize Pluck, FM Bell, Noise Wash and Sync Funk Bass. The French Touch
presets are the Snarl translation of [docs/french_touch_reference.md](docs/french_touch_reference.md); the Future
Funk / city pop production notes and tracklist anchor are in
[docs/future_funk_reference.md](docs/future_funk_reference.md), mapped onto the existing presets. Choosing one
writes its values into the other controls, so the knobs show and edit the loaded sound from there; loading a state
keeps the stored values instead of reapplying the preset.

For a wub, start on Growl or Formant with Drive high and Shape on Fold, Cutoff low, LFO Rate at 1/8 or 1/16, LFO
Depth around 60–80%, Glue around 50–75% and Presence around 50–80%. For a pluck or stab, use Saw or Sync, a
short Decay, low Sustain and a positive Filter EG; for a chord patch choose a Chord mode and play one note per
chord.

| Page | Parameter | Range | Default |
| --- | --- | --- | --- |
| 1 | Wave | Basic, Pulse, Sync, Saw, Formant, Growl, Fold | Saw |
| 1 | Morph | 0 – 100 % | 35 % |
| 1 | Cutoff | 80 Hz – 16 kHz | 5 kHz |
| 1 | Resonance | 0 – 100 % | 15 % |
| 1 | Drive | 0 – 100 % | 15 % |
| 1 | Unison | 0 – 100 % | 35 % |
| 1 | Sub | 0 – 100 % | 15 % |
| 1 | Level | 0 – 1 gain, shown in dB | 0.78 |
| 2 | LFO Rate | 1/1, 1/2, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 | 1/8 |
| 2 | LFO Depth | 0 – 100 % | 0 % |
| 2 | LFO Shape | Sine, Tri, Saw, Square | Sine |
| 2 | Filter EG | −100 – +100 % | +25 % |
| 2 | Attack | 1 ms – 2 s | 4 ms |
| 2 | Decay | 5 ms – 4 s | 400 ms |
| 2 | Sustain | 0 – 100 % | 55 % |
| 2 | Release | 10 ms – 5 s | 250 ms |
| 3 | Preset | Init, Wub 1/8, Wub 1/16, Dub Scream, Optimus, Vowel Bass, Vowel Lead, Reese, Dirty Reese, Fold Bass, Bass House, Donk Bass, Acid Pulse, Saw Pluck, Sync Pluck, Super Lead, Electro Lead, Rave Stab, Electro Stab, Hoover, Siren, Bass House Bark, House Stab, Future Chords, Minor Pad, UKG Pluck, Future Funk Lead, Synth Brass, Chord Organ, Saw Stack, French Slap Bass, French Drive Bass, Disco Pluck Seq, Disco Brass Stab, Juno Strings, Nu-Disco Pad, DX EP Keys, Talkbox Lead, French Glide Lead, Sync Lead, Mirror Pad, Quantize Pluck, FM Bell, Noise Wash, Sync Funk Bass | Init |
| 3 | Shape | Soft, Fold, Hard | Soft |
| 3 | Glue | 0 – 100 % | 0 % |
| 3 | Presence | 0 – 100 % | 0 % |
| 3 | Chorus | 0 – 100 % | 0 % |
| 3 | Chord | Off, Octave, Fifth, Major, Minor, Sus2, Min7, Maj7 | Off |
| 3 | Sub Root | −24 – +24 st | 0 st |
| 3 | Warp | Off, Sync, Bend +, Bend −, Mirror, Quantize, FM, AM, 4 Saw, Peak | Off |
| 4 | Warp Amt | 0 – 100 % | 0 % |
| 4 | Sub Shape | Sine, Tri, Square, Saw | Sine |
| 4 | Noise Type | White, Pink, Brown, Blue, Crush | White |
| 4 | Noise Level | 0 – 100 % | 0 % |
| 4 | Noise Pitch | 100 Hz – 16 kHz | 16 kHz |
| 4 | Noise Width | 0 – 100 % | 0 % |
| 4 | Osc Oct | −2 – +2 oct | 0 |
| 4 | Osc Fine | −100 – +100 ct | 0 |
| 5 | Wave Set | Classic, Character | Classic |
| 5 | Filter Type | LP 24, LP 12, BP 12, HP 12, Notch | LP 24 |
| 5 | Pitch EG | −24 – +24 st | 0 st |
| 5 | Pitch Decay | 1 ms – 2 s | 40 ms |
| 5 | Mod Drive | 0 – 100 % | 0 % |
| 5 | Mod Presence | 0 – 100 % | 0 % |
| 5 | Mod Unison | 0 – 100 % | 0 % |
| 5 | LFO Pitch | 0 – 12 st | 0 st |

### LowEnd — instrument, one voice, four parameter pages

A monophonic bass engine in five modes: Tech Bass (two saws and a quiet octave), 808 (a sine body with
harmonics and a pitch drop on every note), Reese (detuned saw pair and an octave), Donk (a sine body with a
triangle overbite, a pitch snap on the transient and a cutoff that tracks the keyboard) and Growl (a tight saw
pair pushing an FM carrier, a sweep LFO on the cutoff and a clean sub anchor under the filter). Two sine subs —
Sub at the note's pitch, Sub 2 an octave below — add the low end; Sub Root and Sub 2 Root offset each sub by −24
to +24 semitones while they keep tracking the played note (0 st is the original interval). Click is a short noise
transient into the drive stage, and a ladder filter with drive and output soft clip finishes the voice. One voice, no polyphony control: a
new note retriggers it and cuts the previous note — envelope, filter and oscillators restart behind a
two-millisecond fade, like a sampler's "Cut itself" option. The output is the same on both channels.

The last four controls on page 3 belong to the two later modes and do nothing in Tech Bass, 808 and Reese. In
Donk, Mode Mod is the depth of the pitch snap, Formant picks the overbite's octave between +12 and +24
semitones, and Fold mixes a resonant peak in beside the ladder. In Growl, Mode Mod is the sweep LFO's rate
(0.25 Hz to 12 Hz), Formant sets the FM ratio from 1.5:1 to 3.5:1 and moves the notch, Fold mixes in a wavefold
and the notch, and Sub Split blends the clean sub anchor under the filtered voice. Sub Split does nothing
outside Growl — the other modes keep their sub in the voice.

The ADSR envelope is the VCA. Filter EG and Pitch EG are bipolar: a positive value opens cutoff or pitch and
decays back to the base, a negative value closes them first and decays to the base. Pitch Vel and Filter EG Vel
scale the two envelopes by velocity. Pitch EG is in semitones (±24).

| Page | Parameter | Range | Default |
| --- | --- | --- | --- |
| 1 | Mode | Tech Bass, 808, Reese, Donk, Growl | Tech Bass |
| 1 | Cutoff | 60 Hz – 6 kHz | 400 Hz |
| 1 | Attack | 1 ms – 2 s | 4 ms |
| 1 | Decay | 20 ms – 3 s | 350 ms |
| 1 | Sustain | 0 – 100 % | 35 % |
| 1 | Release | 10 ms – 3 s | 250 ms |
| 1 | Glide | 0 – 300 ms | 15 ms |
| 1 | Drive | 0 – 100 % | 35 % |
| 2 | Sub | 0 – 100 % | 55 % |
| 2 | Sub 2 | 0 – 100 % | 40 % |
| 2 | Harmonics | 0 – 100 % | 25 % |
| 2 | Filter EG | −100 – +100 % | +55 % |
| 2 | EG Decay | 10 ms – 2 s | 250 ms |
| 2 | Resonance | 0 – 100 % | 35 % |
| 2 | Click | 0 – 100 % | 20 % |
| 2 | Level | 0 – 1 gain, shown in dB | 0.85 |
| 3 | Pitch EG | −24 – +24 st | 0 st |
| 3 | Pitch Decay | 1 ms – 1 s | 60 ms |
| 3 | Pitch Vel | 0 – 100 % | 50 % |
| 3 | Filter EG Vel | 0 – 100 % | 50 % |
| 3 | Mode Mod | 0 – 100 % | 0 % |
| 3 | Formant | 0 – 100 % | 0 % |
| 3 | Fold | 0 – 100 % | 0 % |
| 3 | Sub Split | 0 – 100 % | 100 % |
| 4 | Sub Root | −24 – +24 st | 0 st |
| 4 | Sub 2 Root | −24 – +24 st | 0 st |

### Pump — effect

A tempo-synced ducking device: it turns the gain down at the start of each cycle and lets it rise back. The
cycle length is Rate, the ducking part of it is Release (a fraction of the cycle), Shape curves the rise, Offset
shifts the cycle, Smooth takes the corners off and Makeup restores level. The phase comes from the host's project
time when the host provides it, so the pump locks to the grid; without it Pump free-runs at the host tempo, or
120 BPM if there is none.

| Parameter | Range | Default |
| --- | --- | --- |
| Rate | 1/1, 1/2, 1/4, 1/8, 1/16, 1/32 | 1/4 |
| Depth | 0 – 100 % | 80 % |
| Shape | 0 – 100 % | 50 % |
| Offset | 0 – 100 % | 0 % |
| Release | 2 – 100 % | 45 % |
| Mix | 0 – 100 % | 100 % |
| Makeup | 0.25 – 4.0 gain | 1.0 |
| Smooth | 0 – 100 % | 20 % |

### Rumble — effect

A small four-line feedback delay network reverb: two allpass diffusers in front, four delay lines at fixed
ratios of Size, damping under Tone, Predelay on the input, drive on the wet signal, stereo Width and a wet/dry
Mix.

| Parameter | Range | Default |
| --- | --- | --- |
| Size | 0 – 100 % | 40 % |
| Decay | 20 – 97 % | 62 % |
| Tone | 200 Hz – 9 kHz | 1.8 kHz |
| Predelay | 0 – 80 ms | 12 ms |
| Drive | 0 – 100 % | 30 % |
| Width | 0 – 100 % | 60 % |
| Mix | 0 – 100 % | 35 % |
| Level | 0 – 1 gain, shown in dB | 0.85 |

## Repository layout

```
common/dsp/     DSP building blocks shared by the engines, header-only, no VST3 dependency: Envelope, LadderFilter,
                Saw, Smoother, OnePole, DelayLine, Allpass, Halfband, EnvelopeFollower, SlowRandom, Random,
                Saturation, Denormals, Simd, Math
common/vst/     the VST3 side shared by the seven:
                  ParamTable   parameter scales (linear, exponential, squared) and display/parse of value strings
                               ("1.2 kHz", "12 ms", "-6.0 dB", "C#", choice labels)
                  ParamEffect  SingleComponentEffect base: parameters from the table, display strings, state,
                               audio bus defaults
                  State        the state blob: magic, version, entries keyed by parameter id
plugins/<name>/ <Name>Params.h   the plug-in's parameter table (the id of a parameter is its row index)
                <Name>Engine.h/.cpp  plain C++ DSP: Settings struct, noteOn/noteOff or process, render
                <Name>Plugin.cpp     the VST3 wrapper: buses, sample size, engine calls, state migration
cmake/          AddPlugin.cmake    lab_add_plugin(): builds the bundle, runs the SDK's moduleinfotool and validator
                                   on it as post-build steps; a failed validator test fails the build
                Vst3Sdk.cmake     fetches the VST3 SDK v3.8.1_build_84 without VSTGUI and its examples
                TargetLauncher.cmake  runs the built tools and tests under the device sysroot loader in a cross build
docker/         Dockerfile.host and build-vsts.sh: Ubuntu 22.04, GCC 10, CMake, Ninja
tests/          common_tests: the DSP and VST helper tests
tools/          vst3render, wavstats and helper scripts (below)
panel/          the MASCHINE+ PANEL page, its pictures and generator scripts; see panel/README.md
```

## Build

The build can run on the unit's own architecture or in the supplied container. What matters is the C++ library
ceiling on the device: `GLIBCXX_3.4.29`. Ubuntu 22.04's GCC 10 keeps the bundles at or below it; a newer GCC can
pull in later symbols, which the unit's libstdc++ does not have.

```sh
docker build -f docker/Dockerfile.host -t maschine-vsts-host:22.04 docker
docker run --rm -v "$PWD":/src maschine-vsts-host:22.04
```

The container configures `build/host` with Ninja, builds every plug-in and `vst3render`, runs the tests, and
stops at the first failure. The bundles land in `build/host/VST3/Release/<Name>.vst3`, the render host at
`build/host/tools/vst3render/vst3render`.

The same build without Docker, on Linux with a C++20 compiler, CMake ≥ 3.25 and Ninja:

```sh
cmake -S . -B build/host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/host
```

CMake fetches the VST3 SDK at configure time. Without network access, point it at a checkout that has the
`base`, `cmake`, `pluginterfaces` and `public.sdk` submodules:

```sh
cmake -S . -B build/host -G Ninja -DFETCHCONTENT_SOURCE_DIR_VST3SDK=/path/to/vst3sdk
```

Options: `LAB_BUILD_TOOLS=OFF` leaves out `vst3render`, `LAB_BUILD_TESTS=OFF` leaves out the tests,
`LAB_RUN_TARGET_TOOLS=OFF` stops the build from running the validator and moduleinfotool on the bundles (they need
to execute on the build machine; a cross build to another architecture cannot).

Check the symbol ceiling before installing:

```sh
objdump -T build/host/VST3/Release/Afterglow.vst3/Contents/x86_64-linux/Afterglow.so \
  | grep -o 'GLIBCXX_[0-9.]*' | sort -u
```

## Tests

`common_tests` is a single binary with no test framework: every `CHECK` that fails prints its file and line, and
the exit status is the number of failures. `ctest --test-dir build/host --output-on-failure` runs it (the Docker
build already does).

It covers the parameter table (display text and parsing round trips for every display kind), the state blob
(round trip, unknown ids skipped, short streams refused), and the DSP building blocks: saw, ladder filter, ADSR
envelope, half-band decimator, delay line, allpass, envelope follower and slow random. It also holds the LowEnd
retrigger contract: a new note cuts the previous one, the cut is a two-millisecond fade rather than a step, and
the filter and oscillators restart from silence.

## Offline renders and measurements

`vst3render` loads any VST3 bundle and renders it offline to a 32-bit float stereo WAV, on the build machine or on
the unit. It is the way to measure a change without playing a pattern:

```
vst3render --out out.wav [--rate 48000] [--seconds 4] [--block 256] [--in input.wav]
           [--mono-in] [--note-ids] [--bench] [--show-params]
           --plugin A.vst3 [--preset file] [--params "id=value[@time],..."]
                           [--notes "pitch:start:length:velocity,..."]
                           [--pressure "pitch:time:value,..."] [--state-out file]
           [--plugin B.vst3 ...]
```

Each `--plugin` starts a stage; later stages take the output of the stage before. `--params` takes normalized
values (with `@time` to change one mid-render), `--notes` and `--pressure` take seconds and velocities from 0 to
1, `--preset` loads a `.vstpreset` or a component-state file, `--show-params` prints every parameter as the
plug-in displays it, `--state-out` saves the component state, and `--bench` prints the share of the render time
spent inside `process()`. The exit status is 2 if the output contains a NaN or infinity.

```sh
build/host/tools/vst3render/vst3render --out /tmp/lowend.wav --seconds 2 \
  --plugin build/host/VST3/Release/LowEnd.vst3 \
  --notes "36:0:0.4:0.9,36:0.5:0.4:0.9"

# a pluck through the reverb: one stage into the next
build/host/tools/vst3render/vst3render --out /tmp/pluck-wet.wav --seconds 3 \
  --plugin build/host/VST3/Release/DarkPluck.vst3 --notes "60:0:0.2:0.8" \
  --plugin build/host/VST3/Release/Rumble.vst3
```

`tools/wavstats.py` prints the level and stereo figures of such WAV files (needs numpy):
`python3 tools/wavstats.py /tmp/lowend.wav`.

Three more scripts live in `tools/`, written for the work they measure:

- `tools/design_halfband.py` designs the half-band FIR coefficients in `common/dsp/Halfband.h` and prints them.
- `tools/render_chord_kit.py` renders a 16-pad chord kit through Afterglow with `vst3render` and writes 24-bit
  WAVs. It was written against an earlier Afterglow whose row 6 was Air; row 6 is Wave now, so the Wave choice it
  passes is not the one it was written for.
- `tools/measure_spur.py` and `tools/measure_zacken.py` drive `Spur.vst3` and `Zacken.vst3`, which this
  repository does not build.

## Maschine user chords

`tools/export_maschine_chords.py` converts the four SoulChords banks into Maschine+ User Chords JSON sets. Each
source bank has 16 chords and each Maschine set holds 12, so a bank is split into an A set of 12 and a B set of the
remaining 4, written as `user_chord_set_02.json` through `user_chord_set_09.json` beside the unit's existing set:

```
uv run python tools/export_maschine_chords.py --out user_chords --upload
```

The generator reads `plugins/soulchords/SoulChordsData.h`; `--start-index` changes the numbering, and `--host` /
`--remote-dir` change the upload destination. Restart or reload Maschine if it does not pick the files up live.

`--progressions` instead writes four curated 12-pad sets (`Neo Prog`, `RnB Prog`, `JPop Prog`, `Dark Prog`). Each set
is three four-chord progressions: pads 1-4, 5-8 and 9-12:

```
uv run python tools/export_maschine_chords.py --progressions --out user_chords --upload
```

## Install on the unit

Copy each `.vst3` directory to `/run/media/mmcblk0p1/Native Instruments/VST/` on the unit, switch **Custom VSTs**
on under Settings > Advanced if it is off, and rescan. The seven show up under vendor `Geoffrey Broomfield`.

The panel overlay is separate: `panel/make_overlay.py` writes the page and its stylesheet into a Custom Resources
overlay. [panel/README.md](panel/README.md) has the details.

## Notes

- **The parameter table is the interface.** The row index of a parameter is its VST3 id, and saved projects,
  presets and automation refer to parameters by that id: append rows, never reorder or remove them.
- **State is versioned.** A plug-in writes a magic (four letters, e.g. `LOWE`), a version and its parameter
  values keyed by id. Unknown ids are skipped and missing ones keep their defaults, so adding a parameter does not
  need a version bump; a version changes only when a stored value changes meaning. LowEnd is on version 7 and
  still loads versions 4 to 6: version 6 made its two envelope amounts bipolar, and version 7 widened Mode from
  three choices to five, so an older state's Mode is put back on the choice it was — Tech Bass, 808 or Reese —
  and the four controls added to page 3 come up at their neutral defaults.
- **LowEnd is one voice.** A new note retriggers the voice and cuts the previous note — envelope, filter and
  oscillators restart behind a 2 ms fade, like a sampler's "Cut itself".
- **Presets are Maschine's.** There is no program list in the plug-in. A saved project and a saved sound both
  carry the state above, so a sound saved from the unit's SAVE AS page (Shift and button 4 on the Control page)
  recalls every value, the four page 3 controls included. Snarl adds a Preset parameter on page 3 that loads one
  of its 45 factory presets into the normal parameters; it is the only plug-in here with a preset selector.
  Selecting a preset in the host controller notifies the host of the new knob values; a preset change arriving
  through the process queue updates the DSP values without calling `performEdit()` on the audio thread, and a
  restored state keeps its stored edits even when the preset selector still names the factory sound.
- **A sound keeps the parameter layout it was saved with.** Maschine takes a slot's parameter list from the
  project it lives in, so a LowEnd slot saved before the four page 3 controls existed shows its 20 parameters
  and leaves the new four hidden until the plug-in is removed and added again. Mode still offers Donk and Growl
  in that slot, and the old settings survive the version 7 migration.
- **Pump reads the host.** Its ducking phase comes from the host's project time, falling back to the host tempo
  and then to 120 BPM.
- **32-bit samples.** The plug-ins announce `kSample32` only. Instruments accept no audio input; the two effects
  take stereo in and stereo out.
- **No editor, by design.** Values are typed and displayed through the parameter table's display strings
  (`getParamStringByValue` / `getParamValueByString`), which is what the unit's controller uses.

## Licence

MIT — see [LICENSE.txt](LICENSE.txt). The build fetches the Steinberg VST3 SDK (v3.8.1_build_84, MIT) and compiles
parts of it into the bundles, the render host and the tests; its notice is in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
