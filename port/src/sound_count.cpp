// Test only (TMX_SOUND_TELL=1, campaign): how often the game starts and stops sounds and asks whether one still plays, and how often a sound that has only just begun is taken for finished or stopped at once.
// Another game asked that in every picture and began the sound anew each time, because above 30 pictures a second the sound library had not begun it yet. The three are methods of the game's own class "sound" (called by table only); +68: the library's number of the sound that plays
#include "game.h"
#include "rt.h"
#include <cstdlib>
#include <algorithm>
#include <mutex>
#include <string>
#include <vector>
#include <unordered_map>
namespace tmx::rt { namespace {
constexpr u32 kStart = 0xD3B1C, kStop = 0xD33D0, kPlays = 0xD3478; Fn *start_was, *stop_was, *plays_was; std::mutex one; std::unordered_map<u32, u64> begun; u32 starts, refused, stops, stopped_young, asked, over_young; u64 next; struct One { u32 starts, refused, young, close, by, way[5]; u64 last; }; std::unordered_map<u64, One> each; std::unordered_map<u32, u64> which;      // each: by bank and number of the sound. close: begun anew within 50 ms. by: who asked last
// D1DA8: "play the sound of this number": who in the game asks, and how often. Told with the ten seconds
constexpr u32 kPlay = 0xD1DA8; Fn* play_was; struct Way { u32 n; u64 last; u32 close; }; std::unordered_map<std::string, Way> ways;
void play(Ppu& c, u8* m) {
    char t[160]; int k = snprintf(t, sizeof t, "%u from %X", (u32)c.r[3], (u32)c.lr); u32 f = (u32)c.r[1]; for (int i = 0; i < 6; i++) { f = (u32)ld64(m + f); if (f < 0x10000) break; k += snprintf(t + k, sizeof t - k, " < %X", (u32)ld64(m + f + 16)); }
    { const u64 now = micros(); std::lock_guard hold(one); Way& w = ways[t]; w.n++; w.close += now - w.last < 50000; w.last = now; } c.pad0 = 1; play_was(c, m);
}
void tell(u64 now) {
    if (now < next) return; if (next) log("sounds in 10 s: %u started (%u refused), %u stopped (%u younger than 50 ms), asked %u times whether one plays (%u times no within 50 ms of its start)", starts, refused, stops, stopped_young, asked, over_young);
    std::vector<std::pair<u64, One>> v(each.begin(), each.end()); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second.starts > b.second.starts; }); if (next) for (size_t i = 0; i < v.size() && i < 6; i++) if (const One& o = v[i].second; o.starts > 9) log("  sound %X:%u: %u started, %u refused, %u within 50 ms of the one before, %u over within 50 ms; asked from %X < %X < %X < %X < %X < %X", (u32)(v[i].first >> 32), (u32)v[i].first, o.starts, o.refused, o.close, o.young, o.by, o.way[0], o.way[1], o.way[2], o.way[3], o.way[4]);
    std::vector<std::pair<std::string, Way>> y(ways.begin(), ways.end()); std::sort(y.begin(), y.end(), [](auto& a, auto& b) { return a.second.n > b.second.n; }); if (next) for (size_t i = 0; i < y.size() && i < 8; i++) if (y[i].second.n > 9) log("  asked %u times, %u within 50 ms: sound %s", y[i].second.n, y[i].second.close, y[i].first.c_str()); ways.clear();
    each.clear(); if (which.size() > 20000) which.clear(); next = now + 10000000; starts = refused = stops = stopped_young = asked = over_young = 0; if (begun.size() > 20000) begun.clear();
}
bool young(u32 n, u64 now) { const auto f = begun.find(n); if (f == begun.end()) return false; const bool y = now - f->second < 50000; begun.erase(f); if (const auto w = which.find(n); y && w != which.end()) each[w->second].young++; return y; }
void start(Ppu& c, u8* m) { const u32 at = (u32)c.r[3], by = (u32)c.lr; const u64 key = (u64)(u32)ld32(m + at + 8) << 32 | (u16)ld32(m + at + 4); c.pad0 = 1; start_was(c, m); const u32 n = (u32)ld32(m + at + 0x68); const u64 now = micros(); std::lock_guard hold(one); starts++; One& o = each[key]; o.starts++; o.by = by; { u32 f = (u32)c.r[1]; for (u32& w : o.way) { f = (u32)ld64(m + f); if (f < 0x10000) { w = 0; break; } w = (u32)ld64(m + f + 16); } } o.close += now - o.last < 50000; o.last = now; if (n) begun[n] = now, which[n] = key; else refused++, o.refused++; tell(now); }
void stop(Ppu& c, u8* m) { const u32 n = (u32)ld32(m + (u32)c.r[3] + 0x68); c.pad0 = 1; stop_was(c, m); const u64 now = micros(); std::lock_guard hold(one); stops++; stopped_young += young(n, now); tell(now); }
void plays(Ppu& c, u8* m) { const u32 n = (u32)ld32(m + (u32)c.r[3] + 0x68); c.pad0 = 1; plays_was(c, m); const bool no = !(u32)c.r[3]; const u64 now = micros(); std::lock_guard hold(one); asked++; if (no) over_young += young(n, now); tell(now); }
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); if (!getenv("TMX_SOUND_TELL") || program_now().name != "campaign") return; auto over = [](u32 at, Fn*& was, Fn* now) { Fn*& f = g_code[(at - g_code_begin) / 4]; was = f; f = now; }; over(kStart, start_was, start); over(kStop, stop_was, stop); over(kPlays, plays_was, plays); over(kPlay, play_was, play);
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
} }
