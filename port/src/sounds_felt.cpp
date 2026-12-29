// Haptics out of the game's own effects (the person the port is for, 28 December 2026: "make sure the haptic feedback can detect everything so it feels real"). The console's game never vibrates: it is from 2006, and there is no call for it in the program.
// What sounds is played by SCREAM, Sony's sound library: a table of voices, 0x200 bytes each, 192 of them (those behind belong to the other loudspeakers), and three small functions begin a voice, let it go and stop it. They are listened to here, so every beginning is seen exactly once; how loud a voice is meanwhile is read once a picture.
// All voices of this table play effects out of the level's bank; music and speech are streams with a table of their own and stay out. What is made of them: felt.h in the kit.
//   +04 speed (of 48000 samples a second)   +14 -1: no loop   +1C the sound (Sony's ADPCM)   +20 where it goes on   +24 its bytes   +94, +A8 loudness left and right (can be negative: turned round)
// Loudness in the first streets of York (work/resistance1/facts/voices_rec.py): the player's own rifle 0.14, a fight some streets away 0.001 to 0.03
// The name of this file begins with s on purpose: game.cpp sets game.code_ready plainly, and what was hung in before it (by the alphabet) would be lost
#include "game.h"
#include "rt.h"
#include "input.h"
#include <atomic>
#include <cmath>
#include <cstring>
#include <utility>
#include <string>
namespace tmx::rt { bool several_here(); std::atomic<u64> own_shot;                      // when the player fired last: game.cpp, triggers()
namespace {
constexpr u32 VOICES = 192, SIZE = 0x200; Fn *begin_was, *go_was, *stop_was; struct Was { std::atomic<bool> on{ false }; float left = 0, right = 0, hz = 0; } was[VOICES]; std::atomic<u32> table; const bool tell = getenv("TMX_FELT_SAY") != nullptr;
u32 table_of(const Ppu& c, const u8* m) { if (!table) table = (u32)ld32(m + (u32)(c.r[2] - (program_now().name != "menu" ? 27644 : extra_runs ? 27296 : 27356))); return table; }      // 10372280 in the campaign
// The places 192 and 384 further on, for the other loudspeakers, are not used: they keep what an earlier sound left there. Taken in, a level began with a shaking that nothing in it made (28 December)
bool effect(const u8* sound) { static const u8 none[16]{}; return !memcmp(sound, none, 16); }      // every sound of a bank begins with an empty block (1,613 of 1,613). With 5.1 the streams of music and speech go through this table too: they do not, and stay out
void begin(Ppu& c, u8* m) {
    const u64 t0 = tell ? micros() : 0; const u32 i = (u32)c.r[3]; if (i < VOICES && input::sounds_wanted()) {
        const u8* v = m + table_of(c, m) + i * SIZE; Was& w = was[i]; const u32 at = (u32)ld32(v + 0x1C), bytes = (u32)ld32(v + 0x24), loop = (u32)ld32(v + 0x20); const bool on = (u32)ld32(v + 0x14) != ~0u && loop >= at; w.left = (float)ldf(v + 0x94); w.right = (float)ldf(v + 0xA8); w.hz = (float)ldf(v + 4) * 48000;
        if (at >= 0x40000000 && at + (u64)bytes <= 0x50000000 && effect(m + at)) { // Mine or the world's? What stands somewhere in the level comes with any loudness left and right, often turned round. The player's own weapon has no place: two voices begin in the same moment, one the mirror image of the other (0.141 0.081 and 0.081 0.141). In recordings of York, a walk
            // and a match that found every shot of the player's and nothing else (facts/felt_all.sh). One voice exactly in the middle: steps, reloading, the menu
            // Two weapons are made otherwise (the alien Auger, the shotgun): four voices or more without any place in one moment, together loud. In fifteen recordings that found their shots and nothing false in the streets of York (28 December)
            static struct One { u64 at; u32 voice; float left, right, hz; bool free, side, told; } last[16]; static u32 n; const u64 now = micros(); float mine = 0; const float l = w.left, r = w.right, big = std::max(l, r), low = std::min(l, r); const bool middle = low > 0 && big < low * 1.012f, side = low == 0 && big > .004f && !on, free = middle || side || (low > 0 && std::fabs(big / low - 1.732f) < .03f + .0009f / low);      // side: 5.1, one voice wholly left and one wholly right. There everything in the world is on one side only too, so it counts only with its own counterpart, equally loud and equally fast, and never what goes on and on (28 December)
            u32 who = ~0u; if (several_here()) if (const u32 h = input::who_holds(input::R1) | input::who_holds(input::L1)) who = h;      /* split screen: the shot is felt by who fires */ auto shot = [&](One& x) { if (!std::exchange(x.told, true)) input::sound_mine((int)x.voice, 1, who); mine = 1; own_shot = now; }; if (middle) mine = .4f; One me{ now, i, l, r, w.hz, free, side, false };
            if (free) { u32 many = 1; float sum = big, both[2]{ l > 0 ? l : 0, r > 0 ? r : 0 }; bool sides = side; for (auto& x : last) if (x.at && now - x.at < 2000 && x.free) { many++; sum += std::max(x.left, x.right); both[0] += std::max(x.left, 0.f); both[1] += std::max(x.right, 0.f); sides |= x.side; if (!middle && std::fabs(x.left - r) < .0011f && std::fabs(x.right - l) < .0011f && (!side || std::fabs(x.hz - w.hz) < 1)) shot(x); } if (many >= 4 && sum >= .2f && (!sides || std::min(both[0], both[1]) > .7f * std::max(both[0], both[1]))) for (auto& x : last) if (x.at && now - x.at < 2000 && x.free) shot(x); }
            me.told = mine >= 1; last[n++ % 16] = me; input::sound_begins((int)i, m + at, bytes, on ? loop - at : ~0u, w.hz, w.left, w.right, mine, mine >= 1 ? who : ~0u); w.on = true; if (tell && std::max(std::fabs(w.left), std::fabs(w.right)) > .02f) log("felt: voice %u sound %X, %u bytes, %.0f Hz, %.3f %.3f%s, mine %.1f", i, at, bytes, (double)w.hz, (double)w.left, (double)w.right, on ? ", goes on" : "", (double)mine); }
    }
    if (tell) if (const u64 t = micros() - t0; t > 200) log("felt: a beginning took %llu us", (unsigned long long)t);      // tests: the game's sound must never wait for us
    c.pad0 = 1; begin_was(c, m);
}
void end(u32 i) { if (i < VOICES && was[i].on.exchange(false)) input::sound_ends((int)i); } void go(Ppu& c, u8* m) { end((u32)c.r[3]); c.pad0 = 1; go_was(c, m); } void stop(Ppu& c, u8* m) { end((u32)c.r[3]); c.pad0 = 1; stop_was(c, m); }
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); if (const char* e = getenv("TMX_FELT"); e && *e == '0') return; input::sounds_heard(.035f, .22f); const bool menu = program_now().name == "menu";
    auto over = [](u32 at, Fn*& before, Fn* now) { Fn*& f = g_code[(at - g_code_begin) / 4]; before = f; f = now; }; over(!menu ? 0x5210AC : extra_runs ? 0x55D1F0 : 0x51ECDC, begin_was, begin); over(!menu ? 0x521128 : extra_runs ? 0x55D26C : 0x51ED58, go_was, go); over(!menu ? 0x521194 : extra_runs ? 0x55D2D8 : 0x51EDC4, stop_was, stop);
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
void felt_picture(const u8* m) {                                        // once a picture, from flip: who came nearer, went away, turned
    const u32 t = table; if (!t) return; const bool wanted = input::sounds_wanted(); for (u32 i = 0; i < VOICES; i++) {
        Was& w = was[i]; if (!w.on) continue; if (!wanted) { end(i); continue; } const u8* v = m + t + i * SIZE; const float left = (float)ldf(v + 0x94), right = (float)ldf(v + 0xA8), hz = (float)ldf(v + 4) * 48000;
        if (std::fabs(left - w.left) > .1f * std::fabs(w.left) + .002f || std::fabs(right - w.right) > .1f * std::fabs(w.right) + .002f || std::fabs(hz - w.hz) > .03f * w.hz) { w.left = left; w.right = right; w.hz = hz; input::sound_goes((int)i, hz, left, right); }
    }
}
}
