// the second game: the look of the game's own menus. Olive metal with rust and cables, a black old screen with a green glow and scan lines, the game's capitals in pale yellow, a grey-green bar on what is chosen.
// The person the port is for, 26 December 2026: "I want it to be completely drowned out from the game's assets, from the game's UI, so it looks similar to the game's UI." So the pictures are the game's, read from the PLAYER'S OWN copy (pictures.cpp); none is in the port.
// Where the copy cannot be read, the same is drawn from the shapes below. How such a file works: launcher/overlay/style.h of the kit, which this one replaces.
#pragma once
#include <rex/ui/overlay/pause_menu_style.h>
#include <rex/ui/overlay/perf_overlay.h>
#include <cstdint>
#include <vector>
#include "parts.h"
#include <overlay/setup_look.h>
#define TMX_LOOK_WINDOW                                               // this file has a shape of its own for the window of the Configuration program
namespace tmx::ui {
inline constexpr uint32_t kGround = 0xFF0C1412, kNote = 0xFF9CE0EC;       // 0xAABBGGRR
inline constexpr int kWindowWidth = 1360, kWindowHeight = 765; inline constexpr float kNoteGap = 13, kNoteSize = 21;      // as wide as the game's pictures; the line that says how things stand, under the title
inline rex::ui::PauseMenuStyle make_window_style(bool pictures) {
    using namespace rex::ui::pause_menu; PauseMenuStyle s; s.uppercase = s.uppercase_help = true; auto& l = s.layout;
    l.margin = 85; l.title_top = 66; l.title_height = 34; l.title_in_panel = true; l.column_width = 330; l.rows_top = 262; l.row_height = 71; l.row_gap = 13; l.row_padding = 26; l.row_align = Align::kCenter; l.panel_gap = 59; l.panel_top = 146; l.panel_width = 4000; l.panel_right = 60; l.panel_padding = 26;
    l.tab_height = 44; l.tab_gap = 2; l.setting_height = 48; l.setting_gap = 3; l.setting_padding = 16; l.help_height = 104; l.footer_height = 46; l.footer_bottom = 26; l.box_width = 720; l.box_padding = 44; l.button_width = 250; l.button_height = 56;
    constexpr Color bright = 0xE9DF9CFF, text = 0xA8A171FF, dim = 0x7F7B55FF, shade = 0x000000C0, on_metal = 0xD8CF96FF, black = 0x050703FF;
    s.title = { 25, 0xCFC688FF, shade, 1, 1 }; s.row = { 22, on_metal, 0x000000E0, 1, 2 }; s.row_focused = { 22, 0x100F05FF, 0xF0E8A860, 0, 1 }; s.row_open = { 22, 0xF4EAA8FF, 0x000000E0, 1, 2, 0x9AA84060, 8 }; s.panel_title = { 25, bright, shade, 1, 1 }; s.help = { 18, text, shade, 1, 1 };
    s.tab = { 16, dim, shade, 1, 1 }; s.tab_open = { 16, bright, shade, 1, 1 }; s.setting = { 19, text, shade, 1, 1 }; s.setting_focused = { 19, bright, shade, 1, 1 }; s.value = { 18, text, shade, 1, 1 }; s.value_focused = { 18, bright, shade, 1, 1 }; s.restart = { 13, 0xB08A3CFF }; s.restart_focused = { 13, 0xE0B050FF };
    s.box_title = { 27, bright, shade, 1, 1 }; s.box_text = { 20, 0xBDB580FF, shade, 1, 1 }; s.button = { 21, on_metal, 0x000000E0, 1, 2 }; s.button_focused = { 21, 0x100F05FF, 0xF0E8A860, 0, 1 }; s.footer = { 18, on_metal, 0x000000E0, 1, 2 };
    const auto rivet = [](Edge x, Edge y) { const auto by = [](Edge e, float u) { e.units += u; return e; }; return Shapes{ Fill({ by(x, -7), by(y, -6), by(x, 8), by(y, 9) }, Flat(0x00000090), 8), Fill({ by(x, -7), by(y, -7), by(x, 7), by(y, 7) }, Down(0xA4A07EFF, 0x34331FFF), 7), Fill({ by(x, -4), by(y, -4), by(x, 4), by(y, 4) }, Down(0x6B6848FF, 0x504E34FF), 4) }; };
    const auto add = [](Shapes& to, const Shapes& more) { to.insert(to.end(), more.begin(), more.end()); };
    // the metal that everything is on
    if (pictures) s.scrim = { Framed(look::METAL, { 60, 0, 1223, 720 }, { 75, 0, 98, 0 }, 0, {}), Cropped(look::METAL, { 214, 0, 532, 720 }, 46, { Near(36), Near(0), Near(452), Far(0) }) };
    else {
        s.scrim = { Fill({}, Down(0x5A5A38FF, 0x3A3B24FF)), Radial({ At(-0.2f), At(-0.3f), At(0.8f), At(0.9f) }, 0x77764C50), Radial({ At(0.5f), At(0.5f), At(1.3f), At(1.4f) }, 0x1A1A0C80), Specks({ { Near(0), Near(0) }, { Far(0), Near(0) }, { Far(0), Far(0) }, { Near(0), Far(0) } }, Flat(0x6A3C1638), 160, 9, 5), Specks({ { Near(0), Near(0) }, { Near(420), Near(0) }, { Near(420), Far(0) }, { Near(0), Far(0) } }, Flat(0x1C1A0A48), 70, 7, 17),
                    Fill({ Near(0), At(0.68f), Far(0), At(0.68f, 3) }, Flat(0x12120AFF)), Fill({ Near(0), At(0.68f, 3), Far(0), At(0.68f, 5) }, Flat(0x8A8860A0)) };
        for (int i = 0; i < 4; i++) add(s.scrim, rivet(i & 1 ? Far(-28) : Near(28), i & 2 ? Far(-28) : Near(28)));
    }
    // a screen in its frame. The hole reaches this far over the part on each side
    const auto screen = [&](float left, float top, float right, float bottom, bool crack) {
        const Area hole{ Near(-left), Near(-top), Far(right), Far(bottom) }; Shapes p{ Glow({ Near(-left - 40), Near(-top - 16), Far(right + 40), Far(bottom + 24) }, Flat(0x000000A0), 22, 8), Fill(hole, Flat(black), 8), Radial({ At(-0.05f, -left), At(-0.1f, -top), At(1.05f, right), At(1.1f, bottom) }, 0x39461470) };
        if (pictures) {
            constexpr float g = 0.72f; if (crack) p.push_back(Pictured(look::CRACK, { 0, 0, 128, 128 }, { Far(right - 150), Far(bottom - 150), Far(right - 6), Far(bottom - 6) }, 0xFFFFFFB0));
            p.push_back(Framed(look::SCREEN, { 178, 14, 1104, 596 }, { 82, 54, 82, 56 }, g, { Near(-left - 64 * g), Near(-top - 35 * g), Far(right + 64 * g), Far(bottom + 37 * g) }));
        } else {
            Shapes frame{ Lines(hole, Flat(0x00000060), 1, 0, 4) }; const auto edge = [&](float out, Colors c, float w, float r) { frame.push_back(Outline({ Near(-left - out), Near(-top - out), Far(right + out), Far(bottom + out) }, c, w, r)); };
            edge(34, Down(0x6A6942FF, 0x47472BFF), 32, 6); edge(34, Down(0xA5A274FF, 0x1E1E10FF), 2, 6); edge(6, Down(0x15150BFF, 0xB0AD78FF), 5, 9); add(p, frame);
        }
        return p; };
    s.settings_panel = s.help_panel = screen(0, 112, 0, 6, true); s.box = screen(0, 0, 0, 0, false); s.box_scrim = { Fill({}, Flat(0x020301B8)) };
    s.title_part = { Fill({ Near(-8), Far(43), Far(8), Far(45) }, Across(0xA8A171A0, 0xA8A17140)) };
    // buttons are plates of metal; the chosen one is the bright one
    const auto plate = [&](bool lit) -> Shapes {
        Shapes p; if (lit) p.push_back(Glow(Inset(3), Flat(0xC8D05038), 20, 8));
        if (pictures) { p.push_back(lit ? Framed(look::BUTTON_LIT, { 1, 1, 287, 53 }, { 24, 14, 24, 14 }, 1.2f, {}) : Framed(look::BUTTON, { 2, 1, 296, 63 }, { 30, 18, 30, 18 }, 1.05f, {})); if (lit) p.push_back(Fill(Inset(6), Down(0xF0E89C58, 0xF0E89C20), 14)); return p; }
        p.push_back(Fill({}, Flat(0x0E0E07FF), 5)); p.push_back(Fill(Inset(3), lit ? Down(0xB4AE66FF, 0x7D7840FF) : Down(0x66643CFF, 0x403F25FF), 4)); p.push_back(Outline(Inset(3), lit ? Down(0xE6E0A0FF, 0x55512AFF) : Down(0x8F8C5EFF, 0x24230FFF), 1.5f, 4)); p.push_back(Specks({ { Near(8), Near(8) }, { Far(-8), Near(8) }, { Far(-8), Far(-8) }, { Near(8), Far(-8) } }, Flat(0x5A2E1050), 14, 6, lit ? 3 : 8)); return p; };
    s.row_part = s.button_part = plate(false); s.row_focused_part = s.button_focused_part = plate(true); s.row_open_part = plate(false); s.row_open_part.insert(s.row_open_part.begin(), Glow(Inset(3), Flat(0xC8D05028), 14, 8));
    // rows on the screen: a thin line under each, the bar of the game on the chosen one
    const Shapes bar{ Fill({ Near(0), Near(0), At(0.7f), Far(0) }, Across(0x5D6340D8, 0x767C58C8)), Fill({ At(0.7f), Near(0), Far(0), Far(0) }, Across(0x767C58C8, 0x767C5830)) };
    s.setting_part = { Fill({ Near(0), Far(0), Far(0), Far(1) }, Flat(0xA8A17138)) }; s.setting_focused_part = bar; s.tabs_part = { Fill({ Near(0), Far(6), Far(0), Far(7) }, Flat(0xA8A17150)) }; s.tab_open_part = { Fill({ Near(0), Near(2), At(0.5f), Far(0) }, Across(0x767C5828, 0x767C58C8)), Fill({ At(0.5f), Near(2), Far(0), Far(0) }, Across(0x767C58C8, 0x767C5828)) };
    s.settings_help = { Fill({ Near(0), Near(0), Far(0), Near(1) }, Flat(0xA8A17160)) };
    s.arrow = 0xA8A171A0; s.arrow_focused = bright; s.track = 0xA8A17128; s.track_focused = 0xE9DF9C30; s.mark = 0xA8A17190; s.mark_focused = bright; s.scroll_track = 0x20241080; s.scroll_thumb = 0xA8A171C0;
    s.key_fill = 0x24251AFF; s.key_edge = 0xA8A171FF; s.key_text = bright; s.pad_fill = 0x14150EFF; s.pad_edge = 0xA8A17160; s.pad_text = bright; return s;
}
// The small window over the running picture (overlay/panel.cpp, the photo mode): the same screen in its frame
#define LOOK_PANEL 1
struct PanelInk { uint32_t title, line, tab, tab_open, tab_line, text, focused, grey, arrow, track, bar, bar_focused, knob, thumb, hint, note; };
inline constexpr PanelInk panel_ink() { return { 0xE9DF9CFF, 0xA8A171C0, 0x8F8B62FF, 0xE9DF9CFF, 0xA8A17150, 0xB9B27EFF, 0xF4EAA8FF, 0x6C6948FF, 0xA8A171B0, 0xA8A17138, 0x9A9560FF, 0xE9DF9CFF, 0xF4EAA8FF, 0xA8A171FF, 0xA8A171FF, 0xA8A171FF }; }
// The setup window: one of the game's old screens in its metal, plates of metal as buttons. width, height: of the window in units; the metal is cut to its shape, never squeezed
#define TMX_LOOK_SETUP
inline SetupLook make_setup_look(bool pictures, float width, float height) {
    using namespace rex::ui::pause_menu; SetupLook k; const rex::ui::PauseMenuStyle s = make_window_style(pictures); constexpr float left = 60, wide = 1163, high = 720;
    if (pictures) { const float shape = width / height; float w = wide, h = high; if (shape < wide / high) w = high * shape; else h = wide / shape; k.ground = { Pictured(look::METAL, { left, (high - h) * 0.4f, left + w, (high - h) * 0.4f + h }, {}), Fill({}, Down(0x00000028, 0x00000058)) }; } else k.ground = s.scrim;
    k.width = 740; k.margin = 72; k.above = 42; k.below = 42; k.reach = 14; k.font_size = 1.0f; k.capitals = true;
    k.screen = s.box; const float tall = height - 2 * k.reach, grain = tall < 60 ? tall / 58 : 1.05f; k.button = s.button_part; k.button_lit = s.button_focused_part;      // plates for small buttons: the frame of the picture gets thinner with them
    if (pictures) { k.button = { Framed(look::BUTTON, { 2, 1, 296, 63 }, { 30, 18, 30, 18 }, grain, {}) }; k.button_lit = { Glow(Inset(2), Flat(0xC8D05030), 12, 4), Framed(look::BUTTON_LIT, { 1, 1, 287, 53 }, { 24, 14, 24, 14 }, grain * 1.1f, {}), Fill(Inset(3), Down(0xF0E89C58, 0xF0E89C20), 6) }; }
     k.shine = { Fill(Inset(4), Down(0xFFF8C038, 0xFFF8C010), 4) }; k.pressed = { Fill(Inset(1), Flat(0x05070388), 4) };
    k.track = { Fill({}, Flat(0x20241CFF), 2), Outline({}, Down(0x15150BFF, 0x8F8C5E90), 1, 2) }; k.bar = { Fill(Inset(2), Down(0xC8C274FF, 0x7D7840FF), 1), Fill({ Near(2), Near(2), Far(-2), At(0.45f) }, Flat(0xFFF8C030), 1) };
    k.text = 0xE4DA98; k.text2 = 0xA8A171; k.off = 0x6C694A; k.head = 0xEFE5A6; k.head2 = 0xD8CF96; k.link = 0xE9DF9C; k.line = 0x3A3D26; k.on_button = 0xD8CF96; k.on_main = 0x100F05; k.success = 0xA8C64A; k.caution = 0xE0A53C; k.error = 0xE8693A; return k;
}
// PC SETTINGS over a running match (overlay/panel.cpp, Panel::screen): the same page as in the campaign, where the game draws it itself. All places on the game's grid of 1280x720, measured in its own pages (a tester, 28 December 2026: "still isn't identical to how it is implemented in campaign")
#define LOOK_SCREEN
struct ScreenLook { rex::ui::pause_menu::Shapes page; uint32_t beside, ink_title, ink_line, ink_text, ink_focused, ink_grey, ink_button, bar; int rows; float left, right, title, line, first, step, bar_left, bar_right, bar_high, hint, hint_step, hint_tight, tight_step, button_left, button_step, buttons, title_high, row_high, hint_high, button_high; };
inline ScreenLook screen_look() {
    using namespace rex::ui::pause_menu; const Area all{ Near(0), Near(0), Far(0), Far(0) }; const Piece whole{ 0, 0, 1280, 720 }; ScreenLook k{};
    const Area hole{ Near(236), Near(44), Near(1045), Near(565) }; k.page = { Pictured(look::METAL, whole, all), Fill(hole, Flat(0x030402FF), 14), Radial({ Near(300), Near(120), Near(980), Near(500) }, 0x2E361690), Pictured(look::GLASS, whole, all), Pictured(look::SCREEN, whole, all), Pictured(look::CRACK, { 0, 0, 128, 128 }, { Near(862), Near(382), Near(1040), Near(560) }, 0xFFFFFFB0) };
    k.beside = 0x050604FF; k.ink_title = 0xA8A171FF; k.ink_line = 0x6B6846FF; k.ink_text = 0x9A9463FF; k.ink_focused = 0xE4DA98FF; k.ink_grey = 0x4A4932FF; k.ink_button = 0xC8BF82FF; k.bar = 0x5D634090;
    k.rows = 9; k.left = 270; k.right = 1009; k.title = 80; k.line = 103; k.first = 137; k.step = 39; k.bar_left = 260; k.bar_right = 1019; k.bar_high = 36; k.hint = 491; k.hint_step = 30; k.hint_tight = 479; k.tight_step = 25; k.button_left = 252; k.button_step = 291; k.buttons = 605; k.title_high = 14.4f; k.row_high = 14.6f; k.hint_high = 14.6f; k.button_high = 15.6f; return k;
}
inline rex::ui::PauseMenuStyle make_pause_style() { return make_window_style(false); }      // over the game, where the pictures are not asked for
#define TMX_LOOK_COUNTER
struct Counter { float right, base, size; uint32_t colour, shadow; };  // the counter of pictures, above the round map: as a mod for the console shows it on the console (measured in a picture of the tester, 26 December 2026)
inline Counter counter_look() { return { 0.931f, 0.0574f, 20.5f, 0xE0A53C, 0x140E04 }; }
inline rex::ui::perf_overlay::Theme make_perf_theme() {
    rex::ui::perf_overlay::Theme t; t.box = 0x080A05D8; t.border = 0x7F7B55FF; t.text = 0xE9DF9CFF; t.label = 0xA8A171FF; t.graph_line = 0xC8D060FF; t.graph_fill = 0x7A862C50; t.graph_target = 0xE9DF9C50; t.graph_spike = 0xE0602CFF; t.text_size = 22; t.small_text_size = 16; t.border_width = 1.5f; t.uppercase = true; t.corner = 4; return t;
}
}
