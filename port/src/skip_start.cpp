// "Skip intro" (TMX_SKIP_INTRO=1): straight to the main menu. The menu program begins with two pages of text, the film with the logo of the makers and the lettering, a page with the legal notices and the title over a film that repeats.
// The game itself ends each of them when START is pressed, so START is pressed here until the menu is there. Nothing of the game is changed, and what it loads meanwhile it loads as ever.
// 100BC3A4: the page the menu shows. It is 3 in the program's file and stays 3 until the main menu comes; then 0 (read from the running program, 25 December 2026). Only at a real start: who comes back from the campaign finds the menu as always.
#include "game.h"
#include "rt.h"
#include "pads.h"
namespace tmx::rt {
void skip_start(u8* m) {                                              // once a picture, from the game's main thread
    static bool asked, on; static double next; static u32 taps; if (asked && !on) return;
    if (!asked) { asked = true; const char *e = getenv("TMX_SKIP_INTRO"), *round = getenv("TMX_ROUND"); on = e && !strcmp(e, "1") && program_now().name == "menu" && (!round || atoi(round) <= 1); return; }
    const double t = seconds(); const u32 page = (u32)ld32(m + (extra_runs ? 0x100BF820 : 0x100BC3A4)); if (page != 3 || taps == 40) { on = false; log("skip: %s after %.1f s, START was pressed %u times", page != 3 ? "the menu is there" : "the menu did not come,", t, taps); return; }
    if (t >= next) { pads_tap(PAD_START, 0); taps++; next = t + 0.4; }
}
}
