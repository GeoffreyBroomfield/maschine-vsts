# Maschine+ lightweight VSTs

Six small VST3 bundles for the Maschine+ (Intel Atom E3940, 3.7 GB RAM, no AVX):

- **Afterglow** — six-voice two-oscillator pad with slow filter movement, chorus, and a Wave selector (Saw+Saw, Saw+Sqr, Pulse, Tri+Saw, Sine+Sine, Saw+Sub, Saw+Tri). No built-in reverb or noise layer; pair it with LowEnd for sub and Rumble for space.
- **SoulChords** — 16-pad chord-bank instrument, four banks (Neo Soul, RnB, J-Pop, Dark), key and voicing controls.
- **DarkPluck** — eight-voice 2-op FM pluck/bell with a sine sub.
- **LowEnd** — monophonic bass engine with three parameter pages: page 1 keeps Mode (Tech Bass / 808 / Reese), Cutoff, Attack, Decay, Sustain, Release, Glide and Drive; page 2 adds Sub, Sub 2, Harmonics, Filter EG, EG Decay, Resonance, Click and Level; page 3 adds Pitch EG, Pitch Decay, Pitch Vel and Filter EG Vel. Filter EG and Pitch EG are bipolar: positive opens pitch/cutoff and decays toward the base, negative closes them first and decays toward the base. LowEnd has no polyphony control; it is one voice and retriggers that voice. A new note cuts the previous note — envelope, filter and oscillators restart behind a two-millisecond fade so the cut does not click — like a sampler’s “Cut itself” option.
- **Pump** — tempo-synced ducking effect.
- **Rumble** — small four-line FDN reverb with drive.

The [`panel/`](panel/README.md) folder puts the Maschine+ PANEL page — a faceplate, knobs and audio level bars in three modes — and the slot-stack icons on the unit for all six.

The common VST helpers under `common/` and the build files under `cmake/`, `tools/`, and `tests/`
come from Native Instruments' MIT-licensed `maschine-plus-sdk-examples` (see `LICENSE.txt` and
`THIRD-PARTY-NOTICES.txt`). The six plug-ins and the additions to the parameter display table are
this repository's own.

## Build

Build on Ubuntu 22.04 with GCC 10 so the resulting `.so` files stay within the unit's
`GLIBCXX_3.4.29` ceiling:

```sh
docker build -f docker/Dockerfile.host -t maschine-vsts-host:22.04 docker
docker run --rm -v "$PWD":/src maschine-vsts-host:22.04
```

The bundles land in `build/host/VST3/Release/*.vst3`. Check the symbol ceiling before installing:

```sh
objdump -T build/host/VST3/Release/Afterglow.vst3/Contents/x86_64-linux/Afterglow.so \
  | grep -o 'GLIBCXX_[0-9.]*' | sort -u
```

Copy each `.vst3` directory to `/run/media/mmcblk0p1/Native Instruments/VST/` on the unit and rescan.
