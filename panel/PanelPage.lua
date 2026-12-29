-- SPDX-License-Identifier: MIT
-- Copyright (c) 2026 inMusic NI GmbH

------------------------------------------------------------------------------------------------------------------------
-- PANEL page: the focused plug-in's parameters over both displays, drawn with Maschine's own parameter widgets.
--
-- A plug-in has a panel when PanelPage.txt lists it: Bar#PanelTable carries one property "panel-<key>" per panel,
-- where <key> is the plug-in's name in lower case without anything but letters and digits.
--
-- The page shows the eight parameters of the plug-in page in the native parameter bar: the names, values and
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
local BUTTON_INDEX_PREVIOUS = 5
local BUTTON_INDEX_NEXT = 6
local POLL_TICKS = 2            -- the controller timer runs at 50 ticks a second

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

    self.Ticks = 0
    self.TitleText = nil
    self.Failed = false

    self:setupScreen()

end

------------------------------------------------------------------------------------------------------------------------

function PanelPage:setupScreen()

    self.Screen = ScreenMaschineStudio(self)

    -- Left display: BACK on button 1. Right display: the arrows on buttons 5 and 6 page the parameters, and the
    -- arrow label between them shows the current page.
    self.Screen:styleScreenWithParameters(self.Screen.ScreenLeft, {"BACK", "", "", ""}, "HeadButton", false, false)
    self.Screen:styleScreenWithParameters(self.Screen.ScreenRight, {"<<", ">>", "", ""}, "HeadButton", false, false)

    -- The name of the focused plug-in over the parameter bar on the left display
    self.Screen.ScreenLeft.DisplayBar:style(NI.GUI.ALIGN_WIDGET_DOWN, "StudioDisplay")
    self.Title = NI.GUI.insertMultilineLabel(self.Screen.ScreenLeft.DisplayBar, "PanelTitle")
    self.Title:style("")
    self.Screen.ScreenLeft.DisplayBar:setFlex(self.Title)

    -- The left/right buttons (hardware and the on-screen arrows) switch the parameter page
    self.ParameterHandler.PrevNextPageFunc =
        function (Inc)
            NI.DATA.ParameterCache.advanceFocusPage(App, Inc > 0)
        end

    Table = NI.GUI.insertBar(self.Screen.ScreenLeft, "PanelTable")
    Table:style(NI.GUI.ALIGN_WIDGET_DOWN, "")
    Table:setNoAlign(true)
    Table:setVisible(false)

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
        self:guarded(function() self:updateTitle() end)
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

    if Index == BUTTON_INDEX_PREVIOUS or Index == BUTTON_INDEX_NEXT then
        self:onLeftRightButton(Index == BUTTON_INDEX_NEXT, Pressed)
        return
    end

    PageMaschine.onScreenButton(self, Index, Pressed)

end

------------------------------------------------------------------------------------------------------------------------
