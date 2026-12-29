-- SPDX-License-Identifier: MIT
-- Copyright (c) 2026 inMusic NI GmbH

------------------------------------------------------------------------------------------------------------------------
-- PANEL page: the focused plug-in's parameters over both displays, with a native face for the six custom VSTs.
--
-- A plug-in has a panel when PanelPage.txt lists it: Bar#PanelTable carries one property "panel-<key>" per panel,
-- where <key> is the plug-in's name in lower case without anything but letters and digits.
--
-- The page has three modes, cycled by screen button 4:
--   FACE  - native lines, gauges and meters over both displays, with the plug-in's animated motif on the right display;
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

-- Geometry, in screen coordinates of one display. The face band is 480 x 171 below the 35 pixel head row, which
-- is all of the display the parameter bar leaves: four encoder columns hold the native gauges and the meter runs
-- along the bottom edge.
local HEAD_HEIGHT = 35
local COLUMN_WIDTH = 120        -- one encoder
local BAR_X = 24
local BAR_WIDTH = 432
local LIVE_Y = 108              -- top of a large level bar in VU mode
local PEAK_Y = 170
local VU_TITLE_Y = 40
local VU_CAPTION_Y = 90
local VU_SCALE_Y = 186          -- the -60 dB .. 0 dB legend under the peak bars
local VU_SCALE_WIDTH = 80

-- Native FACE geometry, in display coordinates (both displays are 480 x 272; the face band is y = 35 .. 206)
local FACE_Y = HEAD_HEIGHT
local FACE_W = 480
local FACE_H = 171
local COLUMN_X = { 60, 180, 300, 420 }
local RULE_LEFT = 24
local RULE_W = 432
local RULE_TOP_Y = 87
local RULE_BOTTOM_Y = 188
local GRID_Y = 87
local GRID_H = 119
local GAUGE_EDGE_W = 46
local GAUGE_EDGE_H = 57
local GAUGE_TOP_Y = 101
local GAUGE_SEG_W = 26
local GAUGE_SEG_H = 3
local GAUGE_SEG_STEP = 5
local GAUGE_SEG_TOP_Y = 102
local GAUGE_ZERO_Y = 149
local GAUGE_ROWS = 10
local GAUGE_MARKER_W = 3
local GAUGE_MARKER_X = -27
local METER_X = 24
local METER_Y = 177
local METER_H = 9
local METER_W = 8
local METER_COUNT = 36
local METER_SPAN = RULE_W - METER_W
local MOTIF_X = 0
local MOTIF_STEPS = 24
local MOTIF_CYCLE = 32
local MOTIF_STEP_W = 14
local MOTIF_TOP_Y = 51
local MOTIF_BOTTOM_Y = 78
local MOTIF_AMP = MOTIF_BOTTOM_Y - MOTIF_TOP_Y
local MOTIF_LINE = 2
local ANIM_TICKS = 6            -- 50 Hz controller timer: animate the motif at ~8.3 fps

-- How fast a level bar falls, in normalised units per timer tick
local LEVEL_FALL = 0.05
local PEAK_FALL = 0.012

local MODES = { "FACE", "PLAIN", "VU" }

local ATTR_PANEL = NI.UTILS.Symbol("panel")
local BAR_VALUES = 1000         -- ProgressBar values run from 0 to 1000

local SUBTITLES = {
    afterglow = "POLYPHONIC PAD SYNTHESIZER",
    soulchords = "16-PAD CHORD BANK",
    darkpluck = "FM PLUCK / BELL",
    lowend = "BASS ENGINE",
    pump = "TEMPO DUCKING",
    rumble = "FDN REVERB",
}

-- 32 steps of the header motif; values are 0 (bottom) to 1 (top). The pattern scrolls one step per animation tick.
local MOTIF_PATTERNS = {
    afterglow = { 0, 0, .25, .25, .5, .5, .75, .75, .75, .5, .5, .25, .25, 0, 0, .25,
                  .25, .5, .5, .75, .75, .5, .5, .25, .25, 0, 0, .25, .25, .5, .5, .25 },
    soulchords = { 1, 1, 0, 0, .5, .5, .5, .5, 1, 1, .5, .5, 0, 0, .5, .5,
                   1, 1, .5, .5, 0, 0, .5, .5, 1, 1, 0, 0, .5, .5, 1, 1 },
    darkpluck = { 1, 1, .85, .85, .7, .7, .55, .55, .42, .42, .3, .3, .2, .2, .12, .12,
                  .07, .07, .03, .03, .01, .01, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    lowend = { 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1,
               1, 1, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 0 },
    pump = { 1, 1, .85, .65, .45, .3, .2, .15, .1, .1, .15, .25, .4, .55, .75, .9,
             1, 1, .85, .65, .45, .3, .2, .15, .1, .1, .15, .25, .4, .55, .75, .9 },
    rumble = { 1, .9, .8, .7, .6, .5, .42, .35, .28, .22, .17, .13, .1, .07, .05, .03,
               .02, .01, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
}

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
    self.FaceShown = nil        -- whether the native FACE widgets show
    self.FaceWidgets = {}       -- every native FACE widget, toggled together
    self.FaceAccent = {}        -- widgets that take the plug-in's accent colour
    self.FaceAccentText = {}    -- labels that take the plug-in's accent colour as text
    self.Gauges = {}            -- per column: frame, segments, marker, zero line and the value shown
    self.Meters = {}            -- per channel: 36 meter blocks and the number lit
    self.MotifHoriz = {}        -- horizontal motif segments
    self.MotifVert = {}         -- vertical connectors between motif steps
    self.MotifY = {}            -- the y of each of the 32 motif steps, reused every frame
    self.MotifPhase = 0
    self.Levels = { 0, 0 }      -- the level meter, left and right channel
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

    -- FACE: native lines, gauges, meters and the title band
    self:setupFace()

    -- VU: a large level bar per channel, the peak bar under it
    self.LiveLeft = self:addBar(self.Screen.ScreenLeft, "PanelVuLiveLeft", BAR_X, LIVE_Y)
    self.LiveRight = self:addBar(self.Screen.ScreenRight, "PanelVuLiveRight", BAR_X, LIVE_Y)
    self.PeakLeft = self:addBar(self.Screen.ScreenLeft, "PanelVuPeakLeft", BAR_X, PEAK_Y)
    self.PeakRight = self:addBar(self.Screen.ScreenRight, "PanelVuPeakRight", BAR_X, PEAK_Y)

    self.Bars = { self.LiveLeft, self.LiveRight, self.PeakLeft, self.PeakRight }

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

-- The native FACE: flat panels, rules, gauges, meters and the animated title motif. Every widget is a plain Label
-- with a background colour or text; nothing in the face band is a bitmap.
function PanelPage:setupFace()

    local Left, Right = self.Screen.ScreenLeft, self.Screen.ScreenRight

    for _, Side in ipairs({ { Parent = Left, Name = "Left" }, { Parent = Right, Name = "Right" } }) do
        local Parent, Name = Side.Parent, Side.Name
        self:addFaceLabel(Parent, "PanelFaceBG"..Name, "PanelFaceBG", 0, FACE_Y, FACE_W, FACE_H)
        self:addFaceLabel(Parent, "PanelRuleTop"..Name, "PanelRule", RULE_LEFT, RULE_TOP_Y, RULE_W, 1)
        self:addFaceLabel(Parent, "PanelRuleBottom"..Name, "PanelRule", RULE_LEFT, RULE_BOTTOM_Y, RULE_W, 1)
        for Column = 1, 3 do
            self:addFaceLabel(Parent, "PanelGrid"..Name..Column, "PanelGrid",
                COLUMN_WIDTH * Column, GRID_Y, 1, GRID_H)
        end
    end

    self:addFaceAccent(self:addFaceLabel(Left, "PanelStripe", "PanelStripe", 16, 43, 3, 35))
    self.FaceName = self:addFaceLabel(Left, "PanelFaceName", "PanelFaceName", 24, 39, 230, 30)
    self.FaceSubtitle = self:addFaceAccentText(
        self:addFaceLabel(Left, "PanelFaceSubtitle", "PanelFaceSubtitle", 24, 68, 260, 12))

    local BrandName = self:addFaceLabel(Right, "PanelBrandName", "PanelBrandName", 276, 44, 180, 11)
    BrandName:setText("GEOFFREY BROOMFIELD")
    local BrandSub = self:addFaceLabel(Right, "PanelBrandSub", "PanelBrandSub", 276, 57, 180, 11)
    BrandSub:setText("MASCHINE+ / CUSTOM VST")

    for Column = 1, 8 do
        local Parent = Column <= 4 and Left or Right
        local Cx = COLUMN_X[(Column - 1) % 4 + 1]
        local Gauge = { Widgets = {}, Segments = {}, State = {}, Count = -1, Shown = false, Cx = Cx }
        local function Own(Widget)
            Gauge.Widgets[#Gauge.Widgets + 1] = Widget
            return Widget
        end

        Own(self:addFaceLabel(Parent, "PanelGaugeEdge"..Column, "PanelGaugeEdge",
            Cx - GAUGE_EDGE_W / 2, GAUGE_TOP_Y, GAUGE_EDGE_W, GAUGE_EDGE_H))
        Own(self:addFaceLabel(Parent, "PanelGaugeBack"..Column, "PanelGaugeBack",
            Cx - GAUGE_EDGE_W / 2 + 1, GAUGE_TOP_Y + 1, GAUGE_EDGE_W - 2, GAUGE_EDGE_H - 2))

        for Row = 1, GAUGE_ROWS do
            local Y = GAUGE_SEG_TOP_Y + (Row - 1) * GAUGE_SEG_STEP
            local Segment = Own(self:addFaceLabel(Parent, "PanelGaugeSeg"..Column.."_"..Row, "PanelSegment",
                Cx - GAUGE_SEG_W / 2, Y, GAUGE_SEG_W, GAUGE_SEG_H))
            self:addFaceAccent(Segment)
            Gauge.Segments[Row] = Segment
            Gauge.State[Row] = false
        end

        Gauge.Zero = Own(self:addFaceAccent(self:addFaceLabel(Parent, "PanelGaugeZero"..Column, "PanelGaugeZero",
            Cx - GAUGE_SEG_W / 2, GAUGE_ZERO_Y, GAUGE_SEG_W, 1)))
        Gauge.Zero:setVisible(false)
        Gauge.Marker = Own(self:addFaceAccent(self:addFaceLabel(Parent, "PanelGaugeMark"..Column, "PanelGaugeMark",
            Cx + GAUGE_MARKER_X, GAUGE_SEG_TOP_Y, GAUGE_MARKER_W, GAUGE_MARKER_W)))

        self.Gauges[Column] = Gauge
    end

    for Channel = 1, 2 do
        local Parent = Channel == 1 and Left or Right
        local Meter = { Segments = {}, Lit = {}, Count = -1 }
        for Block = 1, METER_COUNT do
            local X = METER_X + math.floor((Block - 1) * METER_SPAN / (METER_COUNT - 1) + 0.5)
            local Segment = self:addFaceLabel(Parent, "PanelMeter"..Channel.."_"..Block, "PanelMeter",
                X, METER_Y, METER_W, METER_H)
            self:addFaceAccent(Segment)
            Meter.Segments[Block] = Segment
            Meter.Lit[Block] = false
        end
        self.Meters[Channel] = Meter
    end

    for Step = 0, MOTIF_STEPS - 1 do
        local X = MOTIF_X + Step * MOTIF_STEP_W
        local Widget = self:addFaceLabel(Right, "PanelMotifH"..Step, "PanelMotifH",
            X, MOTIF_BOTTOM_Y, MOTIF_STEP_W, MOTIF_LINE)
        self:addFaceAccent(Widget)
        self.MotifHoriz[#self.MotifHoriz + 1] = { Index = Step, X = X, Widget = Widget }
    end
    for Step = 1, MOTIF_STEPS - 1 do
        local X = MOTIF_X + Step * MOTIF_STEP_W
        local Widget = self:addFaceLabel(Right, "PanelMotifV"..Step, "PanelMotifV",
            X, MOTIF_BOTTOM_Y, MOTIF_LINE, MOTIF_LINE)
        self:addFaceAccent(Widget)
        self.MotifVert[#self.MotifVert + 1] = { Index = Step, X = X, Widget = Widget }
    end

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

-- A native FACE widget: added to the widget list that shows and hides with the FACE mode
function PanelPage:addFaceLabel(Parent, Name, Style, X, Y, Width, Height)

    local Widget = self:addLabel(Parent, Name, Style, X, Y)
    if Width then
        Widget:setWidth(Width)
    end
    if Height then
        Widget:setHeight(Height)
    end
    self.FaceWidgets[#self.FaceWidgets + 1] = Widget
    return Widget

end

function PanelPage:addFaceAccent(Widget)

    self.FaceAccent[#self.FaceAccent + 1] = Widget
    return Widget

end

function PanelPage:addFaceAccentText(Widget)

    self.FaceAccentText[#self.FaceAccentText + 1] = Widget
    return Widget

end

------------------------------------------------------------------------------------------------------------------------

-- The panel key the FACE and meter widgets take their accent colour from
function PanelPage:setPanel(Key)

    if Key == self.Panel then
        return
    end

    self.Panel = Key
    self.MotifPhase = 0
    self.MotifDrawnPhase = nil

    if Key then
        for _, Widget in ipairs(self.FaceAccent) do
            Widget:setAttribute(ATTR_PANEL, Key)
        end
        for _, Widget in ipairs(self.FaceAccentText) do
            Widget:setAttribute(ATTR_PANEL, Key)
        end
        for _, Bar in ipairs(self.Bars) do
            Bar:setAttribute(ATTR_PANEL, Key)
        end
    end

    self.FaceName:setText(Key and string.upper(Key) or "")
    self.FaceSubtitle:setText(Key and (SUBTITLES[Key] or "") or "")
    self:guarded(function() self:updateMotif(true) end)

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

    if Face ~= self.FaceShown then
        self.FaceShown = Face
        for _, Widget in ipairs(self.FaceWidgets) do
            Widget:setVisible(Face)
        end
        for _, Gauge in ipairs(self.Gauges) do
            Gauge.Shown = false
        end
    end

    self.LiveLeft:setVisible(VU)
    self.LiveRight:setVisible(VU)
    self.PeakLeft:setVisible(VU)
    self.PeakRight:setVisible(VU)

    if Face then
        self:updateMotif()
    end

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

-- The numeric gauges from the focused page's parameters; touches a widget only when its lit count changes
function PanelPage:updateGauges()

    if self.Mode ~= "FACE" then
        return
    end

    for Column = 1, 8 do

        -- a page with fewer than eight parameters leaves empty gauges behind at the end, named ""
        local Param = self.ParameterHandler.Parameters[Column]
        local Name = Param and NI.GUI.ParameterWidgetHelper.getParameterName(Param) or ""
        local Shown = Name ~= ""
        local Gauge = self.Gauges[Column]

        if Shown ~= Gauge.Shown then
            Gauge.Shown = Shown
            for _, Widget in ipairs(Gauge.Widgets) do
                Widget:setVisible(Shown)
            end
            if Shown then
                Gauge.Count = -1
            end
        end

        if Shown then
            local Value = MaschineHelper.getModulatedValueNormalized(Param) or 0
            Value = math.max(0, math.min(1, Value))
            local Count = math.floor(Value * GAUGE_ROWS + 0.5)

            if Count ~= Gauge.Count then
                Gauge.Count = Count
                for Row = 1, GAUGE_ROWS do
                    local On = Row > GAUGE_ROWS - Count
                    if Gauge.State[Row] ~= On then
                        Gauge.State[Row] = On
                        Gauge.Segments[Row]:style("", On and "PanelSegmentOn" or "PanelSegment")
                    end
                end
                local TopRow = Count > 0 and (GAUGE_ROWS - Count + 1) or GAUGE_ROWS
                Gauge.Marker:setPos(Gauge.Cx + GAUGE_MARKER_X,
                    GAUGE_SEG_TOP_Y + (TopRow - 1) * GAUGE_SEG_STEP)
                Gauge.Zero:setVisible(Count == 0)
            end
        end

    end

end

------------------------------------------------------------------------------------------------------------------------

-- Positions the 32-step header motif for the current phase; only changes widgets when they move
function PanelPage:updateMotif(Force)

    if self.Mode ~= "FACE" or not self.Panel then
        return
    end

    if not Force and self.MotifDrawnPhase == self.MotifPhase then
        return
    end

    local Pattern = MOTIF_PATTERNS[self.Panel]
    if not Pattern then
        return
    end

    self.MotifDrawnPhase = self.MotifPhase

    for Step = 0, MOTIF_STEPS - 1 do
        local Level = Pattern[(Step + self.MotifPhase) % MOTIF_CYCLE + 1]
        self.MotifY[Step] = math.floor(MOTIF_BOTTOM_Y - Level * MOTIF_AMP + 0.5)
    end

    for _, Item in ipairs(self.MotifHoriz) do
        local Y = self.MotifY[Item.Index]
        if Force or Item.Y ~= Y then
            Item.Y = Y
            Item.Widget:setPos(Item.X, Y)
        end
    end

    for _, Item in ipairs(self.MotifVert) do
        local Y1 = self.MotifY[Item.Index - 1]
        local Y2 = self.MotifY[Item.Index]
        local Y = math.min(Y1, Y2)
        local Height = math.abs(Y2 - Y1) + MOTIF_LINE
        if Force or Item.Y ~= Y or Item.Height ~= Height then
            Item.Y = Y
            Item.Height = Height
            Item.Widget:setPos(Item.X, Y)
            Item.Widget:setHeight(Height)
        end
    end

end

------------------------------------------------------------------------------------------------------------------------

-- The segmented level meter in FACE mode: one block per 1/36 of the level
function PanelPage:updateFaceMeter()

    for Channel = 1, 2 do
        local Meter = self.Meters[Channel]
        local Count = math.floor(self.Levels[Channel] * METER_COUNT + 0.5)
        if Count ~= Meter.Count then
            Meter.Count = Count
            for Block = 1, METER_COUNT do
                local On = Block <= Count
                if Meter.Lit[Block] ~= On then
                    Meter.Lit[Block] = On
                    Meter.Segments[Block]:style("", On and "PanelMeterOn" or "PanelMeter")
                end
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
        self:updateFaceMeter()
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

    self:guarded(function() self:updateGauges() end)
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

        if self.Mode == "FACE" and self.Panel and self.Ticks % ANIM_TICKS == 0 then
            self.MotifPhase = (self.MotifPhase + 1) % MOTIF_CYCLE
            self:updateMotif()
        end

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
