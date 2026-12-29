// the second game: the metal, the screen, the buttons and the lettering of the game's own menus, read from the player's own copy (game.psarc on their disc). The person the port is for's wish of 26 December 2026: the settings program and its question shall look like the game.
// What is read is kept in user/menu_look.bin exactly as it stands on the disc (about 5 MB), so the disc's drive is asked only once. If anything is not as expected (another edition), nothing is taken and look.h draws the look itself.
#include <overlay/look_pictures.h>
#include "parts.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
namespace tmx::look {
using Bytes = std::vector<uint8_t>; namespace fs = std::filesystem; using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
static u32 be(const u8* p, int n) { u32 v = 0; while (n--) v = v << 8 | *p++; return v; } static u64 be40(const u8* p) { return (u64)p[0] << 32 | be(p + 1, 4); }
// ---- zlib
struct Codes {
    u16 count[16], symbol[320]; void make(const u8* len, int n) { memset(count, 0, sizeof count); for (int i = 0; i < n; i++) count[len[i]]++; count[0] = 0; u16 to[17]; to[1] = 0; for (int i = 1; i < 16; i++) to[i + 1] = (u16)(to[i] + count[i]); for (int i = 0; i < n; i++) if (len[i]) symbol[to[len[i]]++] = (u16)i; }
};
static bool unzip(const u8* p, size_t n, Bytes& out, size_t want) {   // appends `want` bytes or says no
    if (n < 6 || (p[0] & 15) != 8) return false; size_t at = 2; const size_t end = out.size() + want; u64 hold = 0; u32 have = 0; bool bad = false;
    const auto bits = [&](u32 k) { while (have < k) { if (at < n) hold |= (u64)p[at] << have; else if (at > n + 8) bad = true; at++; have += 8; } const u32 v = (u32)(hold & ((1ull << k) - 1)); hold >>= k; have -= k; return v; };
    const auto code = [&](const Codes& h) { int c = 0, first = 0, index = 0; for (int l = 1; l < 16; l++) { c |= (int)bits(1); const int k = h.count[l]; if (c - k < first) return (int)h.symbol[index + c - first]; index += k; first = (first + k) << 1; c <<= 1; } bad = true; return 256; };
    static const u16 lb[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }, le[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 db[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 }, de[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    for (bool last = false; !last && !bad;) {
        last = bits(1); const u32 kind = bits(2); Codes l, d; u8 len[330] = {}; if (kind == 3) return false;
        if (kind == 0) { bits(have & 7); u32 k = bits(16); bits(16); while (k-- && !bad && out.size() < end) out.push_back((u8)bits(8)); continue; }
        if (kind == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; l.make(len, 288); memset(len, 5, 30); d.make(len, 30); }
        else {
            static const u8 order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 }; const u32 nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4; u8 cl[19] = {}; for (u32 i = 0; i < nc; i++) cl[order[i]] = (u8)bits(3); l.make(cl, 19);
            for (u32 i = 0; i < nl + nd && !bad;) { const int s = code(l); if (s < 16) { len[i++] = (u8)s; continue; } if (s > 18 || (s == 16 && !i)) return false; const u8 v = s == 16 ? len[i - 1] : 0; u32 k = s == 16 ? 3 + bits(2) : s == 17 ? 3 + bits(3) : 11 + bits(7); while (k-- && i < nl + nd) len[i++] = v; }
            l.make(len, (int)nl); d.make(len + nl, (int)nd);
        }
        while (!bad) {
            int s = code(l); if (s == 256) break; if (s < 256) { if (out.size() >= end) return false; out.push_back((u8)s); continue; } s -= 257; if (s > 28) return false; u32 k = lb[s] + bits(le[s]); const int t = code(d); if (t > 29) return false; const size_t back = db[t] + bits(de[t]);
            if (back > out.size() || out.size() + k > end) return false; for (size_t from = out.size() - back; k--; from++) out.push_back(out[from]);
        }
    }
    return !bad && out.size() == end;
}
// ---- the archive: game.psarc, whole or cut into pieces of 1 GB (.66600 and so on)
struct Archive {
    std::vector<std::pair<std::ifstream, u64>> parts; Bytes toc; u32 entry = 0, files = 0, block = 0; std::vector<std::string> names;
    bool raw(u64 at, size_t n, u8* to) { for (auto& [f, size] : parts) { if (at < size) { const size_t k = (size_t)std::min<u64>(n, size - at); f.clear(); f.seekg((std::streamoff)at); if (!f.read((char*)to, (std::streamsize)k)) return false; to += k; n -= k; at += k; } if (!n) return true; at -= size; } return false; }
    bool open(const fs::path& p) {
        std::error_code e; for (int i = -1; i < 100; i++) { fs::path q = p; if (i >= 0) { char t[8]; snprintf(t, sizeof t, ".666%02d", i); q += t; } const u64 n = fs::file_size(q, e); if (e) { if (i < 0) continue; break; } parts.emplace_back(std::ifstream(q, std::ios::binary), n); if (i < 0) break; }
        u8 h[32]; if (parts.empty() || !raw(0, 32, h) || memcmp(h, "PSAR", 4) || memcmp(h + 8, "zlib", 4)) return false; const u32 size = be(h + 12, 4); entry = be(h + 16, 4); files = be(h + 20, 4); block = be(h + 24, 4); if (size < 32 || size > 64u << 20 || entry != 30 || !block || block > 65536 || (u64)files * entry + 32 > size) return false;
        toc.resize(size - 32); if (!raw(32, toc.size(), toc.data())) return false; Bytes list; if (!part(0, 0, SIZE_MAX, list)) return false; std::string s; for (u8 c : list) if (c == '\n') { names.push_back(s); s.clear(); } else if (c != '\r') s += (char)c; names.push_back(s); return true;
    }
    int find(const char* name) const { for (size_t i = 0; i < names.size(); i++) if (names[i] == name) return (int)i + 1; return 0; }
    bool part(u32 file, u64 from, size_t n, Bytes& out) {             // only the blocks in which it lies are read
        if (file >= files) return false; const u8* e = &toc[(size_t)file * entry]; u32 z = be(e + 16, 4); const u64 size = be40(e + 20); u64 at = be40(e + 25); if (n == SIZE_MAX) n = (size_t)size; if (from + n > size || size > 256u << 20) return false; const u8* sizes = &toc[(size_t)files * entry]; const size_t many = (toc.size() - (size_t)files * entry) / 2;
        Bytes all, b; const u64 first = from / block * block;
        for (u64 pos = 0; pos < size && pos < from + n; pos += block, z++) {
            if (z >= many) return false; const u32 want = (u32)std::min<u64>(block, size - pos); u32 k = be(sizes + (size_t)z * 2, 2); if (!k) k = block; if (pos < first) { at += k; continue; } b.resize(k); if (!raw(at, k, b.data())) return false; at += k;
            const size_t before = all.size(); if (!(k >= 2 && b[0] == 0x78 && (b[0] * 256 + b[1]) % 31 == 0 && unzip(b.data(), k, all, want))) { all.resize(before); if (k < want) return false; all.insert(all.end(), b.begin(), b.begin() + want); }
        }
        out.assign(all.begin() + (size_t)(from - first), all.begin() + (size_t)(from - first) + n); return true;
    }
};
// ---- pictures
struct Raw { u32 width = 0, height = 0, kind = 0, pitch = 0; Bytes data; };      // kind: 0x86 (8 bytes for 4 x 4 pixels) or 0x88 (16, with an alpha of its own)
static size_t line_of(const Raw& r) { return r.pitch ? r.pitch : (size_t)(r.width + 3) / 4 * (r.kind == 0x86 ? 8 : 16); }
static size_t bytes_of(const Raw& r) { const size_t rows = (r.height + 3) / 4; return line_of(r) * (rows - 1) + (size_t)(r.width + 3) / 4 * (r.kind == 0x86 ? 8 : 16); }
static bool picture(Archive& a, const char* head, const char* data, u32 index, int w, int h, Raw& out) {
    const int hf = a.find(head), df = a.find(data); u8 t[64]; Bytes b; if (!hf || !df || !a.part((u32)hf, 0x80 + index * 32, 32, b)) return false; memcpy(t, b.data(), 32); const u32 at = be(t, 4), format = be(t + 4, 4) >> 8 & 0xFF, size = be(t + 24, 4), pitch = be(t + 28, 4) & 0xFFFFF;
    out.kind = format & 0x9F; out.width = size >> 16; out.height = size & 0xFFFF; out.pitch = format & 0x20 ? pitch : 0; if ((int)out.width != w || (int)out.height != h || (out.kind != 0x86 && out.kind != 0x88) || line_of(out) > 1 << 16) return false; return a.part((u32)df, 0x80ull + at, bytes_of(out), out.data);
}
static Image decode(const Raw& r) {
    Image o; o.width = (int)r.width; o.height = (int)r.height; o.px.resize((size_t)r.width * r.height); const size_t line = line_of(r), step = r.kind == 0x86 ? 8 : 16;
    for (u32 by = 0; by < (r.height + 3) / 4; by++) for (u32 bx = 0; bx < (r.width + 3) / 4; bx++) {
        const u8 *b = &r.data[by * line + bx * step], *c = b + step - 8; const u32 c0 = c[0] | c[1] << 8, c1 = c[2] | c[3] << 8; int p[4][4]; for (int i = 0; i < 2; i++) { const u32 v = i ? c1 : c0; p[i][0] = (int)(v & 31) * 255 / 31; p[i][1] = (int)(v >> 5 & 63) * 255 / 63; p[i][2] = (int)(v >> 11) * 255 / 31; p[i][3] = 255; }
        const bool four = r.kind != 0x86 || c0 > c1; for (int k = 0; k < 4; k++) { p[2][k] = four ? (2 * p[0][k] + p[1][k]) / 3 : (p[0][k] + p[1][k]) / 2; p[3][k] = four ? (p[0][k] + 2 * p[1][k]) / 3 : 0; }
        int alpha[8]; u64 ab = 0; if (r.kind == 0x88) { alpha[0] = b[0]; alpha[1] = b[1]; for (int i = 1; i < 7; i++) alpha[i + 1] = b[0] > b[1] ? ((7 - i) * b[0] + i * b[1]) / 7 : i < 5 ? ((5 - i) * b[0] + i * b[1]) / 5 : i == 5 ? 0 : 255; for (int i = 0; i < 6; i++) ab |= (u64)b[2 + i] << 8 * i; }
        const u32 bits = c[4] | c[5] << 8 | c[6] << 16 | (u32)c[7] << 24;
        for (u32 k = 0; k < 16; k++) { const u32 x = bx * 4 + k % 4, y = by * 4 + k / 4; if (x >= r.width || y >= r.height) continue; const int* q = p[bits >> 2 * k & 3]; const u32 a = (u32)(r.kind == 0x88 ? alpha[ab >> 3 * k & 7] : q[3]); u32 v = a << 24; for (int i = 0; i < 3; i++) v |= ((u32)q[i] * a + 127) / 255 << 8 * i; o.px[(size_t)y * r.width + x] = v; }
    }
    return o;
}
// ---- the lettering: the game has it as a picture. The edge of every letter is followed where the brightness is half, between the pixels, and becomes the outline of a letter in a TrueType font: sharp at every size
struct P2 { float x, y; }; using Loop = std::vector<P2>;
static std::vector<Loop> loops(const std::vector<float>& a, int w, int h) {      // a: with an empty border of one pixel
    struct Next { P2 at; int to; }; std::map<int, Next> next; const auto v = [&](int x, int y) { return a[(size_t)y * w + x]; }; const auto cut = [](float p, float q) { return (0.5f - p) / (q - p); };
    for (int y = 0; y + 1 < h; y++) for (int x = 0; x + 1 < w; x++) {
        const float c[4] = { v(x, y), v(x + 1, y), v(x + 1, y + 1), v(x, y + 1) }; int k = 0; for (int i = 0; i < 4; i++) k |= (c[i] >= 0.5f) << i; if (!k || k == 15) continue;
        const int id[4] = { (y * w + x) * 2, (y * w + x + 1) * 2 + 1, ((y + 1) * w + x) * 2, (y * w + x) * 2 + 1 }; const auto place = [&](int e) -> P2 { switch (e) { case 0: return { x + cut(c[0], c[1]), (float)y }; case 1: return { x + 1.0f, y + cut(c[1], c[2]) }; case 2: return { x + cut(c[3], c[2]), y + 1.0f }; default: return { (float)x, y + cut(c[0], c[3]) }; } };
        static const signed char go[16][4] = { { -1, -1, -1, -1 }, { 3, 0, -1, -1 }, { 0, 1, -1, -1 }, { 3, 1, -1, -1 }, { 1, 2, -1, -1 }, { 3, 0, 1, 2 }, { 0, 2, -1, -1 }, { 3, 2, -1, -1 }, { 2, 3, -1, -1 }, { 2, 0, -1, -1 }, { 0, 1, 2, 3 }, { 2, 1, -1, -1 }, { 1, 3, -1, -1 }, { 1, 0, -1, -1 }, { 0, 3, -1, -1 }, { -1, -1, -1, -1 } };
        for (int i = 0; i < 4 && go[k][i] >= 0; i += 2) next[id[go[k][i]]] = { place(go[k][i]), id[go[k][i + 1]] };
    }
    std::vector<Loop> out; while (!next.empty()) { Loop l; int k = next.begin()->first; for (auto i = next.find(k); i != next.end(); i = next.find(k)) { l.push_back({ i->second.at.x - 1, i->second.at.y - 1 }); k = i->second.to; next.erase(i); } if (l.size() > 5) out.push_back(std::move(l)); } return out;
}
static void thin(const Loop& p, size_t a, size_t b, Loop& out) {      // from a to b, without b: only the points that a straight line would miss by more than an eighth of a pixel
    const P2 s = p[a], e = p[b % p.size()]; const float ux = e.x - s.x, uy = e.y - s.y, l = std::hypot(ux, uy); float most = 0.13f; size_t at = 0; for (size_t i = a + 1; i < b; i++) { const float x = p[i].x - s.x, y = p[i].y - s.y, d = l > 1e-6f ? std::abs(ux * y - uy * x) / l : std::hypot(x, y); if (d > most) most = d, at = i; }
    if (at) { thin(p, a, at, out); thin(p, at, b, out); } else out.push_back(s);
}
static std::string font_of(const Image& sheet, const Bytes& table, const char* face) {      // table: the game's list of letters, 16 bytes each
    struct Letter { Bytes outline; u16 advance = 0; short left = 0; }; std::map<u16, Letter> set; const float unit = 1000 / 44.0f, base = 42; int x_min = 0, y_min = 0, x_max = 0, y_max = 0; size_t most_points = 0, most_loops = 0;
    const auto w16 = [](Bytes& b, int v) { b.push_back((u8)(v >> 8)); b.push_back((u8)v); }; const auto w32 = [&](Bytes& b, u32 v) { w16(b, (int)(v >> 16)); w16(b, (int)(v & 0xFFFF)); };
    for (size_t i = 0x20; i * 16 + 16 <= table.size(); i++) {
        const u8* e = &table[i * 16]; const int l = (signed char)e[0], r = (signed char)e[1], w = e[4], h = e[5], x = (int)be(e + 6, 2), y = (int)be(e + 8, 2); const u16 code = (u16)be(e + 10, 2); if (be(e + 12, 2) || code < 0x20 || code == 0xFFFF || set.count(code) || (i > 126 && !w) || x + w > sheet.width || y + h > sheet.height) continue;
        Letter t; t.advance = (u16)std::max(0.0f, std::round((l + w + r) * unit)); t.left = (short)std::round(l * unit);
        if (w && h) {
            std::vector<float> a((size_t)(w + 2) * (h + 2)); for (int v = 0; v < h; v++) for (int u = 0; u < w; u++) a[(size_t)(v + 1) * (w + 2) + u + 1] = (float)(sheet.px[(size_t)(y + v) * sheet.width + x + u] >> 24) / 255; std::vector<std::vector<std::pair<int, int>>> lines; size_t points = 0;
            for (const Loop& p : loops(a, w + 2, h + 2)) { size_t far_ = 0; float d = -1; for (size_t k = 0; k < p.size(); k++) if (const float q = std::hypot(p[k].x - p[0].x, p[k].y - p[0].y); q > d) d = q, far_ = k; Loop q; thin(p, 0, far_, q); thin(p, far_, p.size(), q); if (q.size() < 3) continue; lines.emplace_back(); for (auto& s : q) lines.back().push_back({ (int)std::round((l + s.x + 0.5f) * unit), (int)std::round((base - s.y - 0.5f) * unit) }); points += q.size(); }
            if (!lines.empty()) {
                int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999; for (auto& s : lines) for (auto& [px, py] : s) x0 = std::min(x0, px), x1 = std::max(x1, px), y0 = std::min(y0, py), y1 = std::max(y1, py); Bytes& o = t.outline; w16(o, (int)lines.size()); w16(o, x0); w16(o, y0); w16(o, x1); w16(o, y1); int last = -1; for (auto& s : lines) w16(o, last += (int)s.size()); w16(o, 0);
                for (size_t k = 0; k < points; k++) o.push_back(1); int before = 0; for (auto& s : lines) for (auto& q : s) w16(o, q.first - before), before = q.first; before = 0; for (auto& s : lines) for (auto& q : s) w16(o, q.second - before), before = q.second; while (o.size() & 3) o.push_back(0);
                t.left = (short)x0; x_min = std::min(x_min, x0); y_min = std::min(y_min, y0); x_max = std::max(x_max, x1); y_max = std::max(y_max, y1); most_points = std::max(most_points, points); most_loops = std::max(most_loops, lines.size());
            }
        }
        set.emplace(code, std::move(t));
    }
    if (set.size() < 90 || !set.count('A') || !set.count('z')) return {}; const int glyphs = (int)set.size() + 1; std::map<std::string, Bytes> T; Bytes &glyf = T["glyf"], &loca = T["loca"], &hmtx = T["hmtx"]; int widest = 0; w32(loca, 0); w16(hmtx, 500); w16(hmtx, 0); w32(loca, 0);
    for (auto& [c, t] : set) { glyf.insert(glyf.end(), t.outline.begin(), t.outline.end()); w32(loca, (u32)glyf.size()); w16(hmtx, t.advance); w16(hmtx, t.left); widest = std::max(widest, (int)t.advance); }
    { Bytes& b = T["head"]; w32(b, 0x10000); w32(b, 0x10000); w32(b, 0); w32(b, 0x5F0F3CF5); w16(b, 3); w16(b, 1000); for (int i = 0; i < 4; i++) w32(b, 0); w16(b, x_min); w16(b, y_min); w16(b, x_max); w16(b, y_max); w16(b, 0); w16(b, 8); w16(b, 2); w16(b, 1); w16(b, 0); }
    { Bytes& b = T["hhea"]; w32(b, 0x10000); w16(b, 850); w16(b, -250); w16(b, 0); w16(b, widest); w16(b, 0); w16(b, 0); w16(b, x_max); w16(b, 1); for (int i = 0; i < 7; i++) w16(b, 0); w16(b, glyphs); }
    { Bytes& b = T["maxp"]; w32(b, 0x10000); w16(b, glyphs); w16(b, (int)most_points); w16(b, (int)most_loops); w16(b, 0); w16(b, 0); w16(b, 1); for (int i = 0; i < 8; i++) w16(b, 0); }
    {   // the letters by their number: runs that follow each other
        struct Run { int from, to, first; }; std::vector<Run> runs; int g = 1; for (auto& [c, t] : set) { if (!runs.empty() && runs.back().to + 1 == c) runs.back().to = c; else runs.push_back({ c, c, g }); g++; } runs.push_back({ 0xFFFF, 0xFFFF, 0 }); const int n = (int)runs.size(); int p = 1, k = 0; while (p * 2 <= n) p *= 2, k++;
        Bytes& b = T["cmap"]; w16(b, 0); w16(b, 1); w16(b, 3); w16(b, 1); w32(b, 12); w16(b, 4); w16(b, 16 + n * 8); w16(b, 0); w16(b, n * 2); w16(b, p * 2); w16(b, k); w16(b, (n - p) * 2); for (auto& r : runs) w16(b, r.to); w16(b, 0); for (auto& r : runs) w16(b, r.from); for (auto& r : runs) w16(b, r.from == 0xFFFF ? 1 : r.first - r.from); for (int i = 0; i < n; i++) w16(b, 0);
    }
    { Bytes& b = T["OS/2"]; w16(b, 3); w16(b, 560); w16(b, 400); w16(b, 5); w16(b, 0); for (int v : { 650, 600, 0, 75, 650, 600, 0, 350, 50, 300, 0 }) w16(b, v); for (int i = 0; i < 10; i++) b.push_back(0); w32(b, 3); w32(b, 0); w32(b, 0); w32(b, 0); for (char c : { 'N', 'O', 'N', 'E' }) b.push_back((u8)c); w16(b, 0x40); w16(b, set.begin()->first); w16(b, set.rbegin()->first); w16(b, 850); w16(b, -250); w16(b, 0); w16(b, 850); w16(b, 250); w32(b, 1); w32(b, 0); w16(b, 520); w16(b, 730); w16(b, 0); w16(b, 32); w16(b, 1); }
    { Bytes& b = T["post"]; w32(b, 0x30000); w32(b, 0); w16(b, -100); w16(b, 50); for (int i = 0; i < 5; i++) w32(b, 0); }
    { Bytes &b = T["name"], s; const std::string full = face; struct { int id; std::string t; } L[] = { { 1, full }, { 2, "Regular" }, { 3, full + " 1" }, { 4, full }, { 5, "Version 1" }, { 6, "GameMenu" } }; w16(b, 0); w16(b, 6); w16(b, 6 + 6 * 12); for (auto& l : L) { w16(b, 3); w16(b, 1); w16(b, 0x409); w16(b, l.id); w16(b, (int)l.t.size() * 2); w16(b, (int)s.size()); for (char c : l.t) w16(s, (u8)c); } b.insert(b.end(), s.begin(), s.end()); }
    const auto sum = [](const Bytes& b) { u32 s = 0; for (size_t i = 0; i < b.size(); i++) s += (u32)b[i] << (24 - 8 * (i & 3)); return s; }; Bytes f; const int n = (int)T.size(); int p = 1, k = 0; while (p * 2 <= n) p *= 2, k++; w32(f, 0x10000); w16(f, n); w16(f, p * 16); w16(f, k); w16(f, (n - p) * 16); u32 at = 12 + (u32)n * 16, head = 0;
    for (auto& [name, b] : T) { if (name == "head") head = at; for (char c : name) f.push_back((u8)c); w32(f, sum(b)); w32(f, at); w32(f, (u32)b.size()); at += (u32)(b.size() + 3) & ~3u; } for (auto& [name, b] : T) { f.insert(f.end(), b.begin(), b.end()); while (f.size() & 3) f.push_back(0); } const u32 fit = 0xB1B0AFBA - sum(f); for (int i = 0; i < 4; i++) f[head + 8 + i] = (u8)(fit >> (24 - 8 * i));
    return std::string(f.begin(), f.end());
}
const Messages& messages() {                                          // the same frame and plates as in look.h
    static const Messages m{ { SCREEN, 178, 14, 1104, 596, { 82, 54, 82, 56 }, 0.62f, { 64, 35, 64, 37 } }, { BUTTON, 2, 1, 296, 63, { 30, 18, 30, 18 }, 0.72f, {} }, { BUTTON_LIT, 1, 1, 287, 53, { 24, 14, 24, 14 }, 0.84f, {} }, 0x050703, 0x39461A, 0xF0E89C }; return m;
}
// ---- all of it
static const char kMark[] = "menu look 1\n";
static bool kept(const fs::path& p, std::vector<Raw>& all, Bytes& table) {
    std::ifstream f(p, std::ios::binary); char m[sizeof kMark - 1]; if (!f.read(m, sizeof m) || memcmp(m, kMark, sizeof m)) return false; u32 n = 0; const auto get = [&](void* to, size_t k) { return (bool)f.read((char*)to, (std::streamsize)k); }; if (!get(&n, 4) || n != PICTURES + 1) return false; all.resize(n);
    for (auto& r : all) { u32 h[5]; if (!get(h, 20)) return false; r = { h[0], h[1], h[2], h[3], {} }; if (!r.width || !r.height || r.width > 4096 || r.height > 4096 || (r.kind != 0x86 && r.kind != 0x88) || r.pitch > 65536 || h[4] != bytes_of(r)) return false; r.data.resize(h[4]); if (!get(r.data.data(), h[4])) return false; } if (!get(&n, 4) || n > 1 << 16) return false; table.resize(n); return get(table.data(), n);
}
static void keep(const fs::path& p, const std::vector<Raw>& all, const Bytes& table) {      // written under another name first: two programs may do this at the same time
    std::error_code e; fs::path t = p; t += L".new" + std::to_wstring((u64)(uintptr_t)&all & 0xFFFF); { std::ofstream f(t, std::ios::binary); u32 n = (u32)all.size(); f.write(kMark, sizeof kMark - 1); f.write((char*)&n, 4); for (auto& r : all) { u32 h[5] = { r.width, r.height, r.kind, r.pitch, (u32)r.data.size() }; f.write((char*)h, 20); f.write((const char*)r.data.data(), (std::streamsize)r.data.size()); } n = (u32)table.size(); f.write((char*)&n, 4); f.write((const char*)table.data(), n); if (!f) { f.close(); fs::remove(t, e); return; } } fs::rename(t, p, e); if (e) fs::remove(t, e);
}
FromGame from_game(const fs::path& home, const fs::path& user, const fs::path& given) {
    FromGame o; std::vector<Raw> all; Bytes table; const fs::path store = user / "menu_look.bin"; std::error_code e;
    if (user.empty() || !kept(store, all, table)) {
        fs::path disc = given; if (disc.empty()) { std::ifstream f(home / "start.txt"); for (std::string l; std::getline(f, l);) if (l.rfind("disc=", 0) == 0) { while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); disc = fs::path(std::u8string(l.begin() + 5, l.end())); } } if (disc.empty()) return o;
        fs::path at; for (const char* p : { "PS3_GAME/USRDIR", "USRDIR", "" }) if (fs::exists(disc / p / "game.psarc", e) || fs::exists(disc / p / "game.psarc.66600", e)) { at = disc / p / "game.psarc"; break; } Archive a; if (at.empty() || !a.open(at)) return o;
        const char *front = "/built/anark/frontend/images/texturebank_0.bnk", *front_h = "/built/anark/frontend/images/texturebank_0.bnkh", *pause = "/built/anark/pause/images/texturebank_0.bnk", *pause_h = "/built/anark/pause/images/texturebank_0.bnkh"; all.assign(PICTURES + 1, {});
        const struct { int to; bool of_pause; u32 index; int w, h; } want[] = { { METAL, false, 24, 1280, 720 }, { SCREEN, false, 43, 1280, 720 }, { BUTTON, false, 1, 298, 64 }, { BUTTON_LIT, true, 10, 288, 54 }, { GLASS, false, 30, 1280, 720 }, { CRACK, false, 42, 128, 128 }, { GLOW, false, 8, 256, 256 } };
        for (auto& w : want) if (!picture(a, w.of_pause ? pause_h : front_h, w.of_pause ? pause : front, w.index, w.w, w.h, all[(size_t)w.to])) return o; if (!picture(a, "/built/fonts/fonts.tph", "/built/fonts/fonts.tp", 0, 512, 512, all[PICTURES]) || !a.part((u32)a.find("/built/fonts/fonts.dat"), 0xE0, 0xB0D * 16, table)) return o; if (!user.empty()) keep(store, all, table);
    }
    o.face = "Game Menu"; o.font = font_of(decode(all[PICTURES]), table, o.face.c_str()); if (o.font.empty()) return {}; all.pop_back(); for (auto& r : all) o.images.push_back(decode(r)); return o;
}
}
