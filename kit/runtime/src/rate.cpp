// The frame rate: [picture] fps = 30 (as on the console), any number up to RATE_MOST, display, unlimited (TMX_FPS). With 30 nothing is different: the game keeps two vertical syncs between its pictures itself.
// Otherwise the group FPS of the game's changes (patches.txt) is on: the game does not wait, what it counts in pictures goes by time, and rate_wait() holds the distance between two pictures.
// The game measures the time of every picture, so most of it runs right at any rate. TMX_SLOW=4 or 4@75 (tests): from second 0 or 75 on the time of the whole program goes 4 times slower, so every picture is ready in time.
#include "game.h"
#include "rt.h"
#include "rate.h"
#include "waits.h"
#include "turns.h"
#include <algorithm>
#include <bit>
#include <mutex>

namespace tmx::rt {
namespace { struct Slow { s64 real = INT64_MAX, game = 0; u32 before = 1, times = 1; }; }   // since the moment `real` the clock goes on from `game`, `times` slower; `before`: for a thread that read the clock just before the change
static const Slow* slow_first() { static Slow s; const char* e = getenv("TMX_SLOW"); u32 n = 1; double at = 0; if (!e || sscanf(e, "%u@%lf", &n, &at) < 1 || n < 2 || n > 16) return &s; LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); s.real = s.game = t.QuadPart + (s64)(at * f.QuadPart); s.times = n; return &s; }
static std::atomic<const Slow*>& slow() { static std::atomic<const Slow*> s{ slow_first() }; return s; }
static s64 slowed(const Slow& s, s64 ticks) { return ticks < s.real ? s.real == INT64_MAX ? ticks : s.game - (s.real - ticks) / s.before : s.game + (ticks - s.real) / s.times; }
s64 slowed(s64 ticks) { return slowed(*slow().load(), ticks); }
bool time_is_slowed() { return slow().load()->real != INT64_MAX; }
u32 time_slow() { const Slow& s = *slow().load(); if (s.times == 1 && s.before == 1) return 1; LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart < s.real ? s.before : s.times; }
void slow_set(u32 times) { LARGE_INTEGER t; QueryPerformanceCounter(&t); const Slow& s = *slow().load(); slow() = new Slow{ t.QuadPart, slowed(s, t.QuadPart), t.QuadPart < s.real ? s.before : s.times, times }; }   // a few times in a test
static std::atomic<u32> wanted{ 30 }; std::atomic<u32> flips_asked{ 0 }, flips_shown{ 0 };
static u32 screen_rate() { DEVMODEW m{}; m.dmSize = sizeof m; return EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &m) && m.dmDisplayFrequency > 1 ? m.dmDisplayFrequency : 60; }
// With vertical sync the display itself holds the pictures back, and our limit lies just above it: then up to two finished pictures wait for the display, and a hitch is not seen. With a limit of the display's own number the two clocks drift against each other, and this reserve comes and goes: 2 to 10 ms instead of 14
// (issue 11, 1 January 2027; alone on the PC both are even, beside another game 0 to 17 turns of the display were missed in 11 seconds with "144" and 0 to 2 with this). A lower number stays: whoever caps below the display wants the shorter way from the hand to the screen, or has a display with a variable rate
static constexpr u32 above_the_screen(u32 n, u32 screen, bool vsync) { const u32 near_by = screen / 50 ? screen / 50 : 1; return vsync && n >= screen && n < screen + near_by ? screen + near_by : n; }
static_assert(above_the_screen(144, 144, true) == 146 && above_the_screen(144, 143, true) == 145 && above_the_screen(143, 144, true) == 143 && above_the_screen(145, 144, true) == 146 && above_the_screen(146, 144, true) == 146);
static_assert(above_the_screen(144, 144, false) == 144 && above_the_screen(120, 144, true) == 120 && above_the_screen(72, 144, true) == 72 && above_the_screen(160, 144, true) == 160);      // without vertical sync, or far from the display: as it was asked for
static_assert(above_the_screen(60, 60, true) == 61 && above_the_screen(60, 59, true) == 60 && above_the_screen(240, 240, true) == 244 && above_the_screen(240, 360, true) == 240 && above_the_screen(90, 90, true) == 91);
static bool vsync_asked() { const char* v = getenv("TMX_VSYNC"); return !v || atoi(v); }
static std::atomic<u32> most_now{ RATE_MOST };                           // `unlimited`: how close together pictures may come at the most; on a display of 240 turns with vertical sync a little more, for the same reason. It is the display that holds them back there
static u32 rate_from(const char* s, bool& ok) {
    ok = true; const u32 screen = screen_rate(); const bool sync = vsync_asked(); most_now = above_the_screen(rate_most(), screen, sync); if (!s || !*s) return 30; if (!_stricmp(s, "unlimited")) return 0; const bool display = !_stricmp(s, "display"); u32 n = display ? screen : (u32)std::max(0, atoi(s));
    if (n > RATE_MOST) { log("%s: more than %u pictures a second are not drawn", s, RATE_MOST); n = RATE_MOST; } ok = n >= 30; if (!ok) return 30; return display || n > 30 ? above_the_screen(n, screen, sync) : n;
}
u32 rate_now() { return wanted; }
// Only between two pictures, by the thread of the game: a step of the physics that began with one rate must end with it.
void rate_set(u32 fps) { wanted = fps; code_state().on[FPS] = fps != 30; code_state().part = 1; if (game.rate_changed) game.rate_changed(fps); log(fps == 30 ? "30 pictures a second, by the game's own clock" : fps ? "up to %u pictures a second" : "as many pictures a second as possible, at most %u", fps ? fps : RATE_MOST); }
bool rate_set(const char* text) { bool ok; u32 n = rate_from(text, ok); if (!ok) log("fps=%s is not a frame rate from 30 to %u, `display` or `unlimited`: 30 is used", text, RATE_MOST); rate_set(n); return ok; }
void rate_start() { { const char* e = getenv("TMX_SOUND_RING"); code_state().on[RING] = e && atoi(e) == 16; } rate_set(getenv("TMX_FPS")); }
static std::mutex ask_lock; static std::string ask_text; static int ask_vsync = -1; static std::atomic<bool> ask_there;
void rate_ask(const char* text, int vsync) { std::lock_guard l(ask_lock); if (vsync >= 0) ask_vsync = vsync; ask_text = text; ask_there = true; }
void rate_turn() { if (!ask_there) return; std::string t; { std::lock_guard l(ask_lock); t.swap(ask_text); ask_there = false; if (ask_vsync >= 0) _putenv_s("TMX_VSYNC", ask_vsync ? "1" : "0"); ask_vsync = -1; } rate_set(t.c_str()); }
// Even motion, for a game that calls moment_begins() at the start of each of its pictures; without that every picture is shown at once. Car and camera in a picture stand where they were when the picture before it began: `moment_before`. To the eye they move evenly if every picture comes out the same time after its moment.
// The delay is what 46 of the last 48 pictures needed until the card was done, at most 5 ms more than the middle one, and it changes by .2 ms a picture at most, unless it is wrong by more than 3 ms. Who comes later than that is shown at once.
static double moment, moment_before; static std::atomic<double> moments[64];
static double clock_now() { return (double)micros() / 1e6; }
static std::atomic<bool> moments_told; void moment_begins() { moments_told = true; moment_before = moment; moment = clock_now(); }
void rate_asked(u32 number) { moments[number % 64] = moment_before; }
double rate_moment(u32 number) { static const bool even = [] { const char* e = getenv("TMX_EVEN_PACE"); return !e || strcmp(e, "0"); }(); return wanted == 30 || !moments_told ? 0 : !even ? 0 : moments[number % 64].load(); }
void rate_hold(double from) {                                          // only one thread asks
    static double late[48], delay; static u32 n; double now = clock_now(), l = now - from; if (!(l > 0 && l < .1)) return; late[n++ % 48] = l; if (n < 48) return;
    double s[48]; std::copy(late, late + 48, s); std::sort(s, s + 48); double d = std::min(s[46], s[24] + .005); delay = std::abs(d - delay) > .003 ? d : delay + std::clamp(d - delay, -.0002, .0002);
    double at = from + delay; if (at - now > .0008) sleep_micros((u64)((at - now) * 1e6) - 700); while (clock_now() < at) _mm_pause();
}
// Even frame times at a limit. rate_wait() lets the game begin its pictures at even ticks, but a picture comes to the window when the card is done with it, and that is a different time after the tick for each. So a picture is kept until a fixed time after its tick.
// That time is what the slowest of the last 240 pictures needed and .4 ms more, but at most one step more than the middle one: this is the price. It grows at once when a picture comes too late (that one is late anyway, the ones after it keep the new distance), and shrinks by .02 ms a picture.
// Nothing is kept without a limit, at 30 (the game's own clock), while the PC does not reach the limit (more than half of the last 32 pictures had nothing to wait for; again when at most 4 had not), and for a picture that took more than one and a half steps to draw.
static std::atomic<int> even_on{ -1 }; static std::atomic<double> even_step{ 0 }; static double even_tick; static u32 even_late = ~0u; static bool even_good;      // the last three: only the thread of the graphics commands
static bool even_wanted() { int v = even_on; if (v < 0) { const char* e = getenv("TMX_EVEN_FRAMES"); int none = -1; even_on.compare_exchange_strong(none, e && atoi(e) == 1); v = even_on; } return v == 1; }
void even_set(bool on) { even_on = on; }
double EvenPace::delay_for(double late, double step_now, double most) {
    if (step_now != step) { *this = {}; step = step_now; } need[n++ % kLast] = late; const u32 have = std::min(n, kLast); double s[kLast]; std::copy(need, need + have, s); std::nth_element(s, s + have / 2, s + have);
    const double dearest = std::min(s[have / 2] + step, most * step), want = std::min(*std::max_element(s, s + have) + .0004, dearest);
    if (late > delay) delay = std::min(late, dearest); else if (want > delay) delay = std::min(want, delay + .0001); else delay = std::max(want, delay - .00002); return delay;
}
double even_moment() { if (!even_good || !even_wanted()) return 0; const double now = (double)micros() / 1e6; return now - even_tick > 1.5 * even_step ? 0 : even_tick; }
void even_hold(double tick, double most) {                             // only one thread asks
    static EvenPace pace; const double late = (double)micros() / 1e6 - tick; if (!(late > 0 && late < .2)) return; const double at = tick + pace.delay_for(late, even_step, most); const double rest = at - (double)micros() / 1e6;
    if (rest > .0008) sleep_micros((u64)(rest * 1e6) - 700); while ((double)micros() / 1e6 < at) _mm_pause();
}
static void even_flip(bool waited, u64 tick, u64 step) { even_late = even_late << 1 | !waited; const int late = std::popcount(even_late); if (!even_good && late <= 4) even_good = true; else if (even_good && late > 16) even_good = false; even_tick = (double)tick / 1e6; even_step = (double)step / 1e6; }
static std::atomic<u64> wish{ 0 };                                     // (until, in ms of micros()) << 16 | pictures a second
u32 rate_most() { static const u32 n = [] { const char* e = getenv("TMX_RATE_MOST"); const int x = e ? atoi(e) : 0; return x > 0 ? std::clamp((u32)x, 30u, 5000u) : RATE_MOST; }(); return n; }
void rate_wish(u32 most, u32 milliseconds) { wish = most ? (micros() / 1000 + std::min(milliseconds, 10000u)) << 16 | std::clamp(most, 30u, 1000u) : 0; }
static double given, before; static u64 give_way(u64 step, u64 now) {                              // microseconds from picture to picture: those of the limit, or of a wish for fewer pictures
    static u64 last; if ((double)step != before) given = 0; before = (double)step; u64 w = wish; double want = w && now / 1000 < w >> 16 ? std::max((double)step, 1e6 / (double)(w & 0xFFFF)) : (double)step, time = std::min((double)(now - last) / 1e6, .1); last = now;
    if (given <= 0 || want >= given) given = want; else given = std::max(want, given / (1 + .1 * time)); return (u64)given;
}
// The thread of the graphics commands, before the game hears that the picture is shown. The next picture is due one step after the last was due, or now if that has passed: a late picture does not make the next one short.
// TMX_EACH_SECOND=1: a line in the log for every second: how many pictures, and the longest time between two of them
static void each_second() { static const bool on = getenv("TMX_EACH_SECOND") != nullptr; if (!on) return; static u64 from, last, longest; static u32 n; const u64 now = micros(); if (!from) { from = last = now; return; } longest = std::max(longest, now - last); last = now; n++; if (now - from >= 1000000) { log("second: %.1f pictures, the longest took %.1f ms", n * 1e6 / (double)(now - from), longest / 1000.0); from = now; n = 0; longest = 0; } }
static u32 turns_each(double turns, u32 n) {                          // a picture for each so many turns of the screen; 0: the limit does not fit it
    if (!n) return turns <= rate_most() * 1.01 ? 1 : 0; const double m = std::round(turns / n); return m < 1 ? 1 : std::abs(turns / m - n) <= .025 * n ? (u32)m : 0;
}
static bool by_the_screen(u32 n) {                                     // turns.h: with vertical sync, where the screen's turns are known
    static TurnPace pace; static double step; static u32 each_before; const Turns t = time_is_slowed() ? Turns{} : turns_now(); const double now = (double)micros() / 1e6; const u32 each = t.step > 0 && !(wish && (u64)(now * 1e3) < wish >> 16) && given <= before * 1.001 ? turns_each(1 / t.step, n) : 0; if (!each) { pace.begin(); return false; }
    if (each != each_before || std::abs(t.step / step - 1) > .01) pace.begin(); each_before = each; step = t.step; const double at = pace.next(now, t, each, turn_was_held());
    if (at > now) { if (at - now > .0015) sleep_micros((u64)((at - now) * 1e6) - 1000); static const bool few = processors() <= 8; while ((double)micros() / 1e6 < at) { _mm_pause(); if (few) SwitchToThread(); } } return true;
}
void rate_wait() {
    flips_shown++; each_second(); static u64 due; u32 n = wanted; if (n != 30 && by_the_screen(n)) { due = 0; even_good = false; even_late = ~0u; return; } if (n == 30) { due = 0; even_good = false; even_late = ~0u; return; } u64 now = micros(); u64 step = 1000000 / (n ? n : most_now.load()); step = give_way(step, now);
    if (due > now + step) due = now;                                  // the rate was raised, or the clock is another
    const bool waits = due > now; if (due > now) { if (due - now > 1500) sleep_micros(due - now - 1000); static const bool few = processors() <= 8; while ((now = micros()) < due) { _mm_pause(); if (few) SwitchToThread(); } }
    due = (now > due + step / 2 ? now : due) + step; if (n) even_flip(waits, due - step, step); else { even_good = false; even_late = ~0u; }
}
void (*test_call)(Ppu& c, u8* m, u32 at) = nullptr;                   // tests: places of the group TEST
}
// What the changed places call (patches.txt: `first` and `instead`): the game knows them.
void tmx::code_hook(Ppu& c, u8* m, u32 at) {
    if (rt::game.code_hook && rt::game.code_hook(c, m, at)) return;
    if (rt::test_call) return rt::test_call(c, m, at);
    rt::stop("the game's code calls the runtime at %X, where nothing is planned", at);
}
