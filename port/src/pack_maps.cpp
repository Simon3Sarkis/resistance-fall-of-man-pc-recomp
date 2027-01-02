// The map packs (optional; the player brings packs, licence files and the updated program). On the console a file that the maker's server handed out ("patch") told the updated program of the four new maps: a longer list for the option Map and the texts from number 1030 on.
// That server is gone and the file is in neither the packs nor on the disc, so both are made here: the list is lengthened by the maps whose pack is there, and the texts are our own words.
// The updated program is not needed (1 January 2027, issue 18): a pack is an open archive with levels made exactly like those of the disc (packed/levels/level310/..), and the disc's own program plays them when they lie in its archive (both, below).
// Only with the licence file of the pack beside it, as the console asked for it. In both programs: The option (number 24) is a record: +13 how many, +32 a table of
// the sizes' names ("largedm" ..., "largenode" ... in the modes with nodes), +36 a table of the levels' numbers. It is read anew with every game mode, so it is looked at in every picture
#include "game.h"
#include "rt.h"
#include <array>
#include <bit>
#include <windows.h>
#include "game_file.h"
#include "programs.h"
#include <algorithm>
#include <memory>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <cmath>
#include <string>
namespace tmx::rt { namespace {
constexpr u32 kText = 0x2AC520, kThere = 0x1019D8A0 /* two bytes: pack 1, pack 2 */, kLevelText = 0x3129B8, kOption = 0x26D1E8 /* an option's record by its number */, kSizedText = 0x312CA0 /* the disc's program: the name of a level; the same with the number of players, r4: "largedm" .. */, MAP = 24, DISC = 200, NEW_TEXTS = 1030;
struct Map { u32 level, pack, name, sized; const char* text; } const maps[] = { { 310, 0, 1057, 1040, "Westmoreland" }, { 320, 0, 1056, 1051, "Camborne" }, { 330, 1, 1129, 1120, "Bracknell" }, { 340, 1, 1124, 1125, "Axbridge" } };      // sized: the first of four texts, for 8, 16, 32 and 40 players
u32 kCount = 0x103C8034, kOptions = 0x103C8038; bool ours[2]; /* the disc's program, and the pack is there */ bool pack_there(const u8* m, u32 k) { return extra_runs ? m[kThere + k] != 0 : ours[k]; }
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
void lengthen(u8* m) {
    auto word = [&](u32 a) { return (u32)ld32(m + a); }; auto there = [](u32 a) { return a >= 0x40000000 && a < 0x4FFF0000 && !(a & 3); };
    if (!pack_there(m, 0) && !pack_there(m, 1)) return;
    for (u32 i = 0; i < m[kCount]; i++) {
        const u32 o = word(kOptions + 4 * i); if (!there(o) || word(o) != MAP) continue; const u32 n = m[o + 13], names = word(o + 32), levels = word(o + 36); auto level = [&](u32 k) { return (u32)(m[levels + 2 * k] << 8 | m[levels + 2 * k + 1]); };
        if (!there(names) || levels < 0x40000000 || levels >= 0x4FFF0000 || n < 4 || level(0) != DISC || level(n - 1) >= 310) return;
        u32 sizes = 0; while (sizes < n && level(sizes) == DISC) sizes++; if (sizes > 4) return;
        static std::map<u32, u32> rooms; u32& room = rooms[o]; if (!room) room = library_memory.take(64 * 6, 16); if (!room) return;      // the same record is used again for the same mode
        const u32 levels_ = room + 64 * 4; u32 k = n; memcpy(m + room, m + names, 4 * n); memcpy(m + levels_, m + levels, 2 * n);
        for (const Map& p : maps) if (pack_there(m, p.pack)) for (u32 s = 0; s < sizes && k < 64; s++, k++) { memcpy(m + room + 4 * k, m + names + 4 * s, 4); m[levels_ + 2 * k] = (u8)(p.level >> 8); m[levels_ + 2 * k + 1] = (u8)p.level; }
        st32(m + o + 32, room); st32(m + o + 36, levels_); m[o + 13] = (u8)k; static std::set<u32> told; if (told.insert(o).second) { std::string l; for (u32 s = 0; s < sizes; s++) l += (s ? " " : "") + std::string((const char*)m + word(names + 4 * s)); log("map packs: the list of maps has %u entries now, %u before (%s)", k, n, l.c_str()); } return;
    }
}
void (*flip_was)(u8*); void flip(u8* m) { if (flip_was) flip_was(m); lengthen(m); }
Fn* option_was; void option(Ppu& c, u8* m) { const u32 which = (u32)c.r[3]; if (which == MAP) lengthen(m); c.pad0 = 1; option_was(c, m); }      // the record is asked for: also before the first picture, when the game is started with a level
// The new maps have objects of classes that came after the disc (its program knows 0 to 1309, the updated one 1633). Everywhere a class that is not known is passed over, but when a level is loaded the length of such an object is compared with 0, and the program stops itself. It gets the length it compares with
constexpr u32 kLength = 0x403E40, kCompares = 0x6BE0F8; Fn* length_was; void length(Ppu& c, u8* m) {
    const u32 which = (u32)c.r[3], from = (u32)c.lr; c.pad0 = 1; length_was(c, m); if ((u32)c.r[3] || from != kCompares) return; c.r[3] = c.r[29]; static std::mutex l; std::lock_guard hold(l); static std::set<u32> told; if (told.insert(which).second) log("map packs: an object of class %u, which the program of the disc does not know (%u bytes)", which, (u32)c.r[3]);
}
// The only new class in the four maps is 1633: a lift of air. Who steps into its circle (+34 wide, +40 high) is carried up and thrown off at the top, towards the edge (+48 away, +44 high); read in the updated program (468800, 2F2184, 2FD748, 2FD980), and done here,
// since the disc's program has nothing of the kind. An object needs a table of functions: it gets the one of a plain class (1267) with our own step in it. The step needs an address, and takes one in the middle of a table of jumps, where no code is
// A player has two states more for it there, 20 (is carried) and 21 (is thrown). The disc's program knows 0 to 19 and moves a player in any other with the speed he has, so the two are set here as well, and "ready for the next step of the movement" (kBefore) gives them their speed
constexpr u32 LIFT = 1633, PLAIN = 1267, kKind = 0x40597C, kTable = 0x41BDEC, kStep = 0x403E6C, kCries = 0x1036B148, kCry = 0x104864, kFirst = 0x15B180, kMore = 0x15B18C, kWho = 0x15B1B0, kNext = 0x15B0C0, kBefore = 0x2DB6E8, kMoves = 0x2E52A4 /* who asks it: the movement */, kInto = 0x2DA39C, kAlive = 0x2C8444, kSteer = 0x2D2E98, kClock = 0x103B4530, DEAD = 14, FALLS = 5, CARRIED = 20, THROWN = 21;
Fn *kind_was, *table_was, *before_was; u32 lift_table;
void kind(Ppu& c, u8* m) { if ((u32)c.r[3] == LIFT) { c.r[3] = 77; return; } c.pad0 = 1; kind_was(c, m); }      // what the updated program says of it, and of 1267 too
void table(Ppu& c, u8* m) {      // the functions of a class: what the loader writes into the first word of an object
    if ((u32)c.r[3] != LIFT) { c.pad0 = 1; table_was(c, m); return; } const u32 toc = (u32)c.r[2]; c.r[3] = PLAIN; c.pad0 = 1; table_was(c, m); const u32 plain = (u32)c.r[3]; if (!plain) return; static std::mutex l; std::lock_guard hold(l);
    if (!lift_table) { const u32 a = library_memory.take(16 + 4 * 96 + 16, 16); if (!a) return; memcpy(m + a, m + plain - 16, 16 + 4 * 96); st32(m + a + 400, kStep); st32(m + a + 404, toc); st32(m + a + 16 + 4 * 4, a + 400); lift_table = a + 16; } c.r[3] = lift_table;
}
struct Ride { u32 lift = 0; float time = 0, pull = 0, speed = 0; }; std::map<u32, Ride> rides; std::mutex rides_lock;
struct Call { Ppu c; u8* m; u32 operator()(u32 what, std::initializer_list<u64> a, std::initializer_list<double> x = {}) { u32 k = 3; for (const u64 y : a) c.r[k++] = y; k = 1; for (const double y : x) c.f[k++] = y; c.pad0 = 0; g_code[(what - g_code_begin) / 4](c, m); return (u32)c.r[3]; } };
bool lift_tell() { static const bool t = getenv("TMX_PACK_TELL") != nullptr; return t; }
void step(Ppu& from, u8* m) {      // a lift, once in every step of the game: who has stepped in?
    const u32 o = (u32)from.r[3]; Call call{ from, m }; call.c.r[1] = (u32)from.r[1] - 0x400; const u32 row = (u32)call.c.r[1] + 0x200, cry = (u32)call.c.r[1] + 0x240; auto f = [&](u32 a) { return (float)ldf(m + a); };
    const u32 at = (u32)ld32(m + o + 0x24); if (!at) return;
    if (lift_tell()) { static std::set<u32> seen; if (seen.insert(o).second) log("map packs: a lift at %.2f %.2f %.2f, %.2f round, %.2f high", f(at + 0x30), f(at + 0x34), f(at + 0x38), f(o + 0x34), f(o + 0x40)); }
    for (call(kFirst, { row }); call(kMore, { row }); call(kNext, { row })) {
        const u32 who = call(kWho, { row }); if (!who) continue; const float x = f(who + 0x3E80) - f(at + 0x30), y = f(who + 0x3E84) - f(at + 0x34), z = f(who + 0x3E88) - f(at + 0x38);
        if (!(std::sqrt(x * x + z * z) < f(o + 0x34) && y < f(o + 0x40) - 0.1f && y > -0.2f) || ld32(m + who + 0x1D0) == DEAD || !call(kAlive, { who })) continue; { std::lock_guard hold(rides_lock); rides[who].lift = o; } if (ld32(m + who + 0x1D0) == CARRIED) continue;
        if (const u32 part = (u32)ld32(m + who + 0x3E94), body = part ? (u32)ld32(m + part + 0x40) : 0; body) { for (u32 i = 0; i < 0x54; i += 4) st32(m + cry + i, 0); for (const u32 i : { 0x0Cu, 0x30u, 0x40u, 0x48u }) st32(m + cry + i, ~0u); st32(m + cry, (u32)ld32(m + body + 0x24)); st32(m + cry + 4, 0x50); st32(m + cry + 0x24, 0xFF); stf(m + cry + 0x2C, -1); st32(m + cry + 0x38, (u32)ld32(m + body + 0x28)); call(kCry, { kCries, cry }); }
        call(kInto, { who, CARRIED }); if (lift_tell()) log("map packs: a player is carried up, from %.2f %.2f %.2f", f(who + 0x3E80), f(who + 0x3E84), f(who + 0x3E88));
    }
}
float towards(float v, float to, float most) { return v + std::clamp(to - v, -most, most); }
void carry(const Ppu& from, u8* m, u32 who) {      // the speed (+F0, metres a second) of a player in one of the two states
    Call call{ from, m }; call.c.r[1] = (u32)from.r[1] - 0x400; auto f = [&](u32 a) { return (float)ldf(m + a); }; const u32 vx = who + 0xF0, vy = who + 0xF4, vz = who + 0xF8, part = (u32)ld32(m + who + 0x3E94); std::lock_guard hold(rides_lock); Ride& r = rides[who]; const u32 o = r.lift, at = o ? (u32)ld32(m + o + 0x24) : 0;
    if (!part || !at || (u32)ld32(m + o) != lift_table) { call(kInto, { who, FALLS }); return; } const float dt = f(part + 0xD0) * f(kClock + 4);
    if (ld32(m + who + 0x1D0) == CARRIED) {
        call(kSteer, { who, 0, 0, 0, 0 }, { 6, 12, 12 }); const float x = f(who + 0x3E80) - f(at + 0x30), y = f(who + 0x3E84) - f(at + 0x34), z = f(who + 0x3E88) - f(at + 0x38), away = std::sqrt(x * x + z * z), high = f(o + 0x40);
        if (y < high) {      // up, and held in the circle
            const float round = f(o + 0x38), nx = away > 0 ? x / away : 0, nz = away > 0 ? z / away : 0;
            if (away > round) { stf(m + vx, -6 * nx); stf(m + vz, -6 * nz); } else if (const float out = f(vx) * nx + f(vz) * nz, most = std::sqrt(24 * (round - away)) - 0.5f; out > 0 && out > most) { stf(m + vx, f(vx) * most / out); stf(m + vz, f(vz) * most / out); }
            const float pull = f(o + 0x3C); stf(m + vy, towards(std::max(f(vy), 2.0f), std::sqrt(2 * pull * (high + 1.5f - y)), pull * dt)); return; }
        const bool rises = f(vy) >= 0; const float left = high + (rises ? 3.0f : 0.1f) - y; float v = towards(f(vy), (left >= 0 ? 1 : -1) * std::sqrt(std::fabs(left) * (rises ? 16.0f : 10.0f)), (rises ? 8.0f : 5.0f) * dt); if (v == 0) v = f(who + 0x114) >= 0 ? -0.01f : 0.01f; stf(m + vy, v);
        if (!(away > f(o + 0x34))) return; call(kInto, { who, THROWN }); if (v < 0) v *= 0.5f; stf(m + vy, v);
        const float s = std::sqrt(f(vx) * f(vx) + f(vz) * f(vz)), faster = std::max((6 - s) / 12, 0.0f), t = faster + std::max(f(o + 0x48) - f(o + 0x34) - faster * 0.5f * (s + 6), 0.0f) / 6, rise = f(o + 0x44) - y; r.speed = 6; r.time = t; r.pull = t > 0 && t * (v - 10 * t) < rise ? 2 * (rise - t * v) / (t * t) : -20;      // so that he comes down where the edge is
        if (lift_tell()) log("map packs: a player is thrown off at %.2f %.2f %.2f, for %.2f s", f(who + 0x3E80), f(who + 0x3E84), f(who + 0x3E88), t); return; }
    if (r.time > dt) r.time -= dt; else { r.time = 0; r.speed = towards(r.speed, 2, 12 * dt); } call(kSteer, { who, 0, 0, 0, 0 }, { r.speed, 12, 24 }); stf(m + vy, std::max(f(vy) + (r.time > 0 ? r.pull : -20) * dt, -37.0f));
}
void before(Ppu& c, u8* m) {
    const u32 who = (u32)c.r[3], from = (u32)c.lr; const Ppu was = c; const bool thrown = ld32(m + who + 0x1D0) == THROWN; if (thrown) st32(m + who + 0x1D0, FALLS); c.pad0 = 1; before_was(c, m); if (thrown && ld32(m + who + 0x1D0) == FALLS) st32(m + who + 0x1D0, THROWN);      // comes down like one who falls
    if (const u32 s = (u32)ld32(m + who + 0x1D0); from == kMoves && (s == CARRIED || s == THROWN)) carry(was, m, who);
}
// ---- the disc's program: names
Fn *level_was, *sized_was; u32 names[4][5];                               // the name alone, and with 8, 16, 32 and 40 players
const Map* map_of(const Ppu& c) { for (const Map& p : maps) if (p.level == (u32)c.r[3] && ours[p.pack]) return &p; return nullptr; }
u32 name_of(u8* m, const Map& p, u32 k) { std::lock_guard hold(one); u32& a = names[&p - maps][k]; static const char* const players[] = { "", " (8p)", " (16p)", " (32p)", " (40p)" }; if (!a) a = kept(m, std::string(p.text) + players[k]); return a; }
void level_text(Ppu& c, u8* m) { if (const Map* p = map_of(c)) if (const u32 a = name_of(m, *p, 0)) { c.r[3] = a; return; } c.pad0 = 1; level_was(c, m); }
void sized_text(Ppu& c, u8* m) {
    if (const Map* p = map_of(c); p && c.r[4]) { const char* s = (const char*)m + (u32)c.r[4]; const u32 k = !strncmp(s, "tiny", 4) ? 1 : !strncmp(s, "small", 5) ? 2 : !strncmp(s, "medium", 6) ? 3 : 4; if (const u32 a = name_of(m, *p, k)) { c.r[3] = a; return; } }
    c.pad0 = 1; sized_was(c, m);
}
// ---- and files. All levels of the disc lie in one archive, game.psarc (PSARC: a head, 30 bytes for each file, a table with the packed length of every piece of 64 KB, then the pieces), and a pack is an archive of the same kind. So the game
// gets one archive that holds both: a table of ours in front, behind it the disc's archive, behind that the packs, as they are. Nothing is written, all of it is put together while it is read
u64 big(const u8* p, u32 n) { u64 v = 0; while (n--) v = v << 8 | *p++; return v; }
void put_big(u8* p, u64 v, u32 n) { while (n--) { p[n] = (u8)v; v >>= 8; } }
constexpr u32 PIECE = 65536, HEAD = 32, ENTRY = 30;
struct Table { u8 head[HEAD]{}; std::vector<u8> entries; std::vector<u8> pieces; u32 first_data = 0; u32 count() const { return (u32)(entries.size() / ENTRY); } u32 pieces_() const { return (u32)(pieces.size() / 2); } };
bool table_of(const FileView::Read& file, u64 bytes, Table& t) {
    if (file(0, t.head, HEAD) != HEAD || memcmp(t.head, "PSAR", 4) || memcmp(t.head + 8, "zlib", 4)) return false; t.first_data = (u32)big(t.head + 12, 4); const u32 each = (u32)big(t.head + 16, 4), n = (u32)big(t.head + 20, 4);
    if (each != ENTRY || big(t.head + 24, 4) != PIECE || n < 2 || n > 100000 || t.first_data <= HEAD + ENTRY * n || t.first_data > 64u << 20 || t.first_data > bytes) return false;
    std::vector<u8> all(t.first_data - HEAD); if (file(HEAD, all.data(), all.size()) != all.size()) return false; t.entries.assign(all.begin(), all.begin() + ENTRY * n); t.pieces.assign(all.begin() + ENTRY * n, all.end()); t.pieces.resize(t.pieces.size() & ~(size_t)1);
    for (u32 i = 0; i < n; i++) { const u8* e = &t.entries[ENTRY * i]; if ((big(e + 20, 5) + PIECE - 1) / PIECE + big(e + 16, 4) > t.pieces_() || big(e + 25, 5) > bytes) return false; } return true;
}
bool whole(const FileView::Read& file, const Table& t, u32 which, std::string& s) {      // a file of an archive, unpacked
    const u8* e = &t.entries[ENTRY * (size_t)which]; const u64 size = big(e + 20, 5); u64 at = big(e + 25, 5); if (size > 16u << 20) return false; s.assign((size_t)size, 0); u32 k = (u32)big(e + 16, 4);
    for (u64 got = 0; got < size; k++) { const u32 full = (u32)std::min<u64>(PIECE, size - got), n = (u32)big(&t.pieces[2 * (size_t)k], 2), packed = n ? n : full; if (packed > full) return false; std::vector<u8> b(packed); if (file(at, b.data(), packed) != packed) return false; if (packed == full) memcpy(&s[(size_t)got], b.data(), full); else if (!gpu::inflate(b.data(), packed, (u8*)&s[(size_t)got], full)) return false; at += packed; got += full; } return true;
}
bool list_of(const FileView::Read& file, const Table& t, std::vector<std::string>& names) {      // the first file: the names of all others
    std::string s; if (!whole(file, t, 0, s)) return false; for (size_t a = 0; a < s.size();) { const size_t z = std::min(s.find('\n', a), s.size()); std::string n = s.substr(a, z - a); while (!n.empty() && (n.back() == '\r' || !n.back())) n.pop_back(); names.push_back(n); a = z + 1; } return names.size() + 1 >= t.count();
}
struct Pack { HANDLE file = INVALID_HANDLE_VALUE; u64 bytes = 0; Table table; std::vector<std::string> names; u64 read(u64 at, void* to, u64 n) const { u64 done = 0; while (done < n) { OVERLAPPED o{}; o.Offset = (DWORD)(at + done); o.OffsetHigh = (DWORD)((at + done) >> 32); DWORD got = 0; if (!ReadFile(file, (u8*)to + done, (DWORD)std::min<u64>(n - done, 1u << 30), &got, &o) || !got) break; done += got; } return done; } } packs[2];
bool open_pack(const std::wstring& name, Pack& p) {
    p.file = CreateFileW(name.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); LARGE_INTEGER n; if (p.file == INVALID_HANDLE_VALUE || !GetFileSizeEx(p.file, &n)) return false; p.bytes = (u64)n.QuadPart; const FileView::Read r = [&p](u64 at, void* to, u64 k) { return p.read(at, to, k); };
    if (!table_of(r, p.bytes, p.table) || !list_of(r, p.table, p.names)) return false; u64 end = 0; for (u32 i = 0; i < p.table.count(); i++) { const u8* e = &p.table.entries[ENTRY * i]; u64 at = big(e + 25, 5), left = big(e + 20, 5); for (u32 k = (u32)big(e + 16, 4); left; k++) { const u64 full = std::min<u64>(PIECE, left), x = big(&p.table.pieces[2 * (size_t)k], 2); at += x ? x : full; left -= full; } end = std::max(end, at); } return end <= p.bytes;      // cut short: none at all
}
struct Both : FileView {
    std::vector<u8> front, list; u64 shift = 0, disc = 0, at_list = 0, at_pack[2] = {}, all = 0;
    u64 size() const override { return all; }
    u64 read(const Read& file, u64 at, void* to, u64 bytes) const override {
        u64 done = 0; while (done < bytes && at < all) {
            u64 n = 0; u8* d = (u8*)to + done; const u64 left = std::min(bytes - done, all - at); auto within = [&](u64 from, u64 size) { return at >= from && at - from < size ? n = std::min(left, size - (at - from)) : 0; };
            if (within(0, front.size())) memcpy(d, &front[(size_t)at], (size_t)n); else if (within(at_list, list.size())) memcpy(d, &list[(size_t)(at - at_list)], (size_t)n); else if (within(shift, disc)) { if (file(at - shift, d, n) != n) break; }
            else { bool got = false; for (u32 k = 0; k < 2 && !got; k++) if (ours[k] && within(at_pack[k], packs[k].bytes)) { if (packs[k].read(at - at_pack[k], d, n) != n) return done; got = true; } if (!got) { n = 1; *d = 0; } } done += n; at += n; } return done; }
};
// MD5, after its public description (RFC 1321): an archive of this kind names its files by it. Our own, because Linux has no library of Windows
bool md5_of(const std::string& s, u8* to) {
    static const auto sines = [] { std::array<uint32_t, 64> k{}; for (int i = 0; i < 64; i++) k[(size_t)i] = (uint32_t)(int64_t)std::floor(std::fabs(std::sin(i + 1.)) * 4294967296.); return k; }(); static const u8 turns[4][4] = { { 7, 12, 17, 22 }, { 5, 9, 14, 20 }, { 4, 11, 16, 23 }, { 6, 10, 15, 21 } };
    std::string b = s; b += (char)0x80; while (b.size() % 64 != 56) b += (char)0; for (u32 i = 0; i < 8; i++) b += (char)((u64)s.size() * 8 >> 8 * i); uint32_t h[4] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476 };
    for (size_t at = 0; at < b.size(); at += 64) {
        uint32_t w[16], v[4] = { h[0], h[1], h[2], h[3] }; memcpy(w, &b[at], 64);
        for (u32 i = 0; i < 64; i++) { const uint32_t x = v[1], y = v[2], z = v[3], f = i < 16 ? (x & y) | (~x & z) : i < 32 ? (z & x) | (~z & y) : i < 48 ? x ^ y ^ z : y ^ (x | ~z); const u32 g = i < 16 ? i : i < 32 ? (5 * i + 1) % 16 : i < 48 ? (3 * i + 5) % 16 : 7 * i % 16; const uint32_t a = v[0] + f + sines[i] + w[g]; v[0] = z; v[3] = y; v[2] = x; v[1] = x + std::rotl(a, turns[i / 16][i % 4]); }
        for (int i = 0; i < 4; i++) h[i] += v[i]; }
    memcpy(to, h, 16); return true;
}
int place_of(const Pack& p, const std::string& name) { for (size_t i = 0; i < p.names.size(); i++) if (p.names[i].size() == name.size() && !_stricmp(p.names[i].c_str(), name.c_str())) return (int)i + 1; return -1; }
// The disc's list of levels: game.wad has a record for each (its number, a date, then where each of its files lies on the disc: part, sector, how many sectors), game.wad.lst has the names to the places. The program has room for just the 41 levels of the disc.
// The four campaign levels that come last are never loaded by this program (the campaign is a program of its own), so their records become those of the new maps. The list of pack 2 has 45 levels and fits only the updated program
bool new_lists(std::string& wad, std::string& lst) {
    std::vector<std::string> l; for (size_t a = 0; a < lst.size();) { const size_t z = std::min(lst.find('\n', a), lst.size()); l.push_back(lst.substr(a, z - a)); a = z + 1; }
    struct Line { u32 part; u64 at, bytes; std::string name; }; auto read = [](const std::string& x, Line& o) { unsigned part; unsigned long long at, bytes; long long date; char n[300]; if (sscanf(x.c_str(), "7 2 %u %llu %llu %lld %299s", &part, &at, &bytes, &date, n) != 5) return false; o = { part, at, bytes, n }; return true; };
    std::map<u32, u64> ends; for (auto& x : l) if (Line o; read(x, o)) { u64& e = ends[o.part]; e = std::max(e, o.at + o.bytes); } std::vector<std::pair<u64, u32>> room; for (auto& [part, e] : ends) room.push_back({ e, part }); std::sort(room.begin(), room.end()); if (room.size() < 4) return false;      // the emptiest parts: a place has to stay below 2 GB
    static constexpr u32 kSlots[4] = { 81, 82, 90, 91 }; constexpr u64 SECTOR = 2048; auto word = [&](size_t k) { return (u32)big((const u8*)wad.data() + 4 * k, 4); };
    for (u32 m = 0; m < 4; m++) { const Map& p = maps[m]; if (!ours[p.pack]) continue;
        const std::string was = "/level" + std::to_string(kSlots[m]) + "/", now = "/level" + std::to_string(p.level) + "/"; std::vector<size_t> at; std::vector<Line> lines; for (size_t i = 0; i < l.size(); i++) if (Line o; l[i].find(was) != std::string::npos && read(l[i], o)) at.push_back(i), lines.push_back(o); const size_t n = lines.size(), words = wad.size() / 4; if (!n || 2 + 3 * n > words) return false;
        size_t rec = 0; for (size_t k = 0; k + 2 + 3 * n <= words && !rec; k++) if (word(k) == kSlots[m]) { bool same = true; for (size_t i = 0; i < n && same; i++) same = word(k + 2 + 3 * i) == lines[i].part && word(k + 3 + 3 * i) == lines[i].at / SECTOR && word(k + 4 + 3 * i) == (lines[i].bytes + SECTOR - 1) / SECTOR; if (same) rec = k; } if (!rec) return false;
        u64 sector = (room[m].first + SECTOR - 1) / SECTOR + 1; put_big((u8*)&wad[4 * rec], p.level, 4); bool any = false;
        for (size_t i = 0; i < n; i++) { std::string name = lines[i].name; name.replace(name.find(was), was.size(), now); const int f = place_of(packs[p.pack], "/" + name); const u64 bytes = f > 0 ? big(&packs[p.pack].table.entries[ENTRY * (size_t)f + 20], 5) : 0, many = (bytes + SECTOR - 1) / SECTOR; any |= bytes > 0; const u32 part = bytes ? room[m].second : 0; const u64 from = bytes ? sector : 0;
            char x[500]; snprintf(x, sizeof x, "7   2  %2u %14llu %14llu     1193795094   %s   x:/i8   1\r", part, (unsigned long long)(from * SECTOR), (unsigned long long)bytes, name.c_str()); l[at[i]] = x; u8* w = (u8*)&wad[4 * (rec + 2 + 3 * i)]; put_big(w, part, 4); put_big(w + 4, from, 4); put_big(w + 8, many, 4); sector += many; }
        if (!any || sector * SECTOR >= 1ull << 31) return false; }
    lst.clear(); for (auto& x : l) lst += x + "\n"; return true;
}
std::shared_ptr<const FileView> both(u64 bytes, const FileView::Read& file) {
    Table t; std::vector<std::string> names; if (!table_of(file, bytes, t) || !list_of(file, t, names) || big(t.head + 28, 4) & 1) return nullptr;      // 1: names without capitals, as the packs have them. The disc's has the names as they are
    struct Blob { std::string s; u32 place; u32 piece = 0; u64 at = 0; }; Blob blobs[3] = { { {}, 0 }, { {}, 0 }, { {}, 0 } }; for (u32 i = 0; i < names.size(); i++) { if (names[i] == "/packed/game/game.wad") blobs[1].place = i + 1; if (names[i] == "/packed/game/game.wad.lst") blobs[2].place = i + 1; }
    for (u32 k = 1; k < 3; k++) if (!blobs[k].place || !whole(file, t, blobs[k].place, blobs[k].s)) return nullptr; if (!new_lists(blobs[1].s, blobs[2].s)) return nullptr;
    auto b = std::make_shared<Both>(); b->disc = bytes; struct More { u32 pack; u8 e[ENTRY]; }; std::vector<More> more; std::string& list = blobs[0].s; for (auto& n : names) list += n + "\n";
    for (u32 k = 0; k < 2; k++) if (ours[k]) for (u32 i = 1; i < packs[k].table.count(); i++) { std::string n = packs[k].names[i - 1]; if (n.find("/level3") == n.npos && n.find("_level3") == n.npos) continue; for (char& c : n) if (c >= 'A' && c <= 'Z') c += 32; More x{ k, {} }; memcpy(x.e, &packs[k].table.entries[ENTRY * i], ENTRY); if (!md5_of(n, x.e)) return nullptr; more.push_back(x); list += n + "\n"; }      // small letters, as the disc's list asks for them: one of the pack's has a capital
    list.pop_back(); const u32 old = t.pieces_(); u32 pieces = old; for (auto& x : blobs) { x.piece = pieces; pieces += (u32)((x.s.size() + PIECE - 1) / PIECE); } u32 from[2] = {}; for (u32 k = 0; k < 2; k++) if (ours[k]) { from[k] = pieces; pieces += packs[k].table.pieces_(); }
    const u32 count = t.count() + (u32)more.size(), front = HEAD + ENTRY * count + 2 * pieces; b->shift = (front - std::min(front, t.first_data) + PIECE - 1) / PIECE * PIECE; b->at_list = b->shift + bytes; u64 end = b->at_list; for (auto& x : blobs) { x.at = end; end += x.s.size(); b->list.insert(b->list.end(), x.s.begin(), x.s.end()); } for (u32 k = 0; k < 2; k++) if (ours[k]) { b->at_pack[k] = end; end += packs[k].bytes; } b->all = end;
    b->front.assign(front, 0); u8* f = b->front.data(); memcpy(f, t.head, HEAD); put_big(f + 12, front, 4); put_big(f + 20, count, 4); u8* e = f + HEAD; memcpy(e, t.entries.data(), t.entries.size()); for (u32 i = 1; i < t.count(); i++) put_big(e + ENTRY * i + 25, big(e + ENTRY * i + 25, 5) + b->shift, 5);
    for (auto& x : blobs) { u8* y = e + ENTRY * (size_t)x.place; put_big(y + 16, x.piece, 4); put_big(y + 20, x.s.size(), 5); put_big(y + 25, x.at, 5); } e += t.entries.size(); for (auto& x : more) { memcpy(e, x.e, ENTRY); put_big(e + 16, big(e + 16, 4) + from[x.pack], 4); put_big(e + 25, big(e + 25, 5) + b->at_pack[x.pack], 5); e += ENTRY; }
    memcpy(e, t.pieces.data(), t.pieces.size()); e += t.pieces.size(); for (auto& x : blobs) for (u64 a = 0; a < x.s.size(); a += PIECE, e += 2) put_big(e, std::min<u64>(PIECE, x.s.size() - a) & 0xFFFF, 2); for (u32 k = 0; k < 2; k++) if (ours[k]) { memcpy(e, packs[k].table.pieces.data(), packs[k].table.pieces.size()); e += packs[k].table.pieces.size(); }
    log("map packs: %zu files of theirs in the disc's archive, which has %u", more.size(), t.count() - 1); return b;
}
// without the archive of both there is no pack: no map of theirs in the lists, and the page says so
std::shared_ptr<const FileView> joined(u64 bytes, const FileView::Read& r) { auto b = both(bytes, r); if (!b && (ours[0] || ours[1])) { ours[0] = ours[1] = false; log("map packs: the disc's archive has another form, or a pack is not as expected: they are left out"); } return b; }
decltype(game.view) view_was; std::shared_ptr<const FileView> view(const std::string& guest, u64 bytes, const FileView::Read& r) { if (!_stricmp(guest.c_str(), "/dev_bdvd/PS3_GAME/USRDIR/game.psarc")) { if (auto b = joined(bytes, r)) return b; } return view_was ? view_was(guest, bytes, r) : nullptr; }
void packs_of_player() {
    static const char* const kFile[2] = { "download_03.psarc", "download_07.psarc" }; const auto& p = game_file().extra.packages;
    for (u32 k = 0; k < 2 && k < p.size(); k++) { std::wstring rap, at; if (host_path("/dev_hdd0/home/00000001/exdata/" + p[k].id + ".rap", false, rap) || GetFileAttributesW(rap.c_str()) == INVALID_FILE_ATTRIBUTES || host_path(folder_of_game() + "/USRDIR/data/" + kFile[k], false, at) || GetFileAttributesW(at.c_str()) == INVALID_FILE_ATTRIBUTES) continue; ours[k] = open_pack(at, packs[k]); log("map packs: %s %s", p[k].title.c_str(), ours[k] ? "is there" : "is damaged, its maps are left out"); }
}
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); if (program_now().name != "menu") return; flip_was = game.flip; auto put = [](u32 at, Fn*& was, Fn* mine) { Fn*& f = g_code[(at - g_code_begin) / 4]; was = f; f = mine; }; if (extra_runs) { put(kText, text_was, text); game.flip = flip; return; }
    packs_of_player(); if (!ours[0] && !ours[1]) return; kCount = 0x103C3434; kOptions = 0x103C3438; put(kLevelText, level_was, level_text); put(kSizedText, sized_was, sized_text); put(kOption, option_was, option); put(kLength, length_was, length); put(kKind, kind_was, kind); put(kTable, table_was, table); put(kBefore, before_was, before); { Fn* none; put(kStep, none, step); } view_was = game.view; game.view = view; game.flip = flip;
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
std::shared_ptr<const FileView> packs_in_disc(const std::wstring (&pack)[2], u64 bytes, const FileView::Read& file, bool (&good)[2]) { for (u32 k = 0; k < 2; k++) { if (packs[k].file != INVALID_HANDLE_VALUE) CloseHandle(packs[k].file); packs[k] = Pack(); good[k] = ours[k] = !pack[k].empty() && open_pack(pack[k], packs[k]); } return joined(bytes, file); }      // for tests (tests/system/packs.cpp)
bool map_packs_there() { return extra_runs || ours[0] || ours[1]; }         // for the page SYSTEM
}
