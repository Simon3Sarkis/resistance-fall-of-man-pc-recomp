// The map packs (optional; the player brings packs, licence files and the updated program). On the console a file that the maker's server handed out ("patch") told the updated program of the four new maps: a longer list for the option Map and the texts from number 1030 on.
// That server is gone and the file is in neither the packs nor on the disc, so both are made here: the list is lengthened by the maps whose pack is there, and the texts are our own words. Only in the updated program. The option (number 24) is a record: +13 how many, +32 a table of
// the sizes' names ("largedm" ..., "largenode" ... in the modes with nodes), +36 a table of the levels' numbers. It is read anew with every game mode, so it is looked at in every picture
#include "game.h"
#include "rt.h"
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <string>
namespace tmx::rt { namespace {
constexpr u32 kText = 0x2AC520, kThere = 0x1019D8A0 /* two bytes: pack 1, pack 2 */, kCount = 0x103C8034, kOptions = 0x103C8038, MAP = 24, DISC = 200, NEW_TEXTS = 1030;
struct Map { u32 level, pack, name, sized; const char* text; } const maps[] = { { 310, 0, 1057, 1040, "Westmoreland" }, { 320, 0, 1056, 1051, "Camborne" }, { 330, 1, 1129, 1120, "Bracknell" }, { 340, 1, 1124, 1125, "Axbridge" } };      // sized: the first of four texts, for 8, 16, 32 and 40 players
Fn* text_was; std::mutex one; std::map<u32, u32> texts; std::set<u32> missed;
u32 kept(u8* m, const std::string& s) { const u32 a = library_memory.take((u32)s.size() + 1, 16); if (a) memcpy(m + a, s.c_str(), s.size() + 1); return a; }
void text(Ppu& c, u8* m) {
    const u32 n = (u32)c.r[3];
    if (n >= NEW_TEXTS && n < 4096) {      // above that: a text of another kind, with a mark of its own (0A......)
        std::lock_guard hold(one);
        if (texts.empty()) for (const Map& p : maps) { texts[p.name] = kept(m, p.text); const char* players[] = { " (8p)", " (16p)", " (32p)", " (40p)" }; for (u32 i = 0; i < 4; i++) texts[p.sized + i] = kept(m, std::string(p.text) + players[i]); }
        if (const auto f = texts.find(n); f != texts.end() && f->second) { c.r[3] = f->second; return; }
        if (n == 1068) { c.r[3] = 339; c.pad0 = 1; text_was(c, m); return; }      // the first column of the points in a match: the disc's program has its text 339 there
        if (missed.insert(n).second) log("map packs: the updated program asks for text %u, which nobody has (from %X)", n, (u32)c.lr);
    }
    c.pad0 = 1; text_was(c, m);
}
void (*flip_was)(u8*); void flip(u8* m) {
    if (flip_was) flip_was(m); auto word = [&](u32 a) { return (u32)ld32(m + a); }; auto there = [](u32 a) { return a >= 0x40000000 && a < 0x4FFF0000 && !(a & 3); };
    if (!m[kThere] && !m[kThere + 1]) return;
    for (u32 i = 0; i < m[kCount]; i++) {
        const u32 o = word(kOptions + 4 * i); if (!there(o) || word(o) != MAP) continue; const u32 n = m[o + 13], names = word(o + 32), levels = word(o + 36); auto level = [&](u32 k) { return (u32)(m[levels + 2 * k] << 8 | m[levels + 2 * k + 1]); };
        if (!there(names) || levels < 0x40000000 || levels >= 0x4FFF0000 || n < 4 || level(0) != DISC || level(n - 1) >= 310) return;
        u32 sizes = 0; while (sizes < n && level(sizes) == DISC) sizes++; if (sizes > 4) return;
        static std::map<u32, u32> rooms; u32& room = rooms[o]; if (!room) room = library_memory.take(64 * 6, 16); if (!room) return;      // the same record is used again for the same mode
        const u32 levels_ = room + 64 * 4; u32 k = n; memcpy(m + room, m + names, 4 * n); memcpy(m + levels_, m + levels, 2 * n);
        for (const Map& p : maps) if (m[kThere + p.pack]) for (u32 s = 0; s < sizes && k < 64; s++, k++) { memcpy(m + room + 4 * k, m + names + 4 * s, 4); m[levels_ + 2 * k] = (u8)(p.level >> 8); m[levels_ + 2 * k + 1] = (u8)p.level; }
        st32(m + o + 32, room); st32(m + o + 36, levels_); m[o + 13] = (u8)k; static std::set<u32> told; if (told.insert(o).second) { std::string l; for (u32 s = 0; s < sizes; s++) l += (s ? " " : "") + std::string((const char*)m + word(names + 4 * s)); log("map packs: the list of maps has %u entries now, %u before (%s)", k, n, l.c_str()); } return;
    }
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); if (!extra_runs) return; Fn*& f = g_code[(kText - g_code_begin) / 4]; text_was = f; f = text; flip_was = game.flip; game.flip = flip; }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
} }
