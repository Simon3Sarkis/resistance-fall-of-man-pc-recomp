// What the photo mode needs of My Game (runtime/parts/photo/photo.h, struct Game). Campaign program only.
//   The camera: once a picture 1AEC4 has made the matrix "view to world" (rows: left as seen on the screen, up, forward, place; metres, y is up) and gives it to B54B4, which works out all else, the planes for culling too; twice, for the world and for the weapon, which has a lens of its own. lists/patches_campaign.txt calls
//   photo_camera() just before (1B088). The lens is the matrix at +C0 of each block; the game writes it only when the angle changes.
//   Time: word 0 of the game's clock (10330B40): 0 it runs, 2 it stands; the game goes on drawing. Signs: 1017A680, 2 = none. What walls hide from a player is drawn as well (1017A44C, the game's own switch -noocclusion).
//   It runs again when the button that left the photo mode is let go: as long as the console's system has the controllers the game opens its pause menu.
//   Out of the pause menu: the menu is left first, and the first picture in which the player can move again stands still.
//   Tests: TMX_PHOTO_OPEN=SECOND opens it then, as the key does; TMX_PHOTO_CLOSE=SECOND closes it
#include "photo_mode.h"
#include "../parts/photo/photo.h"
#include "game.h"
#include "pads.h"
#include "../../launcher/src/pc_settings.h"
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace tmx::rt {
namespace {
using photo::P; using photo::Eye;
constexpr u32 kClock = 0x10330B40, kSigns = 0x1017A680, kNoHiding = 0x1017A44C, kView = 0x1032A500 + 0x1180, kWeapon = 0x300, kLens = 0xC0;
std::atomic<bool> want, frozen, leave, two; std::atomic<u64> seen, split, soon; u32 before[3]; bool taken;      // seen: the last picture with a camera; split: the last one with a second view; two: the game was last played by two on one screen (its pause menu has no camera to see it by)
struct Lens { u32 at; u8 own[64], ours[64]; bool kept; } world{ kView + kLens, {}, {}, false }, weapon{ kView + kWeapon + kLens, {}, {}, false };
float rd(const u8* p) { u32 x = ld32(p); float f; memcpy(&f, &x, 4); return f; } void wr(u8* p, float f) { u32 x; memcpy(&x, &f, 4); st32(p, x); }
void keep(Lens& l, const u8* m) { if (!l.kept || memcmp(m + l.at, l.ours, 64)) memcpy(l.own, m + l.at, 64), l.kept = true; }      // what stands there is the game's, unless we wrote it
void put(Lens& l, u8* m, float x, float y) { memcpy(l.ours, l.own, 64); for (int k = 0; k < 4; k++) wr(l.ours + k * 16, rd(l.own + k * 16) * x), wr(l.ours + k * 16 + 4, rd(l.own + k * 16 + 4) * y); memcpy(m + l.at, l.ours, 64); }      // across and up and down, as parts of the game's own
void give_back(Lens& l, u8* m) { if (l.kept && !memcmp(m + l.at, l.ours, 64)) memcpy(m + l.at, l.own, 64); l.kept = false; }
std::string why() {
    if (program_now().name != "campaign") return "Only in the campaign."; const u64 now = micros(); if (two) return "Not in split screen."; if (now - seen > 500000 || !in_play()) return "Only while you play."; return "";
}
bool still() { return frozen; } void stand(bool on) { want = on; }
void take() {} void back() { want = false; }                            // all else is done in photo_camera, on the game's thread
}
namespace photo { const Game game{ "My Game", why, still, stand, take, back, 8, 1 | 8, 1, false, "MY WEAPON", "Your weapon and hands. They are only to be seen from your own place.", "", "" }; }
bool photo_open() { return photo::open(); }
std::string photo_why_not() { if (program_now().name != "campaign") return "Only in the campaign."; if (two) return "Not in split screen."; return seen ? "" : "Only while you play."; }      // in the pause menu there is no camera
void photo_from_menu() { leave = true; soon = micros(); } bool photo_leaves_menu() { return leave.exchange(false); }
void photo_camera(Ppu& c, u8* m) {                                     // on the game's main thread
    const u32 view = (u32)c.r[3], matrix = (u32)c.r[29]; const u64 now = micros(); if (view != kView) { split = now; two = true; return; } if (two && now - split > 1000000 && seen > split) two = false; seen = now;
    static const bool first = [] { pads_photo = [] { photo::ask(true); }; photo::upside_kept = [](int put) { if (put >= 0) pc::keep("photo_invert", put ? "1" : "0"); return pc::value("photo_invert") == "1"; }; return true; }(); (void)first; static double at = [] { const char* e = getenv("TMX_PHOTO_OPEN"); return e && *e ? atof(e) : 0.; }(); if (at > 0 && seconds() >= at) at = 0, photo::ask(true);
    static double end = [] { const char* e = getenv("TMX_PHOTO_CLOSE"); return e && *e ? atof(e) : 0.; }(); if (end > 0 && seconds() >= end) end = 0, photo::ask(false);
    if (soon) { if (now - soon > 8000000) soon = 0; else if (in_play()) soon = 0, photo::ask(true); }      // the menu goes away within a second; when a question about changed settings comes first, a little later
    if (want != frozen && (want || !pads_busy())) { const bool on = want; const u32 is = (u32)ld32(m + kClock); if (!on) st32(m + kClock, before[0]); else if (is != 2) before[0] = is, st32(m + kClock, 2); if (on && is == 2) want = false; else frozen = on; }      // it stands already: the pause menu is about to come, that is its clock and not ours
    P row[4]; for (u32 r = 0; r < 4; r++) for (u32 k = 0; k < 3; k++) (&row[r].x)[k] = rd(m + matrix + r * 16 + k * 4);
    const bool open = photo::open(); if (open && !taken) { taken = true; before[1] = (u32)ld32(m + kSigns); before[2] = (u32)ld32(m + kNoHiding); st32(m + kNoHiding, 1); }
    if (open) {
        // the photo mode's space has z up and is right-handed: x, y or -y, z are the game's x, z, y
        static float turn; auto to = [&](P p) { return P{ p.x, p.z * turn, p.y }; }; auto from = [&](P p) { return P{ p.x, p.z, p.y * turn }; }; if (!turn) { turn = 1; if (camera::dot(camera::cross(to(row[2]), to(row[0])), to(row[1])) < 0) turn = -1; }      /* the first row points to the LEFT of the screen: A and D, and the look to the sides, were the wrong way round until 27 December 2026 (the tester) */
        keep(world, m); keep(weapon, m); const float high = rd(world.own + 20); const double fov = high > 0 ? 2 * std::atan(1 / (double)high) : 0.9; const P place = to(row[3]); const photo::Box around{ place - P{ 1500, 1500, 300 }, place + P{ 1500, 1500, 600 } };
        const Eye own = photo::eye_of(place, to(row[2]), to(row[1]), fov); const Eye e = photo::step({ own, around, [](P, P, photo::Hit&) { return false; } });
        if (static const bool say = getenv("TMX_GROUND_SAY") != nullptr; say && photo::open()) {      // tests: where the camera is, where it looks, and how far away is what it sees in the middle (facts/ground_seen.py)
            static u64 next; if (now > next) { next = now + 60000; const photo::Axes a = photo::axes(e); const P d = from(a.ahead), o = from({ (float)e.x, (float)e.y, (float)e.z }); log("seen: %.3f %.3f %.3f %.4f %.4f %.4f %.4f", o.x, o.y, o.z, d.x, d.y, d.z, photo::card_distance()); } }
        if (photo::open()) {
            const photo::Axes a = photo::axes(e); const P mine[4] = { from(a.right * -1.f), from(a.up), from(a.ahead), from({ (float)e.x, (float)e.y, (float)e.z }) }; for (u32 r = 0; r < 4; r++) for (u32 k = 0; k < 3; k++) wr(m + matrix + r * 16 + k * 4, (&mine[r].x)[k]);
            const float zoom = (float)(std::tan(fov / 2) / std::tan(e.fov / 2)); put(world, m, zoom, zoom); const P far_ = mine[3] - row[3]; const bool away = camera::dot(far_, far_) > 0.09f; const float w = (away && !drives()) || photo::hides().mine ? 0 : zoom; put(weapon, m, w, w); st32(m + kSigns, photo::hides().signs ? 2 : before[1]); return;      // 0: all of the weapon falls together into a point
        }
    }
    if (taken) { taken = false; give_back(world, m); give_back(weapon, m); st32(m + kSigns, before[1]); st32(m + kNoHiding, before[2]); }
}
}
