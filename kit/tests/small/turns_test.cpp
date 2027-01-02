// The clock of the screen and who goes by it (runtime/src/turns.h), with made-up screens and made-up pictures: no window, no card. tests/small/turns_test.py builds and runs it
#include "turns.h"
#include <cstdio>
#include <random>
using namespace tmx; using namespace tmx::rt; static int failed;
#define CHECK(x, ...) do { if (!(x)) { failed++; printf("WRONG (%d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static std::mt19937 dice(7); static double any() { return (dice() & 0xFFFFFF) / (double)0x1000000; }
struct Screen { double step, at; double t = 0; double turn_after(double x) const { return at + (std::floor((x - at) / step + 1e-6) + 1) * step; }
    std::vector<double> burst(const TurnClock& c, int n, double late, double much = 0) { t += c.agreed > 6 && !c.wrong ? .9 : .15; std::vector<double> v; for (int i = 0; i < n; i++) { t = turn_after(t); v.push_back(t + any() * late + (any() < .06 ? much : 0)); } return v; } };      // at first often, then once in a second, as turns.cpp does it
static double off(const TurnClock& c, const Screen& s, double at) { const double x = c.now.turn_before(at + s.step / 2); return std::abs(x - std::round((x - s.at) / s.step) * s.step - s.at); }
// a game: each picture takes work(i) from its beginning until it is shown; the window takes one at each turn and keeps three at most
struct Seen { double longest = 0, shortest = 1, delay = 0; int twice = 0, begun = 0; double seconds = 0; };
template <class F> static Seen play(const Screen& s, const Turns& k, u32 each, int n, F work, bool pace_on, int fill = 0, int from = 0) {
    TurnPace pace; double t = 1, before = 0, held = 0; std::vector<double> begin, on; double last_on = 0; Seen r; 
    for (int i = 0; i < n; i++) { if (i == n / 4) for (int q = 0; q < fill; q++) on.push_back(on.back() + s.step); if (pace_on && i >= from) t = std::max(t, pace.next(t, k, each, held)); const double b = t; if (i > n / 2) { if (before) { const double d = b - before; r.longest = std::max(r.longest, d), r.shortest = std::min(r.shortest, d); } } before = b;
        double ready = b + work(i); const double free = on.size() >= 2 ? on[on.size() - 2] : 0; held = std::max(0., free - ready); ready = std::max(ready, free); double x = s.turn_after(ready); if (!on.empty()) x = std::max(x, on.back() + s.step); on.push_back(x); begin.push_back(b); t = ready; if (i > n / 2) { r.delay += x - b; r.begun++; r.twice += x - last_on > s.step * (each + .5); } if (i == n / 2) r.seconds = -b; last_on = x; }
    r.seconds += before; r.delay /= r.begun; return r;
}
int main() {
    for (double hz : { 59.94, 60., 90., 119.88, 143.91, 165., 239.76 }) {
        Screen s{ 1 / hz, .0123 }; TurnClock c; const double set = 1 / std::round(hz); c.learn(s.burst(c, 40, .0003), set); CHECK(!c.good(), "%.2f: sure after one look", hz); for (int i = 0; i < 12; i++) c.learn(s.burst(c, 12, .0003, .003), set);
        CHECK(c.good() && std::abs(1 / c.now.step - hz) < .02, "%.2f: taken for %.3f", hz, c.now.step > 0 ? 1 / c.now.step : 0); CHECK(off(c, s, s.t + 3) < .0004, "%.2f: three seconds later %.2f ms beside the turn", hz, off(c, s, s.t + 3) * 1e3);
        for (int i = 0; i < 2; i++) c.learn(s.burst(c, 12, s.step * .99, s.step), set); CHECK(c.good(), "%.2f: two bad looks and the clock is gone", hz); for (int i = 0; i < 3; i++) c.learn(s.burst(c, 12, .0003), set); CHECK(c.good() && off(c, s, s.t + 1) < .0005, "%.2f: wrong after two bad looks", hz);
        Screen slow{ 1.2 / hz, 0, s.t }; for (int i = 0; i < 5; i++) c.learn(slow.burst(c, 12, .0003), set); CHECK(!c.good(), "%.2f: a screen that waits for the pictures is taken for a clock", hz); Screen half{ 2 / hz, 0, s.t }; for (int i = 0; i < 5; i++) c.learn(half.burst(c, 12, .0003), set); CHECK(!c.good(), "%.2f: the same with pictures at half the rate", hz);
        Screen other{ 1 / hz, s.at + s.step * .4, 0 }; TurnClock d; for (int i = 0; i < 9; i++) d.learn(s.burst(d, 12, .0003), set); other.t = s.t; for (int i = 0; i < 12; i++) d.learn(other.burst(d, 12, .0003), set); CHECK(d.good() && off(d, other, other.t) < .0004, "%.2f: the turns begin anew and the old ones are kept", hz);
    }
    { Screen s{ 1 / 143.91, .0123 }; TurnClock c; for (int i = 0; i < 400; i++) c.learn(s.burst(c, 12, .0003), 1 / 144.); s.step *= 1.00002; s.at = s.t; double worst = 0; for (int i = 0; i < 600; i++) { c.learn(s.burst(c, 12, .0003), 1 / 144.); if (i > 300) worst = std::max(worst, off(c, s, s.t)); } CHECK(c.good() && worst < .0005, "a clock that drifts is lost: %.2f ms", worst * 1e3); }
    const Screen s{ 1 / 143.91, 0 }; const Turns k{ s.step, 0 }; auto light = [](int) { return .002 + any() * .002; }; auto hitch = [](int i) { return i % 200 == 199 ? .016 : .002 + any() * .002; };
    { const Seen a = play(s, k, 1, 4000, light, false), b = play(s, k, 1, 4000, light, true); CHECK(b.longest - b.shortest < 1e-5, "light work, by the clock: %.2f to %.2f ms", b.shortest * 1e3, b.longest * 1e3); CHECK(a.delay > 2 * s.step && b.delay < 1.01 * s.step, "delay %.1f ms without, %.1f with", a.delay * 1e3, b.delay * 1e3); CHECK(!b.twice, "%d turns without a new picture", b.twice); printf("light: delay %.1f ms without, %.1f with\n", a.delay * 1e3, b.delay * 1e3); }
    { const Seen b = play(s, k, 1, 8000, hitch, true); CHECK(b.delay < 1.15 * s.step, "after a hitch the pictures wait in the row: %.1f ms", b.delay * 1e3); CHECK(b.twice >= 15 && b.twice <= 60, "a hitch costs %d turns in 20 hitches", b.twice); }
    { const Seen b = play(s, k, 1, 4000, light, true, 2); CHECK(b.delay < 2.01 * s.step, "the row is full for a reason that we do not see, and stays full: %.1f ms", b.delay * 1e3); }
    { const Seen b = play(s, k, 1, 240, light, true, 0, 60); CHECK(b.delay < 1.01 * s.step, "vertical sync switched on with a full row: still %.1f ms a second later", b.delay * 1e3); }
    for (double w : { .0075, .0083, .0102, .0151 }) { auto heavy = [w](int) { return w - .0005 + any() * .001; }; const Seen a = play(s, k, 1, 4000, heavy, false), b = play(s, k, 1, 4000, heavy, true); CHECK(b.seconds < a.seconds * 1.01, "a PC that needs %.1f ms a picture: %.1f s without, %.1f with", w * 1e3, a.seconds, b.seconds); CHECK(b.delay <= a.delay * 1.02, "%.1f ms a picture: delay %.1f without, %.1f with", w * 1e3, a.delay * 1e3, b.delay * 1e3); }
    { const Seen b = play(s, k, 2, 3000, light, true); CHECK(b.longest - b.shortest < 1e-5 && std::abs(b.longest - 2 * s.step) < 1e-5 && !b.twice, "every second turn: %.2f to %.2f ms, %d missing", b.shortest * 1e3, b.longest * 1e3, b.twice); }
    { const Seen b = play(s, k, 1, 4000, [&](int) { return s.step * .93 + any() * s.step * .06; }, true); CHECK(b.delay < 2.01 * s.step && b.twice < 3, "work that nearly fills a turn: delay %.1f ms, %d turns empty", b.delay * 1e3, b.twice); }
    printf("%d wrong\n", failed); return failed != 0;
}
