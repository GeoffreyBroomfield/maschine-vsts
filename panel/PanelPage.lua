-- SPDX-License-Identifier: MIT
-- Copyright (c) 2026 inMusic NI GmbH

------------------------------------------------------------------------------------------------------------------------
-- PANEL page: the focused plug-in's parameters over both displays, with a faceplate for the six custom VSTs.
--
-- A plug-in has a panel when PanelPage.txt lists it: Bar#PanelTable carries one property "panel-<key>" per panel,
-- where <key> is the plug-in's name in lower case without anything but letters and digits.
--
-- The page has three modes, cycled by screen button 4:
--   FACE  - the plug-in's faceplate picture, a knob per parameter, and its output level in the slots under the two
--           displays;
--   PLAIN - the plug-in's name over nothing but the parameter bar;
--   VU    - the plug-in's name over a large level meter, left display for the left channel and right for the right.
--
-- In every mode the eight parameters of the plug-in page sit in the native parameter bar: the names, values and
-- units come from the plug-in itself, so they change with its parameter page. The left/right buttons and the
-- on-screen arrows on the right display switch the parameter page; the page number sits above the widgets.
-- A plug-in with one page has nothing to page, so the arrows are hidden there.
--
-- The plug-in page opens this page from its PANEL button (ControlPageMK3). The page closes itself when the focus
-- moves to a slot without a panel.
--
-- The controller registers the page on a borrowed page id, one that exists in Maschine and that no page of the
-- Maschine+ uses, and stores it in PanelPage.PageID (make_overlay.py writes that patch).
------------------------------------------------------------------------------------------------------------------------

require "Scripts/Shared/Pages/PageMaschine"
require "Scripts/Shared/Components/ScreenMaschineStudio"
require "Scripts/Shared/Helpers/MaschineHelper"

local class = require 'Scripts/Shared/Helpers/classy'
PanelPage = class( 'PanelPage', PageMaschine )

-- Set by the controller once the page is registered. Without it no PANEL button shows.
PanelPage.PageID = nil

local BUTTON_INDEX_BACK = 1
local BUTTON_INDEX_MODE = 4
local BUTTON_INDEX_PREVIOUS = 5
local BUTTON_INDEX_NEXT = 6
local POLL_TICKS = 2            -- the controller timer runs at 50 ticks a second

-- Geometry, in screen coordinates of one display. The faceplate pictures are 480 x 171 in the band below the
-- 35 pixel head row, which is all of the display the parameter bar leaves: the knobs sit at the four encoder
-- columns and the level bars in the slots at the band's bottom edge.
local HEAD_HEIGHT = 35
local COLUMN_WIDTH = 120        -- one encoder
local KNOB_SIZE = 66            -- one frame of a knob strip
local KNOB_Y = 90               -- top of a knob
local BAR_X = 24
local BAR_WIDTH = 432
local STRIP_Y = 179             -- top of a thin level bar in the faceplate slot
local LIVE_Y = 108              -- top of a large level bar in VU mode
local PEAK_Y = 170
local VU_TITLE_Y = 40
local VU_CAPTION_Y = 90
local VU_SCALE_Y = 186          -- the -60 dB .. 0 dB legend under the peak bars
local VU_SCALE_WIDTH = 80
local FRAMES = 64

-- How fast a level bar falls, in normalised units per timer tick
local LEVEL_FALL = 0.05
local PEAK_FALL = 0.012

local MODES = { "FACE", "PLAIN", "VU" }

local ATTR_PANEL = NI.UTILS.Symbol("panel")
local ATTR_FRAME = NI.UTILS.Symbol("frame")
local BAR_VALUES = 1000         -- ProgressBar values run from 0 to 1000

local Table = nil               -- the widget that carries the panel-<key> properties
local Known = {}                -- key -> whether the stylesheet lists it

------------------------------------------------------------------------------------------------------------------------

-- The key of the panel of the focus slot's plug-in, or nil: no slot, an internal module, a plug-in without a panel.
function PanelPage.getFocusPanel()

    if not Table or not PanelPage.PageID then
        return nil
    end

    local Slot = NI.DATA.StateHelper.getFocusSlot(App)
    local Module = Slot and Slot:getModule()
    local Info = Module and Module:getInfo()
    if not Info or Info:getId() ~= NI.DATA.ModuleInfo.ID_PLUGINHOST then
        return nil
    end

    local Name = NI.DATA.SlotAlgorithms.getDisplayName(Slot)
    local Key = string.gsub(string.lower(Name or ""), "[^%l%d]", "")
    if not string.match(Key, "^%l") then
        return nil -- attribute values must be identifiers
    end

    if Known[Key] == nil then
        Known[Key] = Table:getStringProperty("panel-"..Key, "no") ~= "no"
    end

    return Known[Key] and Key or nil

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage.open()

    if PanelPage.PageID and PanelPage.getFocusPanel() then
        NHLController:getPageStack():pushPage(PanelPage.PageID)
    end

end

------------------------------------------------------------------------------------------------------------------------
-- The page
------------------------------------------------------------------------------------------------------------------------

function PanelPage:__init(Controller)

    PageMaschine.__init(self, "PanelPage", Controller)

    self.PageLEDs = { NI.HW.LED_CONTROL }

    self.Mode = MODES[1]
    self.Panel = nil            -- the key of the panel that shows
    self.Frames = {}            -- per knob, the frame the widget shows now
    self.KnobShown = {}         -- per knob, whether it shows (a page can have fewer than eight parameters)
    self.Levels = { 0, 0 }      -- the level bars, left and right channel
    self.Peaks = { 0, 0 }       -- the peak bars of VU mode
    self.BarValues = {}         -- per progress bar, the value it shows now
    self.Ticks = 0
    self.TitleText = nil
    self.Failed = false

    self:setupScreen()

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:setupScreen()

    self.Screen = ScreenMaschineStudio(self)

    -- Left display: BACK on button 1, the mode on button 4. Right display: the arrows on buttons 5 and 6 page the
    -- parameters, and the arrow label between them shows the current page.
    self.Screen:styleScreenWithParameters(self.Screen.ScreenLeft, {"BACK", "", "", ""}, "HeadButton", false, false)
    self.Screen:styleScreenWithParameters(self.Screen.ScreenRight, {"<<", ">>", "", ""}, "HeadButton", false, false)

    -- The left/right buttons (hardware and the on-screen arrows) switch the parameter page
    self.ParameterHandler.PrevNextPageFunc =
        function (Inc)
            NI.DATA.ParameterCache.advanceFocusPage(App, Inc > 0)
        end

    -- FACE: the faceplate pictures, the knobs over them and the level bars in their slots
    self.ArtLeft = self:addLabel(self.Screen.ScreenLeft, "PanelArtLeft", "PanelArt", 0, HEAD_HEIGHT)
    self.ArtRight = self:addLabel(self.Screen.ScreenRight, "PanelArtRight", "PanelArt", 0, HEAD_HEIGHT)

    self.Knobs = {}
    for Index = 1, 8 do
        local Side = Index <= 4 and self.Screen.ScreenLeft or self.Screen.ScreenRight
        local Column = (Index - 1) % 4
        self.Knobs[Index] = self:addLabel(Side, "PanelKnob"..Index, "PanelKnob",
            COLUMN_WIDTH * Column + COLUMN_WIDTH / 2 - KNOB_SIZE / 2, KNOB_Y)
    end

    self.StripLeft = self:addBar(self.Screen.ScreenLeft, "PanelVuStripLeft", BAR_X, STRIP_Y)
    self.StripRight = self:addBar(self.Screen.ScreenRight, "PanelVuStripRight", BAR_X, STRIP_Y)

    -- VU: a large level bar per channel, the peak bar under it
    self.LiveLeft = self:addBar(self.Screen.ScreenLeft, "PanelVuLiveLeft", BAR_X, LIVE_Y)
    self.LiveRight = self:addBar(self.Screen.ScreenRight, "PanelVuLiveRight", BAR_X, LIVE_Y)
    self.PeakLeft = self:addBar(self.Screen.ScreenLeft, "PanelVuPeakLeft", BAR_X, PEAK_Y)
    self.PeakRight = self:addBar(self.Screen.ScreenRight, "PanelVuPeakRight", BAR_X, PEAK_Y)

    self.Bars = { self.StripLeft, self.StripRight, self.LiveLeft, self.LiveRight, self.PeakLeft, self.PeakRight }

    -- PLAIN and VU: the name of the focused plug-in
    self.Title = NI.GUI.insertMultilineLabel(self.Screen.ScreenLeft, "PanelTitle")
    self.Title:style("")
    self.Title:setNoAlign(true)
    self.Title:setPos(0, HEAD_HEIGHT)

    self.VuTitle = NI.GUI.insertMultilineLabel(self.Screen.ScreenLeft, "PanelVuTitle")
    self.VuTitle:style("")
    self.VuTitle:setNoAlign(true)
    self.VuTitle:setPos(0, VU_TITLE_Y)

    self.VuCaptionLeft = self:addLabel(self.Screen.ScreenLeft, "PanelVuCaptionLeft", "", BAR_X, VU_CAPTION_Y)
    self.VuCaptionLeft:setText("LEFT")
    self.VuCaptionRight = self:addLabel(self.Screen.ScreenRight, "PanelVuCaptionRight", "", BAR_X, VU_CAPTION_Y)
    self.VuCaptionRight:setText("RIGHT")

    -- VU: the ends of the meter's scale, under the peak bars
    self.VuScale = {}
    for _, Side in ipairs({ self.Screen.ScreenLeft, self.Screen.ScreenRight }) do
        local Name = Side == self.Screen.ScreenLeft and "Left" or "Right"
        local Min = self:addLabel(Side, "PanelVuScaleMin"..Name, "", BAR_X, VU_SCALE_Y)
        Min:setText("-60 dB")
        local Max = self:addLabel(Side, "PanelVuScaleMax"..Name, "",
            BAR_X + BAR_WIDTH - VU_SCALE_WIDTH, VU_SCALE_Y)
        Max:setText("0 dB")
        self.VuScale[#self.VuScale + 1] = Min
        self.VuScale[#self.VuScale + 1] = Max
    end

    Table = NI.GUI.insertBar(self.Screen.ScreenLeft, "PanelTable")
    Table:style(NI.GUI.ALIGN_WIDGET_DOWN, "")
    Table:setNoAlign(true)
    Table:setVisible(false)

end

------------------------------------------------------------------------------------------------------------------------

-- A label placed by hand, outside the bars' flow
function PanelPage:addLabel(Parent, Name, Style, X, Y)

    local Widget = NI.GUI.insertLabel(Parent, Name)
    Widget:style("", Style)
    Widget:setNoAlign(true)
    Widget:setPos(X, Y)
    return Widget

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:addBar(Parent, Name, X, Y)

    local Bar = NI.GUI.insertProgressBar(Parent, Name)
    Bar:style(true, BAR_VALUES, NI.GUI.ProgressBar.PROGRESS_NORMAL, "")
    Bar:setNoAlign(true)
    Bar:setPos(X, Y)
    self.BarValues[Name] = -1
    return Bar

end

------------------------------------------------------------------------------------------------------------------------

-- The pictures of the panel that shows, on every widget that carries one
function PanelPage:setPanel(Key)

    if Key == self.Panel then
        return
    end

    self.Panel = Key
    self.Frames = {}

    local Widgets = { self.ArtLeft, self.ArtRight }
    for Index = 1, 8 do
        Widgets[#Widgets + 1] = self.Knobs[Index]
    end
    for _, Bar in ipairs(self.Bars) do
        Widgets[#Widgets + 1] = Bar
    end

    for _, Widget in ipairs(Widgets) do
        Widget:setAttribute(ATTR_PANEL, Key)
    end

end

------------------------------------------------------------------------------------------------------------------------

-- Shows the widgets of the current mode and names it on screen button 4
function PanelPage:applyMode()

    local Mode = self.Mode
    local Face = Mode == "FACE"
    local VU = Mode == "VU"

    self.Title:setVisible(Mode == "PLAIN")
    self.VuTitle:setVisible(VU)
    self.VuCaptionLeft:setVisible(VU)
    self.VuCaptionRight:setVisible(VU)
    for _, Label in ipairs(self.VuScale) do
        Label:setVisible(VU)
    end
    self.ArtLeft:setVisible(Face)
    self.ArtRight:setVisible(Face)
    self.KnobShown = {}
    for Index = 1, 8 do
        self.Knobs[Index]:setVisible(Face)
    end
    self.StripLeft:setVisible(Face)
    self.StripRight:setVisible(Face)
    self.LiveLeft:setVisible(VU)
    self.LiveRight:setVisible(VU)
    self.PeakLeft:setVisible(VU)
    self.PeakRight:setVisible(VU)

    local ModeButton = self.Screen.ScreenButton[BUTTON_INDEX_MODE]
    ModeButton:style(Mode, "HeadButton")
    ModeButton:setVisible(true)
    ModeButton:setEnabled(true)

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:cycleMode()

    local Index = 1
    for i, Mode in ipairs(MODES) do
        if Mode == self.Mode then
            Index = i
        end
    end
    self.Mode = MODES[Index % #MODES + 1]

    self:guarded(function()
        self:applyMode()
        self:updateParameters(true)
    end)

end

------------------------------------------------------------------------------------------------------------------------

-- Runs Function unless an earlier call failed: an error must not repeat on every timer tick
function PanelPage:guarded(Function)

    if self.Failed then
        return
    end

    local Ok, Error = pcall(Function)
    if not Ok then
        self.Failed = true
        print("PanelPage stopped: "..tostring(Error))
    end

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:onShow(Show)

    if Show then

        self.Failed = false
        self.Ticks = 0
        self:guarded(function()
            self:setPanel(PanelPage.getFocusPanel())
            self:applyMode()
            self:updateTitle()
        end)
        NHLController:setEncoderMode(NI.HW.ENC_MODE_CONTROL)
        -- Maschine gives a page id it has no pad mode for no pads at all: play the sounds as on the plug-in page.
        -- Maschine turns this into Keyboard or 16 Velocity mode when one of them is on. The base class restores
        -- the page default when the page hides.
        if NI.HW.FEATURE.PADS then
            NHLController:setPadMode(NI.HW.PAD_MODE_SOUND)
        end

    else

        NHLController:setEncoderMode(NI.HW.ENC_MODE_NONE)

    end

    PageMaschine.onShow(self, Show)

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:updateTitle()

    local Slot = NI.DATA.StateHelper.getFocusSlot(App)
    local Text = Slot and NI.DATA.SlotAlgorithms.getDisplayName(Slot) or ""

    if Text ~= self.TitleText then
        self.TitleText = Text
        self.Title:setText(Text)
        self.VuTitle:setText(Text)
    end

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:updateScreenButtons(ForceUpdate)

    -- not the base class: on a modifier page id it makes button 1 the pin button
    self.Screen.ScreenButton[BUTTON_INDEX_BACK]:setSelected(false)

    local NumPages = self.ParameterHandler.NumPages
    local PageIndex = self.ParameterHandler.PageIndex

    self.Screen.ScreenButton[BUTTON_INDEX_PREVIOUS]:setEnabled(PageIndex > 1)
    self.Screen.ScreenButton[BUTTON_INDEX_NEXT]:setEnabled(PageIndex < NumPages)

    -- An unset arrow is two empty buttons, so a plug-in with one page loses the arrow bar
    if self.Screen.Arrows[1] then
        self.Screen.Arrows[1].Bar:setVisible(NumPages > 1)
    end

    if NumPages > 1 then
        local Text = tostring(PageIndex).." / "..tostring(NumPages)
        self.Screen:setArrowText(1, Text, "Parameter page "..tostring(PageIndex).." of "..tostring(NumPages))
    else
        self.Screen:unsetArrowText(1)
    end

    self.Controller:updateScreenButtonLEDs(self.Screen.ScreenButton)

end

------------------------------------------------------------------------------------------------------------------------

-- Knob frames from the parameters; touches a widget only when the frame changes
function PanelPage:updateKnobs()

    if self.Mode ~= "FACE" then
        return
    end

    for Index = 1, 8 do

        -- a page with fewer than eight parameters leaves empty ones behind at the end, named ""
        local Param = self.ParameterHandler.Parameters[Index]
        local Name = Param and NI.GUI.ParameterWidgetHelper.getParameterName(Param) or ""
        local Shown = Name ~= ""

        if Shown ~= self.KnobShown[Index] then
            self.KnobShown[Index] = Shown
            self.Knobs[Index]:setVisible(Shown)
        end

        if Shown then
            local Value = MaschineHelper.getModulatedValueNormalized(Param) or 0
            local Frame = math.floor(math.max(0, math.min(1, Value)) * (FRAMES - 1) + 0.5)
            if Frame ~= self.Frames[Index] then
                self.Frames[Index] = Frame
                self.Knobs[Index]:setAttribute(ATTR_FRAME, "f"..Frame)
            end
        end

    end

end

------------------------------------------------------------------------------------------------------------------------

-- The focus sound's output level, scaled the way Maschine's own level meter page scales it
function PanelPage:readLevels()

    local LevelL, LevelR = 0, 0
    local Sound = NI.DATA.StateHelper.getFocusSound(App)

    if Sound then
        LevelL = NI.UTILS.LevelScale.convertLevelTodBNormalized(Sound:getLevel(0), -60, 0) or 0
        LevelR = NI.UTILS.LevelScale.convertLevelTodBNormalized(Sound:getLevel(1), -60, 0) or 0
    end

    return math.max(0, math.min(1, LevelL)), math.max(0, math.min(1, LevelR))

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:setBar(Bar, Name, Value)

    local New = math.floor(Value * BAR_VALUES + 0.5)
    if New ~= self.BarValues[Name] then
        self.BarValues[Name] = New
        Bar:setValue(New)
    end

end

------------------------------------------------------------------------------------------------------------------------

-- The level bars rise at once and fall at LEVEL_FALL; the peak bars of VU mode fall slower
function PanelPage:updateMeter()

    if self.Mode == "PLAIN" then
        return
    end

    local RawL, RawR = self:readLevels()

    for Channel = 1, 2 do
        local Raw = Channel == 1 and RawL or RawR
        local Level = self.Levels[Channel]
        if Raw < Level then
            Level = math.max(Raw, Level - LEVEL_FALL)
        else
            Level = Raw
        end
        self.Levels[Channel] = Level
        self.Peaks[Channel] = math.max(self.Peaks[Channel] - PEAK_FALL, Level)
    end

    if self.Mode == "FACE" then
        self:setBar(self.StripLeft, "PanelVuStripLeft", self.Levels[1])
        self:setBar(self.StripRight, "PanelVuStripRight", self.Levels[2])
    else
        self:setBar(self.LiveLeft, "PanelVuLiveLeft", self.Levels[1])
        self:setBar(self.LiveRight, "PanelVuLiveRight", self.Levels[2])
        self:setBar(self.PeakLeft, "PanelVuPeakLeft", self.Peaks[1])
        self:setBar(self.PeakRight, "PanelVuPeakRight", self.Peaks[2])
    end

end

------------------------------------------------------------------------------------------------------------------------

-- The eight parameters of the focus slot's page, as the plug-in page collects them
function PanelPage:updateParameters(ForceUpdate)

    local Params = {}
    for Index = 1, 8 do
        Params[Index] = NI.DATA.ParameterCache.getParameterByPosition(App, Index - 1)
    end

    self.ParameterHandler.NumPages = NI.DATA.ParameterCache.getNumPages(App)
    self.ParameterHandler.PageIndex = NI.DATA.ParameterCache.getFocusPage(App) + 1
    self.ParameterHandler:setParameters(Params, true)
    self.Controller.CapacitiveList:assignParametersToCaps(Params)

    PageMaschine.updateParameters(self, ForceUpdate)
    self:updateScreenButtons(ForceUpdate)

    self:guarded(function() self:updateKnobs() end)
    self:guarded(function() self:updateMeter() end)

end

------------------------------------------------------------------------------------------------------------------------

-- Follows the focus and values that change without a model update (automation, modulation)
function PanelPage:onControllerTimer()

    self.Ticks = self.Ticks + 1
    if self.Ticks % POLL_TICKS ~= 0 then
        return
    end

    self:guarded(function()

        local Key = PanelPage.getFocusPanel()

        if not Key or not MaschineHelper:isShowingPlugins() then
            if NHLController:getPageStack():getTopPage() == PanelPage.PageID then
                NHLController:getPageStack():popPage()
            end
            return
        end

        self:setPanel(Key)
        self:updateTitle()
        self:updateParameters()

    end)

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:onScreenButton(Index, Pressed)

    -- not the base class for BACK: on a modifier page id it toggles the pin state on button 1
    if Index == BUTTON_INDEX_BACK then
        if Pressed then
            NHLController:getPageStack():popPage()
        end
        return
    end

    if Index == BUTTON_INDEX_MODE then
        if Pressed then
            self:cycleMode()
        end
        return
    end

    if Index == BUTTON_INDEX_PREVIOUS or Index == BUTTON_INDEX_NEXT then
        self:onLeftRightButton(Index == BUTTON_INDEX_NEXT, Pressed)
        return
    end

    PageMaschine.onScreenButton(self, Index, Pressed)

end

------------------------------------------------------------------------------------------------------------------------
