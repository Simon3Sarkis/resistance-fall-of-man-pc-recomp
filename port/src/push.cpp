// The name of this file has to come after game.cpp in the alphabet (letters.cpp says why).
// The player thrown away while running against uneven walls or over rubble at high rates (found in the second game 2 on 1 January 2027, the person the port is for's own report there; this game has the same lines). 2AA7BC moves the player in every picture: speed (+240, and +256 from outside) times the length of the picture,
// then out of what they stick in. Then it makes their real speed (+272) out of new place minus old place by the length of the picture, WITH the push in it, and 2AB0A8 runs on with that (+240 = +272). Out of a step of 10 cm came 3 m/s at 30 pictures a second, 24 at 240.
// Here: the push may take away speed against it as before, down to nothing, but give no more than it would at 30. At 30 nothing is changed. OFF, only with TMX_PUSH=1: in this game nobody was ever seen thrown (1 January 2027, 30 to 300 pictures a second), and something that moves and pushes the player would give less speed than on the console. TMX_PUSH_TELL=1, a test: says what was taken off
#include "game.h"
#include "rt.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace tmx::rt { namespace {
Fn* was; u32 kTime, kBody;                                            // kTime: pace of the clock, length of the picture, one by it; kBody: where the player has their body, at +208 of which a pace of its own stands
struct Way { float x, y, z; }; float f32(const u8* m, u32 at) { const u32 v = (u32)ld32(m + at); float f; memcpy(&f, &v, 4); return f; } Way way(const u8* m, u32 at) { return { f32(m, at), f32(m, at + 4), f32(m, at + 8) }; }
constexpr u32 kLasts = 40; struct Push { float at, l, gave; }; struct Last { u32 who = 0, n = 0; float age = 0; u64 seen = 0; Push of[kLasts]; } lasts[4];      // the pushes of the last 1/30 s, for each player on the screen
Last& last_of(u32 p) { const u64 now = micros(); Last* z = nullptr; for (Last& x : lasts) if (x.who == p) z = &x; if (!z) { z = lasts; for (Last& x : lasts) if (x.seen < z->seen) z = &x; *z = {}; z->who = p; } if (now - z->seen > 200000 || z->age > 1000) z->age = 0, z->n = 0; z->seen = now; return *z; }
void move(Ppu& c, u8* m) {
    const u32 p = (u32)c.r[3]; const Way out = way(m, p + 256); c.pad0 = 1; was(c, m);      // +288: the function writes +256 there and adds the push to it
    static const bool on = [] { const char* e = getenv("TMX_PUSH"); return e && atoi(e); }(), tell = getenv("TMX_PUSH_TELL") != nullptr; const Way sum = way(m, p + 288); const u32 body = (u32)ld32(m + p + kBody); if (!body) return;
    const float own_pace = f32(m, body + 208), by = f32(m, kTime + 8) * own_pace, pace = f32(m, kTime), limit = (pace > 0.01f ? 30 / pace : 30) * own_pace;      // in slow motion the console has more than 30 pictures a second of the game's time
    if (tell) { static float last = -1; if (std::fabs(pace - last) > 0.05f) { last = pace; log("push: pace of the clock %.3f, step %.5f, one by it %.2f, limit %.1f", pace, f32(m, kTime + 4), by, limit); } }
    if (!(by > limit * 1.02f) || !(limit >= 1) || by > 5000) return; Last& z = last_of(p); z.age += 1 / by;
    const Way push{ sum.x - out.x, sum.y - out.y, sum.z - out.z }; const float l = std::sqrt(push.x * push.x + push.y * push.y + push.z * push.z); if (!(l > 1e-5f && l < 20)) return;
    const Way n{ push.x / l, push.y / l, push.z / l }, speed = way(m, p + 272); const float now = speed.x * n.x + speed.y * n.y + speed.z * n.z, own = now - l * by;      // own: their speed that way without the push
    while (z.n && z.age - z.of[0].at > 1 / limit) { for (u32 i = 1; i < z.n; i++) z.of[i - 1] = z.of[i]; z.n--; }      // in a narrow gap each picture pushes again; the console has one push in 1/30 s. So all of that time together give no more than the largest of them would there
    float largest = l, given = 0; for (u32 i = 0; i < z.n; i++) { largest = std::max(largest, z.of[i].l); given += z.of[i].gave; }
    const float may = std::min(std::max(largest * limit - given, 0.f), l * limit), most = std::max(own, 0.f) + (own >= 0 ? may : std::max(may + own, 0.f)), gave = std::max(std::min(now, most) - std::max(own, 0.f), 0.f); if (z.n == kLasts) { for (u32 i = 1; i < z.n; i++) z.of[i - 1] = z.of[i]; z.n--; } z.of[z.n++] = { z.age, l, gave }; if (!(now > most)) return;
    const float off = now - most; if (tell && off > 1) { static u32 told; if (told++ < 400) log("push: %.3f m out of something in a picture of %.2f ms gives %.1f m/s, at 30 it would be %.1f (push %.3f %.3f %.3f)%s", l, 1000 / by, now, most, push.x, push.y, push.z, on ? "" : ", left as it is"); }
    if (!on) return; stf(m + p + 272, speed.x - n.x * off); stf(m + p + 276, speed.y - n.y * off); stf(m + p + 280, speed.z - n.z * off);
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); const int k = program_now().name == "campaign" ? 0 : extra_runs ? 2 : 1; static const u32 kMove[3] = { 0x2AA7BC, 0x2E4668, 0x2FC6C8 }, kPace[3] = { 0x10330B70, 0x103B44F0, 0x103B9070 }; kTime = kPace[k]; kBody = k == 2 ? 16084 : 16020; Fn*& f = g_code[(kMove[k] - g_code_begin) / 4]; was = f; f = move; }
[[maybe_unused]] const bool started = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
} }
