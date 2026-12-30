// The hoses of the hybrids at more than 30 pictures a second, campaign (30 December 2026). 1582E4 moves one hose for one picture. A hose is a chain of up to 32 points: places at +80, those of the step before at +592 (the difference is the speed), a step of 1/48 s with every picture, however long
// the picture lasted: at 120 a hose lived four times as fast as on the console, and one that had burst whipped about. Shorter steps do not cure it: most of the braking and stiffness comes from the links and counts by steps, not by time.
// So the game's own step stays whole and is done as often as at 30: when a full 1/30 s has come together. The pictures between draw the hose on its way from the last step but one to the last (1/30 s late), and its ends sit on the body as it is now: the rest of the hose is moved along with them.
// Outside of the call the memory always holds what the last step left, so hits and explosions (154814, 155DD4) meet what they meet on the console. A picture between two steps goes the way that the game has for a resting hose: it draws and does not move.
// At 30 nothing is touched; one slow picture among fast ones is a step like any other. Hoses far away (+4924: 1 and 0) hang without speed, they stay as they are. TMX_HOSES=0: as before
#include "game.h"
#include "rt.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace tmx::rt { namespace {
constexpr u32 kHoses = 0x103120C0, kPoints = 80, kEnds = 4112, kKind = 4472, kOwner = 4488, kWhole = 4508, kLinks = 4520, kLinksCount = 4544, kState = 4924, kCount = 4934, kBurst = 4936, kUsed = 4939, kStill = 4943, kMoved = 4946, kMost = 256;      // kEnds: where the body holds it, two matrices. kStill .. kMoved: does not move, sleeps, -, the body has moved
struct Point { float x, y, z; }; struct Hose { u64 owner; u32 kind, count, slow; float full, since; bool known; Point from[32], to[32]; };      // slow: pictures of 1/30 s or longer in a row; full: how much of the next 1/30 s has gone by; from, to: the last two steps
Hose hoses[kMost]; bool cure = true; struct Call { Hose* hose; bool between, seen, close; u8 points[1024], ends[128], marks[4]; } now;
Fn *hose_was, *state_was, *follow_was, *burst_was, *steam_was, *rest_was, *draw_was;
void read(u8* m, u32 a, Point* p, u32 n) { for (u32 i = 0; i < n; i++) p[i] = { (float)ldf(m + a + i * 16), (float)ldf(m + a + i * 16 + 4), (float)ldf(m + a + i * 16 + 8) }; }
void hose(Ppu& c, u8* m) {
    const CodeState& s = code_state(); const u32 h = (u32)c.r[3], base = (u32)ld32(m + kHoses), size = (u32)ld32(m + kHoses + 4), i = size && h >= base ? (h - base) / size : kMost; const float part = (float)s.part; now.hose = nullptr;
    if (i >= kMost) { c.pad0 = 1; return hose_was(c, m); }
    Hose& a = hoses[i]; a.slow = part >= 1 ? std::min(a.slow + 1, 99u) : 0; if (!cure || !s.on[FPS] || part <= 0 || (part >= 1 && (!a.known || a.slow > 8))) { a.known = false; c.pad0 = 1; return hose_was(c, m); }
    const u64 owner = ld64(m + h + kOwner); const u32 kind = (u32)ld32(m + h + kKind), n = std::min<u32>(ld8(m + h + kCount), 32); if (a.owner != owner || a.kind != kind || a.count != n) { a.owner = owner; a.kind = kind; a.known = false; }
    if (a.known) { Point p[32]; read(m, h + kPoints, p, n); for (u32 k = 0; k < n; k++) { a.from[k].x += p[k].x - a.to[k].x; a.from[k].y += p[k].y - a.to[k].y; a.from[k].z += p[k].z - a.to[k].z; a.to[k] = p[k]; } }      // moved from outside (a hit) since the last picture: seen at once, as on the console
    else a.full = 1, a.since = 0;
    a.full += a.known ? part : 0; a.since += (float)c.f[1]; now.hose = &a; now.between = a.known && a.full < .9999f; now.seen = now.close = false; if (now.between) { memcpy(now.points, m + h + kPoints, 1024); memcpy(now.ends, m + h + kEnds, 128); memcpy(now.marks, m + h + kStill, 4); } else c.f[1] = a.since;
    c.pad0 = 1; hose_was(c, m); now.hose = nullptr; if (!now.seen || !now.close || !ld8(m + h + kUsed)) { a.known = false; return; }      // gone, or far away
    if (now.between) { memcpy(m + h + kPoints, now.points, 1024); memcpy(m + h + kEnds, now.ends, 128); memcpy(m + h + kStill, now.marks, 4); return; }
    a.full = std::clamp(a.full - 1, 0.f, .9999f); a.since = 0; a.known = true; a.count = std::min<u32>(ld8(m + h + kCount), 32); read(m, h + kPoints, a.to, a.count);
}
void state(Ppu& c, u8* m) {                                              // 1581B0: chooses near or far. Then it is known whether this hose has a step to do; without one it is told to rest for this picture
    const u32 h = (u32)c.r[3]; c.pad0 = 1; state_was(c, m); if (!now.hose) return; now.seen = true; now.close = ld32(m + h + kState) == 2; if (!now.close) now.between = false; if (now.between) st8(m + h + kMoved, 0), st8(m + h + kStill, 1);
}
template <Fn** was> void step_only(Ppu& c, u8* m) { if (now.hose && now.between) return; c.pad0 = 1; (*was)(c, m); }
void draw(Ppu& c, u8* m) {
    const u32 h = (u32)c.r[3]; if (!now.hose || !now.close) { c.pad0 = 1; return draw_was(c, m); }
    Hose& a = *now.hose; const u32 n = std::min<u32>(ld8(m + h + kCount), 32); Point is[32], p[32]; read(m, h + kPoints, is, n); const Point* to = now.between ? a.to : is; const float by = now.between ? a.full : std::clamp(a.full - 1, 0.f, .9999f);
    if (!now.between) {      // a step was done: the one before is where the hose comes from now. A burst has put a point behind the loose one
        if (!a.known) std::copy(is, is + n, a.from); else if (n == a.count) std::copy(a.to, a.to + n, a.from); else if (const u32 loose = ld8(m + h + kBurst); n == a.count + 1 && loose < n) for (u32 k = 0; k < n; k++) a.from[k] = a.to[k > loose ? k - 1 : k]; else std::copy(is, is + n, a.from);
    }
    for (u32 k = 0; k < n; k++) { const Point &f = a.from[k], &t = to[k]; const float x = t.x - f.x, y = t.y - f.y, z = t.z - f.z; p[k] = x * x + y * y + z * z > 1 ? t : Point{ f.x + x * by, f.y + y * by, f.z + z * by }; }      // more than a metre in one step: put there, not flown there
    const u32 links = (u32)ld32(m + h + kLinksCount); for (u32 l = 0; l < std::clamp<u32>(links, 1, 2); l++) {
        const u32 at = h + (links ? kLinks + l * 12 : kWhole), first = (u32)ld32(m + at), last = (u32)ld32(m + at + 4); const bool one = ld8(m + at + 8) != 0, two = ld8(m + at + 9) != 0; if (first >= last || last >= n || (!one && !two)) continue;
        const Point d1{ is[first].x - p[first].x, is[first].y - p[first].y, is[first].z - p[first].z }, d2{ is[last].x - p[last].x, is[last].y - p[last].y, is[last].z - p[last].z };
        for (u32 k = first; k <= last; k++) { const float w = !two ? 0 : !one ? 1 : (float)(k - first) / (float)(last - first); p[k].x += d1.x * (1 - w) + d2.x * w; p[k].y += d1.y * (1 - w) + d2.y * w; p[k].z += d1.z * (1 - w) + d2.z * w; }
        if (one) p[first] = is[first], p[first + 1] = is[first + 1]; if (two) p[last] = is[last], p[last - 1] = is[last - 1];      // the two points at a fixed end stand in the body
    }
    u8 keep[1024]; memcpy(keep, m + h + kPoints, n * 16); for (u32 k = 0; k < n; k++) stf(m + h + kPoints + k * 16, p[k].x), stf(m + h + kPoints + k * 16 + 4, p[k].y), stf(m + h + kPoints + k * 16 + 8, p[k].z);
    c.pad0 = 1; draw_was(c, m); memcpy(m + h + kPoints, keep, n * 16);
}
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); if (program_now().name != "campaign") return; if (const char* e = getenv("TMX_HOSES"); e && *e == '0') { cure = false; return; } auto take = [](u32 a, Fn*& old, Fn* mine) { Fn*& f = g_code[(a - g_code_begin) / 4]; old = f; f = mine; };
    take(0x1582E4, hose_was, hose); take(0x1581B0, state_was, state); take(0x14E828, follow_was, step_only<&follow_was>); take(0x156F08, burst_was, step_only<&burst_was>); take(0x1532B8, steam_was, step_only<&steam_was>); take(0x14ED04, rest_was, step_only<&rest_was>); take(0x14FFAC, draw_was, draw);
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
} }
