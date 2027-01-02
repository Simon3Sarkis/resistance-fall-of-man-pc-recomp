// My Game: everything that the game adds to the kit. Each entry is explained in the kit's runtime/src/game.h and docs/INTERFACE.md; one that is not filled is left out.
#include <utility>
#include "colour.h"
#include "hdr.h"
#include "keys_before.h"
#include "game.h"
#include <immintrin.h>
#include "photo_mode.h"
#include "upscale.h"
#include "gpu.h"
#include "input.h"
#include "pads.h"
#include "rt.h"
#include "waits.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <windows.h>
namespace tmx::rt {
void snow(Ppu& c, u8* m); void wide_start(); bool several_players(const u8* m); void wide_picture(u8* m); void wide_lens(Ppu& c, const u8* m); void wide_weapon_angle(Ppu& c, u8* m); float wide_seen(const u8* m, u32 view, double& slowed); double wide_stick(const u8* m, u32 view); void wide_renew(const Ppu& c, u8* m); bool wide_set(const std::string& name, const std::string& value); gpu::Flat wide_flat(const gpu::State& s, u32 primitive, std::span<const u32> words);      // wide.cpp
// Both programs read options from parameters.txt in the folder of the game if they are started without arguments (it may be asked for as /app_home/... or by the path of the disc). The disc has none. TMX_PARAMETERS=FILE puts one there: the first line is for the campaign, the second for the menu program.
static std::atomic<u32> listed, level_now;                             // for the list of the slowest places only: the player (as led_player, but none from the moment a new level begins until they look around in it), and the level whose files were opened last
static void file(const std::string& guest, std::wstring& host) {
    if (const size_t k = guest.find("levels/level"); k != guest.npos) if (const u32 n = (u32)atoi(guest.c_str() + k + 12); level_now.exchange(n) != n) listed = 0;
    static const std::wstring ours = [] { const char* p = getenv("TMX_PARAMETERS"); return p && *p ? std::filesystem::path(p).wstring() : std::wstring(); }();
    if (!ours.empty() && guest.ends_with("/parameters.txt")) host = ours;
}
// The frame rate. The game measures the time of every picture and calculates with it, but never with less than 1/30 s; until 0.9 of that is over it sleeps. And it lets the chip wait at label 440 until its handler has
// counted two vertical syncs. So two numbers hold it at 30: the shortest time, and the syncs of a picture (it knows 0 to 3 itself). At another rate the wait is answered here, at every flip; the count stays at 1, so that the
// handler answers a wait that we have missed one sync later. rate_wait() in the kit holds the distance between the pictures.
// updated: the menus' program in the version that came with the map packs, if the player has brought it (game.txt, [extra]); its places were carried over with the kit's tools/carry.py.
// The two programs are built from the same engine, and multiplayer runs in the one with the menus: the same functions and the same structures at other places. The numbers in this file are the campaign's; in_menu says that it is the other one, and a pair has both
static bool in_menu; struct Pair { u32 campaign, menu, updated; operator u32() const { return !in_menu ? campaign : extra_runs ? updated : menu; } };      // in_menu: from code_ready() on
static u32 far_back(u32 at) { return in_menu && extra_runs ? at + 64 : at; }      // a field of the player behind +11400: in the updated program there are 64 bytes more before it (packs/fields.py: 3E90 is 3ED0 in 159 places; health 2D10 is 2D50). The controls' own data (+6816..) lies the same
static constexpr Pair kPicture{ 0x10330BD0, 0x103B4550, 0x103B90D0 }, kPictureTime{ 0x10330B74, 0x103B44F4, 0x103B9074 }, kPictureUncut{ 0x10330B54, 0x103B44D4, 0x103B9054 }, kPictureRuns{ 0x10330BB4, 0x103B4534, 0x103B90B4 }, kSearchQueue{ 0x102D1410, 0x1034D210, 0x1034FB10 }, kHideQueue{ 0x102D1390, 0x1034D190, 0x1034FA90 }, kDoneWord{ 0x1019A618, 0x10216418, 0x10218C98 }, kPoseAt{ 0x6045DC, 0x6B8BAC, 0x731920 };
static std::atomic<double> clock_sum;                                 // the sum of the steps the game really took (game.clock)
struct Clock { u32 shortest, syncs, left, label; };                    // left: syncs still to come. label: where the place of label 440 stands
static const Clock& clock_now() { static const Clock menu{ 0x103B44C4, 0x10324768, 0x1032476C, 0x10324770 }, updated{ 0x103B9044, 0x10326FE8, 0x10326FEC, 0x10326FF0 }, campaign{ 0x10330B44, 0x102A8968, 0x102A896C, 0x102A8970 }; return program_now().name != "menu" ? campaign : extra_runs ? updated : menu; }
static std::atomic<u32> rate{ 30 }; static bool counted; static void rate_changed(u32 fps) { rate = fps; counted = false; code_state().tick = true; }     // tick: at 30 nobody counts, every picture is one
static void playing(u8* m); void skip_start(u8* m);      // skip_start.cpp
extern std::atomic<u64> in_match; void felt_picture(const u8* m); void skill_points(const Ppu& c, u8* m); void extras_picture(u8* m); void extras_player(const Ppu& c, u8* m, u32 player); void seats(bool several); void letters_players(u32 n); static std::atomic<bool> split;      /* several play at this PC now */ u32 players_on_screen(const u8* m);
static void flip(u8* m) {
    static const u64 slow = [] { const char* e = getenv("TMX_SLOW_MAIN"); return e ? (u64)(atof(e) * ticks_per_micro) : 0; }(); if (slow) { const u64 until = __rdtsc() + slow; while (__rdtsc() < until) _mm_pause(); }      // tests: every picture so many microseconds longer for the main thread
    clock_sum = clock_sum + (double)ldf(m + kPictureTime); playing(m); felt_picture(m); skip_start(m); wide_picture(m); { const bool several = several_players(m) && (!in_menu || micros() - in_match < 3000000); split = several; seats(several); letters_players(several ? players_on_screen(m) : 1); } static bool ours; const u32 r = rate; const Clock& c = clock_now(); auto word = [&](u32 a) { return (u32)ld32(m + a); }; if (r == 30 && !ours) return; const u32 at = word(c.label); if (!at) return;
    if (r == 30) { ours = false; st32(m + c.shortest, 0x3D088889); st32(m + c.left, 1); st32(m + c.syncs, 2); return; }
    if (!ours) { if (word(c.shortest) != 0x3D088889 || word(c.syncs) > 3) { static u32 told; if (++told == 600) log("the game's clock is not where it should be (%X, %X): 30 pictures a second stay", word(c.shortest), word(c.syncs)); return; } ours = true; }
    static const float pace = [] { const char* v = getenv("TMX_PACE"); return v && atof(v) >= 30 ? 1 / (float)atof(v) : 0.f; }(); if (pace > 0) { stf(m + c.shortest, pace); stf(m + c.shortest + 4, pace); st32(m + c.syncs, 1); st32(m + c.left, 1); st32(m + at, 1); return; }      // tests: every picture lasts 1/N s for the game, however long it really takes: for pictures in a row, whose saving would slow it down
    st32(m + c.shortest, 0x3B5A740E); if (word(c.syncs) != 1) { st32(m + c.syncs, 1); st32(m + c.left, 1); } st32(m + at, 1);      // 1/300 s: shorter than any picture can be
}
// What the game counts in pictures (lists/patches_campaign.txt, group FPS, on unless the rate is 30): "every 8th picture this enemy looks where to go" and the like goes by whole 1/30 s. Its main clock calls us when it has
// measured the last picture and counted it (10330BD0; not while the time stands still). Never more than one step per picture, as on the console, where a slow picture counts as one too.
static void count(u8* m) {
    static double left; static u32 last; CodeState& s = code_state(); const u32 picture = (u32)ld32(m + kPicture); if (!counted) { counted = true; left = 0; s.number = last = picture; s.tick = true; return; } s.tick = false; if (picture == last) return; last = picture;
    const double k = std::clamp((double)ldf(m + kPictureTime) * 30, 0.01, 4.0); s.part = std::min(k, 1.0); left = std::min(left + k, 2.0); if (left >= 0.999) { s.tick = true; left -= 1; s.number++; }
}
// The timers of the game. One function counts nearly all of them down (375 places): time left -= speed * time of the picture; when nothing is left it answers 1 and sets 0. At 30 pictures a second a pause of 0.08 s so
// lasts three pictures, 0.1 s, and the game was balanced with that. (4A80A8: behind this one a second timer runs only while this one says that it is over.) Here the time runs down in every picture as before, but a timer ends only in a picture with which a new 1/30 s begins.
static constexpr Pair kTimer{ 0x1EAD80, 0x201B64, 0x208FC4 }; static Fn* timer_was;
// Test only, TMX_TIMER_WATCH=FILE: which calls ask a timer that was over before this picture and get no "over" from us, though the console's would say it (between two 1/30 s): how often, for each call. Such a place may lose something that lasts one picture
static void timer_watch(u32 lr) {
    static const char* const to = getenv("TMX_TIMER_WATCH"); if (!to || !*to) return; struct Place { std::atomic<u32> lr, n; }; static Place t[4096]; static std::atomic<u64> next{ 0 };
    for (u32 i = lr >> 2, k = 0; k < 64; k++, i++) { Place& x = t[i & 4095]; u32 e = 0; if (x.lr.load() == lr || x.lr.compare_exchange_strong(e, lr) || e == lr) { x.n++; break; } }
    const u64 now = micros(); u64 n = next.load(); if (now < n || !next.compare_exchange_strong(n, now + 5000000)) return;
    if (FILE* f = fopen(to, "w")) { for (auto& x : t) if (x.lr.load()) fprintf(f, "%X %u\n", x.lr.load() - 4, x.n.load()); fclose(f); }
}
// The same switch, FILE.often: the functions of the AI in which our rules make a chance "per picture" rarer. Right only if they are asked picture after picture: calls, and how many of them were the first of a row (the same object, not asked in the picture before)
struct Asked { u32 at; std::atomic<u32> calls{}, rows{}; std::atomic<u64> last[256]{}; };
static Asked asked[] = { { 0x4A045C }, { 0x4A0B50 }, { 0x4A3068 }, { 0x4DF1F0 }, { 0x4A0358 }, { 0x4A42A8 }, { 0x4B1AFC }, { 0x4E15C4 } };
template <int I> struct Often {
    static inline Fn* was; static void now(Ppu& c, u8* m) {
        Asked& a = asked[I]; const u32 of = (u32)c.r[3], n = (u32)ld32(m + kPicture); auto& l = a.last[(of >> 3 ^ of >> 11) & 255]; const u64 x = l.exchange((u64)of << 32 | n); a.calls++; if ((u32)(x >> 32) != of || n - (u32)x > 1) a.rows++;
        static std::atomic<u64> next{ 0 }; const u64 t = micros(); u64 k = next.load(); if (t >= k && next.compare_exchange_strong(k, t + 5000000)) if (FILE* f = fopen((std::string(getenv("TMX_TIMER_WATCH")) + ".often").c_str(), "w")) { for (auto& y : asked) fprintf(f, "%X %u %u\n", y.at, y.calls.load(), y.rows.load()); fclose(f); }
        was(c, m);      // called through a pointer and not in lists/hooks: no pad0, it would stay and let the next taken-over function slip by
    }
};
// Test only, TMX_LONG_PICTURE=N,MS: every Nth picture of the campaign lasts MS longer (a full PC, a slow disk). The game cuts a picture to 0.08 s itself (1EAA40, 10330B48) before it writes the time down; the uncut one stays only at 10330B54, which nobody reads.
// The longest time that the game was told is written to the log: it must never be more than 0.08
static int long_every, long_ms;
static void long_picture(u8* m) {                      // main thread, from pads_history
    static u32 n, longs, last; static float most, raw; const u32 picture = (u32)ld32(m + kPicture); if (picture == last) return; last = picture; most = std::max(most, (float)ldf(m + kPictureTime)); raw = std::max(raw, (float)ldf(m + kPictureUncut));
    if (++n % (u32)long_every == 0) { Sleep((DWORD)long_ms); if (++longs % 10 == 0) log("test: %u long pictures of %d ms; the longest that was measured %.3f s, that the game was told %.3f s", longs, long_ms, raw, most); }
}
static void timer(Ppu& c, u8* m) {
    const CodeState& s = code_state(); const u32 at = (u32)c.r[4]; const float left = (float)ldf(m + at), step = (float)c.f[1] * (float)ldf(m + (u32)c.r[3] + 4); if (!s.on[FPS] || s.tick || !(step > left) || (!in_menu && (u32)c.lr == 0x4A80A8)) { c.pad0 = 1; return timer_was(c, m); }          // pad0: the original itself, not us again (without it every call of a function that was taken over comes back to us: a stack overflow)
    if (left > 1e-6f) stf(m + at, 1e-6f); else if (!(left > 0)) timer_watch((u32)c.lr); c.f[1] = step; c.r[3] = 0;
}
// A thrown thing (grenades) that has touched the ground, campaign. In every picture the game puts it on the point that it touches plus its radius along the slope, takes its fall away and slows it down, and what comes out of the three hangs on how many
// pictures there are: down the same slope 0.74 m a second at 30, 1.3 at 60, 1.7 at 240 (facts/gtrack.sh). So from the first touch on it goes in the console's steps of 1/30 s, and the pictures between show it on the way from the last step to this one. In the air
// nothing is changed. +24 its body, +10C it has touched something; of the body: +30 where it is, +64 its number, +E0 and +E4 how it is turned. Multiplayer has another version of the function, with the other players in it: left alone. TMX_THROWN=0: as the game has it
static constexpr u32 kThrown = 0x2E3030, kTurned = 0x1F08DC; static Fn* thrown_was;
struct Rolling { u32 of = 0, body = 0, number = 0; float from[5]{}, to[5]{}, shown[5]{}; float since = 0, lasts = 0; };
static void thrown(Ppu& c, u8* m) {
    static Rolling all[24]; static constexpr u32 places[5] = { 0x30, 0x34, 0x38, 0xE0, 0xE4 };      // the last two are angles
    const CodeState& s = code_state(); const u32 of = (u32)c.r[3], body = (u32)ld32(m + of + 0x24), number = body ? (u32)ld32(m + body + 0x64) : 0; Rolling* r = nullptr; for (auto& x : all) if (x.of == of) r = &x;
    auto original = [&] { c.pad0 = 1; thrown_was(c, m); }; if (!s.on[FPS] || !body || !m[of + 0x10C]) { if (r) r->of = 0; return original(); }
    auto read = [&](float* to) { for (int i = 0; i < 5; i++) to[i] = (float)ldf(m + body + places[i]); }; auto write = [&](const float* v) { for (int i = 0; i < 5; i++) stf(m + body + places[i], v[i]); };
    float now[5]; read(now); if (r && (r->body != body || r->number != number)) r->of = 0, r = nullptr; if (r) for (int i = 0; i < 5; i++) if (const float by = now[i] - r->shown[i]; by != 0) r->from[i] += by, r->to[i] += by;      // another thing at this place; somebody else has moved it (a lift)
    if (!r) { for (auto& x : all) if (!x.of || (u32)ld32(m + x.of + 0x24) != x.body || (u32)ld32(m + x.body + 0x64) != x.number) { r = &x; break; } if (!r) return original(); *r = {}; r->of = of; r->body = body; r->number = number; memcpy(r->from, now, sizeof now); memcpy(r->to, now, sizeof now); r->lasts = 1 / 30.f; }
    r->since += (float)ldf(m + kPictureRuns);
    if (s.tick) {
        const u32 clock = (u32)ld32(m + kPictureRuns); write(r->to); r->lasts = std::clamp(r->since, 1 / 300.f, 1 / 15.f); stf(m + kPictureRuns, r->lasts); original(); st32(m + kPictureRuns, clock);
        if ((u32)ld32(m + of + 0x24) != body || (u32)ld32(m + body + 0x64) != number) { r->of = 0; return; }                 // it is gone
        memcpy(r->from, r->to, sizeof r->to); read(r->to); r->since = 0;
    }
    const float part = std::min(r->since / r->lasts, 1.f); for (int i = 0; i < 5; i++) { const float way = r->to[i] - r->from[i]; r->shown[i] = r->from[i] + (i < 3 ? way : std::remainder(way, 6.2831853f)) * part; } write(r->shown); read(r->shown);
    if (r->to[3] == r->from[3] && r->to[4] == r->from[4]) return; Ppu k = c; k.r[3] = body; g_code[(kTurned - g_code_begin) / 4](k, m);
}
// Marks in an animation play its sounds, each once until the animation starts over (bit 1 of +258): then 16A990 frees them all. An animation that is held at its end (bit 3; its time stands at +30 of its description) gets that
// bit anew in EVERY picture (172254), and all marks sound again: ten sounds a picture for a Slipskull that waits 0.2 s between two moves, 70 at 30 pictures a second and up to 710 at 240, which took the places of the echoes of the
// player's shots (found by a tester). While it is held the marks are freed only once for each 1/30 s, as often as on the console; everything else, a real start from the beginning above all, is left to the game.
static constexpr Pair kMarksFree{ 0x16A990, 0x17865C, 0x17F078 }; static Fn* marks_free_was;
static void marks_free(Ppu& c, u8* m) {
    const CodeState& s = code_state(); const u32 run = (u32)c.r[3];
    if (s.on[FPS] && !s.tick && (ld32(m + run + 0x258) & 10) == 10) if (const u32 part = (u32)ld32(m + run + 0x200)) if (const u32 anim = (u32)ld32(m + part + 0xA0)) if (const u32 about = (u32)ld32(m + anim)) if (ldf(m + part + 0xAC) >= ldf(m + about + 0x30)) return;
    c.pad0 = 1; marks_free_was(c, m);
}
// "Shake the controller to break a Chimeran grapple": 294318 adds up, over the last 2 s, how much the four motion values changed, times the length of the picture (more than 1 breaks free; so do more than 8 changes of direction of the
// sticks). At 120 the changes and the lengths are a quarter each, and the history of 64 pictures (2B12A0 fills it) is over after 0.5 s: up to 16 times as hard. Here is a history of our own with one entry for each 1/30 s. A mouse that is
// moved to and fro counts as well, at every rate: 3,000 counts within the 2 s, less what is left of them as a turn, are enough. Only what comes after the grab, not the aiming before it
static constexpr Pair kPads{ 0x2B12A0, 0x2F25AC, 0x30E760 }, kShaken{ 0x294318, 0x2CBC88, 0x2E3A30 }; static const u32 HISTORY = 64; static Fn *pads_was, *shaken_was; static float mouse_way, mouse_x, mouse_y;
extern std::atomic<u32> led_player;                                      // the player whose view was turned last (`player` below)
static std::atomic<u64> held;                                       // when somebody last held the player at the keyboard: 294318 is asked in every picture then
struct Shaking { u32 of; u32 count, since; u64 asked; float value[HISTORY][4], mouse[HISTORY][3]; }; static Shaking shaking[4];
static Shaking* shaking_of(u32 pads) { for (auto& x : shaking) if (x.of == pads) return &x; for (auto& x : shaking) if (!x.of) { x.of = pads; return &x; } return nullptr; }
std::atomic<u64> view_asked;                                         // when the view of any player was asked for last, in both programs
std::atomic<u64> in_match;                                           // when the view of a player in a match was asked for last (program menu)
void match_menu(u8* m); void radio_name(u8* m, bool ours); void own_page_step(bool runs); void updates_step(bool in_match); bool match_menu_open();                        // menu_pages.cpp: the menu within a match
// One player at this PC? In split screen everybody has a menu of his own in his part of the picture, so the places of the buttons are others, and there is one pointer only: then the mouse chooses by swipes as before. Counted are the players whose view is
// asked for (view(), also while their menu is open); the records of the controllers are there for more players than play
static u32 viewer; static u64 viewer_at, other_viewer_at; static void views(u32 of) { const u64 now = micros(); if (of == viewer || now - viewer_at > 500000) viewer = of, viewer_at = now; else other_viewer_at = now; } static bool alone() { return !other_viewer_at || micros() - other_viewer_at > 1000000; }
// Keyboard and mouse belong to player 1 (port 0), also in split screen, where every player's view, menu and death come one by one (a reviewer, 27 December 2026: with player 1's menu open the mouse turned player 2). The records of the controls lie one behind the other, 6852
// bytes each, in the order of the ports, and all of them are read at every step of the game: the lowest is player 1's
static u32 first_pads; static u64 first_pads_at; static void pads_seen(u32 pads) { const u64 now = micros(); if (!first_pads || pads <= first_pads || now - first_pads_at > 1000000) first_pads = pads, first_pads_at = now; }
static bool players_own(u32 pads) { return !split || !first_pads || pads == first_pads; }
static void pads_history(Ppu& c, u8* m) {
    const u32 pads = (u32)c.r[3]; pads_seen(pads); extras_picture(m); if (in_menu || view_asked) skill_points(c, m); if (in_menu) { updates_step(micros() - in_match < 3000000); } if (long_every > 0) long_picture(m); c.pad0 = 1; pads_was(c, m); if (in_menu && micros() - in_match < 30000000) { if (alone() && !split) match_menu(m); else radio_name(m, false); } if (in_menu) { static u64 step; if (const u64 t = micros(); t - step > 8000) step = t, own_page_step(t - in_match < 3000000); } if (!code_state().tick || !(ldf(m + kPictureRuns) > 0)) return; if (Shaking* x = shaking_of(pads)) { const u32 now = pads + 96 * ((u32)ld32(m + pads + 6820) & 63), i = x->count++ % HISTORY; for (u32 k = 0; k < 4; k++) x->value[i][k] = (float)ldf(m + now + 64 + 4 * k); if (const u32 who = led_player; !ld32(m + pads + 6840) && !(!in_menu && who && ld32(m + who + 16132) == 1)) { float right, down; if (players_own(pads) && micros() - held < 300000 && pads_mouse(0, right, down)) { mouse_x += right; mouse_y += down; mouse_way += std::fabs(right) + std::fabs(down); }      // the view is not asked while one is held
        x->mouse[i][0] = std::exchange(mouse_way, 0.f); x->mouse[i][1] = std::exchange(mouse_x, 0.f); x->mouse[i][2] = std::exchange(mouse_y, 0.f); } }
}
static void shaken(Ppu& c, u8* m) {
    const u32 player_at = (u32)c.r[3], out = (u32)c.r[4]; const double span = c.f[1]; c.pad0 = 1; shaken_was(c, m); Shaking* x = shaking_of((u32)ld32(m + player_at + far_back(16016))); if (!x || !x->count) return; const u64 t = micros(); if (t - x->asked > 500000) x->since = x->count; x->asked = t; if (!ld32(m + x->of + 6840) && players_own(x->of)) held = t; double sum = 0, way = 0, mx = 0, my = 0;
    for (u32 n = 1; n < HISTORY && n < x->count && n <= span * 30 + 0.5; n++) { const u32 a = (x->count - n) % HISTORY, b = (x->count - n - 1) % HISTORY; for (u32 k = 0; k < 4; k++) sum += std::fabs(x->value[a][k] - x->value[b][k]) / 30; if (n <= x->count - x->since) { way += x->mouse[a][0]; mx += x->mouse[a][1]; my += x->mouse[a][2]; } }
    sum += std::max(0.0, way - std::fabs(mx) - std::fabs(my)) / 3000;      // what goes to and fro; looking round goes one way
    if (sum > ldf(m + out)) stf(m + out, sum);
}
// Every picture the game gives SPU 0 the search for what can be seen (queue 102D1400), then starts the job that hides triangles, for SPU 0 as well (B7D98), and then waits for the search. That job stays on the SPU until the main program has
// no more work for it: is it taken first, then both wait for ever. On the console SPU 0 has taken the search long before; here Windows may not have let its thread run yet. So: only when both queues that belong to one SPU are taken up (102D1380: SPU 1)
static constexpr Pair kCull{ 0xB7D98, 0xC5628, 0xCA9B8 }; static Fn* cull_was; static std::atomic<u32> late;
static void cull(Ppu& c, u8* m) {
    if (static const bool off = getenv("TMX_CULL_OFF"); off) { cull_was(c, m); return; }      // for tests
    for (u32 at : { (u32)kSearchQueue, (u32)kHideQueue }) {                    // how many jobs were put in, how many taken out: 16 bits each
        auto taken = [&] { const u32 x = *(const volatile u32*)(m + at); return (x & 0xFFFF) == x >> 16; }; if (taken()) continue; const u64 from = micros();
        if (!rest_until(m + at, 500, taken)) while (!taken() && micros() - from < 250000) sleep_roughly(100);
        const u64 us = micros() - from; if (us > 2000 && late++ < 20) log("game: SPU %u took up its job %.1f ms late, the picture waited for it%s", at == kSearchQueue ? 0u : 1u, (double)us / 1000, taken() ? "" : "; it still has not");
    }
    c.pad0 = 1; cull_was(c, m);
}
}
#include <tmx/spu.h>
namespace tmx::rt {
// A trap (25 December): once the bodies' job (p29, "phys_sim") read a head that was somebody else's data, took 185,245 bodies from it and wrote over all of its local store without end. Here everything stands still before that, so that a dump of the
// process shows what was read. The two calls are in generated/spu/p29x_1.cpp and p29_2.cpp and go when the cause is known
void job_trap(Spu& c, u8* ls, u32 count) { log("TRAP: the bodies' job counts %u bodies; local store %p, its registers %p; standing still for a dump", count, (void*)ls, (void*)&c); Sleep(600000); }
// For tests of the job manager, only in builds made after work/resistance1/hang81/rest.py on. TMX_REST_AT_TAKE=MS: rests now and then before the first look at the queues after a job (lists/repairs.txt, 17_policy);
// TMX_REST_AT_QUEUE=ADDRESS as well: before looks at this queue instead, so between that look and the one at the queue before it (cull(), which TMX_CULL_OFF=1 leaves out)
static thread_local bool took; static const u32 kRest = getenv("TMX_REST_AT_TAKE") ? atoi(getenv("TMX_REST_AT_TAKE")) : 0, kQueue = getenv("TMX_REST_AT_QUEUE") ? strtoul(getenv("TMX_REST_AT_QUEUE"), nullptr, 16) : 0; static std::atomic<u32> rests;
void take_begins(u32 queue) { static thread_local u32 n; if (!kRest || (kQueue ? queue != kQueue : !took)) return; took = false; if (++n % 97 == 0) { Sleep(kRest); if (u32 k = ++rests; k % 100 == 0) log("test: %u rests of %u ms before a look at the queues", k, kRest); } }
// The queue's line as it was when the job was taken lies at 80, the copy of the entries that the job came from at D00 (for the first 12 entries it is the same line). Are they different, then a job was taken that is not in the queue any more
void take_done(const u8* ls, u32 queue) {
    took = true; static std::atomic<u32> takes, old; const u32 n = ++takes, taken = _byteswap_ushort(*(const u16*)(ls + 0x80 + 18)), i = taken - 1; if (i >= 12) return;
    if (memcmp(ls + 0x80 + 32 + i * 8, ls + 0xD00 + 32 + i * 8, 8)) if (u32 k = ++old; k <= 20 || k % 100 == 0) log("test: AN OLD JOB was taken, number %u of %u takes: queue %X, entry %u is %08X %08X, the copy said %08X %08X", k, n, queue, i, (u32)ld32(ls + 0xA0 + i * 8), (u32)ld32(ls + 0xA4 + i * 8), (u32)ld32(ls + 0xD20 + i * 8), (u32)ld32(ls + 0xD24 + i * 8));
    if (n % 50000 == 0) log("test: %u jobs taken, %u of them old", n, old.load());
}
// The game empties a queue of the job manager for the next picture with single writes: "none taken", then "none put in", then the entries. In between it looks as if the last job had not been taken yet, and an SPU that looks just then does it again. On the
// console the writes leave the processor as one line; here Windows may stop the thread among them. So the entries go first, then nothing can be found, and the 16 bytes with the counts and the SPUs' places are written at once. The game's own writes follow and change nothing
static constexpr Pair kEmpty{ 0x52A564, 0x528194, 0x5666A8 }; static Fn* empty_was;
static void empty_queue(Ppu& c, u8* m) {
    // Tests: TMX_EMPTY_REST=MS lets every 41st emptying rest in its middle; TMX_EMPTY_OFF=1 does it in the game's own order (counts first), as without this function
    static const bool off = getenv("TMX_EMPTY_OFF"); static const u32 rest = getenv("TMX_EMPTY_REST") ? atoi(getenv("TMX_EMPTY_REST")) : 0; static u32 n, rested; const bool now = rest && ++n % 41 == 0; const u32 q = ld32(m + (u32)c.r[3] + 4);
    if (now && ++rested % 50 == 0) log("test: %u of %u emptyings of a queue rested %u ms in the middle", rested, n, rest);
    auto counts = [&] { _mm_mfence(); _mm_store_si128((__m128i*)(m + q + 16), _mm_set_epi32(-1, -1, -1, 0)); _mm_mfence(); }; auto entries = [&] { _mm_mfence(); for (u32 i = 32; i < 128; i += 16) _mm_store_si128((__m128i*)(m + q + i), _mm_setzero_si128()); _mm_mfence(); };
    if (q & 127) {} else if (!off) { entries(); if (now) Sleep(rest); counts(); } else if (now) { counts(); Sleep(rest); entries(); }
    c.pad0 = 1; empty_was(c, m);
}
// 512B6C(set, from): the number of the next member of a set of 192 (bit n & 31 of the word n / 32, from +36 on), -1: none. The game looks at one bit after the other. TMX_NEXT_BIT=0: so do we; check: both, and the log names a difference
static constexpr Pair kNextBit{ 0x512B6C, 0x51079C, 0x54ECB0 }; static Fn* next_bit_was; static int next_bit_checks;
static void next_bit(Ppu& c, u8* m) {
    const u32 at = (u32)c.r[3]; const s32 from = (s32)c.r[4]; s64 found = -1; if (from >= 0 && from < 192) { u32 k = (u32)from >> 5, w = (u32)ld32(m + at + 36 + 4 * k) & ~0u << (from & 31); while (!w && ++k < 6) w = (u32)ld32(m + at + 36 + 4 * k); if (w) found = k * 32 + _tzcnt_u32(w); }
    if (from < 0 || next_bit_checks) [[unlikely]] { c.pad0 = 1; next_bit_was(c, m); if (next_bit_checks && from >= 0) { static std::atomic<u64> n, bad; const u64 k = ++n; if ((s64)c.r[3] != found && bad++ < 5) log("NEXT BIT: from %d the game finds %lld, we find %lld", from, (long long)c.r[3], (long long)found); if (k == 1000 || k % 1000000 == 0) log("NEXT BIT: %llu asked, %llu not the same", (unsigned long long)k, (unsigned long long)bad.load()); } return; } c.r[3] = (u64)found;
}
// 5E9474(stream): the threads of a film (picture, sound, reader, streams) rest here while the film stands still or is over, until somebody calls 5E9530. That call sets ONE sign for all of them, and whoever wakes first takes the sign down again (5F1158). A thread that comes to
// rest a moment after the call finds no sign any more and rests for ever; at the end of a film another thread waits for its end, and the game stands still with a black picture. The PS3 has two slow threads and meets it hardly ever, a PC does: right after the film behind York (level 22),
// 26 December 2026, seen by a tester and in our own run york5. All four callers look at the state of the film again after resting, so here nobody rests longer than 20 ms at a time. TMX_FILM_WAIT=0: as the game does it. Tests: TMX_FILM_LATE=MS lets every thread come so much later
static Fn *lens_was, *weapon_angle_was; static void lens(Ppu& c, u8* m) { wide_lens(c, m); c.pad0 = 1; lens_was(c, m); } static void weapon_angle(Ppu& c, u8* m) { wide_weapon_angle(c, m); c.pad0 = 1; weapon_angle_was(c, m); }      // both views and weapon: src/wide.cpp
static constexpr Pair kFilmRest{ 0x5E9474, 0x5E70A4, 0x62555C }, kSignWait{ 0x5F1158, 0x5EED88, 0x62D198 }; static Fn* film_rest_was;
static void film_rest(Ppu& c, u8* m) {
    static const bool as_it_was = [] { const char* e = getenv("TMX_FILM_WAIT"); return e && *e == '0'; }(); static const u32 late = getenv("TMX_FILM_LATE") ? atoi(getenv("TMX_FILM_LATE")) : 0; static std::atomic<u32> told;
    if (late) { if (told++ < 40) log("test: a thread of the film comes %u ms late to its rest (link %X)", late, (u32)c.lr); Sleep(late); } if (as_it_was) { c.pad0 = 1; film_rest_was(c, m); return; }
    c.r[3] = (u32)c.r[3] + 0x1C8; c.r[4] = 20000; const u64 lr = c.lr; g_code[((u32)kSignWait - g_code_begin) / 4](c, m); c.lr = lr;
}
// D37B0: the game chooses its table and its places of the speakers (5.1, 7.1) right after its sound has begun. A sound job of the SPUs that is under way then still has the block with the places of two speakers, and puts it back when it ends: seen 0.2 ms later, 27 December 2026.
// From then on five speakers' worth of sound went to a layout of two, and centre and rears stayed silent. So look again a little later, and say it once more. (The block: +4 how many, +C which, as bits; the wish: how many channels, +AC of the output)
static constexpr Pair kSpeakers{ 0xD37B0, 0xE1B3C, 0xE6D98 }, kPlaces{ 0x1035D390, 0x1041AF10, 0x10451690 }, kSpeakersOut{ 0x1035D480, 0x1041B000, 0x10451780 }; static Fn* speakers_was;
static void speakers(Ppu& c, u8* m) {
    const u64 a = c.r[3], lr = c.lr; for (int i = 0; ; i++) {
        c.r[3] = a; c.lr = lr; c.pad0 = 1; speakers_was(c, m); const u32 n = ld32(m + kSpeakersOut + 0xAC), wish = n == 6 ? 0xE7 : n == 8 ? 0xFF : 0; if (!wish) return;
        Sleep(20); const u32 is = ld32(m + kPlaces + 0xC); if (is == wish) { log("sound: the game mixes for %u channels%s", n, i ? ", said again" : ""); return; } if (i == 9) { log("sound: the game's places of the speakers stay at %X", is); return; }
    }
}
static bool option_set(const std::string& name, const std::string& value);
static const bool two_samples_somewhere = gpu::scene_two_samples_ever = true;      // the campaign; before anything is prepared
static void code_ready() {
    in_menu = program_now().name == "menu";
    gpu::scene_two_samples = program_now().name == "campaign"; mixes_surround = true;      /* tables and layouts for 5.1 and 7.1 are in both programs; see speakers() above */ gpu::small_colours_stay = 80;      /* the glow, 80x48: a tester saw stairs at the edges of the screen at 4K */ gpu::shadows_leave_nothing = true;      /* the memory of the shadow maps is used again for the glow in the same picture (level 112: 1680000) */ gpu::upscale::effects = true; wide_start(); option_set("haptics", "1");      // on unless the settings say otherwise: a settings.ini from before test 32 has no such line, and the layer's own standard is off
    for (auto [name, variable] : { std::pair{ "detail", "TMX_DETAIL" }, { "skip_films", "TMX_SKIP_FILMS" }, { "flashlight_shadows", "TMX_FLASHLIGHT_SHADOWS" }, { "filtering", "TMX_FILTERING" }, { "upscaling", "TMX_UPSCALING" }, { "upscaling_quality", "TMX_UPSCALING_QUALITY" }, { "dlss_preset", "TMX_DLSS_PRESET" }, { "mouse_aim_assist", "TMX_MOUSE_AIM_ASSIST" }, { "stick_speed", "TMX_STICK_SPEED" }, { "button_layout", "TMX_BUTTON_LAYOUT" }, { "zoom_button", "TMX_ZOOM_BUTTON" }, { "crouch_button", "TMX_CROUCH_BUTTON" }, { "haptics", "TMX_GAME_HAPTICS" }, { "haptics_strength", "TMX_GAME_HAPTICS_STRENGTH" } }) if (const char* d = getenv(variable); d && *d && !option_set(name, d)) log("%s=%s is not understood", variable, d); auto over = [](u32 at, Fn*& was, Fn* now) { Fn*& f = g_code[(at - g_code_begin) / 4]; was = f; f = now; }; over(kTimer, timer_was, timer); if (const char* e = getenv("TMX_THROWN"); !in_menu && (!e || *e != '0')) over(kThrown, thrown_was, thrown); if (const char* e = getenv("TMX_MARKS_FREE"); !e || *e != '0') over(kMarksFree, marks_free_was, marks_free); over(kPads, pads_was, pads_history); over(kShaken, shaken_was, shaken); over(kCull, cull_was, cull); over(kEmpty, empty_was, empty_queue); over((u32)Pair{ 0xB674C, 0xC3FE8, 0xC9370 }, lens_was, lens), over((u32)Pair{ 0x19E38, 0x1B74C, 0x1BD7C }, weapon_angle_was, weapon_angle); over(kFilmRest, film_rest_was, film_rest); over(kSpeakers, speakers_was, speakers); if (const char* w = getenv("TMX_NEXT_BIT"); !(w && *w == '0')) { next_bit_checks = w && !strcmp(w, "check"); over(kNextBit, next_bit_was, next_bit); }
    if (const char* w = getenv("TMX_LONG_PICTURE"); w && sscanf(w, "%d,%d", &long_every, &long_ms) == 2 && long_every > 0) log("test: every %dth picture lasts %d ms longer", long_every, long_ms);
    if (const char* w = getenv("TMX_TIMER_WATCH"); w && *w && !in_menu) [&]<int... I>(std::integer_sequence<int, I...>) { (over(asked[I].at, Often<I>::was, Often<I>::now), ...); }(std::make_integer_sequence<int, 8>());
}
// The mouse turns the view itself: 0.05 degrees for each count at 100 %, less through a sight, so that the picture goes as far under the hand as without one.
static std::atomic<u64> viewed, viewed_others, went_on;      /* viewed: player 1, who has the keyboard; viewed_others: the rest of a split screen */ std::atomic<u32> led_player; static std::atomic<u32>& player = led_player; static std::atomic<u8*> memory; static thread_local double sight = 1, turret; static thread_local u64 turret_took; static thread_local u32 turret_of;     // viewed: when the player's view was turned last; neither a menu nor a film does it. went_on: when the game counted a picture; it does not while it is paused
// Test only, TMX_STAND=SECOND,X,Y,Z,HEADING,PITCH: from then on the player stands there and looks there (facts/spot_of_owner.py reads the numbers out of a running game), so that speed and pictures can be compared at one place
static void stand(u8* m, u32 at_player) {
    static double from; static float to[5]; static const bool on = [] { const char* e = getenv("TMX_STAND"); return e && sscanf(e, "%lf,%f,%f,%f,%f,%f", &from, to, to + 1, to + 2, to + 3, to + 4) == 6; }(); static const double lasts = [] { const char* e = getenv("TMX_STAND_FOR"); return e ? atof(e) : 1e9; }(); if (!on || seconds() < from || seconds() > from + lasts) return; static bool told; if (!told) { told = true; log("test: the player stands at %.2f %.2f %.2f", to[0], to[1], to[2]); }
    if (const u32 body = (u32)ld32(m + at_player + far_back(16020)); body) for (u32 i = 0; i < 3; i++) { stf(m + body + 48 + i * 4, to[i]); stf(m + at_player + 832 + i * 4, to[i] + (i == 1 ? 0.60277f : 0)); stf(m + at_player + far_back(16000) + i * 4, to[i]); }
    static const double pace = [] { const char* e = getenv("TMX_STAND_TURN"); return e ? atof(e) : 0; }(); static int step = -1; if (const int k = pace ? (int)((seconds() - from) / pace) : 0; k != step) { step = k; if (pace) log("test: the player looks %d degrees further", k * 30); }      // TMX_STAND_TURN=SECONDS: 30 degrees further every so many
    stf(m + at_player + 868, (float)std::remainder(to[3] + step * 0.5235988, 6.283185307)); stf(m + at_player + 864, to[4]); stf(m + at_player + far_back(11536), 100);
}
// Tests: TMX_VIEW_SAY=MS writes that often (0: in every picture) where the player stands and looks, how much slower the sight makes the mouse, and the angles across of world and weapon
static void view_say(u8* m, u32 at) {
    static const int every = [] { const char* e = getenv("TMX_VIEW_SAY"); return e ? atoi(e) : -1; }(); static u64 told; if (every < 0 || micros() - told < (u64)every * 1000) return; told = micros(); const u32 body = (u32)ld32(m + at + 16020); auto across = [&](u32 lens) { return std::atan(1 / (double)ldf(m + lens)) * 114.59155903; };
    log("player: at %.3f %.4f %.3f, looks %.4f %.4f, sight %.4f, world %.2f, weapon %.2f, mouse %d, body %.4f", (double)ldf(m + at + 832), (double)ldf(m + at + 836), (double)ldf(m + at + 840), (double)ldf(m + at + 868), (double)ldf(m + at + 864), sight, across(((u32)Pair{ 0x1032A500, 0x103ADE80, 0x103B2A00 }) + 0x1180 + 0xC0), across(((u32)Pair{ 0x1032A500, 0x103ADE80, 0x103B2A00 }) + 0x1480 + 0xC0), input::mouse_leads() ? 1 : 0, body ? (double)ldf(m + body + 52) : 0.);
}
// A blow for the hands whenever a player loses health (+11536 of the player, 100 at the most in a match, the campaign's four pieces are its quarters). How strong: by how much of it goes. The first look, a new life and a refill are none
static input::Where where(u32 port); static struct Hurt { u32 of; float health; std::atomic<u32> blows{ 0 }; std::atomic<float> how{ 0 }; } hurt_of[4];
static void hurt(const u8* m, u32 at_player, u32 pads) {
    const u32 port = first_pads && pads >= first_pads ? (pads - first_pads) / 6852 : 0; if (port > 3) return; Hurt& h = hurt_of[port]; const float now = (float)ldf(m + at_player + far_back(11536)), was = h.health; if (!(now >= -10000 && now < 100000)) return; h.health = now; if (h.of != at_player) { h.of = at_player; return; }
    static const bool say = getenv("TMX_HURT_SAY") != nullptr; if (say && now != was) log("health of player %u: %.2f -> %.2f", port + 1, (double)was, (double)now); if (now < was - .01f && was > 0) { h.how = std::clamp((was - now) / 25, .25f, 1.f); h.blows++; }
}
// The triggers of a DualSense. The game fires with R1 and has the second kind of fire on L1; both are felt when the player has put them on a trigger. While a weapon really fires, its trigger shakes with it. L2 throws a grenade, R2 changes the weapon
extern std::atomic<u64> own_shot;                                        // sounds_felt.cpp
static void triggers(u32 port, input::Feels& o) {
    if (where(port) == input::IN_MENU) return; using F = input::Feel; const bool fires = !split && micros() - own_shot < 130000; F shot; shot.kind = F::SHOT; shot.from = 2; shot.to = 5; shot.force = 5; F shake; shake.kind = F::BUZZ; shake.from = 3; shake.force = 6; shake.rate = 9;
    o.other[input::R1] = fires ? shake : shot; shot.from = 3; shot.to = 6; shot.force = 7; o.other[input::L1] = shot; o.left.kind = F::PEDAL; o.left.from = 1; o.left.force = 4; o.other[input::R3] = o.left;      /* on a trigger only in the modern layout: aiming */ o.right.kind = F::SHOT; o.right.from = 2; o.right.to = 4; o.right.force = 2;
}
static void happens(u32 port, input::Happens& o) { const Hurt& h = hurt_of[port & 3]; o.blows = h.blows; o.blow = h.how; }
std::atomic<bool> own_layout{ false };                                 // the player has chosen another layout than Default on the game's own page (pause, CONTROLS): then the names on our pages do not fit
static std::atomic<bool> torch_shadows; static std::atomic<bool> zoom_holds; static std::atomic<int> crouch_press; static struct Zoomed { std::atomic<u64> at; std::atomic<bool> on, low; std::atomic<int> seat; std::atomic<u32> zooms, crouches; } zoomed_of[4]; static std::atomic<bool> modern;      // crouch_press: 0 held as on the console, 1 one press on a controller, 2 one press everywhere. zooms, crouches: the console's buttons that have these jobs in the game's own table
#include "last_page.h"
static std::filesystem::path pages_file(const char* more = "") { const std::string t = paths.user + "/buttons.txt" + more; return std::filesystem::path((const char8_t*)t.c_str()); }
static std::string pages_name(bool match, u32 k) { return (match ? "match " : "campaign ") + std::to_string(k + 1) + ": "; }
static std::vector<std::string> pages_lines() { std::vector<std::string> v; std::ifstream f(pages_file()); for (std::string l; std::getline(f, l);) if (!l.empty()) v.push_back(l); return v; }
static void pages_write(const std::vector<std::string>& v) { { std::ofstream f(pages_file(".new"), std::ios::trunc); for (auto& l : v) f << l << "\n"; if (!f.flush()) return; } std::error_code e; std::filesystem::rename(pages_file(".new"), pages_file(), e); }
static std::string pages_ours() { std::string mine = "set:"; for (auto& o : input::options()) if (o.name.starts_with("pad.") || o.name.starts_with("key.")) if (const std::string is = input::get(o.name); is != o.standard) mine += " " + o.name + "=" + is + ";"; return mine; }
static void pages_begin() {                                             // at every start, before any menu: what our page says now is what a later change is compared with, for the campaign, a match and every seat at once. Otherwise whatever is changed in the main menu before the first level would count for nothing
    auto v = pages_lines(); const size_t had = v.size(); LastPage p; p.ours = pages_ours(); for (bool match : { false, true }) for (u32 k = 0; k < 4; k++) if (std::none_of(v.begin(), v.end(), [&](const std::string& l) { return l.starts_with(pages_name(match, k)) && LastPage().read(l.substr(pages_name(match, k).size())); })) { std::erase_if(v, [&](const std::string& l) { return l.starts_with(pages_name(match, k)); }); v.push_back(pages_name(match, k) + p.line()); } else continue; if (v.size() != had) pages_write(v);
}
[[maybe_unused]] static const bool pages_at_start = [] { static void (*was)() = game.start; game.start = [] { if (was) was(); pages_begin(); }; return true; }();
static void last_page(u32 who, u8* table, u32 at, u32* now) {           // the page of buttons that was changed last counts (last_page.h). Of the game's main thread
    static LastPage pages[4]; static std::string mine; static u32 seen = ~0u; static bool there; if (const u32 v = input::pictures_changed(); v != seen || mine.empty()) { seen = v; mine = pages_ours(); }
    if (!there) { there = true; for (auto& l : pages_lines()) for (u32 k = 0; k < 4; k++) if (l.starts_with(pages_name(in_menu, k))) pages[k].read(l.substr(pages_name(in_menu, k).size())); }
    if (static const char* const at_s = getenv("TMX_OTHER_LAYOUT"); at_s) { static int done; const char* p = at_s; for (int i = 0; p; i++, p = strchr(p, ','), p = p ? p + 1 : p) if (i == done && seconds() > atof(p)) { done++; st32(table + 12, now[3] = 0x2000); st32(table + 52, now[13] = 0x800); log("TMX_OTHER_LAYOUT: zoom and grenade change places in the game's own layout"); break; } }      // tests, "35,50": as if chosen on the game's page at these seconds
    LastPage::Table t; std::copy_n(now, 16, t.begin()); const int r = pages[who].look(t, at, level_now, mine); if (!r) return;
    if (r & LastPage::TO_DEFAULT) { for (u32 k = 0; k < 16; k++) st32(table + 4 * k, now[k] = LastPage::kDefault[k]); log("buttons, player %u: our page was changed last, so the game's own layout is Default again", who + 1); }
    if (r & LastPage::SAVE) { auto v = pages_lines(); std::erase_if(v, [&](const std::string& l) { return l.starts_with(pages_name(in_menu, who)); }); v.push_back(pages_name(in_menu, who) + pages[who].line()); pages_write(v); }
}
static std::atomic<int> here; int players_here() { return here; }      // guard.cpp: 0 nobody has played yet since this program began, 1 alone, 2 several at this PC
static void view(Ppu& c, u8* m) {
    if (!in_menu) here = several_players(m) ? 2 : std::max<int>(here, 1); stand(m, (u32)c.r[31]); extras_player(c, m, (u32)c.r[31]); view_say(m, (u32)c.r[31]);
    // Multiplayer does not stand still behind its menu: there the view counts only while the player has the controls
    const u32 at_player = (u32)c.r[31], pads = (u32)ld32(m + at_player + far_back(16016)); const bool led = !in_menu && ld32(m + at_player + far_back(16132)) == 1;      /* who leads the player: 0 the player, 1 recorded controls. At the beginning of some levels the game plays such a recording and walks the player into place; it does not look at the stick then, and the mouse has to rest too (the tester, 27 December 2026) */ const bool taken = led || (pads && (ld32(m + pads + 6840) || (in_menu && ldf(m + pads + 6828) > 0)));      // +6828: so many seconds the game keeps the controls from the player, 0.2 again and again while its menu is open (facts/mp_flag.py)
    if (static const bool tell = getenv("TMX_PADS_SAY") != nullptr; tell && pads) { static u64 told; if (micros() - told > 250000) { told = micros(); std::string l; char b[24]; for (u32 k = 0; k < 24; k++) { snprintf(b, sizeof b, " %X", (u32)ld32(m + pads + 6816 + 4 * k)); l += b; } log("pads %X from +6816:%s | player +984 %X +1208 %X +16132 %X", pads, l.c_str(), (u32)ld32(m + at_player + 984), (u32)ld32(m + at_player + 1208), (u32)ld32(m + at_player + far_back(16132))); } }      // tests: what the game keeps about the controls
    { const u32 who = (u32)ld32(m + at_player + 0x458) & 3; Zoomed& z = zoomed_of[who]; z.on = ld32(m + at_player + 0x698) != 0; input::aiming(who, z.on); if (const u32 jobs = pads ? (u32)ld32(m + pads + 0x1AC0) : 0) { z.zooms = (u32)ld32(m + jobs + 0x0C), z.crouches = (u32)ld32(m + jobs + 0x1C); static constexpr u32 kFirst[16] = { 4, 0x80, 0x40, 0x800, 0x1000, 0x4000, 0x20, 0x10, 0x8000, 8, 1, 0x1000, 0x2000, 0x4000, 2, 0x400 };      /* the game's own layout "Default": which button has which job */ static u32 was[4][16]; u32 now[16]; for (u32 k = 0; k < 16; k++) now[k] = (u32)ld32(m + jobs + 4 * k); last_page(who, m + jobs, jobs, now); if (memcmp(now, was[who], sizeof now)) { memcpy(was[who], now, sizeof now); const bool other = memcmp(now, kFirst, sizeof now) != 0; if (!who) own_layout = other; std::string l; char b[16]; for (u32 x : now) { snprintf(b, sizeof b, " %X", x); l += b; } log("the game's own layout of the buttons, player %u:%s%s", who + 1, l.c_str(), other ? ", not Default" : ""); } } { const u32 body = (u32)ld32(m + at_player + 0x1D0), wheel = (u32)ld32(m + at_player + 984); z.low = body == 2; z.seat = in_menu ? input::ON_FOOT : wheel == 9 ? input::DRIVES : body == 14 ? input::SITS : input::ON_FOOT; } z.at = micros(); } hurt(m, at_player, pads); view_asked = micros(); if (in_menu) { in_match = micros(); views(at_player); } const bool own = players_own(pads); if (!in_menu || !taken) (own ? viewed : viewed_others) = micros(); if (!own) return; player = at_player; listed = at_player; float right, down; if (taken) return; if (!pads_mouse(0, right, down)) return; mouse_x += right; mouse_y += down; mouse_way += std::fabs(right) + std::fabs(down); const double k = 0.05 * 3.14159265358979 / 180 * sight; auto turn = [&](u32 at, double by) { double a = ldf(m + at_player + at) + by; stf(m + at_player + at, std::remainder(a, 6.283185307179586)); };
    if ((u32)ld32(m + at_player + 984) == 8) { turret = (turret_of == at_player && viewed - turret_took < 300000 ? turret : 0) + right * k; turret_of = at_player; } else turn(868, -right * k); turn(864, down * k);      // in the tank the view sideways follows its turret, which counts the other way round: 44D2C8
}
// Zoom as long as its button is held (setting zoom_button = hold; the person the port is for, 29 December 2026). The game knows only "one press on, the next one off". What it does is read from it: +698 of the player is 0 without a zoom, whatever the weapon,
// and what its buttons do too: +1AC0 of the controls is the player's own table, one word for each job with the button that has it (279A48; R3 is 800, L2 is 10): +0C zoom, +1C crouch. The player may give the buttons other jobs in the game (its page, or Alpha, Grenadier..): then R3 is left alone.
// Down: the press goes through as it is. Up: one press of ours, as soon as the game zooms. When the zoom ends by itself while the button is held (reloading, another weapon), it is asked for again. During reloading the game keeps a request until it can: so a zoom that comes after the button was let go is ended too
struct ZoomKey { bool down, quiet, ours; u64 pressed, asked, gap, pulse; int looks, tries, ends, low; };      // quiet: down, but the game is not told, because it zooms already; ours: a zoom that is there after letting go is to be ended; asked: our last press; gap: until then up, so that the next one counts as a press; looks: a press lasts two looks of the game at least. Not called in menus: what is owed when a pause begins is paid after it
static void zoom_key(ZoomKey& z, u32& press, bool job, bool known, bool on, u64 t) {
    const bool down = press != 0; if (!job) { z = {}; z.down = down; return; }
    if (down && !z.down) { z.quiet = known && on; z.ours = true; z.pressed = z.asked = t; z.tries = z.ends = z.low = 0; z.gap = z.pulse = 0; } z.down = down;
    if (down) {
        if (known && on) z.tries = 0; else if (known && z.ours && t - z.asked >= 700000 && z.tries < 8) { z.tries++; z.asked = t; z.gap = t + 60000; z.looks = 0; z.quiet = false; }
        if (z.gap) { press = 0; if (++z.looks > 2 && t >= z.gap) z.gap = 0; } else if (z.quiet) press = 0;
    } else {
        z.quiet = false; z.gap = 0;
        if (z.ours && known && !z.pulse) { if (!on) { z.low = 0; if (t - z.asked > 5000000) z.ours = false; } else if (++z.low > 1 && t - z.pressed >= 60000 && t - z.asked >= (z.ends ? 500000u : 0u)) { if (z.ends == 5) z.ours = false; else z.ends++, z.pulse = t + 60000, z.looks = 0, z.asked = t; } }
        if (z.pulse) { press = 255; if (++z.looks > 2 && t >= z.pulse) z.pulse = 0; }
    }
}
// Crouching by one press (setting crouch_button). The game crouches as long as its button is down: here it is told so until the next press, a jump or the player's death. +1D0 of the player is 2 while he crouches. Who presses in the air crouches on landing; what has not come after two seconds is forgotten.
// pad: only on a controller, where the button is a press on the stick; a key can be held
struct CrouchKey { bool was, jumped, on, seen, spent; u64 since; };
static void crouch_key(CrouchKey& k, u32& press, bool job, bool jump, bool known, bool crouched, bool dead, u64 t) {
    const bool down = press != 0, begins = down && !k.was; if (!job) { k = {}; k.was = down; k.jumped = jump; return; } k.was = down;
    if (begins) { k.spent = k.on; k.on = !k.on; k.seen = false; k.since = t; } if (!down) k.spent = false; if ((jump && !k.jumped) || dead) k.on = false; k.jumped = jump;
    if (known && crouched) k.seen = true; if (k.on && known && !k.seen && t - k.since > 2000000) k.on = false, k.spent = down; press = k.on ? 255 : k.spent ? 0 : press;
}
static void hands(u32 port, u32* press, u32*) {
    static ZoomKey keys[4]; static CrouchKey low[4]; if (port > 3) return; const u64 t = micros(); const Zoomed& z = zoomed_of[port];
    if (const int how = crouch_press; !how || (how == 1 && input::key_held((input::Target)input::L2) && !(port && split))) low[port] = {}; else if (const auto w = where(port); (w == input::IN_AIM || (w == input::AT_GUN && !(port && split) && input::key_held((input::Target)input::R2))) && z.seat == input::ON_FOOT) crouch_key(low[port], press[PAD_L2], z.crouches == 0x10, press[PAD_CROSS] != 0, t - z.at < 300000, z.low, hurt_of[port].health <= 0, t); else if (low[port].was = press[PAD_L2] != 0; w != input::IN_MENU) low[port].on = false;
    if (static const bool tell = getenv("TMX_ZOOM_TELL") != nullptr; tell) { static u32 was[4]; const u32 now = low[port].on | z.low << 1 | (press[PAD_L2] != 0) << 2 | (z.crouches != 0x10) << 3; if (now != was[port]) was[port] = now, log("CROUCH player %u: %s, the game %s, told %u%s", port + 1, now & 1 ? "on" : "off", now & 2 ? "crouches" : "stands", now >> 2 & 1, now & 8 ? ", another job" : ""); }
    if (static const bool tell = getenv("TMX_ZOOM_TELL") != nullptr; tell && !port) if (u8* m = memory; const u32 p = player) if (m) { static u32 was[3]; const u32 now[3] = { (u32)ld32(m + p + 984), (u32)ld32(m + p + 1536), (u32)where(0) }; if (memcmp(was, now, sizeof was)) memcpy(was, now, sizeof was), log("SEAT: state %u, sits in %X, where %u", now[0], now[1], now[2]); }
    if (static const char* const to = getenv("TMX_SNAP"); to && !port) { static FILE* f = fopen(to, "wb"); static u64 last; u8* m = memory; const u32 p = player; if (f && m && p && t - last > 250000) { last = t; const float at = (float)seconds(); fwrite(&at, 4, 1, f); fwrite(m + p, 1, 17200, f); if (const u32 q = (u32)ld32(m + p + far_back(16016))) fwrite(m + q, 1, 6852, f); else { static const u8 none[6852] = {}; fwrite(none, 1, 6852, f); } fflush(f); } }      // tests: the player's own data, four times a second
    if (!zoom_holds) { keys[port] = {}; return; } if (where(port) == input::IN_MENU) return; zoom_key(keys[port], press[PAD_R3], z.zooms == 0x800, t - z.at < 300000, z.on, t);
    if (static const bool tell = getenv("TMX_ZOOM_TELL") != nullptr; tell) { static u32 was[4]; const u32 now = keys[port].down | (t - z.at < 300000) << 1 | z.on << 2 | (press[PAD_R3] != 0) << 3 | z.zooms << 4; if (now != was[port]) was[port] = now, log("ZOOM player %u: button %u, the game %s, told %u; zoom lies on %X, crouch on %X", port + 1, now & 1, !(now & 2) ? "says nothing" : now & 4 ? "zooms" : "does not zoom", now >> 3 & 1, now >> 4, z.crouches.load()); }
}
static double turret_turn(u32 driver) { if (driver != turret_of) return 0; turret_took = micros(); return std::exchange(turret, 0); }
#include "own_keys.h"
static void playing(u8* m) { static u32 last; memory = m; if (const u32 n = (u32)ld32(m + kPicture); n != last) { last = n; went_on = micros(); } }
static input::Where where(u32 port) {                                      // +1536: what the player drives or fires from. There the mouse pushes the right stick, as far as it is fast
    const u64 now = micros(), seen = port && split ? viewed_others.load() : viewed.load(); const bool plays = now - went_on < 200000 && (now - seen < 200000 || (!in_menu && now - held < 300000));
    // The weapon wheel (R2). While it is open the campaign turns no view, asks for no hands and counts no pictures. That looked like a menu: the keys of play fell away, the key of the wheel with them, the wheel closed, play went on and the key opened it once more, for ever (the tester, 27 December 2026).
    // So who has begun to hold its key while playing goes on playing until it is let go, and after a moment the mouse pushes the stick instead of turning the view: the game chooses by the stick
    // The same holds for a controller whose wheel lies on another button than R2 (modern: R1), which in a menu has its standard job.
    static std::atomic<u64> choosing[4], chosen[4]; const bool key = !(port && split) && input::key_held((input::Target)input::R2); if (std::atomic<u64>& c = choosing[port & 3]; !key && !(input::who_holds(input::R2) >> port & 1)) { if (c.exchange(0)) chosen[port & 3] = now; if (now - chosen[port & 3] < 400000) return input::IN_AIM;      /* it takes the game a moment to go on; as in a menu, who crouches would stand up in it */ } else if (const u64 since = c) return key && now - since > 180000 ? input::AT_GUN : input::IN_AIM; else if (plays) c = now;
    if (now - went_on > 200000) return input::IN_MENU; if (in_menu) { static bool swipes; if (const bool x = now - in_match < 30000000 && !match_menu_open(); x != swipes) input::menus_point_everywhere(!(swipes = x));      /* what else is asked within a match has no pointer of ours: there a swipe of the mouse chooses. Half a minute: nobody looks round while the player is dead or the points are shown */ return now - seen < 200000 ? input::IN_AIM : input::IN_MENU; }      // the pages of the menu count pictures too
    if (now - seen < 200000 || now - held < 300000) return input::IN_AIM;
    u8* m = memory; const u32 p = player; return m && p && (u32)ld32(m + p + 1536) ? input::AT_GUN : input::IN_MENU;
}
// The wheel of the Jeep keeps the console's buttons, also with the layout Modern: R2 is the pedal there, L2 the way back. The tank and the other seats fire with R1 and do not use R2, so Modern fits. +984 of the player: 9 at the wheel of vehicles, 8 in the tank; +1D0: 14 in any seat
static input::Seat seat(u32 port) { if (!modern || port > 3) return input::ON_FOOT; const auto s = (input::Seat)zoomed_of[port].seat.load(); return s == input::ON_FOOT && where(port) == input::AT_GUN ? input::SITS : s; }
bool several_here() { return split; } bool in_play() { return where(0) != input::IN_MENU || (split && where(1) != input::IN_MENU); }                   // photo_mode.h
bool drives() { u8* m = memory; const u32 p = player; return m && p && (u32)ld32(m + p + 1536); }
// Where the player is, for the list of the slowest places (slow_places.cpp). The player's block +16020: the body, its place at +48; +868 the heading. The level is the one whose files were opened last
static bool place(PlayerPlace& o) {
    const u32 p = listed; if (in_menu) return false; snprintf(o.level, sizeof o.level, "%u", level_now.load()); u8 b[12], h[4]; auto word = [](const u8* at) { u32 x; memcpy(&x, at, 4); return _byteswap_ulong(x); };
    if (!p || !copy_guest(p + 16020, b, 4) || !copy_guest(p + 868, h, 4)) return true; const u32 body = word(b); if (body < 0x10000 || body & 3 || !copy_guest(body + 48, b, 12)) return true;      // the level is being taken down: anything may stand there
    o.x = std::bit_cast<float>(word(b)); o.y = std::bit_cast<float>(word(b + 4)); o.z = std::bit_cast<float>(word(b + 8)); o.look = std::bit_cast<float>(word(h)) * 57.29578f; o.there = true; return true;
}
// in_play() alone goes on while the player lies dead and the checkpoint is loaded again (+1536 still names what was in the hands): that stood in the list as the slowest place
static bool lives() { const u32 p = listed; u8 b[4]; u32 x; if (!in_play()) return false; if (in_menu || !p) return in_menu; if (!copy_guest(p + 11536, b, 4)) return false; memcpy(&x, b, 4); return std::bit_cast<float>(_byteswap_ulong(x)) > 0; }
// 173954, when a being goes over to another animation: it adds the height at which the new pose stands after its first step, and the way from the beginning to there is walked again with the next pictures. The leap of the swarmers
// (level 41 and others) is made for the sum of the two. It follows an animation that ran out, so its first step is what was left of the last picture: 0.063 s at 30, in which it reaches the top, 0.53 m twice. At 120 it was 0.005 to
// 0.02 s: they rose 0.6 m instead of 1.1 m, were set down by 1.2 m all the same, and some fell through the floor; then the door that waits for their death never opened. Here the height is that of the rest which steps of 1/30 s would have
// left, from the length, the beginning and the speed of the animation that ran out. Animations that begin elsewhere (in step with the one before, or cut off) are left alone: their first time is the same at every rate. Only the height
// of the pose is looked up anew, not its way to the sides
struct Begun { u32 of, clip; float at; }; static Begun begun[1024];   // by the animations of a being: when its present one would have begun at 30
static void pose_height(Ppu& c, u8* m) {
    const CodeState& s = code_state(); if (!s.on[FPS]) return;
    const u32 being = (u32)c.r[19], out = (u32)c.r[29], fresh = (u32)c.r[22], old = (u32)c.r[20], clip = (u32)ld32(m + (u32)c.r[31]); Begun& b = begun[(being >> 4) % 1024]; const double at = ldf(m + (u32)ld32(m + fresh + 512) + 172); double then = at;
    if (const u32 was = old ? (u32)ld32(m + old + 512) : 0) {
        const u32 kind = (u32)ld32(m + was + 160), old_clip = kind ? (u32)ld32(m + kind) : 0; const double length = old_clip ? ldf(m + old_clip + 48) : 0, now = ldf(m + was + 172), step = ldf(m + was + 180) / 30;
        if (length > 0 && step > 0 && now >= length - 1e-4 && at < 2.5 * step) { const double way = length - (b.of == being && b.clip == old_clip ? b.at : 0); then = std::max(at, std::ceil(way / step - 0.01) * step - way); }
    }
    if (s.part >= 0.99) then = at; b = { being, clip, (float)then }; if (then <= at) return;
    then = std::min(then, std::max(at, (double)ldf(m + clip + 48))); u8 pose[64]; memcpy(pose, m + out, 64); Ppu k = c; k.r[3] = out; k.r[4] = (u32)ld32(m + (u32)c.r[31] + 8); k.r[5] = c.r[18]; k.f[1] = then; memset(m + out, 0, 64);
    g_code[(kPoseAt - g_code_begin) / 4](k, m); memcpy(pose + 36, m + out + 36, 4); memcpy(m + out, pose, 64);
}
// The game waits for its SPUs in circles: a few hundred steps of nothing, a look at the clock, a look at the word. Here the core rests until the word's line is written (waits.h) or 20 us are over; the pauses that know no word rest 1.5 us. (With few processors a rest also steps aside: waits.h.)
// TMX_PLAIN_WAITS=1: as the console
// TMX_WAITS=1 (tests): where the main thread waits like this and how long: every 5 s the sites (the caller, and for the pauses the caller's caller) with milliseconds and waits for a picture. Steps less than 60 us apart at one site are one wait
static void wait_seen(u8* m, const Ppu& c, u32 at) {
    static const bool on = getenv("TMX_WAITS") != nullptr; if (!on) return; struct Site { u64 ticks, waits; }; static thread_local std::map<u64, Site> sites; static thread_local u64 last_site, last, from; static thread_local u64 told; static thread_local u32 pictures;
    u32 up = (u32)c.lr; if (!at) { u32 sp = (u32)c.r[1]; for (int i = 0; i < 2 && sp; i++) { const u32 back = (u32)ld64(m + sp); if (back <= sp || back - sp > 0x4000) break; const u32 r = (u32)ld64(m + back + 16); if (r > 0x10000 && r < 0x700000) up = r; if (i == 0 && !in_menu && !(up >= 0xD84A4 && up < 0xD8594)) break; sp = back; } }
    const u64 now = __rdtsc(), site = up; if (site != last_site || now - last > (u64)(60 * ticks_per_micro)) { if (last_site) { Site& x = sites[last_site]; x.ticks += last - from; x.waits++; } from = now; last_site = site; } last = now;
    static thread_local ULONG64 cycles; static thread_local double rested; if (const u64 t = micros(); t - told > 5000000) { const u32 n = (u32)ld32(m + kPicture), k = n - pictures; if (told && k) { std::string l; char b[80]; double all = 0; for (auto& [a, x] : sites) all += (double)x.ticks; ULONG64 now_cycles; QueryThreadCycleTime(GetCurrentThread(), &now_cycles); snprintf(b, sizeof b, " %.2f million cycles, %.2f of them waiting here;", (double)(now_cycles - cycles) / k / 1e6, all / k / 1e6); l += b; for (auto& [a, x] : sites) if ((double)x.ticks / ticks_per_micro / 1000 / k > 0.03) { snprintf(b, sizeof b, " %llX: %.2f ms in %.1f;", a, (double)x.ticks / ticks_per_micro / 1000 / k, (double)x.waits / k); l += b; } log("game: waits for a picture:%s", l.c_str()); } sites.clear(); told = t; pictures = n; QueryThreadCycleTime(GetCurrentThread(), &cycles); (void)rested; }
}
static void wait_step(u8* m, u32 at) {
    static const bool plain = getenv("TMX_PLAIN_WAITS") != nullptr; if (plain) return; static const u64 moment = (u64)(1.5 * ticks_per_micro); alignas(64) static thread_local u64 nothing[8];
    if (at) { const volatile u32* w = (const volatile u32*)(m + at); rest_until(w, 20, [&] { return (_byteswap_ulong(*w) & 2) != 0; }); } else { rest_arm(nothing); rest(moment); }
}
// The detail of the world: a piece that is further away than so many of its own radii is not drawn. 0: as on the console. Through a sight (f30 is 2 then) twice as far. The setting [picture] detail: original, reduced, low; a number (tests): so many radii
static std::atomic<bool> skip_films;                                  // [game] skip_films: START ends a film also the first time
static bool film_new;                                                  // the film over the loading was never seen before (44A54); only the thread that shows it asks
static std::atomic<bool> far_detail;                                  // "high": as through a sight, all the time (lists/patches_campaign.txt, the nine places at the end)
static std::atomic<float> detail_radii{ 0 };
static std::atomic<bool> mouse_assist;                                // [game] mouse_aim_assist
// How fast the right stick turns the view: the game reads its own setting (0 to 1 in nine steps, +44 of the player's controls) at three places of 29ADF8, and only its main menu can change it. A number here (1 to 10) stands in for it
// while playing, what the game has saved stays as it is. In split screen everybody keeps their own.
static std::atomic<int> stick_speed;                                  // [game] stick_speed, 0: the game's own
static double stick_pace(const u8* m, u32 controls) { const int n = stick_speed.load(std::memory_order_relaxed); return n && !several_players(m) ? (float)(n - 1) / 9 : ldf(m + controls + 0x44); }
static bool option_set(const std::string& name, const std::string& value) {
    if (name == "upscaling" || name == "upscaling_quality" || name == "dlss_preset") return gpu::upscale::set(name, value);
    if (name.starts_with("hdr")) return hdr::set(name, value); if (name.starts_with("colour_")) return colour::set(name.substr(7), value);
    if (name == "haptics") return (value == "0" || value == "1") && input::set("haptics", value == "1" ? "full" : "off");      // the game has no vibration of its own, so there is only all of it or nothing: sounds_felt.cpp
    if (name == "haptics_strength") return input::set("haptics_strength", value);
    if (name == "button_layout") { modern = value == "modern" || value == "modern2"; return modern || value == "original"; }      // only what was chosen: its buttons stand in [buttons]
    if (name == "filtering") { const int n = atoi(value.c_str()); if (n < 0 || n > 16) return false; gpu::finer_slopes = n; return true; }
    if (name == "skip_films") { skip_films = value == "1"; return value == "0" || value == "1"; }
    if (name == "flashlight_shadows") { torch_shadows = value == "all"; return torch_shadows || value == "original"; }
    if (name == "zoom_button") { zoom_holds = value == "hold"; return zoom_holds || value == "toggle"; }
    if (name == "crouch_button") { crouch_press = value == "pad" ? 1 : value == "press" ? 2 : 0; return crouch_press || value == "hold"; }
    if (name == "photo_invert") return value == "0" || value == "1";      // the photo mode asks for it when it opens: photo_game.cpp
    if (name == "mouse_dpi") return atoi(value.c_str()) >= 100;      // only shown: menu_pages.cpp
    if (name == "stick_speed") { char* e; const long n = strtol(value.c_str(), &e, 10); if (e == value.c_str() || *e || n < 0 || n > 20) return false; stick_speed = (int)n; return true; }
    if (name == "mouse_aim_assist") { mouse_assist = value == "1"; return value == "0" || value == "1"; }
    if (name != "detail") return wide_set(name, value); far_detail = value == "high"; if (value == "original" || value == "high") detail_radii = 0; else if (value == "reduced") detail_radii = 30; else if (value == "low") detail_radii = 12; else { char* e; const float x = strtof(value.c_str(), &e); if (e == value.c_str() || *e || !(x >= 0)) return false; detail_radii = x; } return true;
}
static void piece_seen(Ppu& c, u8* m) {
    static u32 seen, gone; static u64 told; const float k = detail_radii.load(std::memory_order_relaxed); const double most = k > 0 ? std::min(c.f[12], (double)ldf(m + (u32)c.r[31] + 0x7C) * k * c.f[30]) : c.f[12];
    static const bool stats = getenv("TMX_STATS") != nullptr; if (stats) { if (!(c.f[31] > c.f[12])) { seen++; if (c.f[31] > most) gone++; } if (const u64 t = micros(); t - told > 5000000) { told = t; log("game: %u pieces of the world near enough, %u of them left out by the setting detail (%.0f radii)", seen, gone, (double)k); seen = gone = 0; } }
    c.f[12] = photo_open() ? 1e9 : most;                              // the free camera sees everything, however far away
}
// A jump and a fall. The game takes gravity (20 m/s in a second) off the speed first and moves the player then: with steps of 1/30 s every point of the way lies lower than with small ones, by v = gravity / 60 times the time in the air. A jump was 1.37 m high at 30 pictures a
// second and 1.47 at 240, and took longer ("floaty", 29 December 2026). Here the way of a picture loses what is missing to that: the same curve at every rate, through the points of the console. The speed itself stays (damage by falling). TMX_FALL=0: as it was
static struct { u32 of, picture; float drop; } fall;
static void fall_step(const Ppu& c, u8* m) {
    static const bool off = [] { const char* e = getenv("TMX_FALL"); return e && *e == '0'; }(); const u32 player = (u32)c.r[31]; if (off || fall.of != player || fall.picture != (u32)ld32(m + kPicture)) return; fall.of = 0;
    const float missing = 1 / 30.f - ldf(m + kPictureTime); const u32 body = (u32)ld32(m + player + far_back(16020)), way = (u32)c.r[1] + (in_menu ? 0x1A0 : 0x180) + 4; if (missing > 0 && body) stf(m + way, ldf(m + way) - fall.drop / 2 * missing * ldf(m + body + 208));
}
static bool code_hook(Ppu& c, u8* m, u32 at) {
    if (in_menu) {                                                    // lists/patches_menu.txt: the twin's address in the campaign
        static constexpr Pair places[] = { { 0xD7F48, 0xE62D4, 0xEB674 }, { 0x1C9100, 0x1E0384, 0x1E7560 }, { 0xA3150, 0xB09EC, 0xB5D40 }, { 0x508EC, 0x5C584, 0x60EF8 }, { 0xD44A4, 0xE2830, 0xE7A90 }, { 0xB7A00, 0xC5290, 0xCA620 }, { 0x1EA864, 0x2016B8, 0x208B18 }, { 0x1F4500, 0x20B520, 0x212980 }, { 0x2A4E08, 0x2DE120, 0x2F57D8 }, { 0x2A50B8, 0x2DE3B0, 0x2F5A68 }, { 0x2A4F30, 0x2DE218, 0x2F58D0 }, { 0x1B088, 0x1C9CC, 0x1D014 }, { 0x2AB1FC, 0x2E5F20, 0x2FE44C }, { 0x2ABD6C, 0x2E6668, 0x2FEBAC }, { 0x2AC020, 0x2E6AC8, 0x2FF02C }, { 0x2AA98C, 0x2E484C, 0x2FC8AC }, { 0x2ABAF4, 0x2E5828, 0x2FE0C0 }, { 0x174BA8, 0x182838, 0x1892A8 }, { 0x44D2C8, 0x48BA50, 0x4BF748 }, { 0x29B330, 0x2D276C, 0x2EB294 }, { 0x29B500, 0x2D293C, 0x2EB464 }, { 0x29B518, 0x2D2954, 0x2EB47C }, { 0xC7AAC, 0xD5D9C, 0xDAFD8 }, { 0x67850, 0x750EC, 0x79B08 }, { 0x6AD1C, 0x785B8, 0x7CFD4 }, { 0x6AEB0, 0x7874C, 0x7D168 }, { 0x73680, 0x80F1C, 0x85938 }, { 0x89004, 0x968A0, 0x9BBE8 }, { 0x96CA4, 0xA4540, 0xA9894 }, { 0xA2F24, 0xB07C0, 0xB5B14 }, { 0xA3114, 0xB09B0, 0xB5D04 }, { 0x11102C, 0x11F0F4, 0x125AFC } };
        u32 k = 0; while (k < std::size(places) && (extra_runs ? places[k].updated : places[k].menu) != at) k++; if (k == std::size(places)) return false; at = places[k].campaign;
    }
    static const bool plain_waits = getenv("TMX_PLAIN_WAITS") != nullptr;
    // Three as on the console. With four or five nothing was gained at the square of part 1 (25 December). TMX_SPUS=4 to 6 for tests
    static const u32 job_spus = [] { const char* e = getenv("TMX_SPUS"); const int n = e ? atoi(e) : 3; return (u32)std::clamp(n, 1, 6); }();
    switch (at) { case 0x29B330: c.f[30] = stick_pace(m, (u32)c.r[10]); return true; case 0x29B500: c.f[0] = stick_pace(m, (u32)c.r[9]); return true; case 0x29B518: c.f[0] = stick_pace(m, (u32)c.r[11]); return true; case 0xD7F48: c.r[3] = job_spus; return true; case 0x1C9100: { static const bool rests = getenv("TMX_REST_RESULTS") != nullptr; wait_seen(m, c, 1); if (rests) wait_step(m, 0); return true; }
        case 0xA3150: piece_seen(c, m); return true; case 0x508EC: wait_seen(m, c, 1); wait_step(m, (u32)ld32(m + kDoneWord)); return true; case 0xD44A4: wait_seen(m, c, 0); wait_step(m, 0); if (!plain_waits) c.r[3] = 1; return true; case 0xB7A00: wait_seen(m, c, 0); wait_step(m, 0); if (!plain_waits) c.ctr = 1; return true;      // the loops that wait: one step of ours instead of all of theirs
    case 0x1B088: c.r[3] = (u32)c.r[3]; wide_renew(c, m); if (!in_menu) photo_camera(c, m); return true;      // the matrix of the camera is ready: src/photo_game.cpp
        case 0x1EA864: count(m); return true; case 0x1F4500: c.f[2] /= code_state().part; return true;      // a share as c^(1/(60 * time)), upside down: right only at 30. Now it is always that of 1/30 s, and the lines behind its calls make it that of this picture
        case 0x2A4E08: { double slowed = c.f[29] > 0 && c.f[29] < 0.999 ? c.f[29] : 1; const float seen = wide_seen(m, (u32)ld32(m + (u32)c.r[31] + 1112), slowed); sight = (seen < 0.995f ? input::mouse_zoomed(seen) : 1) * slowed; c.f[29] = c.f[29] * wide_stick(m, (u32)ld32(m + (u32)c.r[31] + 1112)); return true; }      // through a sight the picture goes as far under the hand as without one (rule 4.10; the person the port is for and the tester, 28 December 2026). Until then: the game's own part for the stick, angle by angle, right only at the console's field of view. What a heavy weapon slows counts with and without a sight
        case 0x2A4F30: case 0x2AB1FC: if (!in_menu) c.r[0] = m[(u32)c.r[9] + 0x74]; else c.r[9] = (u64)(s64)(s32)(u32)ld32(m + (u32)c.r[3] + 0x24); { static const bool say = getenv("TMX_ASSIST_SAY") != nullptr; static int last = -1; const bool rests = !mouse_assist && input::keys_were_last((u32)ld32(m + (u32)c.r[31] + 0x458) & 3);      /* r31: the player, +458 his number; in multiplayer r0 is still needed by the next lines */ const int now = (c.r[in_menu ? 9 : 0] & 0xFFFFFFFF ? 1 : 0) + (rests ? 2 : 0); if (say && now != last) last = now, log("aim assist: the game's option %s, %s", now & 1 ? "on" : "off", rests ? "rests for keyboard and mouse" : "as the game has it"); if (rests) c.r[in_menu ? 9 : 0] = 0; } return true;      // "aim assist" of the game's options: the first place pulls the view after a target while the player walks, the second his steps
        case 0x67850: case 0x6AD1C: case 0x6AEB0: case 0x73680: case 0x89004: case 0x96CA4: case 0xA2F24: case 0xA3114: case 0x11102C: if (!in_menu && far_detail.load(std::memory_order_relaxed)) c.f[0] = 0; return true;      // f0: how much of the usual view the lens takes in, 1 from the hip; at 0.8 and less, through a sight, the game counts every distance limit twice
        case 0x2FE54: if (skip_films.load(std::memory_order_relaxed)) c.r[3] = 1; return true;      // a film between two levels or in one: "was it seen before?"; only then START ends it
        case 0x44A54: if (skip_films.load(std::memory_order_relaxed)) { film_new = !c.r[11]; c.r[11] = 1; } else film_new = false; return true;      // the same for the film over the loading of a level: a loop of its own. The game lets any button end it; one that was never seen only START, for whoever still holds the trigger
        case 0x44A64: case 0x44AC8: if (film_new) c.r[0] &= 0x200; return true;      // the buttons just pressed, of the first and the second controller
        case 0xC7AAC: snow(c, m); return true;
        case 0x2A50B8: view(c, m); return true;
        case 0x2ABD6C: case 0x2AC020: case 0x2ABAF4: fall = { (u32)c.r[31], (u32)ld32(m + kPicture), (float)c.f[1] }; return true; case 0x2AA98C: fall_step(c, m); return true;
        case 0x29F5C8: { static const bool say = getenv("TMX_LIGHT_SAY") != nullptr; if (say) log("the flashlight goes on: this level %s its shadows%s", c.r[28] ? "has" : "is without", torch_shadows ? ", they are asked for everywhere" : ""); if (torch_shadows) c.r[28] = 1; if (static const bool turns = getenv("TMX_LIGHT_TURNS") != nullptr; turns) { static u32 n; c.r[28] = n++ & 1; log("the flashlight: shadows %s", c.r[28] ? "on" : "off"); } return true; }      // asked for on the project's page, December 2026
        case 0x174BA8: pose_height(c, m); return true;
        case 0x44D2C8: c.f[30] += turret_turn((u32)c.r[22]); return true; } return false;
}
// The language of texts and voices, the console's number: the disc has English, French, Spanish, German and Italian with voices, Dutch and Portuguese as text. [game] language, "auto" is that of Windows
static std::atomic<bool> english{ false }; bool english_texts() { return english; }      // skill_points.cpp
static u32 spoken_language() {
    static const char* const names[] = { "english", "french", "spanish", "german", "italian", "dutch", "portuguese" }; static const u32 windows[] = { 0x09, 0x0C, 0x0A, 0x07, 0x10, 0x13, 0x16 }; const char* e = getenv("TMX_LANGUAGE"); u32 at = 0; bool found = false;
    for (u32 i = 0; e && i < 7; i++) if (!_stricmp(e, names[i])) at = i, found = true; if (!found) { const u32 w = GetUserDefaultUILanguage() & 0x3FF; for (u32 i = 0; i < 7; i++) if (windows[i] == w) at = i; }
    log("the game speaks %s (%s)", names[at], found ? "chosen" : "the system's language, or English"); english = !at; return at + 1;
}
[[maybe_unused]] static const bool on = [] {
    game.rate_changed = rate_changed; game.happens = happens; game.triggers = triggers; game.flip = flip; game.code_hook = code_hook; game.code_ready = code_ready; game.where = [](u32 p) { const u32 w = (u32)where(p); static const bool told = getenv("TMX_WHERE") != nullptr; if (told) { static std::atomic<u32> last{ 99 }; if (last.exchange(w) != w) log("test: %s", w == input::IN_MENU ? "a menu, a film or a pause" : w == input::IN_AIM ? "somebody plays" : "at a gun or a wheel"); } return w; }; game.first_port = [] { return 0; }; input::own_keys(kKeys, true); input::gyro_for(20); input::menus_point_everywhere(true); game.flat = wide_flat; game.option = option_set; game.hands = hands; input::seats(seat, input::TRIANGLE, input::PAD_CODE + 8);
    game.settings_before = [](const std::string& s) { std::string o = keys_before(s); if (!o.empty()) log("settings.ini: T is the spotlight now and B finds the partner, as their names have always said"); return o; };
    game.standard = [](const char* part, const char* name) -> const char* { static const char* const modern[][3] = { { "picture", "button_layout", "modern" }, { "picture", "zoom_button", "hold" }, { "picture", "crouch_button", "pad" }, { "buttons", "r1", "Pad R2" }, { "buttons", "r2", "Pad R1" }, { "buttons", "r3", "Pad L2" }, { "buttons", "l2", "Pad left stick press" }, { "buttons", "l3", "none" }, { "buttons", "triangle", "Pad top, Pad right stick press" } };      /* for new players, as in launcher/src/options.cpp */ for (auto& x : modern) if (!strcmp(part, x[0]) && !strcmp(name, x[1])) return x[2]; return nullptr; };
    game.file = file; game.in_play = lives; game.place = place; game.clock = [] { return clock_sum.load(); }; game.language = spoken_language;
    return true;
}();
}
