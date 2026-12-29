// The mouse pointer of the second game: an arrow cut from the olive metal of the game's menus, with its pale worn edge, a rivet and some rust; pressed it is lit like the chosen button. Drawn from code, nothing of the game is in it
#pragma once
#include <rex/ui/menu_cursor.h>
namespace tmx::ui {
inline rex::ui::MenuCursorStyle make_menu_cursor() {
    using Layer = rex::ui::MenuCursorLayer; using Points = std::vector<std::array<float, 2>>;
    const Points arrow = { { 0, 0 }, { 0, 0.84f }, { 0.06f, 0.84f }, { 0.22f, 0.68f }, { 0.36f, 1.0f }, { 0.52f, 0.93f }, { 0.385f, 0.62f }, { 0.60f, 0.60f }, { 0.60f, 0.555f } };
    const Points inner = { { 0.075f, 0.185f }, { 0.075f, 0.70f }, { 0.245f, 0.535f }, { 0.41f, 0.515f } }, light = { { 0.075f, 0.185f }, { 0.075f, 0.70f }, { 0.115f, 0.66f }, { 0.115f, 0.235f } };
    const Points tail = { { 0.285f, 0.665f }, { 0.325f, 0.65f }, { 0.435f, 0.895f }, { 0.39f, 0.915f } }, rust = { { 0.085f, 0.60f }, { 0.13f, 0.575f }, { 0.15f, 0.60f }, { 0.10f, 0.67f }, { 0.085f, 0.665f } }, scratch = { { 0.17f, 0.34f }, { 0.31f, 0.475f }, { 0.295f, 0.485f }, { 0.165f, 0.36f } }; Points rivet; for (int i = 0; i < 12; i++) { static const float c[12] = { 1, .866f, .5f, 0, -.5f, -.866f, -1, -.866f, -.5f, 0, .5f, .866f }; rivet.push_back({ 0.165f + 0.026f * c[i], 0.50f + 0.028f * c[(i + 9) % 12] }); }
    using C = rex::ui::MenuCursorColor; const auto make = [&](C edge, C edge_low, C top, C low, C shine, C glow, float wide) {
        return std::vector<Layer>{ { arrow, 0.05f, wide, 0.012f, 0.018f, glow, glow }, { arrow, 0.042f, 0, 0, 0, { 8, 9, 4, 255 }, { 8, 9, 4, 255 } }, { arrow, 0.004f, 0, 0, 0, edge, edge_low }, { inner, 0.032f, 0, 0, 0, { 30, 30, 14, 255 }, { 38, 37, 20, 255 } }, { inner, 0.014f, 0, 0, 0, top, low }, { tail, 0.026f, 0, 0, 0, { 30, 30, 14, 255 }, { 38, 37, 20, 255 } }, { tail, 0.010f, 0, 0, 0, top, low }, { light, 0, 0, 0, 0, shine, { shine.r, shine.g, shine.b, 90 } },
                                   { scratch, 0.002f, 0, 0, 0, { 40, 38, 18, 190 }, { 40, 38, 18, 190 } }, { rust, 0, 0.02f, 0, 0, { 132, 70, 28, 200 }, { 102, 48, 20, 200 } }, { rivet, 0.012f, 0, 0, 0, { 28, 27, 12, 255 }, { 28, 27, 12, 255 } }, { rivet, 0, 0, 0, 0, { 226, 218, 160, 255 }, { 120, 114, 70, 255 } } }; };
    rex::ui::MenuCursorStyle s; s.normal = make({ 236, 226, 160, 255 }, { 150, 144, 92, 255 }, { 128, 124, 72, 255 }, { 84, 82, 46, 255 }, { 176, 170, 112, 200 }, { 0, 0, 0, 170 }, 0.09f);
    s.pressed = make({ 255, 248, 196, 255 }, { 222, 212, 132, 255 }, { 206, 198, 118, 255 }, { 158, 150, 82, 255 }, { 244, 236, 170, 230 }, { 190, 206, 74, 150 }, 0.12f); return s;
}
}
