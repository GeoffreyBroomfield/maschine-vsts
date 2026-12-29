# Maschine+ panels and icons

This folder holds the PANEL page for the six custom VSTs, the faceplates and knobs it shows, and the slot-stack
icons that go with them.

The eight parameters of the focused plug-in's current page always sit in Maschine's own parameter bar at the
bottom of the displays — the same name/value/unit widgets the built-in Control page uses — so the names, values and
units come from the plug-in and change with its parameter page. The left/right buttons (the hard buttons and the
on-screen `<<` `>>` arrows on the right display) switch the parameter page; a plug-in with one page hides the
arrows.

Screen button 4 cycles three modes, named on the button:

- **FACE** — the plug-in's faceplate picture in the band above the parameter bar, a knob for each parameter at the
  four encoder columns of each display, and the plug-in's own output level in the slots at the bottom edge (left
  channel on the left display, right channel on the right). A knob's pointer follows the parameter's normalised
  value, modulation included; a page with fewer than eight parameters leaves the unused knob positions empty.
- **PLAIN** — the plug-in's name over the parameter bar, nothing else.
- **VU** — the plug-in's name over a large level meter: a wide bar and a peak bar per display, left channel on the
  left, right channel on the right, with the -60 dB and 0 dB ends of the scale under them.

The level bars take `Sound:getLevel()` of the focused sound, scaled to dB the way Maschine's own level meter page
scales it (`NI.UTILS.LevelScale.convertLevelTodBNormalized`), rise at once and fall in the page's timer (25 ticks a
second). Pictures and knobs only change when a parameter value moves, so an idle panel costs one timer pass.

`make_overlay.py` and `PanelPage.lua` started from Native Instruments' MIT-licensed Maschine+ Lab panel example.
`make_overlay.py` writes `PanelPage.lua` and the `PanelPage.txt` stylesheet (the `Bar#PanelTable` list of plug-ins
that have a panel, the pictures, the knob frame rules and the level bars), copies the pictures, and patches a
Maschine 3.7.3 overlay: the controller registers the page on a borrowed page id, the plug-in page shows PANEL on
button 4, and the skin's root imports the stylesheet. It is meant to be run against a `Custom/3.7.3` folder that
already holds the three copied built-in files (or against `Built-in/3.7.3` when starting fresh).

`panel_art.py` draws the pictures and the icons:

- `pictures/<key>-art-left.png` and `pictures/<key>-art-right.png` — 480 × 171 faceplate halves, the whole band
  between the head row and the parameter bar, drawn at two times size and downsampled: the wordmark, the brand
  line, the plug-in's motif and the knob tick rings;
- `pictures/<key>-knob.png` — the 64-frame, 66 × 66 knob strip the page draws over the faceplate;
- `icons/<Plugin>/MST_plugin_v2.png` (127 × 70) and `MST_artwork_v2.png` (134 × 66) — the slot-stack and browser
  icons, cut from the older 960 × 237 faceplate.

Run it with the workspace Python (Pillow is installed there):

```powershell
E:\website\.venv\Scripts\python.exe panel_art.py
```

The fonts are looked up by name: the Windows fonts the pictures were designed with (`bahnschrift.ttf`,
`consola.ttf`), then the macOS and Linux equivalents (`DIN Alternate Bold.ttf`, `Menlo.ttc`) if the Windows ones
are not installed.

The unit's existing custom overlay also carries slot-stack artwork support in
`Scripts/Shared/Helpers/ResourceHelper.lua`. The six plugin names were added to its `model72Preview` mapping, and
the icon folders were copied to `pictures/Maschine/HW/MH1071/<Plugin>/`. Back up `ResourceHelper.lua` before merging
on another unit.

The key in `make_overlay.py` and `panel_art.py` is the plug-in's display name in lower case, letters and digits
only:

| Plugin | Panel key |
| --- | --- |
| Afterglow | afterglow |
| SoulChords | soulchords |
| DarkPluck | darkpluck |
| LowEnd | lowend |
| Pump | pump |
| Rumble | rumble |
