// The name of this file has to come after game.cpp in the alphabet (letters.cpp says why).
// The page EXTRAS (30 December 2026; the kit's tricks.h has the rules: a saved game of its own, no skill points, never in the normal game). The makers left switches for tests in both programs, read from a command line that no player has. Of these "-unlockalllevels",
// "-unlock_movies" and "-unlock_journal" still work; here the same words of memory are set. "-superplayer" is read and never asked for, and "-allweapons" only keeps the notes about new weapons away: so invincible, ammunition and weapons are ours. Only the campaign: nothing here touches the multiplayer part.
// All levels: with that switch the game answers "difficulty 5" for every level, but its page LOCATION SELECT has names for 1 to 4 only, and its script ended at the first line. menu_pages.cpp (LevelHandler) gives it an empty fifth one
#include "game.h"
#include "rt.h"
#include "tricks.h"
#include <map>
#include <array>
namespace tmx::rt { bool in_play(); namespace {
using namespace tricks; constexpr u32 kHurt = 0x29EEC0, kThings = 0x102A8480, kHas = 0x296B94, kSlot = 0x296B0C, kGive = 0x2A736C, kName = 0x10330C90, kRounds = 0x3BC, kMost[4] = { 0x338374, 0x3381FC, 0x3383B0, 0x3382AC };      // kHurt (player, how much, ...): takes health away. kHas (player, kind): 1 if they carry one. kSlot (player, 0 to 15): what lies in this place, or 0. kGive (player, a name, kind, 1 into the hands, 0, 1 empty), as the game's scripts call it: 0 if the level has not loaded this weapon. kRounds, in the weapon: loaded, in reserve, the same of the second kind; kMost: the game's answers how many fit
struct Word { Which which; u32 at; }; constexpr Word kCampaign[] = { { UNLOCKED, 0x1034F460 } }, kMenu[] = { { LEVELS, 0x103E1468 }, { UNLOCKED, 0x103E1410 }, { UNLOCKED, 0x10196A08 } }, kUpdated[] = { { LEVELS, 0x103E8288 }, { UNLOCKED, 0x103E8230 }, { UNLOCKED, 0x10198E10 } };
Fn* was; void hurt(Ppu& c, u8* m) { static const bool tell = getenv("TMX_EXTRA_TELL") != nullptr; const u32 p = (u32)c.r[3]; const float before = (float)ldf(m + p + 11536), much = (float)c.f[1]; if (tricks::on(INVINCIBLE)) c.f[1] = 0; c.pad0 = 1; was(c, m); if (tell) log("hurt: %X lr %X, %.2f, health %.2f > %.2f", p, (u32)c.lr, (double)much, (double)before, (double)ldf(m + p + 11536)); }
void (*ready_was)(); void ready() { if (ready_was) ready_was(); if (!tricks::on() || program_now().name != "campaign") return; Fn*& f = g_code[(kHurt - g_code_begin) / 4]; was = f; f = hurt; }
[[maybe_unused]] const bool there = [] { here = true; not_saves = { "/USRDIR/cache", "/USRDIR/data" }; files() = { "/dev_hdd0/game/BCES00001/USRDIR/quick.sav", "/dev_hdd1/cache/PROFILE.SAV" }; ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
void extras_picture(u8* m) {                                          // on the game's thread, once a picture
    if (!tricks::on()) return; static bool set[3]; auto each = [&](const auto& list) { u32 k = 0; for (const Word& w : list) { const bool want = tricks::on(w.which); if (want != set[k]) { set[k] = want; st32(m + w.at, want); } k++; } };
    if (program_now().name == "campaign") each(kCampaign); else if (extra_runs) each(kUpdated); else each(kMenu);
}
static void arm(const Ppu& from, u8* m, u32 player) {                 // all weapons that this level has: one look at one kind, four times a second, beginning two seconds after there is something in the hands
    struct Turn { u32 of, kind, given; u64 next, seen; }; static Turn two[2]; const u64 now = micros(); Turn* mine = nullptr; for (Turn& t : two) if (t.of == player) mine = &t;      // each player of two has their own
    if (!mine) { mine = two[0].seen <= two[1].seen ? &two[0] : &two[1]; *mine = { player, 0, 0, now + 2000000, now }; } mine->seen = now; auto& [of, kind, given, next, seen] = *mine; if (now < next) return; next = now + 250000; auto ask = [&](u32 what, std::initializer_list<u64> a) { Ppu c = from; c.r[1] -= 0x800; c.r[2] = 0x6BD648; c.pad0 = 0; u32 k = 3; for (u64 x : a) c.r[k++] = x; g_code[(what - g_code_begin) / 4](c, m); return (u32)c.r[3]; };
    if (!in_play() || !ld32(m + player + 1536) || !(ldf(m + player + 11536) > 0) || ld32(m + player + 16132) == 1) { next = now + 2000000; return; }
    auto fill = [&](const char* what, u32 number, u32 thing) { const u32 w = thing ? (u32)ld32(m + thing + 64) : 0; if (!w || (u32)ld32(m + w + kRounds) || (u32)ld32(m + w + kRounds + 4)) return; u32 most[4]; for (u32 i = 0; i < 4; i++) { most[i] = ask(kMost[i], { w }); if (const u32 n = most[i]; n && n < 1000) m[w + kRounds + 2 * i] = (u8)(n >> 8), m[w + kRounds + 1 + 2 * i] = (u8)n; } log("extras: %s %u now has %u/%u, %u/%u rounds", what, number, most[0], most[1], most[2], most[3]); };
    const u32 k = kind++ % 16; if (tricks::on(AMMO)) fill("the weapon in place", k, ask(kSlot, { player, k }));      // a level also hands out weapons without a round
    if (!tricks::on(WEAPONS) || k > 12 || ask(kHas, { player, k })) return;      // 13 to 15 are no weapons for the hands (they hold 4500)
    const u8 was = m[0x1017F35C]; m[0x1017F35C] = 1; const u32 thing = ask(kGive, { player, kName, k, 0, 0, 0 }); m[0x1017F35C] = was; if (!thing) return; log("extras: weapon %u is given, %u so far", k, ++given); fill("weapon", k, thing);      // the word is "-allweapons": otherwise each of them opens its page of the notebook, a dozen in a row
}
void extras_player(const Ppu& c, u8* m, u32 player) {                               // the same for each player of the campaign: no weapon ever has less than it had
    if (!tricks::on() || program_now().name != "campaign") return; if (tricks::on(WEAPONS) || tricks::on(AMMO)) arm(c, m, player); static std::map<u32, std::array<u16, 4>> had; if (!tricks::on(AMMO)) { had.clear(); return; } const u32 table = (u32)ld32(m + kThings); if (!table) return; static u64 last; const u64 now_ = micros(); if (had.size() > 400 || now_ - last > 1000000) had.clear(); last = now_;      // after a level was loaded its numbers mean other weapons
    for (u32 k = 0; k < 44; k++) {                                    // what the player carries: the thing's number, in its table 384 bytes each
        const u32 h = (u32)ld32(m + player + 1536 + 4 * k); if (!h) continue; const u32 thing = table + 384 * (h & 0xFFFF); if ((u32)ld32(m + thing + 100) != h) continue; const u32 data = (u32)ld32(m + thing + 64); if (!data) continue;
        auto& a = had.try_emplace(h).first->second; for (u32 i = 0; i < 4; i++) { u8* p = m + data + kRounds + 2 * i; const u16 now = (u16)(p[0] << 8 | p[1]); if (now >= a[i]) a[i] = now; else p[0] = (u8)(a[i] >> 8), p[1] = (u8)a[i]; }
    }
}
}
