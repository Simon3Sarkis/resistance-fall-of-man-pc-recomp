// Until 1.0.4 the names of two keys were the wrong way round: T said "Spotlight" and called the partner, B the other way. An old settings.ini is put right once; only where both keys are still the old ones and the old names stand behind them. Empty: nothing to do.
// Used by the settings pages (launcher/src/options.cpp) and by the game (game.cpp): whoever reads the file first
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
inline std::string keys_before(const std::string& t) {
    std::string o, part, l; bool left = false, right = false; for (size_t a = 0; a < t.size();) {
        const size_t e = std::min(t.find('\n', a), t.size() - 1); l = t.substr(a, e + 1 - a); a = e + 1; if (l.starts_with("[")) part = l.substr(0, l.find(']') + 1); const size_t s = l.find(';'); auto is = [&](const char* name, const char* key) { char n[16], v[64]; return part == "[keys]" && sscanf(l.c_str(), " %15[a-z] = %63[^; \t\r\n]", n, v) == 2 && !strcmp(n, name) && !strcmp(v, key) && l.find(',') > s; };
        if (s != l.npos && is("left", "T") && l.find("Spotlight", s) != l.npos) left = true, l[l.find('T')] = 'B', l.replace(l.find("Spotlight", s), 9, "Find partner"); else if (s != l.npos && is("right", "B") && l.find("Find partner", s) != l.npos) right = true, l[l.find('B')] = 'T', l.replace(l.find("Find partner", s), 12, "Spotlight");
        else if (part == "[buttons]" && s != l.npos) { if (l.starts_with("left") && l.find("Spotlight", s) != l.npos) l.replace(l.find("Spotlight", s), 9, "Find partner"); else if (l.starts_with("right") && l.find("Find partner", s) != l.npos) l.replace(l.find("Find partner", s), 12, "Spotlight"); }
        o += l; }
    return left && right ? o : std::string();
}
