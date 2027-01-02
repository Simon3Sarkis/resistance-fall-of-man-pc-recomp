// The buttons that the game's texts and menus show: "X SELECT", "Press R1 to fire". They are letters of the game's font, all on one picture (built/fonts, 512 x 256), so this picture is exchanged on its way to the graphics card (gpu::stand_in), four times as sharp as the game's:
// the keys and the mouse as they are set now, or the signs of the controller that was used last. With a PlayStation controller the game keeps its own. Nothing in the game's memory is touched; what is not a button (badges of the multiplayer part) is the player's own picture, enlarged.
#include "game.h"
#include "gpu.h"
#include "input.h"
#include "rt.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <memory>
#include <string>
#include <thread>
#include <vector>
namespace tmx::rt {
namespace {
constexpr int W = 512, H = 256, K = 4;                                // the game's picture; ours has K times as many pixels each way
using input::Input;
enum Sign { S_CIRCLE, S_SQUARE, S_CROSS, S_TRIANGLE, S_SELECT, S_START, S_L1, S_L2, S_L3, S_LEFT_STICK, S_R1, S_R2, S_R3, S_RIGHT_STICK, S_UP, S_DOWN, S_LEFT, S_RIGHT, SIGNS };
struct Place { int x, y, w, h; }; struct Sheet { u64 content; Place at[SIGNS]; };
constexpr Sheet kSheets[2] = {                                        // content: of the first level, content_of()
    { 0x2FD9E3459EF93F10ull, { { 379, 15, 40, 40 }, { 423, 15, 40, 40 }, { 467, 15, 40, 40 }, { 4, 83, 40, 40 }, { 402, 138, 54, 40 }, { 289, 138, 52, 40 }, { 129, 193, 70, 40 }, { 203, 193, 70, 40 }, { 4, 16, 44, 40 }, { 95, 138, 44, 40 }, { 277, 193, 70, 40 }, { 351, 193, 70, 40 }, { 52, 16, 44, 40 }, { 143, 138, 44, 40 }, { 48, 83, 40, 40 }, { 92, 83, 40, 40 }, { 136, 83, 40, 40 }, { 180, 83, 40, 40 } } },
    { 0x5210D8C84E32A544ull, { { 379, 10, 40, 40 }, { 423, 10, 40, 40 }, { 467, 10, 40, 40 }, { 4, 78, 40, 40 }, { 402, 128, 54, 40 }, { 289, 128, 52, 40 }, { 129, 178, 70, 40 }, { 203, 178, 70, 40 }, { 4, 16, 44, 40 }, { 95, 128, 44, 40 }, { 277, 178, 70, 40 }, { 351, 178, 70, 40 }, { 52, 16, 44, 40 }, { 143, 128, 44, 40 }, { 48, 78, 40, 40 }, { 92, 78, 40, 40 }, { 136, 78, 40, 40 }, { 180, 78, 40, 40 } } } };
// In a match the buttons between the words are no letters but small pictures of their own (built/gui/ps3gui, 64 wide): "Press TRIANGLE: Respawn At Blue" kept the console's signs (issue 23). They are drawn as a third sheet, a field of 64 x 64 for each, and cut apart
struct Icon { u64 content; int high, sign; }; constexpr int SIDE = 64, ICONS = 17; constexpr Icon kIcons[ICONS] = { { 0xFBE1CE36AF99DE85ull, 64, S_CIRCLE }, { 0xF79831FB59ED2FC2ull, 64, S_CROSS }, { 0xA468AA5E74EBEA90ull, 64, S_SQUARE }, { 0xEB8B8DD018D7A51Eull, 64, S_TRIANGLE }, { 0x9A2CB31BA93B156Dull, 64, S_UP }, { 0xDB4BC142B429D85Dull, 64, S_DOWN }, { 0x0D108094B027D2FAull, 64, S_LEFT }, { 0xA08C1C6AA392B291ull, 64, S_RIGHT },
    { 0x721B5C09868C4AF2ull, 37, S_L1 }, { 0x7A8DEEB370C8535Bull, 37, S_L2 }, { 0x5C35588BA707675Cull, 37, S_R1 }, { 0x0D3F1EA78822265Cull, 37, S_R2 }, { 0xCBC5E41123740873ull, 47, S_SELECT }, { 0x7A423063462C3CC9ull, 49, S_START }, { 0xFC42AC508B27AE79ull, 59, S_LEFT_STICK }, { 0xAB93C3562CB75D49ull, 59, S_RIGHT_STICK }, { 0xC384F4BF05D8F0BBull, 59, S_R3 } };
constexpr Place icon_at(int i) { return { i % 8 * SIDE + 1, i / 8 * SIDE + 1, SIDE - 2, kIcons[i].high - 2 }; }
constexpr Input kButton[SIGNS] = { input::CIRCLE, input::SQUARE, input::CROSS, input::TRIANGLE, input::SELECT, input::START, input::L1, input::L2, input::L3, input::INPUTS, input::R1, input::R2, input::R3, input::INPUTS, input::UP, input::DOWN, input::LEFT, input::RIGHT };
u64 content_of(const u8* b, size_t n = (size_t)W * H) { u64 h = 0xCBF29CE484222325ull; for (size_t i = 0; i < n; i += 8) { u64 v; memcpy(&v, b + i, 8); h = (h ^ v) * 0x100000001B3ull; } return h; }
// ---- what is to be shown
constexpr std::array<int, SIGNS> kInPlace = [] { std::array<int, SIGNS> a{}; for (int i = 0; i < SIGNS; i++) a[(size_t)i] = i; return a; }();
int sign_of(Input b) { for (int i = 0; i < SIGNS; i++) if (kButton[i] == b && b != input::INPUTS) return i; return -1; }
struct Look { input::Pictures set = input::PLAYSTATION; std::array<int, SIGNS> key{}; std::array<int, 4> left{}, right{}; std::array<std::string, SIGNS> name; std::array<int, SIGNS> at = kInPlace;      // at: whose sign stands there, when the player has given a job to another button (SIGNS + n: a button the game has no sign for)
    bool moved() const { return at != kInPlace; } bool operator==(const Look&) const = default; };
Look look_of(input::Pictures set, u32 port = 0) {
    Look l; l.set = set; if (l.set != input::KEYBOARD) { const bool menu = game.where && game.where(port) == input::IN_MENU, drives = input::seat_of(port) == input::DRIVES;      // there the buttons keep their standard jobs (kit, menu_buttons)
        for (int i = 0; i < SIGNS; i++) if (kButton[i] != input::INPUTS) { const int k = sign_of(input::stands_on(kButton[i], menu || drives)), c = input::pad_code(kButton[i], menu || drives) - input::PAD_CODE; l.at[(size_t)i] = k >= 0 ? k : c >= 0 && c < 32 ? SIGNS + c : i; } } if (l.set == input::PLAYSTATION) return l;
    if (l.set != input::KEYBOARD) { for (int i = 0; i < SIGNS; i++) if (kButton[i] != input::INPUTS && l.at[(size_t)i] < SIGNS) l.name[(size_t)i] = input::label(l.set, kButton[l.at[(size_t)i]]); return l; }
    for (int i = 0; i < SIGNS; i++) if (kButton[i] != input::INPUTS) l.key[(size_t)i] = input::prompt_key(kButton[i]);
    const Input a[4] = { input::LY_MINUS, input::LX_MINUS, input::LY_PLUS, input::LX_PLUS }; for (size_t i = 0; i < 4; i++) l.left[i] = input::prompt_key(a[i]); return l;
}
// In split screen everybody sees the signs of their own device (the lead, 27 December 2026). A sign is a rectangle of its own, in points of 1280 x 720, so its first corner says in whose part of the picture it stands: two players have the left and the right half, three and four the quarters
std::atomic<u32> players{ 1 };
std::vector<Look> looks_now() { const u32 n = players; if (n < 2) return { look_of(input::pictures()) }; std::vector<Look> v; for (u32 p = 0; p < n; p++) v.push_back(look_of(input::pictures(p), p)); return v; }
u32 whose(const gpu::State& st, const gpu::TextureInfo& i) {
    if (!(i.width == W && i.height == H && i.chip_format == 0x88) && !(i.width == SIDE && i.chip_format == 0x87)) return 0; const u32 n = players, at = st(0x1680); if ((st(0x1740) & 0xFF) != 0x22 || !st.memory) return 0; u32 v[2]; if (!st.memory->read(at >> 31 ? gpu::MAIN : gpu::LOCAL, (at & 0x7FFFFFFF) + st(0x1738), v, 8)) return 0;
    const float x = std::bit_cast<float>(_byteswap_ulong(v[0])), y = std::bit_cast<float>(_byteswap_ulong(v[1])); const u32 k = (x >= 640) + (n > 2 && y >= 360 ? 2 : 0); return k < n ? k : 0;
}
// ---- drawing, in pixels of the large picture. Colours not multiplied by alpha, red lowest
struct Paper {
    std::vector<u32> px; Paper() : px((size_t)W * K * H * K) {}
    void put(int x, int y, u32 colour, float a) {                     // colour 0xRRGGBB over what is there
        if (x < 0 || y < 0 || x >= W * K || y >= H * K || a <= 0) return; u32& d = px[(size_t)y * W * K + x]; const float da = (float)(d >> 24) / 255, o = a + da * (1 - a); u32 v = (u32)lroundf(o * 255) << 24; for (int i = 0; i < 3; i++) { const float s = (float)(colour >> (16 - 8 * i) & 255), e = (float)(d >> 8 * i & 255); v |= (u32)lroundf(std::clamp((s * a + e * da * (1 - a)) / std::max(o, 1e-4f), 0.0f, 255.0f)) << 8 * i; } d = v;
    }
    template <class F> void field(float x0, float y0, float x1, float y1, u32 colour, F distance) { for (int y = (int)y0 - 1; y <= (int)y1 + 1; y++) for (int x = (int)x0 - 1; x <= (int)x1 + 1; x++) put(x, y, colour, std::clamp(0.5f - distance((float)x + 0.5f, (float)y + 0.5f), 0.0f, 1.0f)); }
    static float box(float x, float y, float x0, float y0, float x1, float y1, float r) { const float dx = std::abs(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, dy = std::abs(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r; return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - r; }
    static float line(float x, float y, float ax, float ay, float bx, float by) { const float ux = bx - ax, uy = by - ay, t = std::clamp(((x - ax) * ux + (y - ay) * uy) / std::max(ux * ux + uy * uy, 1e-4f), 0.0f, 1.0f); return std::hypot(x - ax - t * ux, y - ay - t * uy); }
    void round(float x0, float y0, float x1, float y1, float r, u32 colour) { field(x0, y0, x1, y1, colour, [=](float x, float y) { return box(x, y, x0, y0, x1, y1, r); }); }
    void ring(float x0, float y0, float x1, float y1, float r, float wide, u32 colour) { field(x0, y0, x1, y1, colour, [=](float x, float y) { return std::abs(box(x, y, x0, y0, x1, y1, r) + wide / 2) - wide / 2; }); }
    void stroke(float ax, float ay, float bx, float by, float wide, u32 colour) { field(std::min(ax, bx) - wide, std::min(ay, by) - wide, std::max(ax, bx) + wide, std::max(ay, by) + wide, colour, [=](float x, float y) { return line(x, y, ax, ay, bx, by) - wide / 2; }); }
    void head(float x, float y, float dx, float dy, float size, u32 colour) {      // the point of an arrow, at x, y, looking to dx, dy
        const float bx = x - dx * size, by = y - dy * size, px_ = -dy * size * 0.72f, py_ = dx * size * 0.72f; const float ax[3] = { x, bx + px_, bx - px_ }, ay[3] = { y, by + py_, by - py_ };
        field(x - size * 1.5f, y - size * 1.5f, x + size * 1.5f, y + size * 1.5f, colour, [&](float a, float b) { float d = -1e9f; for (int i = 0; i < 3; i++) { const int j = (i + 1) % 3; const float ex = ax[j] - ax[i], ey = ay[j] - ay[i], l = std::hypot(ex, ey); d = std::max(d, ((a - ax[i]) * ey - (b - ay[i]) * ex) / l * (((ax[1] - ax[0]) * (ay[2] - ay[0]) - (ay[1] - ay[0]) * (ax[2] - ax[0])) > 0 ? 1.0f : -1.0f)); } return d; });
    }
    void text(const std::wstring& t, float x, float y, float wide, float high, u32 colour) {       // in the middle of x, y, its capitals `high` at most and no wider than `wide`
        static thread_local HDC dc = CreateCompatibleDC(nullptr); static const std::wstring face = [] { HFONT f = CreateFontW(-40, 0, 0, 0, 700, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, L"Game Menu"); HGDIOBJ o = SelectObject(dc, f); wchar_t n[64] = {}; GetTextFaceW(dc, 64, n); SelectObject(dc, o); DeleteObject(f); return std::wstring(wcscmp(n, L"Game Menu") ? L"Segoe UI" : n); }();
        const float capital = face == L"Game Menu" ? 0.727f : 0.7f; float size = high / capital; SIZE s{}; HFONT f = nullptr; HGDIOBJ o = nullptr; int narrow = 0; for (int k = 0; k < 2; k++) { if (f) { SelectObject(dc, o); DeleteObject(f); } f = CreateFontW(-(int)lroundf(size), narrow, 0, 0, 700, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, face.c_str()); o = SelectObject(dc, f); GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &s); if ((float)s.cx <= wide || k) break; TEXTMETRICW n; GetTextMetricsW(dc, &n); const float fit = wide / (float)s.cx * 0.98f, slim = std::max(fit, 0.68f); size *= fit / slim; narrow = std::max(1, (int)((float)n.tmAveCharWidth * slim * fit / slim)); }      // too long: narrower letters first, then smaller ones
        TEXTMETRICW m; GetTextMetricsW(dc, &m); const int w = s.cx + 8, h = m.tmHeight + 8; BITMAPINFO i{}; i.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }; void* bits = nullptr; HBITMAP b = CreateDIBSection(dc, &i, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (b) { HGDIOBJ ob = SelectObject(dc, b); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, 0xFFFFFF); TextOutW(dc, 4, 4, t.c_str(), (int)t.size()); GdiFlush(); const u32* q = (const u32*)bits; int top = h, low = 0, from = w, to = 0; for (int v = 0; v < h; v++) for (int u = 0; u < w; u++) if ((q[v * w + u] >> 8 & 255) > 100) { top = std::min(top, v); low = std::max(low, v); from = std::min(from, u); to = std::max(to, u); }
            if (low >= top) { const int ox = (int)lroundf(x - (float)(from + to + 1) / 2), oy = (int)lroundf(y - (float)(top + low + 1) / 2); for (int v = 0; v < h; v++) for (int u = 0; u < w; u++) put(ox + u, oy + v, colour, (float)(q[v * w + u] >> 8 & 255) / 255); } SelectObject(dc, ob); DeleteObject(b); }
        SelectObject(dc, o); DeleteObject(f);
    }
};
constexpr u32 kInk = 0xF6F4EC, kDark = 0x0E0E0C, kEdge = 0x77766C, kLit = 0xF0D86A;
std::wstring short_name(int key) {                                    // what stands on the key
    switch (key) {
    case VK_ESCAPE: return L"ESC"; case VK_SPACE: return L"SPACE"; case VK_TAB: return L"TAB"; case VK_LCONTROL: case VK_RCONTROL: case VK_CONTROL: return L"CTRL"; case VK_LSHIFT: case VK_RSHIFT: case VK_SHIFT: return L"SHIFT"; case VK_LMENU: case VK_RMENU: case VK_MENU: return L"ALT"; case VK_CAPITAL: return L"CAPS";
    case VK_DELETE: return L"DEL"; case VK_INSERT: return L"INS"; case VK_PRIOR: return L"PG UP"; case VK_NEXT: return L"PG DN"; case VK_HOME: return L"HOME"; case VK_END: return L"END"; case VK_XBUTTON1: return L"M4"; case VK_XBUTTON2: return L"M5"; }
    const std::string n = input::key_name(key); std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, n.data(), (int)n.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, n.data(), (int)n.size(), w.data(), (int)w.size()); if (w.rfind(L"Numpad ", 0) == 0) w = L"N" + w.substr(7); CharUpperBuffW(w.data(), (DWORD)w.size()); return w;
}
void mouse(Paper& p, float x, float y, float high, int key, bool moves) {      // a mouse from above; the button that is meant is lit
    const float w = high * 0.66f, x0 = x - w / 2, x1 = x + w / 2, y0 = y - high / 2, y1 = y + high / 2, r = w * 0.48f, t = high * 0.055f, split = y0 + high * 0.42f; p.round(x0, y0, x1, y1, r, kDark);
    if (key == VK_LBUTTON || key == VK_RBUTTON) p.field(x0, y0, x1, split, kLit, [=](float a, float b) { return std::max({ Paper::box(a, b, x0 + t, y0 + t, x1 - t, y1 - t, r - t), b - split, key == VK_LBUTTON ? a - x : x - a }); });
    p.ring(x0, y0, x1, y1, r, t, kInk); p.stroke(x0 + t / 2, split, x1 - t / 2, split, t, kInk); p.stroke(x, y0, x, split, t, kInk);
    if (key == VK_MBUTTON || key == input::WHEEL_UP || key == input::WHEEL_DOWN) { p.round(x - w * 0.15f, y0 + high * 0.1f, x + w * 0.15f, y0 + high * 0.36f, w * 0.14f, kLit); if (key != VK_MBUTTON) p.head(x, key == input::WHEEL_UP ? split + high * 0.1f : y1 - high * 0.1f, 0, key == input::WHEEL_UP ? -1.0f : 1.0f, high * 0.24f, kLit); }
    if (moves) for (int i = 0; i < 4; i++) { const float dx = i == 0 ? -1.0f : i == 1 ? 1.0f : 0.0f, dy = i == 2 ? -1.0f : i == 3 ? 1.0f : 0.0f; p.head(x + dx * high * 0.72f, y + dy * high * 0.72f, dx, dy, high * 0.17f, kInk); }
}
void cap(Paper& p, float x, float y, float w, float h, int key) {     // a key, or what stands for it
    if (key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON || key == input::WHEEL_UP || key == input::WHEEL_DOWN) return mouse(p, x, y, h, key, false);
    const float x0 = x - w / 2, x1 = x + w / 2, y0 = y - h / 2, y1 = y + h / 2, r = h * 0.17f, t = h * 0.045f; p.round(x0, y0, x1, y1, r, kDark); p.ring(x0, y0, x1, y1, r, t, kEdge); p.stroke(x0 + r, y0 + t / 2, x1 - r, y0 + t / 2, t, 0xB9B7A8);
    const float s = h * 0.27f; const auto arrow = [&](float dx, float dy) { p.stroke(x - dx * s, y - dy * s, x + dx * s * 0.5f, y + dy * s * 0.5f, h * 0.09f, kInk); p.head(x + dx * s * 1.15f, y + dy * s * 1.15f, dx, dy, h * 0.27f, kInk); };
    if (key == VK_UP) return arrow(0, -1); if (key == VK_DOWN) return arrow(0, 1); if (key == VK_LEFT) return arrow(-1, 0); if (key == VK_RIGHT) return arrow(1, 0);
    if (key == VK_RETURN) { const float a = y + h * 0.1f; p.stroke(x + w * 0.24f, y - h * 0.2f, x + w * 0.24f, a, h * 0.09f, kInk); p.stroke(x + w * 0.24f, a, x - w * 0.1f, a, h * 0.09f, kInk); p.head(x - w * 0.3f, a, -1, 0, h * 0.26f, kInk); return; }
    if (key == VK_BACK) return arrow(-1, 0); const std::wstring n = short_name(key); p.text(n, x, y, w - h * 0.17f, n.size() < 2 ? h * 0.54f : h * 0.47f, kInk);
}
void disc(Paper& p, float x, float y, float d) { p.round(x - d / 2, y - d / 2, x + d / 2, y + d / 2, d / 2, kDark); }
void other_sign(Paper& p, int code, const Place& at) {                 // what only newer controllers have
    const float x = ((float)at.x + (float)at.w / 2) * K, y = ((float)at.y + (float)at.h / 2) * K, w = (float)at.w * K, h = (float)std::min(at.h, 34) * K - 2;
    static const std::pair<int, const wchar_t*> k[] = { { 5, L"HOME" }, { 15, L"SHARE" }, { 16, L"P1" }, { 17, L"P2" }, { 18, L"P3" }, { 19, L"P4" }, { 20, L"TOUCH" } }; std::wstring t = L"?"; for (auto& [c, n] : k) if (c == code) t = n;
    p.round(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, kDark); p.ring(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, h * 0.04f, kEdge); p.text(t, x, y, w * 0.86f, h * 0.54f, kInk);
}
void sign(Paper& p, int i, const Place& at, const Look& l) {
    if (l.set != input::KEYBOARD && l.at[(size_t)i] >= SIGNS) return other_sign(p, l.at[(size_t)i] - SIGNS, at);
    const float x = ((float)at.x + (float)at.w / 2) * K, y = ((float)at.y + (float)at.h / 2) * K, w = (float)at.w * K, h = (float)at.h * K - 2; const size_t n = (size_t)i;
    if (l.set == input::KEYBOARD) {
        if (i == S_LEFT_STICK) { const float s = h * 0.47f; const float dx[4] = { 0, -s * 1.02f, 0, s * 1.02f }, dy[4] = { -s * 0.52f, s * 0.52f, s * 0.52f, s * 0.52f }; const float q = std::min(s, w / 3.12f); for (size_t k = 0; k < 4; k++) cap(p, x + dx[k] * q / s, y + dy[k], q, s * 0.98f, l.left[k]); return; }
        if (i == S_RIGHT_STICK) return mouse(p, x, y, h * 0.62f, 0, true);
        const std::wstring t = short_name(l.key[n]); const bool one = t.size() < 2 || l.key[n] == VK_RETURN || (l.key[n] >= VK_LEFT && l.key[n] <= VK_DOWN); return cap(p, x, y, one ? std::min(w, h) : std::min(w, h * (0.62f + 0.3f * (float)t.size())), h, l.key[n]);
    }
    const std::string& name = l.name[n]; i = l.at[n]; std::wstring t(name.begin(), name.end());
    if (i >= S_UP) { disc(p, x, y, h); return p.head(x + (i == S_LEFT ? -h : i == S_RIGHT ? h : 0) * 0.28f, y + (i == S_UP ? -h : i == S_DOWN ? h : 0) * 0.28f, i == S_LEFT ? -1.f : i == S_RIGHT ? 1.f : 0.f, i == S_UP ? -1.f : i == S_DOWN ? 1.f : 0.f, h * 0.5f, kInk); }
    if (i <= S_TRIANGLE) { disc(p, x, y, h); u32 c = kInk; if (l.set == input::XBOX) c = name == "A" ? 0x6CC24A : name == "B" ? 0xF0503C : name == "X" ? 0x4C9BE8 : 0xF5C518; return p.text(t, x, y, h * 0.7f, h * 0.56f, c); }
    if (i == S_START || i == S_SELECT) {
        const float d = h * 0.92f, a = d * 0.24f, b = d * 0.09f; disc(p, x, y, d); if (l.set == input::NINTENDO) { p.stroke(x - a, y, x + a, y, b * 1.2f, kInk); if (i == S_START) p.stroke(x, y - a, x, y + a, b * 1.2f, kInk); return; }
        if (i == S_START) for (int k = -1; k < 2; k++) p.stroke(x - a, y + (float)k * a * 0.75f, x + a, y + (float)k * a * 0.75f, b, kInk); else { p.ring(x - a * 1.1f, y - a, x + a * 0.45f, y + a * 0.35f, b * 0.6f, b * 0.8f, kInk); p.round(x - a * 0.5f, y - a * 0.4f, x + a * 1.15f, y + a, b * 0.8f, kDark); p.ring(x - a * 0.45f, y - a * 0.35f, x + a * 1.1f, y + a, b * 0.6f, b * 0.8f, kInk); } return; }
    if (i == S_L3 || i == S_R3) { if (t.size() > 3) t = i == S_L3 ? L"LS" : L"RS"; disc(p, x, y, h); p.ring(x - h / 2, y - h / 2, x + h / 2, y + h / 2, h / 2, h * 0.05f, kEdge); return p.text(t, x, y, h * 0.62f, h * 0.4f, kInk); }
    p.round(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, kDark); p.ring(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, h * 0.04f, kEdge); p.text(t, x, y, w * 0.8f, h * 0.54f, kInk);
}
bool keeps(int i, const Look& l) { return l.set != input::KEYBOARD ? i == S_LEFT_STICK || i == S_RIGHT_STICK || (i >= S_UP && l.at[(size_t)i] == i) : kButton[i] != input::INPUTS && !l.key[(size_t)i]; }      // the game's own stays: sticks and cross of other controllers, and a button that no key does
// ---- the game's picture, larger
std::vector<u32> unpacked(const u8* b, int W = tmx::rt::W, int H = tmx::rt::H, bool plain = false) {      // DXT5; plain: DXT3, four bits of alpha for each point. Whole blocks: H may be up to three larger than the picture
    std::vector<u32> o((size_t)W * H); for (int by = 0; by < H / 4; by++) for (int bx = 0; bx < W / 4; bx++, b += 16) {
        int a[8] = { b[0], b[1] }; for (int i = 1; i < 7; i++) a[i + 1] = b[0] > b[1] ? ((7 - i) * b[0] + i * b[1]) / 7 : i < 5 ? ((5 - i) * b[0] + i * b[1]) / 5 : i == 5 ? 0 : 255; u64 ab = 0; for (int i = 0; i < 6; i++) ab |= (u64)b[2 + i] << 8 * i; const u32 c[2] = { (u32)(b[8] | b[9] << 8), (u32)(b[10] | b[11] << 8) }, bits = (u32)b[12] | (u32)b[13] << 8 | (u32)b[14] << 16 | (u32)b[15] << 24;
        int p[4][3]; for (int i = 0; i < 2; i++) { p[i][0] = (int)(c[i] >> 11) * 255 / 31; p[i][1] = (int)(c[i] >> 5 & 63) * 255 / 63; p[i][2] = (int)(c[i] & 31) * 255 / 31; } for (int i = 0; i < 3; i++) { p[2][i] = (2 * p[0][i] + p[1][i]) / 3; p[3][i] = (p[0][i] + 2 * p[1][i]) / 3; }
        for (int k = 0; k < 16; k++) { const int* q = p[bits >> 2 * k & 3]; o[(size_t)(by * 4 + k / 4) * W + bx * 4 + k % 4] = (u32)q[0] | (u32)q[1] << 8 | (u32)q[2] << 16 | (plain ? (u32)(b[k / 2] >> 4 * (k & 1) & 15) * 17 : (u32)a[ab >> 3 * k & 7]) << 24; } }
    return o;
}
void enlarge(const std::vector<u32>& s, Paper& p) {                   // as the card does it
    for (int y = 0; y < H * K; y++) for (int x = 0; x < W * K; x++) { const float u = std::max(((float)x + 0.5f) / K - 0.5f, 0.0f), v = std::max(((float)y + 0.5f) / K - 0.5f, 0.0f); const int ix = (int)u, iy = (int)v, jx = std::min(ix + 1, W - 1), jy = std::min(iy + 1, H - 1); const float fx = u - (float)ix, fy = v - (float)iy; u32 o = 0;
        for (int c = 0; c < 32; c += 8) { const auto at = [&](int a, int b) { return (float)(s[(size_t)b * W + a] >> c & 255); }; o |= (u32)lroundf((at(ix, iy) * (1 - fx) + at(jx, iy) * fx) * (1 - fy) + (at(ix, jy) * (1 - fx) + at(jx, jy) * fx) * fy) << c; } p.px[(size_t)y * W * K + x] = o; }
}
// ---- three sentences say "the START button" in words: there the name of the key or button takes the place of the words, and with a PlayStation controller they come back. (Not its sign: the typewriter of the loading card shows a box for it.) In the console's memory, where the game keeps the texts of its language (core_text_tags)
// Two more speak of shaking the controller. The mouse does it as well (game.cpp), and with the controllers of the Xbox, which do not feel it, the sticks
struct Shake { const char *said, *mouse, *sticks; }; constexpr Shake kShake[] = { { "Shake the controller", "Shake the mouse", "Wiggle the sticks" }, { "Shake controller", "Shake mouse", nullptr }, { "Agitez la manette", "Agitez la souris", "Agitez les sticks" }, { "Agiter la manette", "Agiter la souris", nullptr }, { "teln Sie den Controller", "teln Sie die Maus", nullptr }, { "teln des Controllers", "teln der Maus", nullptr },
    { "Scuoti il controller per", "Scuoti il mouse per", "Muovi le levette per" }, { "Scuoti il controller", "Scuoti il mouse", nullptr }, { "Sacude el mando para", "Sacude el rat\xC2\xAFn para", "Agita los sticks para" }, { "Sacude el mando", "Sacude el rat\xC2\xAFn", nullptr }, { "Schud de controller", "Schud de muis", "Beweeg de sticks" }, { "Schud controller", "Schud muis", nullptr }, { "Abana o comando para", "Abana o rato para", "Agita os sticks para" }, { "Abana o comando", "Abana o rato", nullptr } };
struct Sentence { u32 at = 0; std::string words, now; size_t cut = 0, len = 0; const Shake* shake = nullptr; }; std::vector<Sentence> sentences;
void find_sentences() {
    constexpr u32 kKeys[] = { 0x91F085, 0xB23FBF, 0xEEFE12, 0x19492A, 0x94D08C }; const char* const kWords[] = { "the START button", "la touche START", "il tasto START", "die START-Taste", "START-Taste", "de START-toets" }; MEMORY_BASIC_INFORMATION r; std::vector<u8> b;
    for (const u8* p = g; p < g + 0x50000000ull && VirtualQuery(p, &r, sizeof r); p = (const u8*)r.BaseAddress + r.RegionSize) {
        if (r.State != MEM_COMMIT || (r.Protect & (PAGE_NOACCESS | PAGE_GUARD))) continue; for (size_t at = 0; at < r.RegionSize; at += 1 << 20) {
            const size_t n = std::min<size_t>((1 << 20) + 0x20000, r.RegionSize - at); b.resize(n); SIZE_T got = 0; const u8* from = (const u8*)r.BaseAddress + at; if (n < 0x100 || !ReadProcessMemory(GetCurrentProcess(), from, b.data(), n, &got) || got != n) continue;
            for (size_t i = 0; i < std::min<size_t>(n - 0x90, 1 << 20); i += 16) { if (memcmp(&b[i], "IGHW\0\0\0\2\0\0\0\4", 12)) continue; const u32 base = (u32)(from + i - g), table = ld32(&b[i + 0x58]), first = table >= base ? table - base : table, many = ld32(&b[i + 0x64]); if (many > 20000 || first > 0x20000 || i + first + many * 8ull > n) continue;
                for (u32 k = 0; k < many; k++) for (u32 key : kKeys) if (ld32(&b[i + first + k * 8]) == key) {
                    const u32 o = ld32(&b[i + first + k * 8 + 4]), place = o >= base ? o - base : o; if (i + place + 4 > n) continue; Sentence s; s.at = base + place; s.words.assign((const char*)&b[i + place], strnlen((const char*)&b[i + place], std::min<size_t>(200, n - i - place))); s.now = s.words; size_t cut = std::string::npos, len = 0;
                    if (key == 0x19492A || key == 0x94D08C) { for (auto& x : kShake) if (cut == std::string::npos && (cut = s.words.find(x.said)) != std::string::npos) len = strlen(x.said), s.shake = &x; if (cut == std::string::npos) continue; } else
                    for (const char* w : kWords) if (cut == std::string::npos && (cut = s.words.find(w)) != std::string::npos) len = strlen(w); if (cut == std::string::npos && !s.shake && (cut = s.words.find("START")) != std::string::npos) { size_t e = cut + 5; if (s.words.compare(e, 10, " (iniciar)") == 0) e += 10; for (int v = 0; v < 2 && cut > 1; v++) { cut = s.words.rfind(' ', cut - 2); cut = cut == std::string::npos ? 0 : cut + 1; } len = e - cut; }      // "el boton START", "o botao START (iniciar)": two words before it
                    if (cut == std::string::npos) continue; s.cut = cut; s.len = len; { bool have = false; for (auto& x : sentences) have |= x.at == s.at; if (!have) sentences.push_back(s); } } }
        }
    }
    if (!sentences.empty()) log("the buttons in the game's texts: %zu sentences with a button or the controller in words", sentences.size());
}
void say_sentences(const Look& l) {
    std::string name = l.set == input::KEYBOARD ? "" : l.name[S_START]; if (l.set == input::KEYBOARD) for (wchar_t c : l.key[S_START] == VK_RETURN ? std::wstring(L"ENTER") : short_name(l.key[S_START])) if (c < 128) name += (char)c; for (char& c : name) if (c >= 'a' && c <= 'z') c -= 32;
    for (auto& s : sentences) { std::string to = s.words; if (s.shake) { if (const char* w = l.set == input::KEYBOARD ? s.shake->mouse : l.set == input::XBOX ? s.shake->sticks : nullptr) { to.replace(s.cut, s.len, w); while (to.size() > s.words.size() && (to.back() == '.' || to.back() == ' ')) to.pop_back(); if (to.size() > s.words.size()) to = s.words; } }      // no longer than the game's own, or it would run into the next text
        else if (l.set != input::PLAYSTATION && !name.empty() && name.size() <= s.len) to.replace(s.cut, s.len, name); if (to == s.now) continue; char now[256] = {}; SIZE_T got = 0; if (ReadProcessMemory(GetCurrentProcess(), g + s.at, now, s.now.size() + 1, &got) && got == s.now.size() + 1 && !strcmp(now, s.now.c_str())) { memcpy(g + s.at, to.c_str(), to.size() + 1); s.now = to; } }
}
void copy_sign(Paper& p, const std::vector<u32>& all, const Place& from, const Place& to, float most = 1) {      // as large as it fits, in the middle
    const float s = std::min({ (float)to.w / (float)from.w, (float)to.h / (float)from.h, most }); constexpr int w = W * K; const float cx = ((float)to.x + (float)to.w / 2) * K, cy = ((float)to.y + (float)to.h / 2) * K, fx = ((float)from.x + (float)from.w / 2) * K, fy = ((float)from.y + (float)from.h / 2) * K;
    for (int y = (to.y - 1) * K; y < (to.y + to.h + 1) * K; y++) for (int x = (to.x - 1) * K; x < (to.x + to.w + 1) * K; x++) { if (x < 0 || y < 0 || x >= w || y >= H * K) continue; const float u = fx + ((float)x + 0.5f - cx) / s, v = fy + ((float)y + 0.5f - cy) / s; const bool in = u >= (float)(from.x - 1) * K && u < (float)(from.x + from.w + 1) * K && v >= (float)std::max(from.y - 1, 0) * K && v < (float)(from.y + from.h + 1) * K; p.px[(size_t)y * w + x] = in ? all[(size_t)v * w + (size_t)u] : 0; }
}
// ---- keeping it up to date, on a thread of its own
struct State { std::atomic<const gpu::StandIn*> now{ nullptr }; std::vector<u32> own; std::atomic<bool> there{ false }; } sheets[2];
// ---- the small pictures
struct One { std::vector<u32> own; std::atomic<bool> there{ false }; std::atomic<const gpu::StandIn*> now{ nullptr }; std::vector<u64> known; } icons[ICONS]; std::atomic<u32> icons_met;
std::vector<std::unique_ptr<gpu::StandIn>> icons_made(const Look& l, u32& number) {      // one for each that the game has shown, else null
    std::vector<std::unique_ptr<gpu::StandIn>> v(ICONS); Paper p; std::vector<u32> sheet((size_t)W * H); for (int i = 0; i < ICONS; i++) if (icons[i].there) for (int y = 0; y < kIcons[i].high; y++) for (int x = 0; x < SIDE; x++) sheet[(size_t)(i / 8 * SIDE + y) * W + i % 8 * SIDE + x] = icons[i].own[(size_t)y * SIDE + x];
    enlarge(sheet, p); int from = -1; for (int k = 0; k < 2; k++) if (sheets[k].there) from = k; std::vector<u32> letters; if (l.set == input::PLAYSTATION && l.moved() && from >= 0) { Paper a; enlarge(sheets[from].own, a); letters = std::move(a.px); }
    for (int i = 0; i < ICONS; i++) if (icons[i].there) {
        const Place a = icon_at(i); const int n = kIcons[i].sign; auto clear = [&] { for (int y = i / 8 * SIDE * K; y < (i / 8 + 1) * SIDE * K; y++) for (int x = i % 8 * SIDE * K; x < (i % 8 + 1) * SIDE * K; x++) p.px[(size_t)y * W * K + x] = 0; };
        if (l.set != input::PLAYSTATION) { if (!keeps(n, l)) { clear(); sign(p, n, a, l); } } else if (const int o = l.at[(size_t)n]; o != n) { if (o >= SIGNS) { clear(); other_sign(p, o - SIGNS, a); } else if (!letters.empty()) { clear(); copy_sign(p, letters, kSheets[from].at[o], a, 2); } }
        auto s = std::make_unique<gpu::StandIn>(); s->width = SIDE * K; s->height = (u32)kIcons[i].high * K; s->number = ++number; s->px.resize((size_t)s->width * s->height); for (u32 y = 0; y < s->height; y++) memcpy(&s->px[(size_t)y * s->width], &p.px[((size_t)(i / 8 * SIDE * K) + y) * W * K + (size_t)(i % 8 * SIDE * K)], s->width * 4); v[(size_t)i] = std::move(s); }
    return v;
}
const gpu::StandIn* icon_of(const gpu::TextureInfo& i, u64 hash, const u8* blocks) {
    if (blocks) { const u32 high = (i.height + 3) / 4 * 4; const u64 c = content_of(blocks, (size_t)SIDE * high); for (int k = 0; k < ICONS; k++) if (c == kIcons[k].content && (int)i.height == kIcons[k].high) { One& o = icons[k]; if (std::find(o.known.begin(), o.known.end(), hash) == o.known.end()) o.known.push_back(hash); if (!o.there) { o.own = unpacked(blocks, SIDE, (int)high, true); o.there = true; icons_met++; } } }
    for (auto& o : icons) if (o.there && std::find(o.known.begin(), o.known.end(), hash) != o.known.end()) return o.now; return nullptr;
}
void keeper() {
    SetThreadDescription(GetCurrentThread(), L"button letters"); std::vector<Look> shown(1), wanted(1); std::vector<std::vector<std::unique_ptr<gpu::StandIn>>> old; bool first = true; u32 number = 0; bool had[2] = {}; u32 icons_had = 0; int looks = 0; double next = 3; for (;; Sleep(25)) {
        if (looks < 12 && sentences.empty() && seconds() > next) { looks++; next = seconds() + 1.5; find_sentences(); if (!sentences.empty()) say_sentences(looks_now()[0]); }
        if (static const char* script = getenv("TMX_LETTERS"); script) { static double done = -1; double at; char n[16]; for (const char* q = script; q; q = strchr(q, ','), q = q ? q + 1 : q) if (sscanf(q, "%lf:%15[a-z]", &at, n) == 2 && at <= seconds() && at > done) { done = at; input::set("pictures", n); } }      // tests: "40:xbox,44:keyboard"
        const std::vector<Look> all = looks_now(); const Look& l = all[0]; const bool several = all.size() > 1; bool fresh = false; for (int k = 0; k < 2; k++) fresh |= sheets[k].there && !had[k]; const u32 met = icons_met; fresh |= met != icons_had; if (!(all == wanted)) { wanted = all; if (!first) continue; } if (all == shown && !fresh) continue;      // the same for two looks: while one thing goes over to another nothing is drawn
        const double t = seconds(); bool any = false; for (int k = 0; k < 2; k++) if (sheets[k].there) { had[k] = any = true; if (!several && l.set == input::PLAYSTATION && !l.moved()) { sheets[k].now = nullptr; continue; }
            auto made = [&](const Look& l) { Paper p; enlarge(sheets[k].own, p); if (l.set == input::PLAYSTATION && l.moved()) { const std::vector<u32> all_ = p.px; for (int i = 0; i < SIGNS; i++) if (const int n = l.at[(size_t)i]; n != i) { const Place& a = kSheets[k].at[i]; if (n < SIGNS) copy_sign(p, all_, kSheets[k].at[n], a); else { for (int y = (a.y - 1) * K; y < (a.y + a.h + 1) * K; y++) for (int x = (a.x - 1) * K; x < (a.x + a.w + 1) * K; x++) if (x >= 0 && x < W * K) p.px[(size_t)y * W * K + x] = 0; other_sign(p, n - SIGNS, a); } } }
            if (l.set != input::PLAYSTATION) for (int i = 0; i < SIGNS; i++) if (!keeps(i, l)) { const Place& a = kSheets[k].at[i]; for (int y = (a.y - 1) * K; y < (a.y + a.h + 1) * K; y++) for (int x = (a.x - 1) * K; x < (a.x + a.w + 1) * K; x++) if (x >= 0 && x < W * K) p.px[(size_t)y * W * K + x] = 0; sign(p, i, a, l); }
            if (const char* f = getenv("TMX_BUTTON_SHEET")) if (FILE* o = fopen((std::string(f) + std::to_string(k) + "_" + std::to_string((int)l.set) + (l.key[S_CROSS] == VK_RETURN ? "_menu" : "") + ".raw").c_str(), "wb")) { fwrite(p.px.data(), 4, p.px.size(), o); fclose(o); }      // for tests
            auto s = std::make_unique<gpu::StandIn>(); s->width = W * K; s->height = H * K; s->number = ++number; s->px = std::move(p.px); return s; };
            old.emplace_back(); auto one = made(l); for (size_t o = 1; o < all.size() && o < 4; o++) if (!(all[o] == l)) { auto s = made(all[o]); one->others[o - 1] = s.get(); old.back().push_back(std::move(s)); } sheets[k].now = one.get(); old.back().push_back(std::move(one)); }
        if (met) { any = true; if (!several && l.set == input::PLAYSTATION && !l.moved()) for (auto& o : icons) o.now = nullptr; else { old.emplace_back(); auto one = icons_made(l, number); for (size_t o = 1; o < all.size() && o < 4; o++) if (!(all[o] == l)) { auto v = icons_made(all[o], number); for (size_t i = 0; i < ICONS; i++) if (v[i] && one[i]) { one[i]->others[o - 1] = v[i].get(); old.back().push_back(std::move(v[i])); } } for (size_t i = 0; i < ICONS; i++) if (one[i]) { icons[i].now = one[i].get(); old.back().push_back(std::move(one[i])); } } } icons_had = met;
        say_sentences(l); if (!any) { if (l.set == input::PLAYSTATION) shown = all; continue; } shown = all; first = false; gpu::stand_in_news++; static const char* const kNames[] = { "PlayStation", "Xbox", "Nintendo", "keys and mouse" }; static u32 told; if (told++ < 40) log("the buttons in the game's texts: %s (%.0f ms, on a thread of its own)", kNames[std::min<int>(l.set, 3)], (seconds() - t) * 1000);
        if (old.size() > 6) { Sleep(500); old.erase(old.begin(), old.end() - 3); }      // nobody looks at the oldest any more
    }
}
const gpu::StandIn* stand(const gpu::TextureInfo& i, u64 hash, const u8* blocks) {
    if (static const bool tell = getenv("TMX_BUTTON_SHEET") != nullptr; tell && blocks && i.width == W && i.height == H) { static u32 n; if (n++ < 40) log("letters? %ux%u format %X linear %d levels %u content %llX", i.width, i.height, i.chip_format, (int)i.linear, i.levels, i.height == H && i.chip_format == 0x88 ? content_of(blocks) : 0ull); if (i.chip_format == 0x88) { char b[300]; snprintf(b, sizeof b, "%s_met_%llX.raw", getenv("TMX_BUTTON_SHEET"), content_of(blocks)); if (FILE* o = fopen(b, "wb")) { const auto px = unpacked(blocks); fwrite(px.data(), 4, px.size(), o); fclose(o); } } }
    if (static const bool tell = getenv("TMX_BUTTON_SHEET") != nullptr; tell && blocks && i.width == 512 && i.height == 512 && i.chip_format == 0x88) { u64 h = 0xCBF29CE484222325ull; for (size_t k = 0; k < 512 * 512; k += 8) { u64 v; memcpy(&v, blocks + k, 8); h = (h ^ v) * 0x100000001B3ull; } static u32 n; if (n++ < 40) { char b[300]; snprintf(b, sizeof b, "%s_sq_%llX.dxt5", getenv("TMX_BUTTON_SHEET"), h); log("letters? 512x512 linear %d levels %u content %llX", (int)i.linear, i.levels, h); if (FILE* o = fopen(b, "wb")) { fwrite(blocks, 1, 512 * 512, o); fclose(o); } } }
    if (i.width == SIDE && i.chip_format == 0x87 && i.height <= SIDE) return icon_of(i, hash, blocks);
    if (i.width != W || i.height != H || i.chip_format != 0x88 || i.linear) return nullptr; static std::vector<u64> known[2];      // the checksums under which the card's side has it: should the same letters be bound with another number of levels, they have another one
    if (blocks) { const u64 c = content_of(blocks); for (int k = 0; k < 2; k++) if (c == kSheets[k].content) { if (std::find(known[k].begin(), known[k].end(), hash) == known[k].end()) { if (known[k].size() > 30) known[k].erase(known[k].begin()); known[k].push_back(hash); if (known[k].size() < 8) log("the buttons in the game's texts: picture %d, %u levels, checksum %llX", k, i.levels, hash); } if (!sheets[k].there) { sheets[k].own = unpacked(blocks); sheets[k].there = true; log("the buttons in the game's texts: picture %d found", k); } } }
    for (int k = 0; k < 2; k++) if (std::find(known[k].begin(), known[k].end(), hash) != known[k].end()) return sheets[k].now; return nullptr;
}
// The name of this file has to come after game.cpp in the alphabet: that one sets code_ready without looking who is there, and the parts are started in this order
void (*ready_was)(); void ready() { if (ready_was) ready_was(); if (const char* e = getenv("TMX_BUTTON_LETTERS"); e && *e == '0') return; gpu::stand_in = stand; std::thread(keeper).detach(); }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
void letters_players(u32 n) { if (players.exchange(std::clamp<u32>(n, 1, 4)) != n) gpu::stand_in_view = n > 1 ? whose : nullptr; }       // how many have a part of the screen now; game.cpp, at every flip
}
