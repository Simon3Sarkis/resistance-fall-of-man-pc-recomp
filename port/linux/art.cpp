// The surfaces of the setup's window on Linux, painted by formulas in the manner of the game's menus: olive metal with scratches and rust, a black old screen with a green glow and scan lines. Nothing here comes from the game's files.
#include "art.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
namespace tmx::ui {
static float dot_(int x, int y, u32 s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + s * 1442695040u; h = (h ^ h >> 13) * 1274126177u; return (float)((h ^ h >> 16) & 0xFFFF) / 65535.f; }
float noise(float x, float y, u32 s) { const int a = (int)std::floor(x), b = (int)std::floor(y); float u = x - (float)a, v = y - (float)b; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); const float p = dot_(a, b, s) * (1 - u) + dot_(a + 1, b, s) * u, q = dot_(a, b + 1, s) * (1 - u) + dot_(a + 1, b + 1, s) * u; return p * (1 - v) + q * v; }
float cloud(float x, float y, u32 s, int n) { float r = 0, k = .5f, all = 0; for (int i = 0; i < n; i++, k *= .5f, x *= 2.03f, y *= 2.03f) r += noise(x, y, s + (u32)i) * k, all += k; return r / all; }
static u32 rgb(float r, float g, float b, float a = 1) { auto c = [&](float v) { return (u32)std::clamp(v * a, 0.f, 255.f); }; return (u32)std::clamp(a * 255, 0.f, 255.f) << 24 | c(r) << 16 | c(g) << 8 | c(b); }      // blue lowest, multiplied by alpha
Picture paint(Art kind, int w, int h, float k, u32 seed) {
    Picture p(std::max(w, 1), std::max(h, 1)); rows(p.height, [&](int y) { u32* o = p.row(y); for (int x = 0; x < p.width; x++) {
        const float X = (float)x / k, Y = (float)y / k, W = (float)w / k, H = (float)h / k, edge = std::min({ X, Y, W - X, H - Y });
        const float grain = cloud(X * .9f, Y * .055f, seed, 3) - .5f, stain = cloud(X * .011f, Y * .013f, seed + 9, 4), rust = std::clamp((cloud(X * .03f, Y * .02f, seed + 31, 4) - .57f) * 5, 0.f, 1.f), scratch = noise(X * 1.7f + Y * .31f, Y * .02f, seed + 77) > .985f ? .22f : 0;
        auto metal = [&](float bright) { const float l = bright * (.72f + stain * .55f + grain * .22f + scratch); return rgb(92 * l + rust * 26, 90 * l - rust * 8, 58 * l - rust * 20); };
        switch (kind) {
        case Art::backdrop: { const float dx = X / W - .3f, dy = Y / H - .25f, fall = std::clamp(1.05f - (dx * dx + dy * dy) * 1.15f, .3f, 1.f); o[x] = metal(fall * .78f); break; }
        case Art::panel: {
            constexpr float frame = 15; if (edge < frame) { const bool top = Y == edge || X == edge; const float rim = edge < 2 ? (top ? 1.7f : .35f) : edge > frame - 3 ? (top ? .3f : 1.35f) : 1; o[x] = metal(1.02f * rim); break; }
            const float in = edge - frame, line = std::fmod(Y, 3.f) < 1.2f ? .8f : 1.f, glow = std::exp(-(X * X / (W * W * .18f) + Y * Y / (H * H * .3f))), dark = std::clamp(in / 26, 0.f, 1.f); o[x] = rgb((5 + 24 * glow) * line * dark, (8 + 31 * glow) * line * dark, (4 + 13 * glow) * line * dark, .97f); break; }
        case Art::bar_red: case Art::bar_dark: case Art::field: {
            const bool lit = kind == Art::bar_red; const float round = 4, cx = std::max(round - std::min(X, W - X), 0.f), cy = std::max(round - std::min(Y, H - Y), 0.f), a = std::clamp(round - std::hypot(cx, cy) + .5f, 0.f, 1.f), up = 1 - Y / H, rim = edge < 1.6f ? (Y < H / 2 ? 1.35f : .5f) : 1;
            if (kind == Art::field) { o[x] = rgb(12 * rim, 15 * rim, 9 * rim, a * .92f); break; } const float l = (lit ? .95f + up * .5f : .42f + up * .16f) * (.9f + stain * .2f + grain * .1f) * rim; o[x] = lit ? rgb(134 * l, 130 * l, 76 * l, a) : rgb(74 * l, 73 * l, 45 * l, a); break; }
        default: o[x] = rgb(10, 13, 8, .8f * std::clamp(edge / 8, 0.f, 1.f)); } } });
    return p;
}
static std::map<std::tuple<int, int, int>, std::unique_ptr<Texture>> kept;
const Texture& art(Art kind, int w, int h, float scale, u32 seed) { auto& t = kept[{ (int)kind, w, h }]; if (!t) t = std::make_unique<Texture>(paint(kind, w, h, scale, seed)); return *t; }
void art_forget() { kept.clear(); }
Picture icon_picture(int size) { return paint(Art::panel, size, size, (float)size / 64, 3); }
}
