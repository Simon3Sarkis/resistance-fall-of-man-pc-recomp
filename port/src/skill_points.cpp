// The game's 44 skill points as achievements (the person the port is for, 28 December 2026). The console's game is older than trophies, but it has these: a list of its own with names, points and what is done, on the page SKILL POINTS of its extras. Names come from the game while it runs, in the
// player's language, so none of them is in the port. The kit keeps them (trophies.h, own_list), shows the message and the page in PC SETTINGS, and tells RecompLauncher, whose page has this game as "Game's Own": number + 1, because 0 is the platinum there.
// 67 places, 44 of them in use; the others are called NOT A SKILLPOINT in every language of the program. What is done stands in the player's profile, one bit each
#include "game.h"
#include "rt.h"
#include "trophies.h"
#include "tricks.h"
#include "font_codes.h"
#include <atomic>
#include <string>
#include <vector>
namespace tmx::rt { bool in_play(); bool english_texts(); namespace {
struct Places { u32 text, points, done; }; constexpr Places kCampaign{ 0x34F54, 0x35364, 0x35420 }, kMenu{ 0x39684, 0x39A94, 0x39B50 }, kUpdated{ 0x3C5FC, 0x3CA0C, 0x3CAC8 }; constexpr u32 MOST = 67;
u64 ask(const Ppu& from, u8* m, u32 what, u64 a) { Ppu c = from; c.r[3] = a; g_code[(what - g_code_begin) / 4](c, m); return c.r[3]; }      // one of the game's own small functions, on its own thread, with registers of our own
}
void skill_points(const Ppu& c, u8* m) {                                // on the game's thread, often; it looks twice a second
    static u64 next; const u64 now = micros(); if (now < next) return; next = now + 500000; const Places& p = program_now().name != "menu" ? kCampaign : extra_runs ? kUpdated : kMenu;
    if (static bool there; !there) {
        trophies::All a; for (u32 i = 0; i < MOST; i++) { const u32 t = (u32)ask(c, m, p.text, i); if (t < 0x10000) return; const std::string name = font_codes((const char*)m + t, false); if (name.empty()) return; if (name == "NOT A SKILLPOINT") continue;      // the texts are not there yet: later
            const int points = (int)ask(c, m, p.points, i); trophies::One o; o.number = i; o.grade = points > 3 ? 'G' : points > 2 ? 'S' : 'B'; o.name = name; o.detail = points > 0 ? std::to_string(points) + (points == 1 ? " point" : " points") : ""; o.told = i + 1; o.told_as = o.detail.empty() ? "Skill point" : "Skill point, " + o.detail; a.list.push_back(std::move(o)); }
        a.public_list = english_texts();
        there = true; trophies::game::word = "Skill point"; trophies::game::page = "SKILL POINTS"; trophies::game::grades = false; a.title = "Skill points"; log("skill points: %zu", a.list.size()); trophies::own_list("OWNR1FOM_00", std::move(a));
    }
    if (tricks::on()) return;                                         // extras (play_extras.cpp): what is earned there does not count
    static const char* script = getenv("TMX_SKILL_TEST"); if (script && &p == &kCampaign) { static u32 given; u32 k = 0; for (const char* t = script; t; t = strchr(t, ','), t = t ? t + 1 : t, k++) { double at; u32 n; if (k == given && sscanf(t, "%lf:%u", &at, &n) == 2 && seconds() >= at && n < MOST) { given++; u8* w = m + (u32)ask(c, m, 0x2B233C, 0) + 8944 + n / 32 * 4; st32(w, (u32)ld32(w) | 1u << (n & 31)); log("skill points: test, %u is done", n); } } }      // tests, campaign: "30:0,34:4" = at that second the game believes that it was earned
    // What comes with a saved game was earned earlier and gets no message. A profile comes in the menu or with the start of a level, all at once; so in the campaign, once somebody has played for three seconds, one or two new ones are news: also in a vehicle, at a gun, in a film and at the end of a level
    static u32 played; if (played < 6 && &p == &kCampaign && in_play()) played++;
    static bool had[MOST]; std::vector<u32> fresh; bool lost = false;
    for (u32 i = 0; i < MOST; i++) if (const bool is = (u32)ask(c, m, p.done, i) & 1; is != had[i]) { had[i] = is; if (is) fresh.push_back(i); else lost = true; }
    if (fresh.empty()) return; if (played < 6 || lost || fresh.size() > 2) { trophies::give_earlier(fresh); if (script) log("skill points: test, %zu taken over in %llu us", fresh.size(), (unsigned long long)(micros() - now)); } else for (u32 i : fresh) trophies::give(i);
}
}
