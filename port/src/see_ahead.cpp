// The next picture begins before the last one is drawn (TMX_AHEAD=1). The game asks the graphics card with little boxes which objects are hidden, reads the answers of picture N-1 at the beginning of picture N (91CA0) and stands still until they are there. On the
// console they were. Here they come when nearly all of N-1 is drawn, so the main thread and the drawing thread hardly ever worked at the same time: a picture took the sum of both instead of the longer one (25 December: 1 ms more in either made it 1.3 ms longer).
// Now the game goes on with what was found out one picture earlier, for the same box; a box that nobody knows counts as seen, which is what the game itself does with a number it has no answer for (916F8). At 60 pictures a second and more that is no older than on
// the console. If the answers are there in time, as with a limited rate, everything is as before. Never more than one picture is skipped: the answers of N-2 must be there.
// Numbers are given out anew in every picture (91730, 917E8, 91B34 return them), so an answer is kept by the content of its box. The memory of the answers is used again in every picture and can hold those of two: so they are taken as they are written
// (GameFunctions::reported). Now and then the game throws a finished picture
// away and the card never sees it. So a mark with the picture's number goes before its questions among the commands (91EA8 writes them), and the drawing thread notes what is really asked, in its order. Does an answer come that is not the next one, all this ends and the
// game waits as on the console.
// What was seen is not asked about in every picture, so an answer counts for a second. A wrong guess lasts one picture all the same: what is held for hidden is asked about again at once, and its true answer is there the next time.
#include "game.h"
#include "rt.h"
#include "waits.h"
#include <algorithm>
#include <atomic>
#include <deque>
#include <mutex>
#include <vector>
namespace tmx::rt {
namespace {
const u32 kState = 0x102A8818, kReports = 0x102A8974, kPicture = 0x102A268C;      // state: +0 how many numbers there are, +4 numbers given out, +8 view, +C ends of the views (this picture), +1C (the last one), +2C samples that count as seen, +30 the picture of the answers, +34 "seen" by number, +38 how many of these are valid, +3C usable
struct Picture { u32 number = 0, left = 0; bool closed = false; std::vector<u64> box; std::vector<u8> seen, guess; };      // guess: 0 none, 1 hidden, 2 seen
struct Known { u64 box, at; u32 picture; bool seen; }; Known known[1 << 16];
std::mutex mine; std::deque<Picture> pictures; std::deque<std::pair<u32, u32>> asked; u32 drawing;      // pictures: the last few, the newest is being made. asked: picture and number, by the drawing thread. drawing: the picture of the last mark
std::atomic<u32> answered; u32 making = 1; std::atomic<bool> broken; u8* memory;
struct { u32 exact, ahead, waited, boxes, unknown, hidden, right, hidden_wrong, seen_wrong, lost, inside; } count;
bool wanted() { static const bool on = [] { const char* e = getenv("TMX_AHEAD"); return e && (*e == '1' || *e == '2'); }(); return on; }
bool only_look() { static const bool on = [] { const char* e = getenv("TMX_AHEAD"); return e && *e == '2'; }(); return on; }      // tests: everything is counted, but the game waits
Picture* picture(u32 n) { for (Picture& p : pictures) if (p.number == n) return &p; return nullptr; }
Picture& now() { if (pictures.empty() || pictures.back().number != making) { pictures.emplace_back(); pictures.back().number = making; while (pictures.size() > 6) pictures.pop_front(); } return pictures.back(); }
void done(Picture& p) { if (p.closed && !p.left) { u32 a = answered; if (p.number > a) answered = p.number; } }
void trouble(const char* what, u32 a, u32 b) { if (!broken.exchange(true)) log("ahead: %s (%u, %u): from now on the game waits for its answers as on the console", what, a, b); }
Fn *point_was, *box_was, *bounds_was, *ask_was, *close_was, *wait_was;
u64 mixed(u64 h, u64 x) { h = (h ^ x) * 0x9E3779B97F4A7C15ull; return h ^ h >> 29; }
void given(Ppu& c, u64 box) { const u32 n = (u32)c.r[3] & 0xFFFF; if (n == 0xFFFF || broken) return; std::lock_guard l(mine); Picture& p = now(); if (p.box.size() <= n) { p.box.resize(n + 1); p.seen.resize(n + 1, 1); p.guess.resize(n + 1); } p.box[n] = box; }
u64 content(u8* m, u32 at, u32 bytes, u64 h) { for (u32 i = 0; i < bytes; i += 4) h = mixed(h, (u32)ld32(m + at + i)); return h; }
void point(Ppu& c, u8* m) { const u64 h = content(m, (u32)c.r[4], 16, 1 + ((u64)ld32(m + kState + 8) << 8)); c.pad0 = 1; point_was(c, m); given(c, h); }
void box(Ppu& c, u8* m) { const u64 h = content(m, (u32)c.r[4], 48, 2 + ((u64)ld32(m + kState + 8) << 8)); c.pad0 = 1; box_was(c, m); given(c, h); }
void bounds(Ppu& c, u8* m) { const u64 h = content(m, (u32)c.r[5], 12, content(m, (u32)c.r[4], 12, 3 + ((u64)ld32(m + kState + 8) << 8))); c.pad0 = 1; bounds_was(c, m); given(c, h); }
void ask(Ppu& c, u8* m) {                                              // the draws of all boxes of a view, each with its report
    if (const u32 n = (u32)c.r[4]; n && !broken) { std::lock_guard l(mine); Picture& p = now(); p.left += n; const u32 queue = (u32)ld32(m + 0x102A230C), at = (u32)ld32(m + queue + 8); st32(m + at, 0x00041800); st32(m + at + 4, 0x70000000 | (p.number & 15) << 24); st32(m + queue + 8, at + 8); }
    ask_was(c, m);
}
void mark(u32 number) { std::lock_guard l(mine); const u32 was = drawing; drawing = making - ((making - number) & 15); for (Picture& p : pictures) if (p.number > was && p.number < drawing && p.left) { count.lost++; if (count.lost == 1) log("ahead: picture %u was never drawn (%u after %u, %u is being made)", p.number, drawing, was, making); } }      // never 16 pictures behind
u32 number_at(u32 at) { u8* m = memory; if (!m) return ~0u; const u32 first = (u32)ld32(m + kReports); if (!first || at < first || at - first >= 0x10000) return ~0u; const u32 n = (at - first) / 16; return n < (u32)ld32(m + kState) ? n : ~0u; }      // the last 64 places belong to somebody else
void question(u32 at) { if (broken) return; const u32 n = number_at(at); if (n == ~0u) return; std::lock_guard l(mine); asked.push_back({ drawing, n }); }
void close(Ppu& c, u8* m) { memory = m; { std::lock_guard l(mine); Picture& p = now(); p.closed = true; done(p); making++; } c.pad0 = 1; close_was(c, m); }
void told(u32 at, u64 samples) {
    if (broken) return; const u32 n = number_at(at); if (n == ~0u) return; std::lock_guard l(mine); if (asked.empty() || asked.front().second != n) { if (!asked.empty()) trouble("an answer that is not the next one", n, asked.front().second); return; }
    const u32 number = asked.front().first; asked.pop_front(); Picture* p = picture(number); if (!p) return; const bool seen = samples > (u32)ld32(memory + kState + 0x2C);
    if (n < p->box.size()) { p->seen[n] = seen; Known& k = known[p->box[n] >> 48]; if (k.box == p->box[n] && k.picture == number) k.seen |= seen; else k = { p->box[n], micros(), number, seen }; if (const u8 g = p->guess[n]) { if ((g == 2) == seen) count.right++; else if (seen) count.hidden_wrong++; else count.seen_wrong++; } }
    if (p->left) p->left--; done(*p);
}
void wait(Ppu& c, u8* m) {
    memory = m; auto word = [&](u32 a) { return (u32)ld32(m + a); }; const u32 view = (u32)c.r[3], last = making - 1; static u64 since; if (const u64 t = micros(); t - since > 5000000) { std::lock_guard l(mine); if (since) log("ahead: %u times the answers were there, %u times the picture before had to do, %u times that was waited for too; %u boxes, %u of them not known, %u hidden; %u guesses right, %u seen but hidden, %u hidden but seen; %u pictures never drawn, %u written while they were read", count.exact, count.ahead, count.waited, count.boxes, count.unknown, count.hidden, count.right, count.seen_wrong, count.hidden_wrong, count.lost, count.inside); count = {}; since = t; }
    { const u32 q = word(0x102A230C), from = word(q), to = word(q + 4), at = commands_read(); if (at > word(q + 8) && at < to) {      /* at the beginning of them it waits for the next picture */ count.inside++; if (count.inside == 1) log("ahead: the drawing thread is at %X, in the commands %X to %X that are being written (at %X)", at, from, to, word(q + 8)); } }
    const u32 end = view < 4 ? word(kState + 0x1C + view * 4) : 0; bool there; { std::lock_guard l(mine); there = answered >= last || !picture(last); }
    if (!wanted() || broken || view > 3 || !end || word(kState + 0x30) != word(kPicture) - 1) { c.pad0 = 1; wait_was(c, m); return; }
    if (there || only_look()) { count.exact++; c.pad0 = 1; wait_was(c, m); return; }
    if (answered + 1 < last) { count.waited++; const u64 begun = micros(); while (answered + 1 < last && !broken) { alignas(64) static u64 nothing[8]; rest_arm(nothing); rest((u64)(1.5 * ticks_per_micro)); if (micros() - begun > 200000) break; } }
    st32(m + kState + 8, view); st32(m + kState + 0x3C, 1); const u32 from = view ? word(kState + 0x38) : 0, seen = word(kState + 0x34); std::lock_guard l(mine); Picture* p = picture(last); count.ahead++; const u64 t = micros();
    for (u32 n = from; n < end; n++) { bool s = true; count.boxes++; if (p && n < p->box.size()) { const Known& k = known[p->box[n] >> 48]; if (k.box == p->box[n] && (k.picture + 1 >= last || t - k.at < 1000000)) s = k.seen; else count.unknown++; p->guess[n] = s ? 2 : 1; count.hidden += !s; } else count.unknown++; m[seen + n] = s; }
    st32(m + kState + 0x38, std::max(from, end));
}
void (*ready_was)();
void ready() {
    if (ready_was) ready_was(); if (program_now().name != "campaign" || !wanted()) return; auto over = [](u32 at, Fn*& was, Fn* f) { Fn*& t = g_code[(at - g_code_begin) / 4]; was = t; t = f; };
    over(0x91730, point_was, point); over(0x917E8, box_was, box); over(0x91B34, bounds_was, bounds); over(0x91EA8, ask_was, ask); over(0x9165C, close_was, close); over(0x91CA0, wait_was, wait); game.marked = mark; game.asked = question; game.reported = told; log("ahead: the next picture does not wait until the last one is drawn");
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
}
