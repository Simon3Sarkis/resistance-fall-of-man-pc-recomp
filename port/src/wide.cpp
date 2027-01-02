// Pictures wider than 16:9 and a free field of view (settings.ini: [picture] aspect, fov, hud).
//   Both programs have one table of their views (campaign 100026C8, menu 10002988): for each kind of picture (4:3 or 16:9, alone or two to four players) the angle across in degrees, width / height, the angle up and down, and the angle within
//   which things are drawn at all (1.122 times the first). Every camera takes its numbers from there. So a wide picture is: another row, and a picture that surfaces.cpp stretches to the wanted shape. The height angle stays, more is seen at the sides.
//   Signs are drawn vertex by vertex, in points of a picture of 1280x720. In a wide picture the renderer gives them only the middle part of the width (Flat), or (hud = edges) lets those of the left and right third stand at the sides.
//   The weapon has a lens of its own (block 1480 beside the world's 1180): its angle is "the weapon's number / 82 x the world's row", so a wider table alone changes nothing for it, and in a wide picture it would be too large. wide_lens() sits before the function that makes
//   both lenses (B674C) and gives the weapon the shape of the picture, the field of view of the world and a value of its own on top (fov_weapon). While the player looks through a scope the zoom gives the angle (33F4B4): then only the shape counts.
//   With 16:9 and fov 1 nothing at all is changed.
#include "game.h"
#include "gpu.h"
#include "input.h"
#include "rt.h"
#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
namespace tmx::rt {
bool wide_zoom(const std::string& v); extern std::atomic<float> hud_size, cross_size; static std::atomic<bool> one_plays;
// The corners of a sign in points of 1280 x 720: of its words, or of an array of two floats (text, its middle is 0), of which only the first letter is known. False: this is no sign
static bool corners(const gpu::State& s, u32 primitive, std::span<const u32> words, float& x0, float& x1, float& y0, float& y1, bool& text) {
    x0 = y0 = 1e9f; x1 = y1 = -1e9f; text = false; if (primitive != 8 || s(0x200) >> 16 != 1280) return false; auto take = [&](float x, float y) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); };
    if (words.empty()) { if ((s(0x1740) & 0xFF) != 0x22 || s(0xA74) || std::bit_cast<float>(s.constants[7][0]) != 640 || !s.memory) return false; text = true; const u32 step = s(0x1740) >> 8 & 0xFF; const u8* v = s.memory->at(s(0x1680) >> 31 ? gpu::MAIN : gpu::LOCAL, (s(0x1680) & 0x7FFFFFFF) + s(0x1738), step * 4 + 16); if (!v) return false; for (u32 i = 0; i < 4; i++) take(std::bit_cast<float>((u32)ld32(v + i * step)), std::bit_cast<float>((u32)ld32(v + i * step + 4))); return true; }
    u32 step = 0; for (u32 a = 0; a < 16; a++) if (s(0x1740 + a * 4) >> 4 & 15) step += 4; if (!step || words.size() % step) return false; for (size_t i = 0; i < words.size(); i += step) take(std::bit_cast<float>(words[i]), std::bit_cast<float>(words[i + 1])); return x1 > 2 && x0 > -4000 && x1 < 6000;
}
static gpu::Flat shaped(const gpu::State& s, u32 primitive, std::span<const u32> words); // Signs of another size (hud_size, crosshair_size; a player's wish), only while the first player plays alone. The crosshair grows and shrinks round the middle of the picture, what stands in the four corners round the corner of the field in which the console draws (110, 56 to 1170, 664), so it keeps its distance from the edge.
// What lies between, the game's sentences and its pages, keeps its size
std::atomic<float> hud_size{ 1 }, cross_size{ 1 };
static gpu::Flat sized(gpu::Flat f, const gpu::State& s, u32 primitive, std::span<const u32> words) {
    const float hud = hud_size.load(std::memory_order_relaxed), cross = cross_size.load(std::memory_order_relaxed); if ((hud == 1 && cross == 1) || primitive != 8 || f.alone || !one_plays.load(std::memory_order_relaxed)) return f; float x0, x1, y0, y1; bool text; if (!corners(s, primitive, words, x0, x1, y0, y1, text)) return f;
    const float x = (x0 + x1) / 2, y = (y0 + y1) / 2; float k, at_x, at_y; if (!text && std::fabs(x - 640) < 90 && std::fabs(y - 360) < 90 && x1 - x0 < 170) k = cross, at_x = 640, at_y = 360; else if ((x < 560 || x > 900) && (y < 240 || y > 560) && x1 - x0 < 500 && y1 - y0 < 260) k = hud, at_x = x < 640 ? 110.f : 1170.f, at_y = y < 360 ? 56.f : 664.f; else return f;
    if (k == 1) return f; f.from += f.part * at_x / 1280 * (1 - k); f.part *= k; f.tall = k; f.top = at_y / 720 * (1 - k); return f;
}
gpu::Flat wide_flat(const gpu::State& s, u32 primitive, std::span<const u32> words) {      // on "graphics", for every draw
    const gpu::Flat f = sized(shaped(s, primitive, words), s, primitive, words); static const double tell = getenv("TMX_FLAT_TELL") ? atof(getenv("TMX_FLAT_TELL")) : 0;
    if (tell && seconds() > tell && seconds() < tell + 0.5) { float x0, x1, y0, y1; bool text; if (corners(s, primitive, words, x0, x1, y0, y1, text)) { static std::map<std::string, int> seen; char b[300]; snprintf(b, sizeof b, "sign %s %.0f..%.0f x %.0f..%.0f picture %X %ux%u at %X, %zu words", text ? "text" : "quad", x0, x1, y0, y1, s(0x1A04) >> 8 & 0xFF, s(0x1A18) >> 16, s(0x1A18) & 0xFFFF, s(0x1A00), words.size()); std::string k = b; if (text) for (u32 r = 0; r < 12; r++) { snprintf(b, sizeof b, " %u(%.3g %.3g %.3g %.3g)", r, std::bit_cast<float>(s.constants[r][0]), std::bit_cast<float>(s.constants[r][1]), std::bit_cast<float>(s.constants[r][2]), std::bit_cast<float>(s.constants[r][3])); k += b; } if (!seen[k]++ && seen.size() < 400) log("%s", k.c_str()); } }
    return f;
}
extern std::atomic<float> picture_shape, window_shape;                 // surfaces.cpp, width / height: what it makes of the game's picture (0: as it comes), and the window it shows it in
namespace {
constexpr float k169 = 16 / 9.f; constexpr u32 kRows = 8;
// The same engine is in both programs, at other places (facts/transpose.py, addrmap.py: 80 of 80 instructions the same)
struct Places { u32 table, views, count, cameras, make_lens, zoom_link, zooms[4], hip, scoped; }; constexpr Places kHere{ 0x100026C8, 0x1017A370, 0x1017F3A0, 0x1032A500, 0xB674C, 0x33F4B8, { 0x29914C, 0x35DE30, 0x35DF48, 0 }, 0x295FA0, 0x35D7B4 }, kMatch{ 0x10002988, 0x10196FC0, 0x101B9950, 0x103ADE80, 0xC3FE8, 0x3B124C, { 0x2D16C4, 0x3CBC0C, 0x3CBD24, 0x3CC08C }, 0x2CDAB8, 0x3CB3C0 }, kUpdated{ 0x10002A30, 0x101993C8, 0x101BC1D0, 0x103B2A00, 0xC9370, 0x3E71BC, { 0x2E8FD4, 0x402168, 0x402280, 0x4025E8 }, 0x2E5E74, 0x401918 };
bool in_match_program() { return program_now().name == "menu"; } const Places& at_() { return !in_match_program() ? kHere : extra_runs ? kUpdated : kMatch; }
std::atomic<u64> camera_at;                                            // when a camera of the world was used last. In the program with the menus that means: a match
struct Asked { float shape = k169, more = 1, weapon = 1; bool edges = false; };    // shape 0: as the window
std::mutex asking; Asked asked; std::atomic<bool> edges; std::atomic<float> squeeze{ 1 };
bool understand(Asked& a, const std::string& name, const std::string& v) {
    if (name == "zoom_view") return wide_zoom(v);
    if (name == "fov") { char* e; float x = strtof(v.c_str(), &e); if (e == v.c_str() || !(x >= 0.5f && x <= 2)) return false; a.more = x; return true; }
    if (name == "fov_weapon") { char* e; float x = strtof(v.c_str(), &e); if (e == v.c_str() || !(x >= 0.5f && x <= 2)) return false; a.weapon = x; return true; }
    if (name == "hud_size" || name == "crosshair_size") { char* e; const float x = strtof(v.c_str(), &e); if (e == v.c_str() || !(x >= 0.25f && x <= 2)) return false; (name == "hud_size" ? hud_size : cross_size) = x; return true; }
    if (name == "hud") { if (v != "centre" && v != "edges") return false; a.edges = v == "edges"; return true; }
    if (name != "aspect") return false; if (v == "auto") { a.shape = 0; return true; } float x = 0, y = 0; if (sscanf(v.c_str(), "%f:%f", &x, &y) != 2 || !(x > 0 && y > 0)) return false; a.shape = std::clamp(x / y, 4 / 3.f, 5.f); return true;
}
float rf(const u8* p) { return std::bit_cast<float>((u32)ld32(p)); }
void wf(u8* p, float x) { st32(p, std::bit_cast<u32>(x)); }
}
bool wide_set(const std::string& name, const std::string& value) { std::lock_guard l(asking); return understand(asked, name, value); }
bool several_players(const u8* m) { return m[at_().count] > 1; } u32 players_on_screen(const u8* m) { return m[at_().count]; }          // on one screen
void wide_start() { for (auto [name, variable] : { std::pair{ "aspect", "TMX_ASPECT" }, { "fov", "TMX_FOV" }, { "fov_weapon", "TMX_FOV_WEAPON" }, { "hud", "TMX_HUD" }, { "hud_size", "TMX_HUD_SIZE" }, { "crosshair_size", "TMX_CROSSHAIR_SIZE" }, { "zoom_view", "TMX_ZOOM_VIEW" } }) if (const char* s = getenv(variable); s && *s && !wide_set(name, s)) log("%s=%s is not understood", variable, s); }
// The weapon's lens, one for each player: the cameras stand 1800 apart. The game's own angle is kept (in +AC of the view), so that nothing is widened twice
namespace {
constexpr u32 kCamera = 0x1800, kWeaponLens = 0x1480; struct Weapon { float wide = 1, high = 1; bool scope = false, real = false; }; Weapon weapons[4]; float weapon_more = 1, shape_wide = 1, shape_high = 1;      // all on the game's main thread. wide, high: what stands in the lens now, as parts of the game's own
int player_of(u32 block) { const u32 d = block - at_().cameras - kWeaponLens; return d % kCamera == 0 && d / kCamera < 4 ? (int)(d / kCamera) : -1; }
}
void wide_weapon_angle(Ppu& c, u8* m) {
    if (const int p = player_of((u32)ld32(m + (u32)c.r[3] + 0x80) + kWeaponLens); p >= 0) weapons[p].scope = (u32)c.lr == at_().zoom_link, weapons[p].real = weapons[p].scope && (u32)ld64(m + (u32)c.r[1] + 0xB0) == at_().scoped;
    static const bool say = getenv("TMX_LENS_SAY"); if (say) log("weapon's angle %.2f, link %X%s", c.f[1], (u32)c.lr, (u32)c.lr == at_().zoom_link ? ": the zoom's own" : "");
}
// The modern zoom (setting zoom_view; asked for on the project's page, December 2026). On the console a rifle jumps to 3.7 times within one picture. Modern: the same step through the sight, but only 1.4 times, and the picture and the weapon glide there. The game's own angle stays what it
// knows (+A8 of the view: how fine far things are, the steps of the launcher's zoom); only the lens is another one, and the stick turns as fast as the picture that is seen (wide_stick). A real scope stays as it is (more than 8 times, or the sniper rifle: it has a function of its own for this, `scoped`, which asks for the weapon's lens just before), and so does every scene, vehicle and gun with a
// camera of its own: who asks is seen by the place in the game (zooms: a sight, hip: without one), which lies in the frame of the function that makes the call
namespace {
constexpr float kSofter = 0.258f, kScope = 8; constexpr u64 kGlide = 170000; std::atomic<bool> modern;      // 3.7 to the power of kSofter is 1.4
struct Soft { float now = 1, from = 1, goal = 1, hip = 0, shape = 0, side = 0; u64 at = 0; bool moves = false; } soft[4]; bool raw;      // now: how many times closer the lens stands; side: how far the weapon still is from its place, 1 to 0, and -1 to 0 on the way back
float across_at(const Soft& s) { return std::atan(std::tan(s.hip * 0.0087266463f) / s.now) * 114.59155903f; }
void remake(const Ppu& c, u8* m, u32 block, float angle, float shape) { const float near_ = rf(m + block), far_ = rf(m + block + 4); if (!(near_ > 0 && far_ > near_)) return; Ppu k = c; k.r[3] = block; k.f[1] = near_; k.f[2] = far_; k.f[3] = angle; k.f[4] = shape; k.f[5] = k.f[6] = 0; raw = true; g_code[(at_().make_lens - g_code_begin) / 4](k, m); raw = false; }
void glide(const Ppu& c, u8* m) {                                      // before every use of a camera
    for (u32 v = 0; v < 4; v++) if (Soft& s = soft[v]; s.moves) {
        const float t = std::min(1.f, (float)(micros() - s.at) / kGlide), k = t * t * (3 - 2 * t); s.now = t >= 1 ? s.goal : s.from * std::pow(s.goal / s.from, k); s.moves = t < 1; const u32 camera = at_().cameras + v * kCamera; remake(c, m, camera + 0x1180, across_at(s), s.shape);
        const float left = s.side * (1 - k); u8* gun = m + camera + kWeaponLens + 0xC0; if (rf(gun) != 0) wf(gun + 32, 0.19f * left), wf(gun + 36, 0.11f * left);      // the weapon stands in its new place at once: its picture is moved instead, from where the sight was to where it is
    }
}
}
bool wide_zoom(const std::string& v) { if (v != "original" && v != "modern") return false; modern = v == "modern"; return true; }
double wide_stick(const u8* m, u32 view) { if (view > 3) return 1; const Soft& s = soft[view]; const u32 first = (u32)ld32(m + at_().views); if (!first || !s.hip || s.goal <= 1) return 1; const float angle = rf(m + first + view * 0x140 + 0xA8); return angle > 0 ? std::max(1.f, across_at(s) / angle) : 1; }
static void soften(Ppu& c, const u8* m, u32 v, float asked_, float hip) {      // asked_: the game's angle, before anything was widened
    Soft& s = soft[v]; if (!modern) { s = {}; return; } const u32 by = (u32)ld64(m + (u32)c.r[1] + 0xB0); const bool sight = std::find(std::begin(at_().zooms), std::end(at_().zooms), by) != std::end(at_().zooms); if (!sight && by != at_().hip) { s = {}; return; }
    if (static const bool say = getenv("TMX_LENS_SAY"); say) log("view %u: the game wants %.2f degrees, %s; it stands at %.2f times, goal %.2f", v + 1, asked_, sight ? "a sight" : "without one", s.now, s.goal);
    const float closer = std::tan(82 * 0.0087266463f) / std::tan(asked_ * 0.0087266463f), goal = sight ? std::pow(std::max(closer, 1.f), kSofter) : 1; if (sight && (closer > kScope || weapons[v].real)) { s = {}; return; }
    const bool turns = (goal > 1) != (s.goal > 1); if (goal != s.goal) { s.from = s.now; s.goal = goal; s.at = micros(); s.moves = true; s.side = !turns ? 0 : goal > 1 ? 1.f : -1.f; } s.hip = hip; s.shape = (float)c.f[4]; c.f[3] = across_at(s);
}
// Through a sight, and where a scene has a camera of its own, the game names an angle across that is meant for 16:9. In a wide picture it was taken as it is, and everything stood there twice as large at 32:9. The view without a sight comes from the table and is wide already: that is the most
static void wide_world(Ppu& c, const u8* m) {
    const u32 d = (u32)c.r[3] - at_().cameras - 0x1180; if (raw || (shape_wide == 1 && !modern && soft[0].goal == 1 && soft[1].goal == 1 && soft[2].goal == 1 && soft[3].goal == 1) || d % kCamera || d / kCamera > 3 || !(c.f[3] > 0)) return; const u8* t = m + at_().table;
    for (u32 r = 0; r < kRows; r++) if (const float widest = rf(t + r * 16); widest > 0 && std::fabs(rf(t + r * 16 + 4) - (float)c.f[4]) < 0.002f) { const float asked_ = (float)c.f[3]; if (shape_wide != 1) c.f[3] = std::min((double)widest, std::atan(std::tan(c.f[3] * 0.0087266463) * shape_wide) * 114.59155903); soften(c, m, d / kCamera, asked_, widest); return; }
}
void wide_lens(Ppu& c, const u8* m) {
    wide_world(c, m);
    const int p = player_of((u32)c.r[3]); if (p < 0) return; Weapon& w = weapons[p]; const float more = w.scope ? 1.f : weapon_more, wide = more * shape_wide, high = more * shape_high; w.wide = wide; w.high = high;
    if (wide != 1 && c.f[3] > 0) c.f[3] = std::atan(std::tan(c.f[3] * 0.0087266463) * wide) * 114.59155903;      // the height follows from the shape the game hands over, which is the table's
}
static void weapon_now(u8* m) {                                        // a setting was changed while the lens stands
    for (u32 p = 0; p < 4; p++) {
        Weapon& w = weapons[p]; const float more = w.scope ? 1.f : weapon_more, wide = more * shape_wide, high = more * shape_high; if (wide == w.wide && high == w.high) continue; u8* lens = m + at_().cameras + p * kCamera + kWeaponLens + 0xC0; if (rf(lens) == 0) continue;      // no such player: the game makes the lens when he comes, and then with today's values
        wf(lens, rf(lens) * w.wide / wide); wf(lens + 20, rf(lens + 20) * w.high / high); w.wide = wide; w.high = high;
    }
}
// The world's lens. The game makes it when a level begins and while a sight goes in or out, never in between: a setting that was changed in the pause menu did nothing until the next level (the tester, 26 December 2026). So after a change it is made once more, by the game's own
// function, for every view there is. The views stand in a row (1017A370, 140 each): +80 the camera, +A8 the angle, +B0 the shape
namespace { float row_was[kRows][2]; bool renew; }
void wide_renew(const Ppu& c, u8* m) {                                 // on the game's main thread, before the matrix of a camera is used
    camera_at = micros(); glide(c, m); if (!renew) return; renew = false; const u32 first_view = (u32)ld32(m + at_().views); if (!first_view) return;
    // Which row of the table a view has: alone it is the first of its kind of picture, 4 or 0; two to four players have the others. Two rows can look alike (32:9 for one player has the shape that two have at 16:9), so what is right already is asked first, and only among the rows that can be meant
    const u32 count = std::clamp<u32>(m[at_().count], 1, 4); auto same = [](float a, float b, float by) { return std::fabs(a - b) < by; };
    for (u32 v = 0; v < count; v++) {
        const u32 at = first_view + v * 0x140, camera = (u32)ld32(m + at + 0x80); if (camera < 0x10000000 || camera >= 0x20000000) break; const u32 block = camera + 0x1180; const float angle = rf(m + at + 0xA8), shape = rf(m + at + 0xB0), near_ = rf(m + block), far_ = rf(m + block + 4);
        if (!(near_ > 0 && far_ > near_ && angle > 0 && shape > 0)) continue; int row = -1; bool sight = false, right = false; const u8* t = m + at_().table;
        for (u32 r = 0; r < kRows; r++) if ((count == 1) == (r % 4 == 0) && row_was[r][0] > 0) { if (same(rf(t + r * 16), angle, 0.01f) && same(rf(t + r * 16 + 4), shape, 0.002f)) right = true; if (!same(row_was[r][1], shape, 0.002f)) continue; if (same(row_was[r][0], angle, 0.01f)) { row = (int)r; sight = false; break; } if (row < 0) row = (int)r, sight = true; }
        if (right || row < 0) continue; const u8* now = m + at_().table + row * 16; const float a = sight ? angle : rf(now), s = rf(now + 4);      // through a sight the angle is the zoom's own
        wf(m + at + 0xA8, a); wf(m + at + 0xB0, s); if (Soft& z = soft[v]; z.goal > 1) z.hip = rf(now), z.shape = s, remake(c, m, block, across_at(z), s); else { Ppu k = c; k.r[3] = block; k.f[1] = near_; k.f[2] = far_; k.f[3] = a; k.f[4] = s; k.f[5] = k.f[6] = 0; g_code[(at_().make_lens - g_code_begin) / 4](k, m); } log("view %u: %.2f degrees across, shape %.3f%s", v + 1, a, s, sight ? ", through a sight" : "");
    }
}
// How much of the open view is seen: tan of half the angle now / tan of half the angle without a sight, out of the lens the picture is made with, so it holds for each step of a zoom, every field of view and shape of the picture. 1: no sight
float wide_seen(const u8* m, u32 view, double& slowed) {      // slowed: in: the game's own part for the stick (angle now / angle without a sight x what the weapon slows); out: what the weapon slows
    const u32 count = std::clamp<u32>(m[at_().count], 1, 4), first_view = (u32)ld32(m + at_().views); if (view >= count || !first_view) return 1; const float now = std::fabs(rf(m + at_().cameras + view * kCamera + 0x1180 + 0xC0)), shape = rf(m + first_view + view * 0x140 + 0xB0), angle = rf(m + first_view + view * 0x140 + 0xA8); const u8* t = m + at_().table; if (!(now > 0)) return 1;      // now: 1 / tan of half the angle across, with the sign of a mirrored axis
    for (u32 r = 0; r < kRows; r++) if (const float widest = rf(t + r * 16); (count == 1) == (r % 4 == 0) && widest > 0 && std::fabs(rf(t + r * 16 + 4) - shape) < 0.002f) { if (angle > 0) slowed = std::clamp(slowed * widest / angle, 0., 1.); return 1 / (now * std::tan(widest * 0.0087266463f)); }
    return 1;
}
void wide_picture(u8* m) {                                             // at every flip, on the game's thread
    one_plays = m[at_().count] <= 1 && game.where && game.where(0) != input::IN_MENU;
    const bool flat = in_match_program() && micros() - camera_at > 500000;      // the menus and films of that program are flat pictures of 16:9 that would only be stretched
    static float first[kRows][4], shape_now = k169, more_now = 1; static bool have; Asked a; { std::lock_guard l(asking); a = asked; } edges = a.edges;
    float shape = a.shape ? a.shape : window_shape.load(); if (!(shape > 0)) shape = shape_now; shape = std::clamp(shape, 4 / 3.f, 5.f); if (std::fabs(shape / k169 - 1) < 0.01f || flat || m[at_().count] > 1) shape = k169;      /* two to four players on one screen: their views fill 16:9 only, beside them it stayed white (until 27 December 2026) */ if (const float both = std::clamp(a.weapon * a.more, 0.4f, 3.f); both != weapon_more) { weapon_more = both; weapon_now(m); }      /* the weapon follows the field of view of the world, fov_weapon comes on top (the tester's way, and rule 5.12) */ if (shape == shape_now && a.more == more_now) return; u8* t = m + at_().table;
    if (!have) { for (u32 r = 0; r < kRows; r++) for (u32 k = 0; k < 4; k++) first[r][k] = rf(t + r * 16 + k * 4); if (first[4][0] != 82 || std::fabs(first[4][1] - 1.77f) > 0.001f) { static bool said; if (!said) log("the table of the views is not where it should be (%g, %g): the picture stays 16:9", first[4][0], first[4][1]); said = true; return; } have = true; }
    auto wider = [](float degrees, float k) { return std::atan(std::tan(degrees * 0.008726646f) * k) * 114.59156f; }; const float across = shape / k169, up = shape < k169 ? 1 / across : 1; shape_wide = across * up; shape_high = up; weapon_now(m);      // a picture that is higher than 16:9 keeps its angle across and shows more above and below
    if (!renew) for (u32 r = 0; r < kRows; r++) row_was[r][0] = rf(t + r * 16), row_was[r][1] = rf(t + r * 16 + 4);
    renew = true; for (u32 r = 0; r < kRows; r++) if (const float* f = first[r]; f[0] > 0) { const float w = wider(f[0], a.more * across * up);
        wf(t + r * 16, w); wf(t + r * 16 + 4, f[1] * across); wf(t + r * 16 + 8, wider(f[2], a.more * up)); wf(t + r * 16 + 12, std::min(w * 1.122f, 175.f)); }
    shape_now = shape; more_now = a.more; picture_shape = shape == k169 ? 0.f : shape; squeeze = shape == k169 ? 1.f : 1 / across; log("the picture is %.3f wide for a height of 1, field of view %.1f degrees across", shape, rf(t + 64));
}
static gpu::Flat shaped(const gpu::State& s, u32 primitive, std::span<const u32> words) {
    const float k = squeeze.load(std::memory_order_relaxed); if (k >= 1 || s(0x200) >> 16 != 1280) return {};
    if (primitive == 8 && s(0x1A0C) >> 31 && (s(0x1A04) & 3) == 2 && s(0x1A18) == 0x050002D0) return { k, (1 - k) / 2, true };      // films and the title pages of the levels: 1280 x 720 points that the processor has made in main memory. All else of this size lies in graphics memory
    if (primitive == 8 && words.empty() && (s(0x1740) & 0xFF) == 0x22 && !s(0xA74) && std::bit_cast<float>(s.constants[7][0]) == 640 && std::bit_cast<float>(s.constants[7][1]) == 360) return { k, (1 - k) / 2 };      // text: arrays of two floats, in points like the signs
    if (words.empty()) { if ((s(0x1740) & 0xFF) != 0x32) return {};     // three floats: the blur behind the menu has two shorts and finds the menu's constants still there
                                                                       // the pages of the pause menu: pieces of 100 x 100 points, sized by constant 32, in a picture without depth (constants 8 to 11: 2 / 1280 and 2 / 720 on the diagonal, nothing else)
        auto is = [&](u32 row, float x, float y, float z, float w) { const u32* p = s.constants[row]; auto near_ = [](u32 a, float b) { return std::fabs(std::bit_cast<float>(a) - b) < 1e-5f; }; return near_(p[0], x) && near_(p[1], y) && near_(p[2], z) && near_(p[3], w); };
        if (!is(8, 2 / 1280.f, 0, 0, 0) || !is(9, 0, 2 / 720.f, 0, 0) || !is(11, 0, 0, 0, 1)) return {}; auto long_ = [&](u32 row) { const u32* p = s.constants[row]; return (std::fabs(std::bit_cast<float>(p[0])) + std::fabs(std::bit_cast<float>(p[1]))) * 100; }; const float across = long_(32), up = long_(33);
        static const bool say = getenv("TMX_WIDE_SAY"); if (say && up > 400) { static u32 told[64], n; const u32 key = (u32)across << 16 | (u32)up; if (std::find(told, told + n, key) == told + n && n < 64) told[n++] = key, log("wide: a piece of the menu, %.1f x %.1f points", across, up); }
        if (across >= 1200) return {};                             // the frame round a page, 1280 x 720, fills the whole width
        for (auto [w, h] : { std::pair{ 900.f, 700.f }, { 1000.f, 700.f }, { 928.f, 728.f }, { 912.f, 512.f } }) if (std::fabs(across - w) < .5f && std::fabs(up - h) < .5f) return {};      // what lies behind its glass goes with it: the black ground (1000 wide on SKILL POINTS), the dark edge, the lines. Else the scene stood as two white strips between ground and frame (a player, 29 December 2026). With the scene to be seen the ground is 770 high (menu_pages.cpp, tall) and stays in the middle
        return { k, (1 - k) / 2 };
    }
    if (primitive != 8) return {}; u32 step = 0; for (u32 a = 0; a < 16; a++) if (s(0x1740 + a * 4) >> 4 & 15) step += 4; if (!step || words.size() % step) return {};
    float x0 = 1e9f, x1 = -1e9f; for (size_t i = 0; i < words.size(); i += step) { const float x = std::bit_cast<float>(words[i]); if (!(x > -4000 && x < 6000)) return {}; x0 = std::min(x0, x); x1 = std::max(x1, x); }
    if (x1 - x0 >= 1200 || x1 <= 2) return {};                         // it covers the whole picture (a fade, black bars), or its places are not points
    const float middle = (x0 + x1) / 2; return { k, !edges ? (1 - k) / 2 : middle < 1280 / 3.f ? 0 : middle > 1280 * 2 / 3.f ? 1 - k : (1 - k) / 2 };
}
}
