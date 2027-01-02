#pragma once
// in namespace tmx::rt, after own_keys.h; no game in it but the table, so tests/system/last_page.cpp can look at it alone
// Two pages change buttons: ours (PC SETTINGS, CONTROLS; the Configuration program) and the game's own (pause, CONTROLS), whose layout lies BELOW ours: with another one than Default every name on our page is wrong, and what a player sets there seems to be ignored (issue 24, 1 January 2027).
// So the page that was changed last counts. Ours was: the game gets its layout Default, in the player's own table, as if it had been chosen on the game's page. The game's was: its layout stays as the player made it.
// What the two looked like when they were last compared stands in user/buttons.txt, for each program and seat, because ours can be changed while the game does not run. Without that file (first start of this version) nothing is touched, and what our page says then is written down before the first menu (pages_begin)
struct LastPage {
    static constexpr int JOBS = 16; using Table = std::array<u32, JOBS>;
    static constexpr Table kDefault{ 4, 0x80, 0x40, 0x800, 0x1000, 0x4000, 0x20, 0x10, 0x8000, 8, 1, 0x1000, 0x2000, 0x4000, 2, 0x400 };
    std::string ours; Table covered{}; bool known = false, leads = false;      // ours: our buttons and keys then; leads: our page counts; covered: the game's layout that was replaced by Default and may come back out of a saved game
    Table last{}; u32 place = 0, level = ~0u; bool seen = false;       // since this program began
    enum What { NOTHING, SAVE = 1, TO_DEFAULT = 2 };
    // at: where the table lies, lv: the level. Called for every picture, so the usual case is quick. -> what is to be done
    int look(const Table& now, u32 at, u32 lv, const std::string& mine) {
        const bool fresh = !seen || at != place || lv != level, same = !fresh && now == last && mine == ours; if (same) return NOTHING; const bool first = !seen; seen = true; place = at; level = lv; last = now; int r = NOTHING;
        if (!known) { known = true; ours = mine; leads = false; r = SAVE; }
        else if (mine != ours) { ours = mine; r = SAVE; if (!leads) leads = true, covered = Table{}; }
        else if (leads && now != kDefault && !(now == covered && fresh)) { leads = false; r = SAVE; }      // another one than we had put there: chosen on the game's page
        if (first && leads && now == kDefault && covered != Table{}) covered = Table{}, r |= SAVE;      // our Default has reached the saved game: whoever takes the old one again on the game's page means it
        if (leads && now != kDefault) { if (covered != now) covered = now, r |= SAVE; last = kDefault; r |= TO_DEFAULT; }
        return r;
    }
    std::string line() const { std::string s = leads ? "ours" : "game"; char b[16]; for (u32 x : covered) snprintf(b, sizeof b, " %X", x), s += b; return s + " | " + ours; }
    bool read(const std::string& s) { char w[8]; int n = 0; if (sscanf(s.c_str(), "%7s%n", w, &n) != 1 || (strcmp(w, "ours") && strcmp(w, "game"))) return false; const char* p = s.c_str() + n; Table t; for (u32& x : t) { int k = 0; if (sscanf(p, " %X%n", &x, &k) != 1) return false; p += k; } if (strncmp(p, " | ", 3)) return false; ours = p + 3; covered = t; leads = w[0] == 'o'; known = true; return true; }
};
