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

The panel is native: PanelPage.lua draws the eight parameters of the plug-in page with Maschine's own parameter
widgets (names, values and units from the plug-in), so it needs no pictures. To add a panel, add the plug-in's key
to PANELS.
"""
import re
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
        "// Background of the display area above the parameter bar",
        "Bar#PanelPageScreenLeft Bar.StudioDisplay,",
        "Bar#PanelPageScreenRight Bar.StudioDisplay",
        "{",
        "    background-color: $colorStandardBGColor;",
        "    outer-margin-top: 1;",
        "}", "",
        "// The plug-in name over the parameter bar on the left display",
        "Bar#PanelPageScreenLeft MultilineLabel#PanelTitle",
        "{",
        "    font-name: $fontPragmatica;",
        "    font-size: 30;",
        "    foreground-color: $colorWhite;",
        "    horizontal-alignment: center;",
        "    vertical-alignment: center;",
        "}", ""]
write(STYLES + "PanelPage.txt", "\n".join(css) + "\n")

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

