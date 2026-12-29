# Maschine+ panels and icons

This folder holds the PANEL page for the six custom VSTs and the slot-stack icons that go with them.

The PANEL page is native. `PanelPage.lua` shows the focused plug-in's current parameter page with Maschine's own
parameter widgets — the same name/value/unit bar the built-in Control page shows at the bottom of the displays —
so there are no panel pictures and no per-plug-in stylesheet rules. The left/right buttons (the hard buttons and
the on-screen `<<` `>>` arrows on the right display) switch the parameter page, and the names follow the page.

`make_overlay.py` and `PanelPage.lua` started from Native Instruments' MIT-licensed Maschine+ Lab panel example.
`make_overlay.py` writes `PanelPage.lua` and the `PanelPage.txt` stylesheet (the `Bar#PanelTable` list of plug-ins
that have a panel, plus the page title style) and patches a Maschine 3.7.3 overlay: the controller registers the
page on a borrowed page id, the plug-in page shows PANEL on button 4, and the skin's root imports the stylesheet. It
is meant to be run against a `Custom/3.7.3` folder that already holds the three copied built-in files (or against
`Built-in/3.7.3` when starting fresh).

`panel_art.py` draws only the slot-stack and browser icons, `icons/<Plugin>/MST_plugin_v2.png` (127 × 70) and
`MST_artwork_v2.png` (134 × 66). Run it with the workspace Python (Pillow is installed there):

```powershell
E:\website\.venv\Scripts\python.exe panel_art.py
```

The unit's existing custom overlay also carries slot-stack artwork support in
`Scripts/Shared/Helpers/ResourceHelper.lua`. The six plugin names were added to its `model72Preview` mapping, and
the icon folders were copied to `pictures/Maschine/HW/MH1071/<Plugin>/`. Back up `ResourceHelper.lua` before merging
on another unit.

The panel shows whatever the plug-in declares as its parameter pages. The key in `make_overlay.py` is the plug-in's
display name in lower case, letters and digits only:

| Plugin | Panel key |
| --- | --- |
| Afterglow | afterglow |
| SoulChords | soulchords |
| DarkPluck | darkpluck |
| LowEnd | lowend |
| Pump | pump |
| Rumble | rumble |
