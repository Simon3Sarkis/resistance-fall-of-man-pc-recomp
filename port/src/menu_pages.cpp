// PC SETTINGS in the game's own OPTIONS, main menu and pause menu alike. Both menus are pages of Anark Gameface, run by scripts in Lua 5.0, and the page AUDIO / VISUAL is the same in both: a list whose lines a script fills (OptionHandler).
// The game loads its scripts through one function. When it asks for one that we want to add to, it gets a text of ours instead: that text first runs the game's own script (tmx_load) and then adds to what it has made. Lua's compiler is part of the game.
// Nothing of the game's scripts is in this file, and nothing of the player's copy is changed.
#include "game.h"
#include "hdr.h"
#include "input.h"
#include "menu_book.h"
#include "checkpoints.h"
#include "menu_gyro.h"
#include "trophies_page.h"
#include "font_codes.h"
#include "new_version_menu.h"
#include "new_version.h"
#include "menu_texts.h"
#include "pads.h"
#include "photo_mode.h"
#include "rt.h"
#include "tricks.h"
#include "upscale_menu.h"
#include "window.h"
#include "../../launcher/src/pc_settings.h"
#include "../../launcher/overlay/panel.h"
#include <cmath>
#include <algorithm>
#include <string>
#include <unordered_map>
#ifndef _WIN32
namespace tmx::rt::menus { void deck_rows(); }                         // runtime/linux/deck.cpp: rows that cannot be used on a Steam Deck
#endif
namespace tmx::rt { void pads_hands(input::Hands&); }                    // pads.cpp: what is held, for a page of ours
namespace tmx::rt { bool map_packs_there(); extern std::atomic<bool> own_layout; }      // pack_maps.cpp, game.cpp
namespace tmx::rt {
namespace {
struct Places { u32 load, push_text, push_function, rawset, to_text, toc; };      // luaL_loadbuffer, lua_pushstring, lua_pushcclosure, lua_rawset, lua_tostring; r2 of the program
constexpr Places kMenu{ 0x54BD24, 0x53B5A4, 0x53B704, 0x53BB98, 0x53B1B4, 0x78ACB8 }, kUpdated{ 0x58A238, 0x579AB8, 0x579C18, 0x57A0AC, 0x5796C8, 0x821380 }, kCampaign{ 0x54E0F4, 0x53D974, 0x53DAD4, 0x53DF68, 0x53D584, 0x6BD648 }; Places at; Fn* load_was;
u64 call(const Ppu& c, u8* m, u32 code, u64 a, u64 b = 0, u64 d = 0, u64 e = 0) { Ppu k = c; k.r[2] = at.toc; k.r[3] = a; k.r[4] = b; k.r[5] = d; k.r[6] = e; g_code[(code - g_code_begin) / 4](k, m); return k.r[3]; }
u32 console_text(u8* m, const std::string& s) { const u32 a = library_memory.take((u32)s.size() + 1, 16); memcpy(m + a, s.c_str(), s.size() + 1); return a; }
struct Script { const char* name; const char* more; u32 text = 0, size = 0, own = 0, own_size = 0; };
Script scripts[] = {
    { "SaveAndQuitControl", R"lua(tmx_load("SaveAndQuitControl")()
local me = self
-- "Are you sure?" with Yes and No side by side: the mouse chooses what it points at
local was = me.onUpdate
local before, moved, aside
local function mouse(s)
    tmx_sure = s.controlActivated local t = tmx_page("mouse") if t == "" or not s.controlActivated or s.countdown ~= 0 then before = nil return end
    local _, _, x, y, moves, clicks = string.find(t, "(%S+) (%S+) (%S+) (%S+)") x, y, moves, clicks = tonumber(x), tonumber(y), tonumber(moves), tonumber(clicks)
    local clicked = before and clicks > before before = clicks
    local on for _, i in ipairs({ s.YES_INDEX, s.NO_INDEX }) do local g = s.choiceData[i][s.TEXT_INDEX].lastGlobalTransform if math.abs(x - g._41) < 75 and math.abs(y - g._42) < 18 then on = i end end
    if on and (moves ~= moved or clicked) then s:SetSelection(on) aside = false elseif moves ~= moved then aside = true end moved = moves
    s.choiceData[s.currentItem][s.HIGHLIGHT_INDEX].opacity = aside and s.INACTIVE_HIGHLIGHT_OPACITY or s.ACTIVE_HIGHLIGHT_OPACITY
    if clicked and on then tmx_page("tap", "ok") end
end
me.onUpdate = function(s) was(s) local ok, why = pcall(mouse, s) if not ok then me.onUpdate = was tmx_page("log", "the mouse at Yes and No: " .. tostring(why)) end end
)lua" },
    { "ScrollableList", R"lua(tmx_load("ScrollableList")()
local me = self
-- The mouse in every list of the game: the line under the pointer is the chosen one; beside the lines none is lit and a click does nothing. One script serves all lists of a page, so what belongs to one list is kept in the list (tmx_...).
-- All places are those of the finished picture: 1280 x 720, 0, 0 in the middle, y up.
local was = { update = me.onUpdate, focus = me.takeFocus }
-- half the width of a line around the middle of its place, by the page and the list; a pair: from, to. The others: 200 to both sides
local WIDE = { ["MainMenu/buttonList"] = 147, ["pauseMenu/MainMenuScrollableList"] = 141, MoviePlayer = 385, AVOptions = { -385, 385 }, intelmenu = 175, text = 350, Behaviors = 140, CreateGame = { -385, 385 } }
-- the page with the drawing of the controller: words that end or begin at their place, two lines with both. From, to, height
local function control(s, i, g) if i > 10 then return 1, 0, 0 elseif i > 8 then return g._41 - 115, g._41 + 115, g._42 elseif s.name == "LeftConfigScrollableList" then return g._41 - 130, g._41 + 8, g._42 end return g._41 - 8, g._41 + 150, g._42 end
-- where the words for the buttons stand below a page: left, right, y
local SIGNS = { AVOptions = { -96, -16, -245 }, MoviePlayer = { -96, -16, -245 }, ControllerConfig = { -168, -80, -245 }, MainMenu = { 145, 225, 27 }, intelmenu = { -192, -100, -256 }, text8 = { -395, -305, -245 }, text6 = { -96, -16, -245 }, Behaviors = { -168, -80, -245 }, CreateGame = { -110, -16, -245 } }
local function names(s) local p = s.parent and s.parent.name or "" return p, p .. "/" .. tostring(s.name) end
local function line_at(s, x, y)
    local u = s.listUpdater local n = u and u:getNumListItems() or 0 local first = s.topItemIndex or 1 local last = math.min(n, first + s.numVisibleRows - 1)
    if last < first then return end
    local a, b = s:getItemFromIndex(first), last > first and s:getItemFromIndex(first + 1) if not a then return end
    local high = b and math.abs(a.lastGlobalTransform._42 - b.lastGlobalTransform._42) or 36 if high < 8 then high = s.rowHeight or 36 end high = math.min(high, 60) / 2
    local page, name = names(s) local wide = s.tmx_wide or WIDE[name] or WIDE[page] or 200
    local best, far = nil, high + 0.01
    for i = first, last do
        local r = s:getItemFromIndex(i)
        if r then
            local g = r.lastGlobalTransform local from, to, at = nil, nil, g._42
            if page == "ControllerConfig" then from, to, at = control(s, i, g) elseif type(wide) == "table" then from, to = wide[1], wide[2] else from, to = g._41 - wide, g._41 + wide end
            if math.abs(y - at) < far and x >= from and x <= to then best, far = i, math.abs(y - at) end
        end
    end
    if best and u.isSelectable and not u:isSelectable(best) then return end return best
end
local function light(s, on)                                              -- the bar, or the lit button
    if (s.tmx_dark or false) == not on then return end s.tmx_dark = not on
    local h, u = s.highlight, s.listUpdater
    if h then h.opacity = on and (h.originalOpacity or 100) or 0
    elseif u.ClearAllButtons then u:ClearAllButtons() if on then u:SetButtonColor(s.selectedItem) end
    elseif u.currentHighlight then u.currentHighlight:goToSlide(on and 2 or 1) end
end
local function choose(s, i)                                              -- without scrolling: the line stays under the pointer
    if i == s.selectedItemIndex then return end light(s, true)
    s.selectedItemIndex = i s.selectedItem = s:getItemFromIndex(i) if s.onSelectedItemChanged then s:onSelectedItemChanged(false) elseif s.listUpdater.onSelectedItemChanged then s.listUpdater:onSelectedItemChanged(i, s.selectedItem, false) end s:updateAllItems()
end
local function mouse(s)
    local t = tmx_page("mouse") if t == "" then light(s, true) s.tmx_moves = nil return end
    local _, _, x, y, moves, clicks = string.find(t, "(%S+) (%S+) (%S+) (%S+)") x, y, moves, clicks = tonumber(x), tonumber(y), tonumber(moves), tonumber(clicks)
    local clicked = s.tmx_clicks and clicks > s.tmx_clicks s.tmx_clicks = clicks
    if s.hasFocus and tmx_fresh then tmx_fresh = tmx_fresh > 1 and tmx_fresh - 1 or nil s.tmx_moves = nil end      -- for a second after a click: a page that opens under a resting pointer
    if clicked and s.hasFocus then tmx_fresh = 60 end
    if s.tmx_own and s.tmx_own(s, x, y, moves, clicked) then return end
    local page = names(s) local sign = SIGNS[page] or SIGNS[page .. s.numVisibleRows]
    if page == "ControllerConfig" and s.name == "LeftConfigScrollableList" then      -- LOOK SENSITIVITY below both lists: the game takes the focus from them for it
        local b, right = s.listUpdater.buttonHandler, s.listUpdater.rightListBehavior local on, over = b.lookSensitivity.sensitivityActive, math.abs(y + 168) < 13 and math.abs(x) < 290
        if over and not on and (clicked or moves ~= s.tmx_moves) then
            local f = s.hasFocus and s or right.hasFocus and right if f then light(f, true) f.selectedItemIndex = 11 f.selectedItem = f:getItemFromIndex(11) f.listUpdater.currentIndex = 11 b:onDownPushed() end
        elseif on and not over and moves ~= s.tmx_moves then b:onUpPushed() s.tmx_moves = nil right.tmx_moves = nil return end
        if on or over then
            s.tmx_moves = moves local to = math.floor((x - 16) / 18.1 + 0.5) if clicked and over and to >= 0 and to <= 9 then
                local now = ExposedDataManager:GetNumber(ExposedDataManager:GetKey("LookSensitivity")) for _ = 1, math.abs(to - now) do if to > now then b:onMenuLookSensitivityUp() else b:onMenuLookSensitivityDown() end end end
            return
        end
    end
    if not s.hasFocus then                                               -- the buttons of the main menu while a window beside them is open: a click there closes it and opens the other one
        if clicked and (page == "MainMenu" and s.name == "buttonList" or tmx_sure and page == "pauseMenu") then local i = line_at(s, x, y) if i then s.tmx_go = { i, 0 } tmx_page("tap", "back") end end
        local o = s.listUpdater.leftListBehavior or s.listUpdater.rightListBehavior      -- two lists side by side: the pointer goes over to the other one
        if o and o.hasFocus and (clicked or moves ~= s.tmx_moves) then s.tmx_moves = moves local i = line_at(s, x, y) if i then o:releaseFocus() s:takeFocus() choose(s, i) s.tmx_by = i end end
        return
    end
    if s.tmx_go then s.tmx_go[2] = s.tmx_go[2] + 1 if s.tmx_go[2] == 1 then choose(s, s.tmx_go[1]) elseif s.tmx_go[2] > 40 then s.tmx_go = nil tmx_page("tap", "ok") end return end
    local i = line_at(s, x, y)
    if moves ~= s.tmx_moves or clicked then s.tmx_moves = moves if i then choose(s, i) end s.tmx_by = s.selectedItemIndex end
    if s.tmx_by ~= s.selectedItemIndex then s.tmx_by = nil end           -- chosen with keys since then: it stays lit
    light(s, not s.tmx_by or i == s.selectedItemIndex)
    if clicked then
        if i and page == "CreateGame" and i <= 5 then tmx_page("tap", x > 0 and x < 240 and "left" or "right")      -- a value: the next one
        elseif i then if not (s.tmx_click and s.tmx_click(s, i, x)) then tmx_page("tap", "ok") end
        elseif sign and x >= sign[1] and x <= sign[2] and math.abs(y - sign[3]) < 14 then tmx_page("tap", "back") end
    end
end
me.takeFocus = function(s) was.focus(s) s.tmx_clicks = nil s.tmx_moves = nil s.tmx_by = nil s.tmx_dark = nil if tmx_page("watch") == "yes" then s.tmx_told = 0 end end
me.onUpdate = function(s)
    if was.update then was.update(s) end
    if s.tmx_bad then return end local ok, why = pcall(mouse, s) if not ok then s.tmx_bad = true tmx_page("log", "the mouse in a list: " .. tostring(why)) end
    if s.tmx_told and s.hasFocus then
        s.tmx_told = s.tmx_told + 1 if s.tmx_told < 40 then return end s.tmx_told = nil
        pcall(function() local _, l = names(s) l = "list " .. l .. " " .. s.numVisibleRows .. " of " .. s.listUpdater:getNumListItems() .. " pitch " .. tostring(s.rowHeight) .. (s.highlight and " bar at " .. s.highlight.position.x or "")
            for i = 1, math.min(s.numVisibleRows, string.find(l, "Controller") and 20 or 5) do local r = s:getItemFromIndex(i) if r then local g = r.lastGlobalTransform l = l .. " | " .. string.sub(tostring(r.type), 1, 1) .. " " .. g._41 .. "," .. g._42 if l and string.find(l, "Controller") then l = l .. " " .. tostring(r.boxwidth) .. " " .. tostring(r.horzalign) end end end tmx_page("log", l) end)
    end
end
)lua" },
{ "OptionHandler", R"lua(tmx_load("OptionHandler")()
local me = self
local close
local ROWS, TOP, PITCH = 9, 220, 39
local LEFT, RIGHT = 0, 2 ^ -123
local list, ui, on, who, going          -- going: the button that leaves this page is on its way to the game; until the other page is there ours stays
local function say(f, t, bright) SetLocalizedText(f, t) f.opacity = bright or 100 end
local function sound(s, kind) pcall(function() AnarkEffectsConduitInterface:EffectEventTriggered(kind, ANARK_UPDATE_CLASS_HIGHLIGHT_BOX, s._EFFECTS_CONDUIT_TAG) end) end
local function digits(items, n) local g = items:getChildByIndex(n):getChildByIndex(2) local d = { y = items:getChildByIndex(n).position.y, made = g:getChildByIndex(1) } for i = 1, 10 do d[i] = g:getChildByIndex(i + 1) end return d end
local function fields(s)
    if ui then return end
    list = s:getObjectByPath("this.parent.AvOptionsScrollableList")
    local items, still = s.optionsList, s:getObjectByPath("this.parent.Static")
    ui = { hidden = {}, groups = { digits(items, 2), digits(items, 3), digits(items, 4) }, x = {}, looks = {} }
    for i = 1, 5 do table.insert(ui.hidden, items:getChildByIndex(i):getChildByIndex(1)) end
    table.insert(ui.hidden, items:getChildByIndex(1):getChildByIndex(2)) table.insert(ui.hidden, items:getChildByIndex(5):getChildByIndex(2))
    for i = 1, still:getNumChildren() do local c = still:getChildByIndex(i) if not c.position or c.position.y < 245 or c.type == "text" then table.insert(ui.hidden, c) end end
    for i = 1, 10 do ui.x[i] = ui.groups[1][i].position.x end
    ui.behind, ui.dark = {}, { 62, 0, 0 }
    for _, n in ipairs({ "blackbg", "Vinette", "Bezel" }) do table.insert(ui.behind, s.parent:getChildWithValue("name", n)) end
    ui.highlight = list.updateHighlight
    ui.move = list.moveSelection
end
local function place(d, i, side, x, y) local f = d[i] f.horzalign = side f.position.x = x f.position.y = y - d.y f.opacity = 0 return f end
local function tall(see)                                                 -- the dark ground is 700 of the picture's 720 high; the frame that hides its ends is away while the scene is seen, and a bright sky was a white line above and below it (a player, 29 December 2026)
    local ok, why = pcall(function() local c = ui.behind[1] ui.tall = ui.tall or c.scale.y c.scale.y = see and ui.tall * 1.1 or ui.tall end) if not ok then tmx_page("log", "the dark ground stays as high as it is: " .. tostring(why)) end
end
local function draw()
    local n, focus = tonumber(tmx_page("places")), tonumber(tmx_page("focus"))
    for i = 1, ROWS do
        if i <= n then
            local bright = tonumber(tmx_page("bright", i))
            say(ui.label[i], tmx_page("label", i), bright) say(ui.value[i], tmx_page("value", i), bright)
        else ui.label[i].opacity = 0 ui.value[i].opacity = 0 end
    end
    say(ui.title, tmx_page("title")) say(ui.more, tmx_page("more"), 60)
    for i, f in ipairs(ui.hint) do local t = tmx_page("hint", i) if t == "" then f.opacity = 0 else f.position.y = tonumber(tmx_page("hint_y", i)) - ui.groups[1].y say(f, t, 60) end end
    ui.focus = focus
    local see = tmx_page("see") == "yes"                                 -- colours and HDR: the scene behind the page is to be seen
    if see ~= ui.see then ui.see = see for i, c in ipairs(ui.behind) do c.opacity = see and ui.dark[i] or 100 end tall(see) end
end
local function open(s, at)
    fields(s) on = true who = s
    for i, f in ipairs(ui.hidden) do ui.looks[i] = f.opacity f.opacity = 0 end
    for _, d in ipairs(ui.groups) do d.update = d.made.onUpdate d.made.onUpdate = function() end for i = 1, 10 do d[i].opacity = 0 end end
    local a, b, c = ui.groups[1], ui.groups[2], ui.groups[3]
    ui.label, ui.value = {}, {}
    for i = 1, ROWS do local y = TOP - PITCH * (i - 1) ui.label[i] = place(b, i, LEFT, -370, y) ui.value[i] = place(c, i, RIGHT, 370, y) end
    ui.title = place(a, 1, LEFT, -370, 277) ui.more = place(a, 2, RIGHT, 370, 277) ui.hint = {} for i = 1, 8 do ui.hint[i] = place(a, i + 2, LEFT, -370, -134) end
    list.updateHighlight = function(l)
        if not on then return ui.highlight(l) end
        ui.highlight(l) l.highlight.position.y = TOP - PITCH * ((ui.focus or 1) - 1)
        if going then going = going + 1 if going > 90 then close() end return end
        local now = tmx_page("tick")
        if now == "new" then draw() elseif now == "left" then sound(who, ANARK_EFFECT_EVENT_TYPE_EXITED) going = 0 elseif now == "moved" then sound(who, ANARK_EFFECT_EVENT_TYPE_LOST_FOCUS) draw() end
    end
    list.moveSelection = function(l, by, quiet) if going then return end if not on then return ui.move(l, by, quiet) end tmx_press(who, by < 0 and "up" or "down") end
    list.tmx_own = function(l, x, y, moves, clicked)                     -- the mouse on our page (ScrollableList has the mouse for all others)
        if not on then return false end if going then return true end
        local n, i = tonumber(tmx_page("places")), math.floor((TOP + PITCH / 2 - y) / PITCH) + 1 if i < 1 or i > n or math.abs(x) > 385 then i = nil end
        if moves ~= l.tmx_moves or clicked then l.tmx_moves = moves if i and i ~= ui.focus then tmx_page("point", i) sound(who, ANARK_EFFECT_EVENT_TYPE_LOST_FOCUS) draw() end l.tmx_by = ui.focus end
        if l.tmx_by ~= ui.focus then l.tmx_by = nil end
        l.highlight.opacity = (not l.tmx_by or i == ui.focus) and (l.highlight.originalOpacity or 100) or 0
        if clicked then
            if i then
                local v = tmx_page("value", i) local start = 370 - string.len(v) * 11.5      -- on the arrow at the left of a value: back by one
                tmx_press(who, string.sub(v, 1, 1) == "<" and x > start - 14 and x < start + 16 and "left" or "ok")
            elseif x >= -96 and x <= -16 and math.abs(y + 245) < 14 then tmx_press(who, "back") end
        end
        return true
    end
    tmx_page("open", at) draw()
end
close = function()
    if not on then return end
    on, going, ui.see = false, nil, false list.tmx_own = nil list.highlight.opacity = list.highlight.originalOpacity or 100 list.tmx_dark = nil
    for _, c in ipairs(ui.behind) do c.opacity = 100 end tall(false)
    for i, f in ipairs(ui.hidden) do f.opacity = ui.looks[i] end
    for _, d in ipairs(ui.groups) do d.made.onUpdate = d.update for i = 1, 10 do local f = d[i] f.horzalign = RIGHT f.position.x = ui.x[i] f.position.y = 0 SetLocalizedText(f, tostring(i - 1)) f.opacity = 35 end end
end
local was = { activate = me.onActivate, select = me.handleSelect, back = me.handleBack, left = me.onLeft, right = me.onRight }
function tmx_press(s, what)
    local did = tmx_page("press", what)
    if did ~= "nothing" then sound(s, what == "ok" and ANARK_EFFECT_EVENT_TYPE_SELECTED or what == "back" and ANARK_EFFECT_EVENT_TYPE_EXITED or ANARK_EFFECT_EVENT_TYPE_LOST_FOCUS) end
    draw()
end
-- a click on a number of a volume sets it
local function volume(s, i, x)
    if i < 2 or i > 4 then return false end local d, now, to = digits(s.optionsList, i), 1, nil
    for k = 1, 10 do if d[k].opacity > d[now].opacity then now = k end if math.abs(x - d[k].lastGlobalTransform._41) < 14 then to = k end end
    if to then for _ = 1, math.abs(to - now) do if to > now then was.right(s) else was.left(s) end end end return true
end
me.onActivate = function(s) close() was.activate(s) local l = s:getObjectByPath("this.parent.AvOptionsScrollableList") if l then l.tmx_click = function(_, i, x) return volume(s, i, x) end end if tmx_wanted then local at = tmx_wanted == "exit" and "exit" or "" tmx_wanted = nil local ok, why = pcall(open, s, at) if not ok then tmx_page("log", "the page cannot be made: " .. tostring(why)) close() end end end
me.handleSelect = function(s) if on and not going then return tmx_press(s, "ok") end return was.select(s) end
me.handleBack = function(s) if on and not going then return tmx_press(s, "back") end return was.back(s) end
me.onLeft = function(s) if on and not going then return tmx_press(s, "left") end return was.left(s) end
me.onRight = function(s) if on and not going then return tmx_press(s, "right") end return was.right(s) end
)lua" },
{ "LevelHandler", R"lua(tmx_load("LevelHandler")()
-- Extras, all levels (play_extras.cpp): the game answers 5 for every level, and has names for 1 to 4
local was = self.updateData
self.updateData = function(s, n) if s.difficultyName then s.difficultyName[5] = "" end was(s, n) end
)lua" },
{ "ButtonHandler", R"lua(tmx_load("ButtonHandler")()
-- The picture of the controller (OPTIONS, CONTROLS): every place shows, and changes, the job of the console's button that stands there now ("Modern" or a player's own buttons), not of the button that the console had there
local me = self
local NAMES = { [0] = { "L2", "L1", "DPadUp", "DPadLeft", "DPadDown", "DPadRight", [8] = "L3" }, [1] = { "R2", "R1", "Triangle", "Circle", "Cross", "Square", [8] = "R3" } }
local function places(s)
    if not s.buttonDataTable or not s.buttonDataTable[1] then return end
    if not s.tmx_jobs then local jobs = {} for side = 0, 1 do for i, n in pairs(NAMES[side]) do jobs[n] = s.buttonDataTable[side][i] end end s.tmx_jobs = jobs end
    s.tmx_none = { [0] = {}, [1] = {} }
    for side = 0, 1 do for i, n in pairs(NAMES[side]) do local job = tmx_page("job", n) s.tmx_none[side][i] = job == "" s.buttonDataTable[side][i] = s.tmx_jobs[job] or s.tmx_jobs[n] end end
end
local was = { fill = me.PopulateData, text = me.getTextForItem, on = me.onActivate }
if was.fill and was.text and me.SetupButtonData then
    me.PopulateData = function(s) local ok, why = pcall(places, s) if not ok then tmx_page("log", "the picture of the controller stays the console's: " .. tostring(why)) end return was.fill(s) end
    me.getTextForItem = function(s, side, i) if s.tmx_none and s.tmx_none[side] and s.tmx_none[side][i] then return 6 end return was.text(s, side, i) end
    me.onActivate = function(s) if s.tmx_jobs then me.PopulateData(s) end if was.on then return was.on(s) end end
end
)lua" },
{ "MainMenuUpdater", R"lua(tmx_load("MainMenuUpdater")()
local me = self
local was = me.SetupMenus
me.SetupMenus = function(s, a, b, c)
    was(s, a, b, c)
    local options = s.menuData[s.OPTIONS_MENU_INDEX]
    if options and options[3] and not options[4] then
        options[4] = options[3]
        options[3] = { tmx_page("name"), function(t) tmx_wanted = true return t.onMenuAVOptions(t) end }
    end
    if tmx_page("watch") == "yes" then
        for i, list in pairs(s.menuData) do if type(list) == "table" then for k, e in pairs(list) do tmx_page("log", "menu " .. tostring(i) .. " line " .. tostring(k) .. ": " .. (type(e) == "table" and tostring(e[1]) .. " " .. tostring(e[2]) .. " " .. tostring(e[3]) or tostring(e))) end end end
        for k, e in pairs(s) do tmx_page("log", "updater " .. tostring(k) .. " = " .. tostring(e)) end
    end
end
)lua" },
{ "SplitStagingHandler", R"lua(tmx_load("SplitStagingHandler")()
local me = self
local was = me.onUpdate
me.onUpdate = function(s, a) tmx_page("lobby") if was then return was(s, a) end end
)lua" },
{ "windowHandler", R"lua(tmx_load("windowHandler")()
local me = self
-- the list has four lines and OPTIONS uses them all. The fifth and sixth, PC SETTINGS and EXIT TO DESKTOP, are two texts of this window that are not shown there (how often the game was finished)
local CLOSE, UP = 0.75, 0.35                     -- of the distance the four lines had: the lines closer together, and all of them a little higher
local SIDE = { [0] = 0, 2 ^ -125, 2 ^ -123 }
local was = { select = me.handleSelect, initialize = me.onInitialize, value = me.setListItemValue, count = me.getNumListItems }
local kept
local function lines(s, five)
    local list, extra = s.listBehavior, { s.numCompsValue, s.numCompsValue.parent:getChildWithValue("name", "numCompsLabel") }
    if five and not kept then
        kept = { was = {}, looks = {}, rows = {}, seen = list.numVisibleRows }
        local all = extra[1].parent for i = 1, all:getNumChildren() do local c = all:getChildByIndex(i) if c.name ~= extra[1].name and c.name ~= extra[2].name and c.opacity then kept.looks[i] = c.opacity c.opacity = 0 end end
        local first, step = list.rows[1].position.y, list.rows[2].position.y - list.rows[1].position.y
        for i = 1, 4 do kept.rows[i] = list.rows[i].position.y list.rows[i].position.y = first - step * UP + step * CLOSE * (i - 1) end
        for i, e in ipairs(extra) do
            kept.was[i] = { x = e.position.x, y = e.position.y, side = e.horzalign, look = e.opacity }
            local a, b = list.rows[1].lastGlobalTransform, e.lastGlobalTransform
            e.horzalign = SIDE[list.rows[1].horzalign] e.position.x = e.position.x + a._41 - b._41 e.position.y = e.position.y + a._42 - b._42 + step * CLOSE * (3 + i)
            list.rows[4 + i] = e
        end
        list.numVisibleRows = 6
    elseif not five and kept then
        for i, e in ipairs(extra) do local k = kept.was[i] e.horzalign = SIDE[k.side] e.position.x = k.x e.position.y = k.y e.opacity = i == 1 and 100 or k.look list.rows[4 + i] = nil if i == 2 then SetLocalizedText(e, tmx_page("own", "5640E0")) end end      -- "# Completes:" in the player's language
        list.numVisibleRows = kept.seen
        local all = extra[1].parent for i, o in pairs(kept.looks) do all:getChildByIndex(i).opacity = o end for i = 1, 4 do list.rows[i].position.y = kept.rows[i] end
        kept = nil
    end
end
local function ours(s) return scene.mainMenuButtonRealm == 4 and s.listBehavior.selectedItemIndex >= 5 end
me.onInitialize = function(s, a, b) was.initialize(s, a, b) if s.optionText and s.optionText[4] and not s.optionText[4][5] then s.optionText[4][5] = tmx_page("name") s.optionText[4][6] = tmx_page("exit") end end
me.getNumListItems = function(s) if s.numCompsValue and s.listBehavior.rows then local ok, why = pcall(lines, s, scene.mainMenuButtonRealm == 4) if not ok then tmx_page("log", "no fifth line: " .. tostring(why)) end end local r, n = scene.mainMenuButtonRealm, was.count(s) if (r == 1 or r == 2) and s.optionText and s.optionText[r] and tmx_page("levels") == "yes" then n = math.max(n, table.getn(s.optionText[r])) end return n end      -- Extras, all levels: LOCATION SELECT also without a saved campaign
me.setListItemValue = function(s, i, line)
    if not line then return end
    was.value(s, i, line)
    if kept then s.numCompsValue.parent.opacity = 100 else SetLocalizedText(s.numCompsValue, tostring(s.numCompsValue.textString)) end
end
me.handleSelect = function(s)
    if not (s.listIsActive and ours(s)) then return was.select(s) end
    local at = s.listBehavior.selectedItemIndex
    tmx_wanted = at == 6 and "exit" or true s.listBehavior.selectedItemIndex = 1 was.select(s) s.listBehavior.selectedItemIndex = at
end
)lua" },
};
std::string argument(Ppu& c, u8* m, int n) { const u32 a = (u32)call(c, m, at.to_text, c.r[3], (u64)(s64)n); return a ? (const char*)m + a : ""; }
u64 script_load(Ppu& c, u8* m) {                                      // tmx_load(name): the game's own script as a function
    const std::string n = argument(c, m, 1); const u64 state = c.r[3]; for (Script& s : scripts) if (n == s.name && s.own) { Ppu k = c; k.r[2] = at.toc; k.r[3] = state; k.r[4] = s.own; k.r[5] = s.own_size; k.r[6] = s.own; static u32 name = 0; if (!name) name = console_text(m, "script"); k.r[6] = name; k.pad0 = 1; load_was(k, m); if (k.r[3]) log("menu: the game's own script %s does not load (%d)", s.name, (int)k.r[3]); return 1; }
    return 0;
}
// What the page shows and does is the kit's (menu_book.h); here is only what the script asks for it
constexpr int kRows = 9; menus::Book* book; menus::Shown shown; bool fresh_view, gone; double gone_at;
std::string loud(const std::string& t) {                              // the menus of this game are in capitals
    std::string s = t; for (size_t i = 0; i < s.size(); i++) { u8 x = (u8)s[i]; if (x >= 'a' && x <= 'z') s[i] = (char)(x - 32); else if (x == 0xC3 && i + 1 < s.size()) { u8 y = (u8)s[i + 1]; if (y >= 0xA0 && y <= 0xBE && y != 0xB7) s[i + 1] = (char)(y - 32); i++; } } return s;
}
// The text below the lines, broken between words. One or two lines stand at -134 and -164, more grow upwards as far as the lines of the page leave room (eight below four lines: a licence is read there); a full page has three that stand closer
struct Hint { std::vector<std::string> lines; int y(int k) const { const int n = (int)lines.size(); return close ? -122 - 25 * k : n < 3 ? -134 - 30 * k : -164 + 30 * (n - 1 - k); } bool close = false; };
Hint hint_of(std::string t, int rows) {
    constexpr size_t most = 65; Hint h; const int room = std::clamp((350 - 39 * (rows - 1)) / 30 + 1, 2, 8), full = room == 2 ? 3 : room;
    while (!t.empty()) { if (t.size() <= most) { h.lines.push_back(t); break; } if ((int)h.lines.size() == full - 1) { h.lines.push_back(menus::brief(t, most)); break; } size_t e = t.rfind(' ', most); if (e == t.npos || !e) e = most; h.lines.push_back(t.substr(0, e)); t.erase(0, t[e] == ' ' ? e + 1 : e); while (!t.empty() && t[0] == ' ') t.erase(0, 1); }
    h.close = room == 2 && h.lines.size() == 3; return h;
}
// The pointer in the units of the game's menus: 1280 x 720, 0, 0 in the middle, y up. "x y moves clicks": the two last ones only grow, so every list can see for itself whether something is new. Empty: a controller or the keys lead, or the pointer is somewhere else
float menu_scale(float w, float h) {                                    // window pixels for one of the menus' 1280 x 720, which stand in the middle of the picture; the picture has the shape of the row "Aspect ratio" in the campaign and is always 16:9 in the main menu
    float shape = 16.0f / 9; if (program_now().name != "menu") { const std::string v = pc::value("aspect"); float a, b; if (v == "auto") shape = std::max(w / h, 1.0f); else if (sscanf(v.c_str(), "%f:%f", &a, &b) == 2 && a > 0 && b > 0) shape = a / b; }
    const float high = std::min(h, w / shape); return std::min(high * shape / 1280, high / 720);
}
std::string pointer() {
    static u32 moves; static float was_x, was_y; float x, y; u32 clicks = input::clicks_seen(); static const char* script = getenv("TMX_POINT");      // tests: "20:822,166;21:822,166,click" = seconds: a place in 1280 x 720 from the top left
    if (script) {
        const double t = seconds(); double at; float a, b; bool any = false; clicks = 0; for (const char* p = script; p && *p; p = strchr(p, ';'), p = p ? p + 1 : p) if (sscanf(p, "%lf:%f,%f", &at, &a, &b) == 3 && at <= t) { x = a; y = b; any = true; const char *c = strstr(p, "click"), *e = strchr(p, ';'); clicks += c && (!e || c < e); } if (!any) return "";
    } else {
        struct Real { DPI_AWARENESS_CONTEXT was = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); ~Real() { SetThreadDpiAwarenessContext(was); } } real;      // this is the game's thread, the window has another: both have to count the same pixels
        HWND h = gpu::window(); POINT p; RECT r; if (!input::mouse_leads() || !h || GetForegroundWindow() != h || !GetCursorPos(&p) || !ScreenToClient(h, &p) || !GetClientRect(h, &r) || r.right < 1 || r.bottom < 1) return ""; const float s = menu_scale((float)r.right, (float)r.bottom); x = ((float)p.x - ((float)r.right - 1280 * s) / 2) / s; y = ((float)p.y - ((float)r.bottom - 720 * s) / 2) / s;
    }
    input::pointing(true); x -= 640; y = 360 - y; if (std::abs(x - was_x) + std::abs(y - was_y) > 0.4f) { moves++; was_x = x; was_y = y; } char t[80]; snprintf(t, sizeof t, "%.1f %.1f %u %u", x, y, moves, clicks); return t;
}
// A text of the game's menu by its key, in the language the game speaks: the file built/localization/frontend_loc_text_tags.X.pkg, which lies in the console's memory while the menu runs. For a text of the game that was written over and comes back
std::string own_text(u32 key) {
    static std::unordered_map<u32, std::string> known; if (auto i = known.find(key); i != known.end()) return i->second; std::string& to = known[key]; const u8* m = g; MEMORY_BASIC_INFORMATION r;
    for (const u8* p = m; p < m + 0x50000000ull && VirtualQuery(p, &r, sizeof r); p = (const u8*)r.BaseAddress + r.RegionSize) {
        if (r.State != MEM_COMMIT || (r.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !(r.Protect & (PAGE_READWRITE | PAGE_READONLY | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY))) continue; const u8 *a = (const u8*)r.BaseAddress, *end = a + r.RegionSize;
        for (; a + 0x90 <= end; a += 16) {
            if (memcmp(a, "IGHW\0\0\0\2\0\0\0\4", 12)) continue; const u32 n = ld32(a + 0x64); if (!n || n > 20000 || a + 0x80 + n * 8ull > end) continue;
            for (u32 i = 0; i < n; i++) if (ld32(a + 0x80 + i * 8) == key) { const u32 o = ld32(a + 0x84 + i * 8), base = (u32)(a - m); const u8* t = o < 0x100000 ? a + o : o > base && o < base + 0x100000 ? m + o : end; if (t < end) { to.assign((const char*)t, strnlen((const char*)t, (size_t)std::min<ptrdiff_t>(end - t, 100))); log("menu: the text %X of the game is there again", key); return to; } }
        }
    }
    log("menu: the text %X of the game was not found", key); return to;
}
std::atomic<u64> lobby_at, menus_at;                                    // when the page on which the players of a split screen join was seen last, and any page of the menus
menus::OnePress one_press; struct { int way; double since; } hold;                                 // left (-1) or right held on a row that is a number
std::string answer(const std::string& what, const std::string& with) {
    if (what == "lobby") { lobby_at = micros(); return ""; } if (what == "mouse") menus_at = micros();
    if (what == "mouse") return pointer(); if (what == "levels") return tricks::on(tricks::LEVELS) ? "yes" : ""; if (what == "watch") { static const bool w = getenv("TMX_MENU_WATCH") != nullptr; return w ? "yes" : ""; } if (what == "tap") { pads_tap(with == "back" ? PAD_CIRCLE : with == "left" ? PAD_LEFT : with == "right" ? PAD_RIGHT : PAD_CROSS, 0); return ""; }
    if (what == "job") {                                              // whose job, of the console's buttons, does this button of the controller do now? "": none of them
        struct Pad { const char *name, *key, *is; }; static constexpr Pad pads[] = { { "L1", "pad_l1", "Pad L1" }, { "L2", "pad_l2", "Pad L2" }, { "L3", "pad_l3", "Pad left stick press" }, { "R1", "pad_r1", "Pad R1" }, { "R2", "pad_r2", "Pad R2" }, { "R3", "pad_r3", "Pad right stick press" }, { "Triangle", "pad_triangle", "Pad top" }, { "Circle", "pad_circle", "Pad right" }, { "Cross", "pad_cross", "Pad bottom" }, { "Square", "pad_square", "Pad left" }, { "DPadUp", "pad_up", "Pad d-pad up" }, { "DPadDown", "pad_down", "Pad d-pad down" }, { "DPadLeft", "pad_left", "Pad d-pad left" }, { "DPadRight", "pad_right", "Pad d-pad right" } };
        const auto here = std::find_if(std::begin(pads), std::end(pads), [&](const Pad& p) { return with == p.name; }); if (here == std::end(pads)) return with; const std::string mine = std::string(", ") + here->is + ",";
        auto does = [&](const Pad& p) { pc::Row r; if (!pc::row(p.key, r)) return &p == here; return (", " + pc::value(p.key) + ",").find(mine) != std::string::npos; }; if (does(*here)) return with; for (auto& p : pads) if (does(p)) return p.name; return "";
    }
    if (what == "own") return own_text((u32)strtoul(with.c_str(), nullptr, 16));
    if (what == "name") return loud(menus::tr("PC settings")); if (what == "exit") return loud(menus::tr("EXIT TO DESKTOP")); if (!book) return ""; const int k = atoi(with.c_str()) - 1;
    if (what == "open") { shown.first = 0; const bool plays = program_now().name != "menu"; if (with == "exit") book->open_exit(plays); else book->open(plays); shown.fit(book->view(), kRows); fresh_view = gone = false; (void)pads_guarded(); return ""; }
    if (what == "tick") {                                             // once a picture. These buttons mean something else here than in the game's menu, so it does not get them: circle would leave the menu at once, START would close it with changes that nobody has decided on
        static bool goes_on; const u32 hit = pads_guarded(); pads_guard(1u << PAD_CIRCLE | 1u << PAD_START | 1u << PAD_TRIANGLE | 1u << PAD_SQUARE); menus::Did d = menus::Did::NOTHING; if (with == "first") goes_on = false;
        if (photo_leaves_menu()) { goes_on = true; d = book->leave_all(); } else if (!book->capturing()) { if (hit >> PAD_START & 1) { goes_on = true; d = book->leave_all(); } else if (hit >> PAD_CIRCLE & 1) { d = book->press(menus::Press::BACK); if (!book->leaving()) goes_on = false; } else if (hit >> PAD_TRIANGLE & 1) d = book->press(menus::Press::APPLY); else if (hit >> PAD_SQUARE & 1) d = book->press(menus::Press::DEFAULTS); }
        { const u32 h = pads_held(true); u32 k = 0; auto add = [&](u32 pads, menus::Press p) { if (h & pads) k |= 1u << (int)p; }; add(1u << PAD_UP | 1u << PAD_LEFT_Y_MINUS, menus::Press::UP); add(1u << PAD_DOWN | 1u << PAD_LEFT_Y_PLUS, menus::Press::DOWN); add(1u << PAD_LEFT | 1u << PAD_LEFT_X_MINUS, menus::Press::LEFT); add(1u << PAD_RIGHT | 1u << PAD_LEFT_X_PLUS, menus::Press::RIGHT); add(1u << PAD_CROSS, menus::Press::OK); add(1u << PAD_CIRCLE, menus::Press::BACK); one_press.look(k); }
        // Left or right held on a number: quickly on, the game's own repeat comes about once a second
        { const u32 h = book->on_number() ? pads_held(true) : 0; const bool l = h & (1u << PAD_LEFT | 1u << PAD_LEFT_X_MINUS), r = h & (1u << PAD_RIGHT | 1u << PAD_LEFT_X_PLUS); const double t = seconds(); static double next; if (l == r) hold.way = 0; else if (const int w = l ? -1 : 1; w != hold.way) hold = { w, t }, next = t + 0.35; else if (t >= next && d == menus::Did::NOTHING) { next = t + 0.06; d = book->press(l ? menus::Press::LEFT : menus::Press::RIGHT); } }
        const bool told = book->tick(seconds()); if (told && !book->depth()) d = menus::Did::LEFT; else fresh_view |= told || d != menus::Did::NOTHING; if (gone) { if (pads_held(true) >> PAD_CROSS & 1 && seconds() < gone_at + 3) return ""; gone = false; d = menus::Did::LEFT; }      /* the game does not listen to circle while the button that answered is still down */
        if (d == menus::Did::LEFT) { pads_guard(0); pads_tap(goes_on && program_now().name != "menu" ? PAD_START : PAD_CIRCLE, 0); goes_on = false;      /* the game itself goes where these buttons lead */ return "left"; }
        if (d == menus::Did::OPENED || d == menus::Did::WENT_BACK) shown.first = 0; static u32 seen; const u32 now = pc::changes(); const bool other = now != seen || fresh_view || book->capturing(); seen = now; fresh_view = false; if (d != menus::Did::NOTHING || other) shown.fit(book->view(), kRows); return d != menus::Did::NOTHING ? "moved" : other ? "new" : "";
    }
    if (what == "point") { book->point(shown.line(k)); shown.fit(book->view(), kRows); return ""; }
    if (what == "press") {
        if (static const bool say = getenv("TMX_PAGE_SAY") != nullptr; say) log("page: %s, held %X", with.c_str(), pads_held(true));
        const menus::Press p = with == "up" ? menus::Press::UP : with == "down" ? menus::Press::DOWN : with == "left" ? menus::Press::LEFT : with == "right" ? menus::Press::RIGHT : with == "ok" ? menus::Press::OK : with == "back" ? menus::Press::BACK : with == "apply" ? menus::Press::APPLY : menus::Press::DEFAULTS;
        const menus::Did d = book->capturing() || (hold.way && seconds() - hold.since > 0.3 && (p == menus::Press::LEFT || p == menus::Press::RIGHT)) ? menus::Did::NOTHING : !one_press.take(p, seconds()) ? menus::Did::NOTHING : book->press(p); if (d == menus::Did::OPENED || d == menus::Did::WENT_BACK) shown.first = 0; if (d == menus::Did::LEFT) { gone = true; gone_at = seconds(); return "nothing"; } shown.fit(book->view(), kRows); return d == menus::Did::NOTHING ? "nothing" : "done";      // the next tick closes the page
    }
    const menus::View& v = book->view(); if (what == "places") return std::to_string(shown.places); if (what == "focus") return std::to_string(shown.place(v.focus) + 1); if (what == "title") return loud(v.title); if (what == "more") return shown.above() && shown.below() ? "^ v" : shown.above() ? "^" : shown.below() ? "v" : "";
    if (what == "see") return program_now().name != "menu" && (loud(v.title) == loud(menus::tr("Colour")) || loud(v.title) == "COLOUR" || (!v.lines.empty() && !v.lines[(size_t)v.focus].label.compare(0, 3, "HDR"))) ? "yes" : "";
    if (what == "hint" || what == "hint_y") { const Hint h = hint_of(loud(v.hint), shown.places); return k < 0 || k >= (int)h.lines.size() ? "" : what == "hint" ? h.lines[(size_t)k] : std::to_string(h.y(k)); } if (k < 0 || k >= shown.places) return ""; const menus::Line& l = v.lines[(size_t)shown.line(k)]; const bool here = shown.line(k) == v.focus;
    if (what == "label") return loud(l.label); if (what == "value") return l.value.empty() ? "" : here && l.chooses ? "< " + loud(l.value) + " >" : loud(l.value); if (what == "bright") return l.fixed ? "25" : here ? "100" : l.quiet ? "45" : "65"; return "";
}
u64 script_page(Ppu& c, u8* m) {                                      // tmx_page(what, with): the answer is a text
    const std::string what = argument(c, m, 1), with = argument(c, m, 2); if (what == "log") { log("menu: %s", with.c_str()); return 0; } static u32 room = library_memory.take(512, 16); const std::string s = what == "own" ? answer(what, with) : font_codes(answer(what, with), true); const size_t n = std::min<size_t>(s.size(), 511); memcpy(m + room, s.data(), n); m[room + n] = 0; call(c, m, at.push_text, c.r[3], room); return 1;
}
// The field radio in a match of the multiplayer part (START): four buttons, and a list on its screen. It is no page with scripts but the program's own, so it gets the pointer from here. What was seen (26 December 2026, facts/mp_pages.py, a picture of every state):
// 10395120 points to it; +36C the button (MUTE, CHANGE SQUAD, CONTROLS, QUIT), +370 the line of the list, +378 is 1 while the list has the choice, +3D4 and +3DC are 0 while the radio is up and 2 when not. The list shows five lines and keeps the chosen one in the third as long as it can
// 10395120 is what the match shows now, whatever that is: only when it is the one kept at 103E147C, of the class 100B7570, with the two numbers that it gets when it is opened first (+368 = 8, +388 = 5), it is this menu (a reviewer; the others are smaller, the same places lie outside of them)
// SYSTEM, MAP PACKS: whether they are there, and the way to the setup, which takes them also after the game was installed (a player found neither, issue 18)
void map_packs_into(menus::Outside& o) {
#ifdef _WIN32
    const bool can = pc::can_set_up(); if (can) o.setup_again = [] { pc::setup_again(); }; const char* const how = can ? "Four more maps for multiplayer, if you have the packs. This opens the setup; choose the folder with them there, the game stays installed." : "Four more maps for multiplayer, if you have the packs. Your launcher opens the setup for them.";
#else
    const bool can = false; const char* const how = "Four more maps for multiplayer, if you have the packs. Start setup.sh again and choose the folder with them, the game stays installed.";
#endif
    auto sys = o.more_on_system; o.more_on_system = [sys, can, how] { auto v = sys ? sys() : std::vector<menus::MoreLine>(); v.push_back({ "packs:go", "MAP PACKS", menus::tr(map_packs_there() ? "Installed" : "Not installed"), !can, menus::tr(map_packs_there() ? "Four more maps for multiplayer." : how) }); return v; };
    auto ok = o.more_ok; o.more_ok = [ok](const std::string& id) { return id == "packs:go" ? std::string("$") : ok ? ok(id) : std::string(); };      // $: asks, then the setup
}
// CONTROLS, below the button layout: the game has ready layouts of its own, which lie below ours. With another one than Default every name on our page of buttons is wrong (a player's zoom threw a grenade, 30 December 2026)
void own_layout_into(menus::Outside& o) {
    auto was = o.more_after; o.more_after = [was](const std::string& key) { auto v = was ? was(key) : std::vector<menus::MoreLine>(); if (key == "button_layout" && own_layout.load()) v.push_back({ "own:layout", "The game's own layout", menus::tr("Not Default"), true, menus::tr("On the game's own page (pause, CONTROLS) another layout than Default is chosen, and the names of the buttons here fit only Default. As soon as you change a button here, this page counts again.") }); return v; };
}
struct Moved { u32 disc, updated; operator u32() const { return extra_runs ? updated : disc; } };      // a place in the menus' program: of the disc's version, and of the one that came with the map packs
constexpr Moved kRadio{ 0x10395120, 0x10399AA0 }, kRadioLarge{ 0x103E147C, 0x103E829C }, kRadioKind{ 0x100B7570, 0x100BA240 }, kRadioUp{ 0x3D4, 0x5E4 }, kRadioThere{ 0x3DC, 0x5EC }; constexpr u32 RADIO_BUTTONS = 4, RADIO_ROWS = 5; std::atomic<u64> radio_seen;
struct { int button = -1, line = -1, tries = 0, from = 0; bool press = false; u32 moves = 0, clicks = 0; bool any = false; u64 next = 0; } aim_;
}
void radio_name(u8* m, bool ours);
extern std::atomic<bool> radio_wants; bool own_page_open(); extern std::atomic<u64> view_asked;
void match_menu(u8* m) {
    static u64 last; const u64 now = micros(); if (now - last < 4000) return; last = now; const u32 r = (u32)ld32(m + kRadio); auto word = [&](u32 o) { return (u32)ld32(m + r + o); };
    if (r < 0x40000000 || r >= 0x4FFFF000 || r & 15 || r != (u32)ld32(m + kRadioLarge) || word(0) != kRadioKind || word(0x368) != 8 || word(0x388) != 5 || word(kRadioUp) || word(kRadioThere) || word(0x36C) >= RADIO_BUTTONS || word(0x370) > 64 || word(0x378) > 1) { aim_ = {}; return; } radio_seen = now; if (own_page_open()) { aim_ = {}; pads_guarded(); radio_wants = false; return; }      /* our page lies over it: a click there is not for the buttons below (a reviewer, 27 December 2026) */ radio_name(m, word(0x378) != 1); if (word(0x378) == 0 && word(0x36C) == 2) { pads_guard(1u << PAD_CROSS); if (pads_guarded() >> PAD_CROSS & 1) radio_wants = true; } else pads_guarded();
    float x, y; u32 moves, clicks; const std::string t = pointer(); if (sscanf(t.c_str(), "%f %f %u %u", &x, &y, &moves, &clicks) != 4) { aim_ = {}; return; }
    const int b = (int)word(0x36C), l = (int)word(0x370), lines = b == 2 ? 8 : b == 3 ? 2 : 0, top = std::clamp(l - 2, 0, std::max(0, lines - (int)RADIO_ROWS)); const bool list = word(0x378) == 1, clicked = aim_.any && clicks != aim_.clicks, moved = !aim_.any || moves != aim_.moves; aim_.any = true; aim_.moves = moves; aim_.clicks = clicks;
    if (moved || clicked) {                                           // what lies under the pointer
        aim_.button = aim_.line = -1; aim_.tries = 0; aim_.press = clicked; const int j = (int)std::lround((2 - y) / 60), row = (int)std::lround((221 - y) / 32);
        if (list && x > -194 && x < 220 && row >= 0 && row < (int)RADIO_ROWS && top + row < lines) aim_.line = top + row; else if (x > -196 && x < 82 && j >= 0 && j < (int)RADIO_BUTTONS && std::fabs(2 - 60 * j - y) < 26) aim_.button = j; else aim_.press = false;
    }
    if (now < aim_.next) return; auto tap = [&](PadInput i) { pads_tap(i, 0); aim_.next = now + 220000; }; auto done = [&] { aim_.button = aim_.line = -1; aim_.press = false; };
    if (aim_.line >= 0 && list) { if (l != aim_.line) st32(m + r + 0x370, (u32)aim_.line); if (aim_.press) tap(PAD_CROSS); done(); }
    else if (aim_.button >= 0) {
        if (list) { if (aim_.press) tap(PAD_CIRCLE); else done(); return; }      // out of the list first; only looking at a button does not close it
        if (b == aim_.button) { if (aim_.press) { if (b == 2) radio_wants = true; else tap(PAD_CROSS); } done(); } else if (aim_.button >= 2) { st32(m + r + 0x36C, (u32)aim_.button); if (!aim_.press) done(); }      // these two can always be chosen
        else if (!aim_.press) done(); else if (!aim_.tries++) { aim_.from = b; tap(PAD_UP); }      // MUTE and CHANGE SQUAD are grey with nobody else there, and only the game knows: a click asks it with the arrow, looking does nothing
        else if (b < aim_.from && aim_.tries < 4) tap(PAD_UP); else { st32(m + r + 0x36C, (u32)aim_.from); done(); }      // it stepped over the grey ones and began again below: as it was
    }
}
bool match_menu_open() { return micros() - radio_seen < 100000; }
// Who sits where when several play at this PC (a tester, 27 December 2026: "works fine with two controllers, just not when one is on controller and the other is on mouse and keyboard"). The kit lets the keyboard share player 1 with the first controller, so that controller could never join.
// Two people need two devices, so all this is only for when there is at most one controller; with two, the keyboard shares player 1 with the first as always, whoever clicked through the menus. On the page for joining the keyboard gets its place as soon as it leads there or one of its
// keys is pressed. In split screen it is decided once, at the beginning: a controller that falls asleep in the middle and comes back must not change the seats (a reviewer, 27 December 2026). Only when nobody has touched the keyboard since and a second controller is there, it was a wrong guess.
// Decided too early is worse than late: when the campaign begins as co-op, Windows tells of the controllers half a second later and one after the other. Counted before that, the first got seat 2, changed over a second later, and the game stood still with "Wireless controller 2 has been
// disconnected". So: only when their number has been the same for 2.5 s
void seats(bool several) {                                             // at every flip, on the game's thread
    static bool apart, in_lobby, used, chosen; static u32 keys, count; static u64 alone_since, counted; const u64 now = micros(), l = lobby_at; const bool lobby = l && now - l < 300000, menus = now - menus_at < 300000; const u32 k = input::presses_seen();
    if (lobby) { if (!in_lobby) used = apart || input::keys_were_last(0); else if (k != keys) used = true; keys = k; apart = used && input::pads_there() < 2; chosen = false; }
    else if (several) { if (!chosen) { const u32 n = input::pads_there(); if (!counted || n != count) count = n, counted = now; if (now - counted > (n ? 2500000 : 5000000)) { chosen = true; keys = k; if (n < 2) apart = true; } } else if (apart && k == keys && !used && input::pads_there() > 1) apart = false; }
    if (several || lobby || !(menus || now - view_asked < 1000000)) alone_since = now;      // back in the menus, or one player only has been playing for two seconds. While a level or a match loads nothing changes, whatever the count says meanwhile
    else if (menus || now - alone_since > 2000000) apart = chosen = used = false;
    if (!several || chosen) counted = 0; in_lobby = lobby; input::seats_apart(apart, several || chosen);
}
// Its third button says PC SETTINGS and opens our page (the person the port is for, 27 December 2026: "add PC SETTINGS and have CONTROLS Inside it instead of pressing tab"). The names of the four buttons hang on a list of pointers at 103E7570; ours takes the place of the third while the
// radio is up. The game's own list behind that button (the ready layouts for controllers) is a line of our page. CROSS on it is kept away from the game (pads_guard) and opens our page; pads_tap goes past that
constexpr Moved kRadioNames{ 0x103E7570, 0x103F7DF0 }; std::atomic<bool> radio_wants; u32 game_name;
void radio_name(u8* m, bool ours) {
    const u32 at_ = kRadioNames + 8, now = (u32)ld32(m + at_); static u32 room = library_memory.take(64, 16); if (now != room) { if (now < 0x40000000 || now >= 0x4FFFFF00) return; game_name = now; }
    if (ours) { const std::string s = font_codes(loud(menus::tr("PC settings")), true).substr(0, 63); memcpy(m + room, s.c_str(), s.size() + 1); if (now != room) st32(m + at_, room); } else if (now == room && game_name) st32(m + at_, game_name);
}
void own_page_step(bool runs);
bool match_menu_open(); static std::atomic<bool> layouts_wanted; static double layouts_due;
namespace {
void photo_into(menus::Outside& o) {                                    // a line on the list of pages, in the pause menu
    auto top = o.more_on_top; o.more_on_top = [top] { const std::string w = photo_why_not(); std::vector<menus::MoreLine> v = top ? top() : std::vector<menus::MoreLine>{}; v.push_back({ "photo:go", "PHOTO MODE", "", !w.empty(), w.empty() ? menus::tr("The game stands still. Fly anywhere with the camera, change colours and sharpness, and take pictures. In play the key F3 opens it.") : menus::tr(w) }); return v; };
    auto ok = o.more_ok; o.more_ok = [ok](const std::string& id) { if (id != "photo:go") return ok ? ok(id) : std::string(); photo_from_menu(); return std::string(); };
}
void layouts_into(menus::Outside& o) {                                 // in a match: the game's own list, which the button of the radio has opened until now
    auto top = o.more_on_top; o.more_on_top = [top] { std::vector<menus::MoreLine> v = top ? top() : std::vector<menus::MoreLine>{}; if (match_menu_open()) v.push_back({ "layouts:go", "CONTROLLER LAYOUTS", "", false, "The game's own: Default, Invert-Y, Alpha, Grenadier and those you have saved in the main menu." }); return v; };
    auto ok = o.more_ok; o.more_ok = [ok](const std::string& id) { if (id != "layouts:go") return ok ? ok(id) : std::string(); layouts_wanted = true; return std::string(); };
}
void book_start() {
    menus::Outside o; o.key_name = [](int k) { return pc::key_name(k); }; o.key_label = [](const std::string& n) { const int k = input::key_code(n); const std::string s = k ? input::key_name(k) : ""; return s.empty() ? n : s; }; o.pad_label = [](const std::string& n, bool row) {                  // a row is called by what it does in this game, its button by what stands on the player's controller; while the keyboard leads, on the one that is there
        if (row) { pc::Row r; return pc::row("pad_" + n, r) ? r.label : n; } auto set = input::pictures(); if (set == input::KEYBOARD) { set = input::PLAYSTATION; for (auto& d : input::devices()) if (d.kind != input::KEYS) { set = d.pictures; break; } }
        static const std::pair<const char*, input::Input> k[] = { { "Pad bottom", input::CROSS }, { "Pad right", input::CIRCLE }, { "Pad left", input::SQUARE }, { "Pad top", input::TRIANGLE }, { "Pad L1", input::L1 }, { "Pad R1", input::R1 }, { "Pad L2", input::L2 }, { "Pad R2", input::R2 }, { "Pad left stick press", input::L3 }, { "Pad right stick press", input::R3 }, { "Pad select", input::SELECT }, { "Pad start", input::START }, { "Pad d-pad up", input::UP }, { "Pad d-pad down", input::DOWN }, { "Pad d-pad left", input::LEFT }, { "Pad d-pad right", input::RIGHT } };
        for (auto& [p, i] : k) if (n == p) return std::string(input::label(set == input::KEYBOARD ? input::PLAYSTATION : set, i)); return n.rfind("Pad ", 0) ? n : n.substr(4);
    };
    static bool pads; static u32 held; o.capture = [](bool x) { pads = false; held = ~0u; input::capture(x); }; o.capture_pad = [](bool x) { pads = x; input::capture(x); };
    o.captured = [] { int k = input::captured(); if (pads) { if (k && k < input::PAD_CODE && k != VK_ESCAPE) { input::capture(true); return 0; } return k; } if (k >= input::PAD_CODE) { input::capture(true); return 0; } const u32 now = pads_held() & (1u << PAD_CIRCLE | 1u << PAD_START), first = held == ~0u ? 0 : now & ~held; held = now; if (k || !first) return k; pads_let_go(); return menus::CANCELLED; };
    // The mouse turns the view by 0.05 degrees a count at 100 % (game.cpp), whatever the field of view: so a full turn is a length on the table (the tester asked for it, 27 December 2026)
    pc::dress("mouse_pace", [](pc::Row& r) { const double speed = atof(pc::value("mouse_pace").c_str()), dpi = atof(pc::value("mouse_dpi").c_str()); if (!(speed > 0 && dpi >= 100)) return; const double way = 360 / (0.05 * speed / 100) / dpi * 2.54; char cm[32]; snprintf(cm, sizeof cm, "%.1f", way);
        r.help = menus::filled(menus::tr("A full turn takes %1 cm of mouse way at %2 DPI, at any field of view. Zooming: next row."), cm, std::to_string((int)dpi)); });
    // The weapon follows the field of view of the world (wide.cpp): the row names the angles that come out now. Until 27 December 2026 it said 50 at any field of view (the tester)
    pc::dress("fov_weapon", [](pc::Row& r) { const double world = atof(pc::value("fov").c_str()); if (!(world > 0) || std::abs(world - 1) < 0.001) return; auto angle = [&](double k) { return (int)std::lround(2 * std::atan(std::tan(25 * 0.017453292519943295) * std::clamp(k * world, 0.4, 3.0)) * 57.29577951308232); };
        for (auto& x : r.choices) { const double k = atof(x.value.c_str()); if (k > 0) { x.label = std::to_string(angle(k)) + "\u00B0" + (k == 1 ? " " + menus::tr("(follows the field of view)") : ""); if (k == 1) x.tip.clear(); } }
        r.help = menus::tr("How wide your weapon is seen. It follows the field of view by itself: a wider view makes it wider too."); });
    pc::grey("hdr", [] { return hdr::why_not(); });
    for (const char* k : { "extra_levels", "extra_unlocked", "extra_weapons", "extra_invincible", "extra_ammo" }) pc::grey(k, [] { return std::string(tricks::on() || pc::value("extras") == "1" ? "" : "Extras are off."); });
    pc::grey("notify_updates", [] { return std::string(tmx::newer::has_page() ? "" : "This test version has no public page yet, so there is nothing to ask."); });
    for (const char* k : { "hdr_peak", "hdr_scene", "hdr_menus", "hdr_black", "hdr_look" }) pc::grey(k, [] { return std::string(pc::value("hdr") == "0" ? "HDR is off." : ""); });
    o.quit = [] { pc::quit(); }; o.exit_line = "EXIT TO DESKTOP"; o.exit_lost = "Do you want to go back to the desktop? What you did since the last checkpoint is lost.";      // the game has no way to the desktop: a console has none (the person the port is for, 26 December 2026)
    o.restart = [] { pc::restart(); }; o.text_lines = 7; o.capitals = o.several_programs = true; menus::upscale_into(o); menus::trophies_into(o); checkpoints::into(o); menus::gyro_into(o); menus::updates_into(o); map_packs_into(o); own_layout_into(o);
#ifndef _WIN32
    menus::deck_rows();
#endif
    if (program_now().name == "campaign") photo_into(o); else layouts_into(o);         // the reasons for grey rows, the sizes beside the steps, and UPSCALING DOWNLOADS: the maker's licence first, then its files, from its own page
    static menus::Book b(std::move(o)); book = &b;
}
// PC SETTINGS while a match runs. The field radio is no page with scripts, so ours cannot be put into it: it lies over the match, in the window that the photo mode has too. The third button of the radio opens it (match_menu()).
// The match goes on behind it, the game gets nothing meanwhile. It goes away with the match
struct Again { bool was = false; double next = 0; bool go(bool down, double t, bool repeats = false) { if (!down) { was = false; return false; } if (!was) { was = true; next = t + 0.4; return true; } if (repeats && t >= next) { next = t + 0.08; return true; } return false; } };
struct { bool open = false, waits = false; Again up, down, left, right, ok, back, apply, defaults, click; double radio = 0; int over = -1; std::string last; } own_page; int match_rows() { return ui::overlay::panel_has_screen() ? 9 : 11; }
}
bool own_page_open() { return own_page.open; }
namespace {
void own_page_shut() { own_page.open = false; own_page.last.clear(); ui::overlay::panel(nullptr); pads_take(false); if (book) book->let_go(); }
void own_page_draw() {
    const menus::View& v = book->view(); shown.fit(v, match_rows()); ui::overlay::Panel p; p.title = loud(v.title); p.corner = 3; p.wide = 0.86f; p.screen = true; p.more = shown.first + shown.places < (int)v.lines.size(); p.focus = shown.place(v.focus); p.hint = ui::overlay::panel_has_screen() ? loud(v.hint) : v.hint; p.keys = input::pictures() == input::KEYBOARD;
    for (int k = 0; k < shown.places; k++) { const menus::Line& l = v.lines[(size_t)shown.line(k)]; p.lines.push_back({ loud(l.label), loud(l.value), -1, l.chooses, l.fixed }); }
    const auto set = input::pictures(); auto b = [&](input::Input i, int k, const char* what) { p.buttons.push_back({ p.keys ? input::key_name(k) : std::string(input::label(set, i)), ui::overlay::panel_has_screen() ? loud(menus::tr(what)) : std::string(menus::tr(what)) }); }; b(input::CROSS, VK_RETURN, ui::overlay::panel_has_screen() && std::string(menus::tr("Choose")) == "Choose" ? "Select" : "Choose");      /* on the whole page the word of the game */ b(input::CIRCLE, VK_ESCAPE, "Back"); if (v.apply) b(input::TRIANGLE, VK_TAB, "Apply"); if (v.defaults) b(input::SQUARE, VK_BACK, "Default");
    std::string now = p.title + '\1' + p.hint + '\1' + std::to_string(p.focus) + (p.keys ? "k" : ""); for (auto& l : p.lines) now += l.label + '\1' + l.value + (l.grey ? "g" : "") + '\1'; for (auto& x : p.buttons) now += x.first + x.second; if (now != own_page.last) own_page.last = now, ui::overlay::panel(&p);
}
void known(const Ppu& c, u8* m, u64 state, const char* name, Native* f) { static std::unordered_map<std::string, std::pair<u32, u32>> made_; auto& x = made_[name]; if (!x.first) x = { console_text(m, name), native_descriptor(f) }; call(c, m, at.push_text, state, x.first); call(c, m, at.push_function, state, x.second, 0); call(c, m, at.rawset, state, (u64)(s64)-10001); }      // -10001: the globals
void load(Ppu& c, u8* m) {                                            // state, text, size, name
    const u32 a = (u32)c.r[4], n = (u32)c.r[5]; if (n > 64 && !memcmp(m + a, "\x1BLua", 4)) {
        const char* source = (const char*)m + a + 22; static const bool all = getenv("TMX_MENU_WATCH") != nullptr; if (static const char* to = getenv("TMX_MENU_DUMP"); to && *to) if (FILE* f = fopen((std::string(to) + "/" + std::string(source, strnlen(source, 60)) + ".luac").c_str(), "wb")) { fwrite(m + a, 1, n, f); fclose(f); }      /* tests: the game's own scripts, compiled */ if (all) log("menu: a script of %u bytes, %.40s, in state %X, called %.40s", n, source, (u32)c.r[3], c.r[6] ? (const char*)m + (u32)c.r[6] : "");
        for (Script& s : scripts) if (!strncmp(source, s.name, strlen(s.name) + 1)) {
            if (!s.text) { std::string t = s.more; if (const char* d = getenv("TMX_MENU_SCRIPTS"); d && *d) if (FILE* f = fopen((std::string(d) + "/" + s.name + ".lua").c_str(), "rb")) { t.assign(1 << 20, 0); t.resize(fread(t.data(), 1, t.size(), f)); fclose(f); }      /* tests: another text, without a new build */ s.size = (u32)t.size(); s.text = console_text(m, t); } if (s.own_size != n || !s.own) { s.own = library_memory.take(n, 16); s.own_size = n; } memcpy(m + s.own, m + a, n);
            if (!book && pc::started()) book_start(); known(c, m, c.r[3], "tmx_load", script_load); known(c, m, c.r[3], "tmx_page", script_page); c.r[4] = s.text; c.r[5] = s.size; const u64 state = c.r[3]; c.pad0 = 1; load_was(c, m); if (c.r[3]) log("menu: the addition to %s is not right (%d): %.200s", s.name, (int)c.r[3], (const char*)m + (u32)call(c, m, at.to_text, state, (u64)(s64)-1)); return;
        }
    }
    c.pad0 = 1; load_was(c, m);
}
void (*ready_was)();
void ready() { if (ready_was) ready_was(); if (const char* e = getenv("TMX_MENU_PAGES"); e && *e == '0') return; at = program_now().name != "menu" ? kCampaign : extra_runs ? kUpdated : kMenu; Fn*& t = g_code[(at.load - g_code_begin) / 4]; load_was = t; t = load; }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
// Check for updates (standard 3.12): the line on SYSTEM and the notice in the main menu are the kit's. Without a page in game.txt there is neither; which page it is, the person the port is for says before 1.0.0
void updates_step(bool in_match) { static u64 next; const u64 now = micros(); if (now < next) return; next = now + 250000; if (book) menus::updates_tick(!in_match && now - menus_at < 600000); }
void own_page_step(bool runs) {                                       // on the game's thread, in every picture of the program with the menus; runs: a match is there
    auto& o = own_page; const double t = seconds(); const bool radio = match_menu_open(); if (radio) o.radio = t;
    if (!o.open) {
        if (!radio || !runs) { radio_wants = false; return; }
        if (layouts_due) { radio_wants = false; if (t - layouts_due > 3) layouts_due = 0; else if (!pads_busy()) { layouts_due = 0; pads_tap(PAD_CROSS, 0); } return; }      // not while the press that chose the line is still held: the game gets nothing until then
        if (!radio_wants.exchange(false)) return; if (!book) book_start(); if (!book) return;
        o = {}; o.open = o.waits = true; o.radio = t; book->open(true); shown.first = 0; pads_take(true); log("menu: PC settings over the match"); own_page_draw(); return;
    }
    if (!runs || t - o.radio > 1.5) { log("menu: the match is over, its settings page goes"); own_page_shut(); return; }
    input::Hands h; pads_hands(h); const auto& b = h.pad.press; auto key = [&](int c) { return h.key[c] || h.taps[c]; }; if (o.waits) { bool any = false; for (u8 x : b) any |= x != 0; for (bool x : h.key) any |= x; if (any) return; o.waits = false; }
    if (static const bool script = getenv("TMX_POINT") != nullptr; script) {      // tests: the pretended pointer clicks in our page too
        static u32 before = ~0u; float x, y; u32 moves, clicks; RECT r; if (const std::string l = pointer(); sscanf(l.c_str(), "%f %f %u %u", &x, &y, &moves, &clicks) == 4 && gpu::window() && GetClientRect(gpu::window(), &r)) { const float k = menu_scale((float)r.right, (float)r.bottom); h.x = (int)(((float)r.right - 1280 * k) / 2 + (x + 640) * k); h.y = (int)(((float)r.bottom - 720 * k) / 2 + (360 - y) * k); h.dx = 1; if (before != ~0u && clicks != before) h.taps[VK_LBUTTON] = true; before = clicks; }
    }
    menus::Did d = menus::Did::NOTHING; auto press = [&](menus::Press p) { if (d == menus::Did::NOTHING) d = book->press(p); };
    if (!book->capturing()) {
        int part = 0; const int over = ui::overlay::panel_at(h.x, h.y, part); if ((h.dx || h.dy) && over >= 0 && over < shown.places && over != o.over) book->point(shown.line(over)); o.over = over; const bool clicked = o.click.go(key(VK_LBUTTON), t);
        if (o.up.go(b[input::UP] || h.stick[1] < -0.6f || key(VK_UP), t, true)) press(menus::Press::UP); if (o.down.go(b[input::DOWN] || h.stick[1] > 0.6f || key(VK_DOWN), t, true)) press(menus::Press::DOWN);
        if (o.left.go(b[input::LEFT] || h.stick[0] < -0.6f || key(VK_LEFT), t, true)) press(menus::Press::LEFT); if (o.right.go(b[input::RIGHT] || h.stick[0] > 0.6f || key(VK_RIGHT), t, true)) press(menus::Press::RIGHT);
        if (o.ok.go(b[input::CROSS] || key(VK_RETURN), t)) press(menus::Press::OK); if (o.back.go(b[input::CIRCLE] || b[input::START] || key(VK_ESCAPE) || key(VK_RBUTTON), t)) press(menus::Press::BACK); if (o.apply.go(b[input::TRIANGLE] || key(VK_TAB), t)) press(menus::Press::APPLY); if (o.defaults.go(b[input::SQUARE], t)) press(menus::Press::DEFAULTS);
        if (clicked && over >= 0 && over < shown.places) { const int l = shown.line(over); book->point(l); press(part < 0 ? menus::Press::LEFT : book->view().lines[(size_t)l].chooses ? menus::Press::RIGHT : menus::Press::OK); }
    }
    if (layouts_wanted.exchange(false)) { own_page_shut(); layouts_due = t; return; }
    const bool told = book->tick(t); if (d == menus::Did::OPENED || d == menus::Did::WENT_BACK) shown.first = 0; if (d == menus::Did::LEFT || (told && !book->depth())) { own_page_shut(); return; } own_page_draw();
}
}
