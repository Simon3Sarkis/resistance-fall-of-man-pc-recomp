// The note about uneven pictures: pace_notes_test    (python tests/pace_notes/run.py)
#include "pace_notes.h"
using namespace tmx::rt::gpu; static int wrong, done_; static void right(bool ok, const char* what) { done_++; if (!ok) wrong++, printf("WRONG: %s\n", what); }
static std::string run(int who, int each, PaceNotes& p, int n = 1700, uint64_t step = 6944) {      // every `each`th picture comes 8 ms late because of: 1 the game, 2 the card, 3 the display's queue, 4 the window had no room
    std::string all; uint64_t t = 1'000'000; for (int i = 0; i < n; i++, t += step) { PaceNotes::One o{ t - 3100, t - 3000, t - 1000, t, t + 200 }; if (each && i % each == each - 1) { if (who == 1) o = { t + 3900, t + 4000, t + 4500, t + 5000, t + 5200 }; if (who == 2) o = { t - 3100, t - 3000, t + 4900, t + 5000, t + 5200 }; if (who == 3) o = { t - 3100, t - 3000, t - 1000, t + 5000, t + 5200 }; if (who == 4) o = { t - 3100, t + 3500, t + 4800, t + 5000, t + 5200 }; } all += p.add(o); } return all;
}
static bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
int main() {
    { PaceNotes p; right(run(0, 0, p).empty(), "even pictures: no note"); } { PaceNotes p; right(run(1, 400, p).empty(), "three hitches in ten seconds: no note"); }
    for (int who : { 1, 2, 3, 4 }) { PaceNotes p; const std::string s = run(who, 40, p); printf("%s\n", s.c_str()); right(has(s, "usual 6.9 ms") && has(s, "longest 11.9"), "the numbers"); right(has(s, who == 1 ? "card 0, the display's queue 0)" : who == 2 ? "(the game 0, " : "(the game 0, the graphics card 0, "), "who was late"); right(!has(s, " 0 too late"), "late ones are counted"); }
    { PaceNotes p; right(run(0, 0, p, 400, 33366).empty(), "a film of 30 pictures: no note"); } { PaceNotes p; std::string s; uint64_t t = 0; for (int i = 0; i < 4000; i++) { t += i % 90 ? 7000 : 400'000; s += p.add({ t, t, t, t, t }); } right(s.empty(), "breaks are no unevenness"); }
    { PaceNotes p; int n = 0; uint64_t t = 0; for (int i = 0; i < 200'000; i++) { t += i % 9 ? 7000 : 15000; n += !p.add({ t, t, t, t, t }).empty(); } right(n == PaceNotes::kLines, "not more lines than kLines"); } { PaceNotes p; p.add({ 9, 9, 9, 900, 9 }); right(p.add({ 1, 1, 1, 100, 1 }).empty() && p.all.size() == 1, "a clock that goes back"); }
    printf("%d checks, %d wrong\n", done_, wrong); return wrong != 0;
}
