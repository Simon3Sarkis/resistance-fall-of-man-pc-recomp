// The heart of the physics (SPU program 10_module, "phys_sim", loop 11BC0): one contact or joint after the other, each says how fast its two bodies move against it, how much push is missing for that, keeps the sum of the pushes between two
// limits, and gives the difference to both bodies. In the heaviest place of the game (level 80) the main thread waits a fifth of its time for this one loop. The translation needs 387 machine instructions for a round, because it knows nothing of the
// layout and turns words about; here it is the same arithmetic in the same order (towards zero, nothing denormal, as spu::quick), so every bit is the same. What could need the SPU's own numbers above 2^128, or is unusual, is left to the translation.
// TMX_SOLVER=0: off. TMX_SOLVER=check: calculates each round beforehand, lets the translation do it and compares what lies in memory afterwards; the log says how many were compared
#include "game.h"
#include "rt.h"
#include <tmx/spu.h>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <immintrin.h>
namespace tmx::rt { namespace {
using F = __m128;
const __m128i kWords = _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);      // lane 0 is the SPU's first word
TM_INLINE u32 word(const u8* ls, u32 a) { u32 v; memcpy(&v, ls + (a & 0x3FFFC), 4); return _byteswap_ulong(v); }
TM_INLINE F quad(const u8* ls, u32 a) { return _mm_castsi128_ps(_mm_shuffle_epi8(_mm_load_si128((const __m128i*)(ls + (a & 0x3FFF0))), kWords)); }
TM_INLINE F one(const u8* ls, u32 a) { return _mm_castsi128_ps(_mm_cvtsi32_si128((int)word(ls, a))); }
TM_INLINE F canon(F x) { return _mm_add_ps(x, _mm_setzero_ps()); }
TM_INLINE __m128i size(F x) { return _mm_and_si128(_mm_castps_si128(x), _mm_set1_epi32(0x7FFFFFFF)); }
TM_INLINE F three(F x) { return _mm_add_ss(_mm_add_ss(x, _mm_movehdup_ps(x)), _mm_movehl_ps(x, x)); }      // first + second, then + third
struct Where { u32 list, first, pairs, sum, soft, want, most, least, ways, speeds, gives; };      // most, least: the limits. ways: how the speeds count (4 quads each). gives: what a push does to them
struct Out { u32 at[5]; __m128i v[5]; u32 n; };
// One round. false: nothing was done, the translation has to do it. `put(address, quad or word)`
template <class Quad, class Word> TM_INLINE bool round(u8* ls, const Where& k, u32 count, Quad&& put, Word&& put_word) {
    const u32 w = word(ls, ((count & 0xFFFF) + k.first) * 4 + k.list), o4 = w * 4, o8 = w * 8, j = ((w << 4) & 0xFFFF) << 2, a = k.speeds + ((u32)(s32)(s16)(word(ls, k.pairs + o8) << 3) << 2), other = (u32)(s32)(s16)(word(ls, k.pairs + o8 + 4) << 3);
    const bool two = (s32)other >= 0; const u32 b = k.speeds + (other << 2); if (two && !((a ^ b) & 0x3FFF0)) return false;
    const F v0 = quad(ls, a), v1 = quad(ls, a + 16), j0 = quad(ls, k.ways + j), j1 = quad(ls, k.ways + j + 16), was = one(ls, k.sum + o4), soft = one(ls, k.soft + o4), want = one(ls, k.want + o4), most = one(ls, k.most + o4), least = one(ls, k.least + o4);
    const F t = canon(_mm_fnmadd_ss(was, soft, want)); __m128i s = _mm_max_epu32(_mm_max_epu32(size(v0), size(v1)), _mm_max_epu32(_mm_max_epu32(size(j0), size(j1)), size(t)));
    F d = _mm_sub_ss(t, _mm_add_ss(three(_mm_mul_ps(v0, j0)), three(_mm_mul_ps(v1, j1))));
    if (two) { const F v2 = quad(ls, b), v3 = quad(ls, b + 16), j2 = quad(ls, k.ways + j + 32), j3 = quad(ls, k.ways + j + 48); s = _mm_max_epu32(s, _mm_max_epu32(_mm_max_epu32(size(v2), size(v3)), _mm_max_epu32(size(j2), size(j3)))); d = _mm_sub_ss(d, _mm_add_ss(three(_mm_mul_ps(v2, j2)), three(_mm_mul_ps(v3, j3)))); }
    d = canon(d); const F now = canon(_mm_add_ss(d, was)), above = _mm_cmpgt_ss(now, most), below = _mm_cmpgt_ss(least, now);
    const F sum = _mm_blendv_ps(_mm_blendv_ps(now, most, above), least, below), push = _mm_blendv_ps(_mm_blendv_ps(d, _mm_sub_ss(most, was), above), _mm_sub_ss(least, was), below), p = canon(_mm_shuffle_ps(push, push, 0));
    const F m0 = quad(ls, k.gives + j), m1 = quad(ls, k.gives + j + 16); s = _mm_max_epu32(s, _mm_max_epu32(_mm_max_epu32(size(m0), size(m1)), size(p))); F m2 = m0, m3 = m1; if (two) { m2 = quad(ls, k.gives + j + 32); m3 = quad(ls, k.gives + j + 48); s = _mm_max_epu32(s, _mm_max_epu32(size(m2), size(m3))); }
    // speeds, ways, pushes below 2^14, the sum and its softness below 2^40, the limits below 2^128 (they may be the largest number that there is)
    const __m128i big = _mm_or_si128(_mm_cmpgt_epi32(s, _mm_set1_epi32(((14 + 127) << 23) - 1)), _mm_cmpgt_epi32(size(_mm_movelh_ps(_mm_unpacklo_ps(was, soft), _mm_unpacklo_ps(most, least))), _mm_setr_epi32(((40 + 127) << 23) - 1, ((40 + 127) << 23) - 1, 0x7F7FFFFF, 0x7F7FFFFF)));
    if (!_mm_testz_si128(big, big)) return false;
    put_word(k.sum + o4, (u32)_mm_cvtsi128_si32(_mm_castps_si128(sum))); auto give = [&](u32 at, F v, F m) { put(at, _mm_shuffle_epi8(_mm_castps_si128(canon(_mm_fmadd_ps(m, p, v))), kWords)); };
    give(a, v0, m0); give(a + 16, v1, m1); if (two) { give(b, quad(ls, b), m2); give(b + 16, quad(ls, b + 16), m3); } return true;
}
std::atomic<u64> compared, wrong, left, lists, single; bool checks;
struct Expected { u8* ls; u32 count, at[5], n; u8 v[5][16]; u32 w; bool words[5]; }; thread_local Expected ahead;
void solver(u8* ls, u32, V& r28, V r31, V r80, V r82, V r85, V r87, V r88, V r89, V r90, V r91, V r95, V r96, V r101, V r113) {
    const Where k{ spu::w0(r87), spu::w0(r31), spu::w0(r85), spu::w0(r82), spu::w0(r90), spu::w0(r89), spu::w0(r95), spu::w0(r96), spu::w0(r88), spu::w0(r80), spu::w0(r91) }; const u32 end = spu::w0(r101), mask = spu::w0(r113); u32 count = spu::w0(r28), n = 0;
    auto next = [](u32 c) { return ((c + 0x10000) & 0xFFFF0000) | ((c + 1) & 0xFFFF); };
    if (checks) [[unlikely]] {                                        // what I would have written, against what the translation wrote
        Expected& e = ahead; const bool goes_on = e.ls == ls && next(e.count) == count; if (!goes_on) { lists++; if (end <= (next(count) & mask)) single++; } if (e.n && e.ls == ls && next(e.count) == count) { bool same = true; for (u32 i = 0; i < e.n; i++) same &= !memcmp(ls + (e.at[i] & (e.words[i] ? 0x3FFFC : 0x3FFF0)), e.v[i], e.words[i] ? 4 : 16); if (const u64 c = ++compared; !same && wrong++ < 5) log("SOLVER: round %u of %u is not the same (number %llu that was compared)", e.count & 0xFFFF, end, c); else if (c == 1000 || c % 200000 == 0) log("SOLVER: %llu rounds compared, %llu not the same, %llu left to the translation; %llu lists, %llu of them with one round", c, wrong.load(), left.load(), lists.load(), single.load()); }
        e = {}; e.ls = ls; e.count = count; if (end > (next(count) & mask)) { if (!round(ls, k, count, [&](u32 at, __m128i v) { e.at[e.n] = at; memcpy(e.v[e.n++], &v, 16); }, [&](u32 at, u32 v) { v = _byteswap_ulong(v); e.at[e.n] = at; e.words[e.n] = true; memcpy(e.v[e.n++], &v, 4); })) left++; } return;
    }
    while (end > (next(count) & mask) && round(ls, k, count, [&](u32 at, __m128i v) { _mm_store_si128((__m128i*)(ls + (at & 0x3FFF0)), v); }, [&](u32 at, u32 v) { v = _byteswap_ulong(v); memcpy(ls + (at & 0x3FFFC), &v, 4); })) count = next(count), n++;
    r28 = _mm_add_epi16(r28, _mm_set1_epi16((short)n));
}
[[maybe_unused]] const bool on = [] { const char* e = getenv("TMX_SOLVER"); if (e && *e == '0') return false; checks = e && !strcmp(e, "check"); spu_solver = solver; return true; }();
} }
