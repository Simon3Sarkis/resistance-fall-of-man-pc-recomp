// The weapons of opponents and allies at more than 30 pictures a second, campaign (29 December 2026). 3401B4 (weapon) takes a weapon through its states, one step with every picture: ready (2), fires, waits until its time is over (3, +364), ready. Every step costs a picture: 33 ms on
// the console, 4 at 240. So between two shots of an opponent lay 142 ms at 30, 116 at 60, 94 at 120 (facts/gaps104.py): a third more shots, and more damage. For everybody but a player there is now one step in each 1/30 s, and with it the time that has gone by since the last
// one: the clock's length of a picture is that long for the call. The player's own weapons fire alike at every rate and are left as they are. TMX_OTHERS_FIRE=0: as before
#include "game.h"
#include "rt.h"
#include <algorithm>
#include <cstdlib>
namespace tmx::rt { namespace {
constexpr u32 kWeapon = 0x3401B4, kPlayerOf = 0x293ED4, kThing = 0x24, kAsks = 0x390, kFire = 0xA0000, kPictures = 0x10330BD0; Fn* was; bool tell;      // kPlayerOf: the player that this thing is, or 0
// TMX_FIRE_TELL=1, a test: each step of each weapon of the others: its state before and after, the wait that is left, what its holder asks for
template <class F> void told(Ppu& c, u8* m, u32 thing, F&& f) { if (!tell) return f(); const u32 w = (u32)c.r[3], state = (u32)ld32(m + thing + 0xA0), asks = (u32)ld32(m + w + 0x390); const float left = (float)ldf(m + w + 0x364); f(); const u32 after = (u32)ld32(m + thing + 0xA0); if (state != 2 || after != 2 || asks) log("fire: %X %u > %u, %.4f > %.4f, asks %X, kind %X", w, state, after, (double)left, (double)ldf(m + w + 0x364), asks, (u32)ld32(m + w)); }
void weapon(Ppu& c, u8* m) {
    const CodeState& s = code_state(); const u32 who = (u32)c.r[3], thing = (u32)ld32(m + who + kThing); auto original = [&] { c.pad0 = 1; was(c, m); }; if (!thing || (!s.on[FPS] && !tell)) return original();
    { Ppu k = c; k.r[1] -= 0x800; k.r[3] = thing; k.pad0 = 0; g_code[(kPlayerOf - g_code_begin) / 4](k, m); if ((u32)k.r[3]) return original(); } if (!s.on[FPS]) return told(c, m, thing, original);
    struct Last { u32 who, seen, stepped, picture, asked, wants, given, since; }; static Last all[1024]; const u32 home = (who * 0x9E3779B1u) >> 22; u32 at = home; for (u32 i = 0; i < 8; i++) { const u32 k = (home + i) % 1024; if (all[k].who == who) { at = k; break; } if (s.number - all[k].seen > s.number - all[at].seen) at = k; } Last& l = all[at];      // two weapons with the same number: the next free place, else the one that has rested longest
    if (l.who != who || s.number - l.seen > 3) l = { who, s.number, s.number - 1, 0, 0, 0, s.number - 9, s.number };      // another weapon, or one that has rested
    // What the holder asks for (+390, fire and the second kind) is taken in every picture, as the weapon itself would. Within two steps it leaves out one picture: 1 of 2 at 30, 1 of 4 at 60, 1 of 8 at 240 (facts/asks104.py). So on the console a request comes in every other step, but
    // above 30 there would be one in each, and a gun fired after three steps instead of four. A request goes through in every other step at most; only a holder that has asked for more than three steps without a gap gets one in each
    const u32 picture = (u32)ld32(m + kPictures), asks = (u32)ld32(m + who + kAsks) & kFire; if (tell && asks) log("wish: %X picture %u step %u%s state %u kind %X", who, picture, s.number, s.tick ? " tick" : "", (u32)ld32(m + thing + 0xA0), (u32)ld32(m + who)); if (asks) { st32(m + who + kAsks, (u32)ld32(m + who + kAsks) & ~kFire); if (l.asked + 1 != picture && l.asked != picture) l.since = s.number; l.asked = picture; l.wants |= asks; }
    l.seen = s.number; if (!s.tick) return; const u32 n = std::clamp(s.number - l.stepped, 1u, 2u); l.stepped = s.number;
    if (l.wants) { if (s.number - l.since > 3 || s.number - l.given > 1) st32(m + who + kAsks, (u32)ld32(m + who + kAsks) | l.wants), l.given = s.number; l.wants = 0; }
    // Whole steps, not the sum of the pictures: that lies a hair below 1/30 s, and a wait of 0.1 s would take four steps instead of three. Times the clock's own speed (+0), which slow motion turns down, and never less than this picture is long (a PC that falls below 30)
    const u32 clock = (u32)ld32(m + (u32)ld32(m + (u32)c.r[2] - 0x7738) - 0x7FDC); const float step = (float)ldf(m + clock + 4), speed = std::clamp((float)ldf(m + clock), 0.f, 1.f); stf(m + clock + 4, std::max((float)n / 30.f * speed, step)); told(c, m, thing, original); stf(m + clock + 4, step);      // the same clock as in there
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); if (const char* e = getenv("TMX_OTHERS_FIRE"); (e && *e == '0') || program_now().name != "campaign") return; tell = getenv("TMX_FIRE_TELL") != nullptr; Fn*& f = g_code[(kWeapon - g_code_begin) / 4]; was = f; f = weapon; }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
} }
