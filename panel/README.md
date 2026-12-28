# Maschine+ panel art

This folder draws the PANEL pages for the six custom VSTs and the files that put them on the unit.

`panel_art.py` generates:

- `pictures/<plugin>-background-left.png` and `-right.png` — 480 × 237 faceplates for the two displays;
- `pictures/<plugin>-knob.png` — 64-frame, 66 × 66 knob strips;
- `icons/<Plugin>/MST_plugin_v2.png` (127 × 70) and `MST_artwork_v2.png` (134 × 66) — slot-stack and browser icons.

Run it with the workspace Python (Pillow is installed there):

```powershell
E:\website\.venv\Scripts\python.exe panel_art.py
```

`make_overlay.py` and `PanelPage.lua` come from Native Instruments' MIT-licensed Maschine+ Lab panel example.
`make_overlay.py` copies the panel pictures and patches a Maschine 3.7.3 overlay. It is meant to be run against a
`Custom/3.7.3` folder that already holds the three copied built-in files (or against `Built-in/3.7.3` when starting
fresh).

The unit's existing custom overlay also carries slot-stack artwork support in
`Scripts/Shared/Helpers/ResourceHelper.lua`. The six plugin names were added to its `model72Preview` mapping, and
the icon folders were copied to `pictures/Maschine/HW/MH1071/<Plugin>/`. Back up `ResourceHelper.lua` before merging
on another unit.

The PANEL page shows the first eight parameters of the focused plugin in order. The printed labels in
`panel_art.py` must match the parameter tables in `plugins/<name>/`:

| Plugin | Panel labels |
| --- | --- |
| Afterglow | Attack, Release, Cutoff, Movement, Detune, Chorus, Wave, Level |
| SoulChords | Key, Bank, Voicing, Strum, Attack, Release, Tone, Chorus |
| DarkPluck | Mod, Decay, Tone, Drive, Sub, Width, Attack, Level |
| LowEnd | Page 1: Mode, Cutoff, Attack, Decay, Sustain, Release, Glide, Drive. Page 2: Sub, Sub 2, Harmonics, Filter EG, EG Decay, Resonance, Click, Level. Page 3: Pitch EG, Pitch Decay, Pitch Vel, Filter EG Vel |
| Pump | Rate, Depth, Shape, Offset, Release, Mix, Makeup, Smooth |
| Rumble | Size, Decay, Tone, Predelay, Drive, Width, Mix, Level |
