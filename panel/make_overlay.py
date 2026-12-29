#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 inMusic NI GmbH

"""Adds the PANEL page to a Custom Resources overlay:

    python3 make_overlay.py <Built-in/version> <Custom/version>

Writes PanelPage.lua and the stylesheet PanelPage.txt, and patches three built-in files (taken from Custom if it
already has them, else from Built-in):

- the controller registers the page on a page id that no page of Maschine+ uses;
- the plug-in page (ControlPageMK3.lua) shows PANEL on button 4 for a plug-in that has a panel;
- the skin's root imports the stylesheet.

The eight parameters of the plug-in page are drawn with Maschine's own parameter widgets (names, values and units
from the plug-in) in every mode. The FACE is built from native labels, rules and segments (PanelPage.txt) plus a
small motif curve strip, because Maschine has no path primitive; the VU mode uses native level bars. To add a
panel, add the plug-in's key to PANELS, its subtitle to PanelPage.lua and its curve strip to panel_art.py.
"""
import re
import shutil
import sys
from pathlib import Path

if len(sys.argv) != 3:
    sys.exit(__doc__)
here, builtin, custom = Path(__file__).resolve().parent, Path(sys.argv[1]), Path(sys.argv[2])

PAGES = "Scripts/Maschine/MaschineMH1071/Pages/"
STYLES = "stylesheets/Maschine/HW/MaschineMH1071/"
CONTROLLER = "Scripts/Maschine/MaschineMH1071/MaschineControllerMH1071.lua"
CONTROL_PAGE = "Scripts/Maschine/MaschineMK3/Pages/ControlPageMK3.lua"

# The plug-ins that have a panel. The key is the plug-in's name as Maschine shows it, in lower case, letters and
# digits only. PanelPage.lua looks the key up in the stylesheet's Bar#PanelTable (property panel-<key>).
PANELS = ["afterglow", "soulchords", "darkpluck", "lowend", "pump", "rumble"]

PICTURES = "Maschine/HW/MH1071/Panel/"

# The accent colour of each panel.
ACCENTS = {
    "afterglow": "rgb(255, 154, 92)",
    "soulchords": "rgb(199, 154, 63)",
    "darkpluck": "rgb(123, 92, 255)",
    "lowend": "rgb(255, 122, 45)",
    "pump": "rgb(255, 74, 61)",
    "rumble": "rgb(95, 211, 196)",
}

# The four large progress bars of VU mode.
BARS = ["PanelVuLiveLeft", "PanelVuLiveRight", "PanelVuPeakLeft", "PanelVuPeakRight"]

# Page ids that exist in Maschine and that no page of Maschine+ uses. The first one that the controller script does
# not register yet is taken, so the PANEL page works next to other added pages.
PAGE_IDS = ["PAGE_DEMO", "PAGE_TAP_TEMPO", "PAGE_ARPEGGIATOR"]


def source(name):
    return (custom / name if (custom / name).exists() else builtin / name).read_text(encoding="utf-8")


def write(name, text):
    (custom / name).parent.mkdir(parents=True, exist_ok=True)
    (custom / name).write_text(text, encoding="utf-8")


def patch(name, edits):
    text = source(name)
    for old, new in edits:
        if new in text:
            continue
        if text.count(old) != 1:
            sys.exit(f"{name}: expected once: {old!r}")
        text = text.replace(old, new)
    write(name, text)


# ---------------------------------------------------------------------------------------------------------------------
# The page and its stylesheet

write(PAGES + "PanelPage.lua", (here / "PanelPage.lua").read_text(encoding="utf-8"))

RULE = "/" * 120
css = ["// SPDX-License-Identifier: MIT", "// Copyright (c) 2026 inMusic NI GmbH", "",
       RULE, "// PANEL PAGE (written by make_overlay.py)", RULE, "",
       "// The plug-ins that have a panel: one property panel-<key> each. The key is the plug-in's name in lower case,",
       "// letters and digits only. PanelPage.lua reads this table. A plug-in has a panel if its property exists and is not \"no\".",
       "Bar#PanelTable", "{", "    width: 0;", "    height: 0;"]
for key in PANELS:
    if not re.fullmatch(r"[a-z][a-z0-9]*", key):
        sys.exit(f"{key}: a panel key starts with a letter and has lower-case letters and digits only")
    css.append(f"    panel-{key}: yes;")
css += ["}", "",
        "// The band between the head row and the parameter bar",
        "Bar#PanelPageScreenLeft Bar.StudioDisplay,",
        "Bar#PanelPageScreenRight Bar.StudioDisplay",
        "{",
        "    background-color: $colorStandardBGColor;",
        "    outer-margin-top: 1;",
        "}", ""]

pictures = {f"{key}-motif.png" for key in PANELS}

# The native face: flat panels, rules, gauges, meters and text. The only image is the narrow motif curve strip:
# the Maschine widget set has no path or line primitive, so an anti-aliased curve has to arrive as a picture.
# Width and height live here: a style rule matched after a widget is positioned can replace imperative sizes.
css += [
    "// Native FACE band",
    "Label.PanelFaceBG", "{", "    width: 480;", "    height: 171;", "    background-color: rgb(13, 16, 20);", "}", "",
    "Label.PanelRule", "{", "    width: 432;", "    height: 1;", "    background-color: rgb(42, 50, 61);", "}", "",
    "Label.PanelGrid", "{", "    width: 1;", "    height: 119;", "    background-color: rgb(24, 29, 36);", "}", "",
    "Label.PanelGaugeEdge", "{", "    width: 46;", "    height: 57;", "    background-color: rgb(43, 52, 63);", "}", "",
    "Label.PanelGaugeBack", "{", "    width: 44;", "    height: 55;", "    background-color: rgb(15, 19, 25);", "}", "",
    "Label.PanelSegment", "{", "    width: 26;", "    height: 3;", "    background-color: rgb(30, 37, 47);", "}", "",
    "Label.PanelSegmentOn", "{", "    width: 26;", "    height: 3;", "}", "",
    "Label.PanelMeter", "{", "    width: 8;", "    height: 9;", "    background-color: rgb(30, 37, 47);", "}", "",
    "Label.PanelMeterOn", "{", "    width: 8;", "    height: 9;", "}", "",
    "Label.PanelStripe", "{", "    width: 3;", "    height: 35;", "}", "",
    "Label.PanelGaugeZero", "{", "    width: 26;", "    height: 1;", "}", "",
    "Label.PanelGaugeMark", "{", "    width: 3;", "    height: 3;", "}", "",
    "Label.PanelMotifCurve", "{", "    width: 336;", "    height: 32;", "}", "",
]
for key in PANELS:
    accent = ACCENTS[key]
    css += [f"Label.PanelStripe[panel={key}],",
            f"Label.PanelGaugeZero[panel={key}],",
            f"Label.PanelGaugeMark[panel={key}],",
            f"Label.PanelSegmentOn[panel={key}],",
            f"Label.PanelMeterOn[panel={key}]",
            "{", f"    background-color: {accent};", "}", "",
            f"Label.PanelMotifCurve[panel={key}]", "{",
            f'    image: url("{PICTURES}{key}-motif.png");', "}", "",
            f"Label.PanelFaceSubtitle[panel={key}]", "{", f"    foreground-color: {accent};", "}", ""]

# The face title, subtitle and brand line.
css += ["// Face title",
        "Label.PanelFaceName", "{",
        "    width: 230;", "    height: 30;",
        "    font-name: $fontPragmatica;", "    font-size: 30;",
        "    foreground-color: rgb(240, 235, 227);", "    horizontal-alignment: left;",
        "    vertical-alignment: center;", "}", "",
        "Label.PanelFaceSubtitle", "{",
        "    width: 260;", "    height: 12;",
        "    font-name: $fontRobotoMonoBold;", "    font-size: 8;",
        "    horizontal-alignment: left;", "    vertical-alignment: center;", "}", "",
        "Label.PanelBrandName", "{",
        "    width: 180;", "    height: 11;",
        "    font-name: $fontRobotoMonoMedium;", "    font-size: 7;",
        "    foreground-color: rgb(150, 160, 172);", "    horizontal-alignment: right;",
        "    vertical-alignment: center;", "}", "",
        "Label.PanelBrandSub", "{",
        "    width: 180;", "    height: 11;",
        "    font-name: $fontRobotoMonoMedium;", "    font-size: 7;",
        "    foreground-color: rgb(92, 102, 116);", "    horizontal-alignment: right;",
        "    vertical-alignment: center;", "}", ""]

# The plug-in name, centred in PLAIN mode and large above the meters in VU mode.
css += ["// Title", "MultilineLabel#PanelTitle", "{",
        "    width: 480;", "    height: 171;", "    font-name: $fontPragmatica;", "    font-size: 30;",
        "    foreground-color: $colorWhite;", "    horizontal-alignment: center;",
        "    vertical-alignment: center;", "}", "",
        "MultilineLabel#PanelVuTitle", "{",
        "    width: 480;", "    height: 48;", "    font-name: $fontPragmatica;", "    font-size: 30;",
        "    foreground-color: $colorWhite;", "    horizontal-alignment: center;",
        "    vertical-alignment: center;", "}", "",
        "// Channel captions over the large level bars of VU mode",
        "Label#PanelVuCaptionLeft,", "Label#PanelVuCaptionRight", "{",
        "    width: 200;", "    height: 14;", "    font-name: $fontPragmatica;", "    font-size: 11;",
        "    foreground-color: rgba(255, 255, 255, 130);", "    horizontal-alignment: left;",
        "    vertical-alignment: center;", "}", "",
        "// The two ends of the meter's scale, under the peak bars",
        "Label#PanelVuScaleMinLeft,", "Label#PanelVuScaleMinRight", "{",
        "    width: 80;", "    height: 14;", "    font-name: $fontPragmatica;", "    font-size: 11;",
        "    foreground-color: rgba(255, 255, 255, 110);", "    horizontal-alignment: left;",
        "    vertical-alignment: center;", "}", "",
        "Label#PanelVuScaleMaxLeft,", "Label#PanelVuScaleMaxRight", "{",
        "    width: 80;", "    height: 14;", "    font-name: $fontPragmatica;", "    font-size: 11;",
        "    foreground-color: rgba(255, 255, 255, 110);", "    horizontal-alignment: right;",
        "    vertical-alignment: center;", "}", ""]


def bar_rule(names, width, height, background, border, indicator):
    lines = [f"ProgressBar#{name}" + ("," if i < len(names) - 1 else "") for i, name in enumerate(names)]
    lines += ["{", f"    width: {width};", f"    height: {height};", "    margin-left: 0;", "    margin-right: 0;",
              "    margin-top: 0;", "    margin-bottom: 0;",
              f"    background-color: {background};", f"    background-border-color: {border};", "}", ""]
    lines += [f"ProgressBar#{name} Label#indicator" + ("," if i < len(names) - 1 else "")
              for i, name in enumerate(names)]
    lines += ["{", f"    height: {indicator};", "    min-width: 0;", "}", ""]
    return lines


# The level bars of VU mode; the native FACE meter uses the labels above.
css += ["// Level bars"]
css += bar_rule(["PanelVuLiveLeft", "PanelVuLiveRight"], 432, 56, "rgb(20, 20, 24)", "rgb(46, 46, 52)", 48)
css += bar_rule(["PanelVuPeakLeft", "PanelVuPeakRight"], 432, 12, "no", "no", 8)
for key in PANELS:
    css += [f"ProgressBar#{name}[panel={key}] Label#indicator" + ("," if i < len(BARS) - 1 else "")
            for i, name in enumerate(BARS)]
    css += ["{", f"    background-color: {ACCENTS[key]};", "}", ""]

write(STYLES + "PanelPage.txt", "\n".join(css) + "\n")

(custom / "pictures" / PICTURES).mkdir(parents=True, exist_ok=True)
for file in sorted(pictures):
    shutil.copy(here / "pictures" / file, custom / "pictures" / PICTURES / file)

# ---------------------------------------------------------------------------------------------------------------------
# Controller: register the page

controller = source(CONTROLLER)
found = re.search(r'register\(NI\.HW\.(\w+), MaschineMH1071\.\."PanelPage"', controller)
if found:
    page_id = found.group(1)
else:
    free = [name for name in PAGE_IDS if f"NI.HW.{name}" not in controller]
    if not free:
        sys.exit(f"{CONTROLLER}: the page ids {', '.join(PAGE_IDS)} are all in use")
    page_id = free[0]

REGISTER = '    self.PageManager:register(NI.HW.PAGE_POWER, MaschineMH1071.."PowerPage", "PowerPage", true)\n'
patch(CONTROLLER, [(REGISTER, REGISTER + f"""
    -- PANEL page (PanelPage.lua), on a page id that no page of this controller uses. Guarded: a script error
    -- while the scripts load makes Maschine drop the whole Custom folder.
    if NI.HW.{page_id} then
        local PanelOk, PanelError = pcall(function()
            self.PageManager:register(NI.HW.{page_id}, MaschineMH1071.."PanelPage", "PanelPage", true)
            PanelPage.PageID = NI.HW.{page_id}
        end)
        if not PanelOk then
            print("PanelPage did not load: "..tostring(PanelError))
            self.PageManager.Pages[NI.HW.{page_id}] = nil
        end
    end
""")])

# ---------------------------------------------------------------------------------------------------------------------
# Plug-in page: PANEL on button 4

BUTTON_4 = '''function ControlPageMK3:setupScreenButton4()

    self.Screen.ScreenButton[4]:style("SAVE", "HeadButton")

    local ShiftPressed = self.Controller:getShiftPressed()
    self.Screen.ScreenButton[4]:setVisible(ShiftPressed and MaschineHelper:isShowingPlugins())

    local FocusSlot = NI.DATA.StateHelper.getFocusSlot(App)
    local CanSave = FocusSlot and NI.GUI.ChainFileCommands.canSave(FocusSlot) or false
    self.Screen.ScreenButton[4]:setEnabled(ShiftPressed and CanSave)

    self.Screen.ScreenButton[4]:setSelected(false)

end
'''
patch(CONTROL_PAGE, [(BUTTON_4, '''-- The key of the focus plug-in's panel (PanelPage.lua), or nil: no panel, channel mode, no PANEL page
local function getFocusPanel()

    local Panel = rawget(_G, "PanelPage")
    if not Panel or not MaschineHelper:isShowingPlugins() then
        return nil
    end

    local Ok, Key = pcall(Panel.getFocusPanel)
    return Ok and Key or nil

end

------------------------------------------------------------------------------------------------------------------------

-- Button 4 is SAVE while SHIFT is held, and PANEL without SHIFT for a plug-in that has a panel
function ControlPageMK3:setupScreenButton4()

    local ShiftPressed = self.Controller:getShiftPressed()
    local ShowPanel = not ShiftPressed and getFocusPanel() ~= nil

    self.Screen.ScreenButton[4]:style(ShowPanel and "PANEL" or "SAVE", "HeadButton")

    self.Screen.ScreenButton[4]:setVisible(ShowPanel or (ShiftPressed and MaschineHelper:isShowingPlugins()))

    local FocusSlot = NI.DATA.StateHelper.getFocusSlot(App)
    local CanSave = FocusSlot and NI.GUI.ChainFileCommands.canSave(FocusSlot) or false
    self.Screen.ScreenButton[4]:setEnabled(ShowPanel or (ShiftPressed and CanSave))

    self.Screen.ScreenButton[4]:setSelected(false)

end

------------------------------------------------------------------------------------------------------------------------

-- Button 4 without SHIFT opens the PANEL page. The base class would toggle the snapshot lock with it.
function ControlPageMK3:onScreenButtonDefault(ButtonIdx)

    if ButtonIdx == 4 and getFocusPanel() then
        self:hidePresets()
        PanelPage.open()
        return
    end

    ControlPageStudio.onScreenButtonDefault(self, ButtonIdx)

end
''')])

# ---------------------------------------------------------------------------------------------------------------------
# Skin root: import the stylesheet

IMPORT = '@import url("Maschine/HW/MaschineMH1071/PowerPage.txt");\n'
patch(STYLES + "MaschineMH1071Styles.txt", [
    (IMPORT, IMPORT + '@import url("Maschine/HW/MaschineMH1071/PanelPage.txt");\n')])

print(f"PANEL page added to {custom}: {', '.join(PANELS)}; page id NI.HW.{page_id}")

