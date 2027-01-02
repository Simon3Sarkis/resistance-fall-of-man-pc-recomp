// What the setup says about copies of a disc: changed_test COPY ..      one line for each: yes, careful or no, the message, the help. For a game with an archive in [disc] split_sample: a changed one that is whole is taken, one that was cut off is not (python launcher/tests/changed.py makes none of them; the game's own folder does)
#include "../src/sources.h"
#include <cstdio>
using namespace tmx::ui;
int wmain(int n, wchar_t** a) { int bad = 0; for (int i = 1; i < n; i++) { const Found f = check_disc(a[i], false); bad += !f.ok; printf("%s | %s | %s\n", !f.ok ? "no" : f.warning ? "careful" : "yes", f.message.c_str(), f.help.c_str()); } return bad; }
