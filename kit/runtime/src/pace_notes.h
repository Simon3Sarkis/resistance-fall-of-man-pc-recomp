// A note for the report when pictures reach the display unevenly with vertical sync, and who was late: the game, the graphics card or the display's own queue (the second game issue 11: spikes of 14 to 20 ms on a laptop, also in a pause menu, never seen on our PCs). Costs five numbers a picture.
// Times in microseconds of one clock. asked: the thread that draws was through with the game's picture and asked the window for room; given: it had room and handed it over; done: the card was through with it; call, back: the call that shows it. What programs beside the game measure and hold back (overlays, limiters) lies between `call` and `back`
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
namespace tmx::rt::gpu {
struct PaceNotes {
    static constexpr uint64_t kSpan = 10'000'000, kGap = 300'000; static constexpr int kLeast = 10, kLines = 40;      // a break longer than kGap is loading or a window put away, no unevenness
    struct One { uint64_t asked, given, done, call, back; }; std::vector<One> all; int lines = 0;
    std::string add(const One& o) {                                      // "": nothing to say
        if (!all.empty() && (o.call < all.back().call || o.call - all.back().call > kGap)) all.clear(); all.push_back(o); if (o.call - all.front().call < kSpan) return {}; std::string s = lines < kLines ? look() : std::string(); all.clear(); all.push_back(o); lines += !s.empty(); return s;
    }
    std::string look() const {
        std::vector<uint64_t> d; for (size_t i = 1; i < all.size(); i++) d.push_back(all[i].call - all[i - 1].call); if (d.size() < 100) return {}; std::vector<uint64_t> v = d; std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); const uint64_t usual = v[v.size() / 2], late = usual + usual / 2;
        int n = 0, game = 0, card = 0, screen = 0, early = 0; uint64_t most = 0, least = ~0ull, held = 0; for (size_t i = 0; i < d.size(); i++) {
            most = std::max(most, d[i]); least = std::min(least, d[i]); early += d[i] < usual / 2; const One &a = all[i], &b = all[i + 1]; held = std::max(held, b.back - b.call); if (d[i] <= late) continue; n++; const uint64_t should = a.call + usual + usual / 4;      // by then it ought to have been there
            if (b.asked > should) game++; else if (b.given <= should && b.done > should) card++; else screen++; }
        if (n < kLeast) return {}; char t[400]; snprintf(t, sizeof t, "uneven pictures with vertical sync: %zu in %.1f s, counted when they were handed to the display, usual %.1f ms, shortest %.1f, longest %.1f; %d too late (the game %d, the graphics card %d, the display's queue %d), %d too close together; the call that shows one lasted %.1f ms at most", d.size(), (double)(all.back().call - all.front().call) / 1e6, usual / 1e3, least / 1e3, most / 1e3, n, game, card, screen, early, held / 1e3); return t;
    }
};
}
