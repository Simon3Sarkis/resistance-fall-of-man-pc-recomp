// With vertical sync the pictures go by the clock of the screen (turns.cpp, rate.cpp).
// Without that two clocks run side by side: the game draws as fast as it may, the finished pictures wait in a row for the screen, and the game is held back at some place in the middle of its work, each time another one. In the mean the rate is right, but one picture takes 2 ms and the next 14, and every picture is two or three turns old when it is seen.
// So we listen to the turns of the screen, and each picture of the game begins at the same moment after a turn. The row stays empty, and the time between two pictures is that of the screen.
#pragma once
#include <tmx/ppu.h>
#include <algorithm>
#include <cmath>
#include <vector>
namespace tmx::rt {
struct Turns {                                                        // seconds. step: from turn to turn; at: one of the turns; step 0: not known
    double step = 0, at = 0;
    double turn_before(double t) const { return at + std::floor((t - at) / step) * step; }
};
// Learns the turns from a few that were counted one after the other, again and again. We are told of a turn a little late, now and then much too late, and never too early: so the early ones count. How long a turn is comes from the way between two bursts that lie far apart.
struct TurnClock {
    static constexpr u32 kBad = 4;                                    // so many bursts in a row that do not fit: another screen, another rate, the PC slept, or a screen that waits for the pictures
    Turns now; u32 wrong = 0, agreed = 0; double from = 0, turns = 0;      // where the way began, so many turns ago
    bool good() const { return now.step > 0 && agreed >= 2; }
    void forget() { *this = {}; }
    void bad() { if (++wrong >= kBad || !agreed) forget(); }
    void learn(const std::vector<double>& t, double set) {            // set: from turn to turn as Windows says it. A screen that waits for the pictures (variable refresh rate) turns slower than that or unevenly: nothing to go by
        const size_t n = t.size(); if (n < 8) return bad(); std::vector<double> gap; for (size_t i = 1; i < n; i++) gap.push_back(t[i] - t[i - 1]); std::sort(gap.begin(), gap.end()); const double middle = gap[gap.size() / 2];
        if (!(set > 0) || std::abs(middle / set - 1) > .03) return bad();
        if (!now.step) { now.step = set; now.at = t[0]; }
        std::vector<double> off; double k = 0; for (double x : t) { k = std::round((x - now.at) / now.step); off.push_back(x - now.at - k * now.step); } std::sort(off.begin(), off.end()); const double o = off[n / 4];
        if (off[n * 3 / 4] - o > now.step * .3) return bad();
        if (agreed && std::abs(o) > now.step * .2) return bad();
        wrong = 0; now.at += k * now.step + o * (agreed > 3 ? .5 : 1.); if (!agreed++) { from = now.at; return; } turns += k; if (turns > 0) now.step = (now.at - from) / turns;
    }
};
// When the next picture of the game may begin. A picture that is late begins at once and the one after it is back in time; who is a whole turn late leaves that turn out and does not hurry after it.
// After a hitch one picture more waits in the row for the screen, and from then on all are seen one turn later. We count along, and when it stays so, one turn is left out.
struct TurnPace {
    static constexpr double kAfter = .1, kHeld = .3; static constexpr u32 kFull = 12, kMore = 30;      // begin so much of a turn after the turn; the window held a picture back by so much of a turn, for so many pictures: the row is full; for so many pictures in a row one too many waits there
    double due = 0, seen = 0; u32 held = 0, pause = 0, rest = 0, more = 0;
    void begin() { *this = {}; }
    double next(double t, const Turns& s, u32 each, double held_back) {      // t: now, the picture before has just been handed over; each: a picture for every so many turns; held_back: how long that one waited for the window. Comes back with the moment, already over: begin at once
        const double step = s.step * each, after = s.step * kAfter, soon = s.turn_before(t) + s.step, on = seen > 0 ? std::max(soon, seen + s.step) : soon; if (!due || due > t + 3 * step) { due = s.turn_before(t) + after + 2 * s.step; seen = 0; return due; }      // the first time two turns are left out, so the row runs empty
        seen = s.turn_before(on + s.step * .5); more = seen > soon + s.step * .5 ? more + 1 : 0;
        due = s.turn_before(due + step - after + s.step * .5) + after; if (t - due >= step) due = s.turn_before(t - after) + after;
        held = held_back > s.step * kHeld ? held + 1 : 0; if (rest) rest--; bool leave = more >= kMore; if (held >= kFull && !rest) { leave = true; pause = std::min(pause ? pause * 2 : 240u, 60000u); rest = pause; }      // held back: if leaving one out does not help it is something else, asked again later and later
        if (leave) { due += s.step; held = more = 0; } return due;
    }
};
Turns turns_now();                                                    // step 0: not known, or the screen waits for the pictures
void turns_wanted(bool on, void* window);                              // vertical sync is on, and this is the window (an HWND)
bool turns_asked();
void turn_held(double seconds); double turn_was_held();                // how long the last picture waited for the window
}
