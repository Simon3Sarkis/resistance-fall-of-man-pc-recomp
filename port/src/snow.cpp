// The falling snow at more than 30 pictures a second (found by a tester in level 110, 27 December 2026: "something just feels off"). A flake is a band from where it is now to where it was in the LAST PICTURE, seen from where
// the camera was then; the longer the band the fainter. At 240 a picture is an eighth as long, and 15,000 soft streaks became small bright dots. The game's part (C7764, multiplayer D5A54) works out for the job on an SPU (p32, multiplayer p13):
//   +10 wind (a second), +84 how fast they fall, +20 the way in this picture, +68 how fast the flakes swirl, +60 the step in this picture, +6C the length of this picture, +48 points to the camera's matrix now and, 40 further, that of the last picture
// Where the flakes ARE does not come from these (+0, +64), so nothing falls faster or slower. Here the four describe 1/30 s, however short the picture is, as on the console. While the clock stands (pause, photo mode) the camera "then" is the camera now.
#include "game.h"
#include "rt.h"
#include <tmx/spu.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace tmx::rt {
// WHICH boxes of air are filled with flakes. The SPU program (44C0) halves the 128 m round the camera six times, 64 m down to 2 m, throws away what the view does not touch, and after each step keeps the FIRST 160 boxes; the rest falls away without a
// word. It draws up to 15 m. The console's view needs 60 to 130 of the boxes of 4 m; a wide one or a wide screen up to 215 and more, and then a whole side of the picture is without snow, another one with every step and turn (a tester and
// the person the port is for, 28 December 2026: "disappearing when moving", "especially to the left and right side"). Here all of them are kept, in the game's own order, so that a view that needs fewer is filled exactly as before. Is there no room for all, the nearest stay.
namespace {
std::atomic<u32> room{ ~0u }; std::atomic<float> much{ 0 };                    // flakes that fit into the picture's memory, and flakes in a box, at the last look of the main program
float real(const u8* ls, u32 a) { u32 v; memcpy(&v, ls + a, 4); v = _byteswap_ulong(v); float f; memcpy(&f, &v, 4); return f; }
void real(u8* ls, u32 a, float f) { u32 v; memcpy(&v, &f, 4); v = _byteswap_ulong(v); memcpy(ls + a, &v, 4); }
u32 whole(const u8* ls, u32 a) { return (u32)_byteswap_ulong(*(const unsigned long*)(ls + a)); }
template <class C> u32 boxes(C& c, u8* ls) {                                   // instead of 44C0; planes of the view 20350 (6), middle 20330, camera 20340; the list goes to where 20250 says, 32 bytes a box, its length to 20230
    constexpr u32 MOST = 8192; struct Box { float x, y, z; }; static thread_local Box a[MOST], b[MOST]; Box *from = a, *to = b; u32 n = 1; from[0] = { real(ls, 0x20330), real(ls, 0x20334), real(ls, 0x20338) };
    const u32 list = whole(ls, 0x20250); if (list != 0x10000 || whole(ls, 0x201D0) > 0x1C000) return 0; constexpr u32 FIT = (0x1C000 - 0x10000) / 32;      // up to the table of random numbers
    float p[6][4]; for (u32 i = 0; i < 24; i++) p[i / 4][i % 4] = real(ls, 0x20350 + 4 * i);
    for (float half = 32; half >= 1; half *= 0.5f) {
        float reach[6]; for (u32 i = 0; i < 6; i++) reach[i] = p[i][3] + half * (std::fabs(p[i][0]) + std::fabs(p[i][1]) + std::fabs(p[i][2])); u32 k = 0;
        for (u32 i = 0; i < n; i++) for (u32 j = 0; j < 8 && k < MOST; j++) {
            const Box q{ from[i].x + (j & 1 ? half : -half), from[i].y + (j & 2 ? half : -half), from[i].z + (j & 4 ? half : -half) }; bool in = true; for (u32 s = 0; s < 6 && in; s++) in = p[s][0] * q.x + p[s][1] * q.y + p[s][2] * q.z + reach[s] >= 0; if (in) to[k++] = q;
        }
        std::swap(from, to); n = k;
    }
    if (static const bool say = getenv("TMX_SNOW_MUCH") != nullptr; say) { static std::atomic<u32> told; if (told++ % 300 == 0) log("snow: %u boxes, %.1f flakes in each, room for %u flakes", n, (double)much.load(), room.load()); }
    const u32 fit = std::min(FIT, (u32)((float)room.load() / (std::max(much.load(), 0.f) + 1)));
    if (n > fit) {                                                            // the nearest, still in the game's order
        static thread_local float d[MOST], e[MOST]; const Box eye{ real(ls, 0x20340), real(ls, 0x20344), real(ls, 0x20348) }; for (u32 i = 0; i < n; i++) { const float x = from[i].x - eye.x, y = from[i].y - eye.y, z = from[i].z - eye.z; d[i] = e[i] = x * x + y * y + z * z; }
        float last = -1; if (fit) { std::nth_element(e, e + fit - 1, e + n); last = e[fit - 1]; } u32 k = 0; for (u32 i = 0; i < n && k < fit; i++) if (d[i] <= last) from[k++] = from[i]; n = k;
    }
    for (u32 i = 0; i < n; i++) { const u32 at = list + 32 * i; real(ls, at, from[i].x); real(ls, at + 4, from[i].y); real(ls, at + 8, from[i].z); real(ls, at + 12, 1); }
    *(unsigned long*)(ls + 0x20230) = _byteswap_ulong(n); memset(ls + 0x20234, 0, 12); return spu::w0(c.r[0]) & 0x3FFFC;
}
[[maybe_unused]] const bool boxes_on = [] { const char* e = getenv("TMX_SNOW_BOXES"); if (e && *e == '0') return false; spu_snow = spu_snow_updated = boxes; return true; }();
}
void snow(Ppu& c, u8* m) {                                            // before C7AAC; r31: the snow, r20: which of up to four views
    { static const char* test = getenv("TMX_SNOW_MUCH"); const u32 w = (u32)c.r[31]; if (test && *test) { stf(m + w + 0x70, (float)atof(test)); for (u32 i = 0; i < 4; i++) stf(m + w + 0x30 + 4 * i, i == 3 ? 1.5 : 1); stf(m + w + 0x8C, 0.01); if (!(ldf(m + w + 0x88) > 0)) stf(m + w + 0x88, 15); if (!(ldf(m + w + 0x84) > 0)) stf(m + w + 0x84, 2); }      // for tests: a gust of that strength all the time, also where no snow falls
      const u32 heap = (u32)c.r[27], end = heap ? ld32(m + heap + 4) : 0, low = heap ? ld32(m + heap + 8) : 0; room = end > low + 4096 ? (end - low - 4096) / 32 : 0; much = (float)ldf(m + w + 0x70); }
    static const bool off = [] { const char* e = getenv("TMX_SNOW"); return e && *e == '0'; }(); if (off) return; constexpr float kThen = 1 / 30.f; constexpr u32 PAST = 64;
    static float length; static struct { struct { double at; float eye[16]; } p[PAST]; u32 n; double clock; } past[4];
    const u32 s = (u32)c.r[31], view = (u32)c.r[20] & 3, eyes = (u32)ld32(m + s + 0x48); auto& h = past[view]; if (!view) length = (float)ldf(m + s + 0x6C); if (!(length < kThen * 0.99f)) { h.n = 0; return; }
    if (!(length > 0)) h.n = 0;
    h.clock += length; auto& now = h.p[h.n++ % PAST]; now.at = h.clock; for (u32 i = 0; i < 16; i++) now.eye[i] = (float)ldf(m + eyes + 4 * i);
    for (u32 i = 0; i < 12; i += 4) stf(m + s + 0x20 + i, (float)(ldf(m + s + 0x10 + i) - (i == 4 ? ldf(m + s + 0x84) : 0)) * kThen); stf(m + s + 0x60, (float)ldf(m + s + 0x68) * kThen); stf(m + s + 0x6C, kThen);
    const double then = h.clock - kThen; u32 k = 1; const u32 most = std::min(h.n, PAST); while (k < most && h.p[(h.n - 1 - k) % PAST].at > then) k++; k = std::min(k, most - 1);      // the youngest that is old enough, and the one after it
    const auto& a = h.p[(h.n - 1 - k) % PAST]; const auto& b = k ? h.p[(h.n - k) % PAST] : a; const float part = b.at > a.at ? (float)std::clamp((then - a.at) / (b.at - a.at), 0., 1.) : 0; for (u32 i = 0; i < 16; i++) stf(m + eyes + 0x40 + 4 * i, a.eye[i] + (b.eye[i] - a.eye[i]) * part);
}
}
