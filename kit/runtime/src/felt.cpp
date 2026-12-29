// The game's side of felt.h: what begins, goes on and ends, from the thread that plays the game's effects
#include "input_inner.h"
#include "felt.h"
#include <unordered_map>
namespace tmx::input {
SoundLine sound_line; static std::unordered_map<uint64_t, std::shared_ptr<Raw>> known; static size_t kept;      // of the writing thread only
bool sounds_wanted() { static const bool tells = [] { const char* e = getenv("TMX_HAPTICS_TELL"); return e && *e; }(); if (tells) return true; Lock l; return config.haptics == (int)Haptics::FULL; }
void sounds_heard(float from, float full) { sound_line.hearing = { from, full }; }
void sound_begins(int voice, const uint8_t* adpcm, uint32_t bytes, uint32_t loop, float hz, float left, float right, float mine, uint32_t who) {
    if (!adpcm || bytes < 16 || bytes > 4 << 20 || !(hz > 100 && hz < 200000)) return; if (!mine && std::max(std::fabs(left), std::fabs(right)) <= std::min(.004f, sound_line.hearing.from * .5f)) { sound_line.put({ SoundNews::ENDS, voice, 0, 0, 0, nullptr }); return; }      // too far away to come near while it lasts
    uint64_t key = (uint64_t)(uintptr_t)adpcm * 0x9E3779B97F4A7C15ull ^ bytes; for (uint32_t at : { 16u, bytes / 2 & ~15u, bytes - 16 }) { uint64_t x; memcpy(&x, adpcm + std::min(at, bytes - 16) + 4, 8); key = (key ^ x) * 0x100000001B3ull; }      // another level puts other sounds at the same place
    if (!known.count(key) && (kept += bytes) > 48u << 20) known.clear(), kept = bytes; auto& q = known[key]; if (!q) { q = std::make_shared<Raw>(); q->bytes.assign(adpcm, adpcm + bytes); q->loop = loop; q->rate = hz; }
    sound_line.put({ SoundNews::BEGINS, voice, left, right, hz, q, mine, who });
}
void sound_goes(int voice, float hz, float left, float right) { sound_line.put({ SoundNews::GOES, voice, left, right, hz, nullptr }); }
void sound_mine(int voice, float mine, uint32_t who) { sound_line.put({ SoundNews::MINE, voice, 0, 0, 0, nullptr, mine, who }); }
void sound_ends(int voice) { sound_line.put({ SoundNews::ENDS, voice, 0, 0, 0, nullptr }); }
}
