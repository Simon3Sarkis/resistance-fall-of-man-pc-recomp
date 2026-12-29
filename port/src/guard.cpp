// Watches over the game while somebody plays it: a freeze is reported by itself, and older saves are kept.
// Freeze: no new picture for 20 seconds although the game does not stand still behind the port's own menu. Then a folder is made (TMX_REPORTS, else "reports" beside the saves) with what every thread waits for and, once per start, the whole memory. If pictures come again
// that is noted and the game goes on; otherwise the player is asked whether the game shall start anew. The exit code FROZEN tells the starter that it shall.
// Saves: the game has one checkpoint and one profile and writes over them. Whenever one of them has changed and lies still, all of them are copied (TMX_OLDER_SAVES, else "older saves" beside the saves); the newest 60 copies stay, of the older ones one for every ten minutes.
// For tests: TMX_FREEZE_FIRST=1 holds the window's first picture for ever, TMX_FREEZE_AT=n stops the game's pictures n seconds after the start, TMX_FREEZE_FOR=n lets them go on after n seconds, TMX_FREEZE_ANSWER=1 answers the question with yes
#include "game.h"
#include "gpu.h"
#include "rsx.h"
#include "rt.h"
#include "window.h"
#include "guard.h"
#include <windows.h>
#ifdef _WIN32
#include <dbghelp.h>
#endif
#include <filesystem>
#include <vector>
#include <algorithm>
namespace tmx::rt {
namespace fs = std::filesystem;
extern std::atomic<bool> tell_player, stopped_already; bool saves_running(); void report_threads(FILE* f); void report_spus(FILE* f);
static void (*flip_was)(u8* m); static double freeze_at, freeze_for;
static double number(const char* name, double otherwise) { const char* s = getenv(name); return s && *s ? atof(s) : otherwise; }
static fs::path wide_path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static fs::path beside(const char* variable, const char* name) { const char* s = getenv(variable); return s && *s ? wide_path(s) : wide_path(paths.user) / name; }
static std::string time_name() { SYSTEMTIME t; GetLocalTime(&t); char b[64]; snprintf(b, sizeof b, "%04u-%02u-%02u %02u.%02u.%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); return b; }
static void flip(u8* m) { if (freeze_at > 0 && seconds() > freeze_at) { const double since = seconds(); freeze_at = 0; log("TMX_FREEZE_AT: the pictures stop now"); while (!freeze_for || seconds() - since < freeze_for) Sleep(10); } if (flip_was) flip_was(m); }
static void memory_file(const fs::path& to) {                         // about 1 to 2 GB. Only when there is room for ten of them, and never on a player's PC (game.txt, [start]: TMX_FREEZE_MEMORY 0): it holds parts of the game
    if (const char* x = getenv("TMX_FREEZE_MEMORY"); x && *x == '0') return;
    // From outside: Windows stops all threads of the process meanwhile, and one of them may hold what the writing itself needs. The start program looks for this file (TMX_DUMP_REQUEST) once a second and does it; without one (tests) it is done here
    if (const char* ask = getenv("TMX_DUMP_REQUEST"); ask && *ask) { const fs::path p = wide_path(ask); if (FILE* f = _wfopen((p.wstring() + L"~").c_str(), L"wb")) { const auto t = to.u8string(); fprintf(f, "%lu\n%s\n", GetCurrentProcessId(), (const char*)t.c_str()); fclose(f); MoveFileExW((p.wstring() + L"~").c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING); log("the start program writes the memory into %s", (const char*)t.c_str()); } return; }
    std::error_code e; if (auto s = fs::space(to.parent_path(), e); e || s.available < 20ull << 30) { log("the memory is not written: less than 20 GB are free"); return; }
#ifdef _WIN32
    using Write = BOOL(WINAPI*)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION, PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION); HMODULE l = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); auto write = l ? (Write)(void*)GetProcAddress(l, "MiniDumpWriteDump") : nullptr; if (!write) return;
    HANDLE f = CreateFileW(to.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return; const bool ok = write(GetCurrentProcess(), GetCurrentProcessId(), f, (MINIDUMP_TYPE)(MiniDumpWithFullMemory | MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules), nullptr, nullptr, nullptr); const DWORD why = GetLastError(); CloseHandle(f);
    if (ok) log("the memory is in %s", to.string().c_str()); else { log("the memory could not be written: %08lX", why); DeleteFileW(to.c_str()); }
#endif
}
static fs::path report(double still) {
    std::error_code e; fs::path d = beside("TMX_REPORTS", "reports") / ("freeze " + time_name()); fs::create_directories(d, e);
    log("FROZEN: no new picture for %.0f seconds. The report is in %s", still, d.string().c_str());
    if (FILE* f = _wfopen((d / "threads.txt").c_str(), L"w")) { const auto& c = gpu::chip_stats; fprintf(f, "%s, program %s: no new picture for %.0f seconds, %.1f seconds after the start, %llu pictures\n", game_file().title.c_str(), program_now().name.c_str(), still, seconds(), c.frames); report_threads(f); report_spus(f); fclose(f); }
    return d;
}
static DWORD WINAPI question(void* over) {
    const char* a = getenv("TMX_FREEZE_ANSWER"); int r = a && atoi(a) ? IDYES : 0; if (!r && tell_player && gpu::window()) r = MessageBoxW(nullptr, L"The game has frozen. A report was saved.\n\nStart it again? \"Continue game\" in the main menu then goes on at the last checkpoint.\n\n\"No\" keeps waiting.", L"My Game", MB_YESNO | MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST);
    if (*(std::atomic<bool>*)over) { log("the freeze was over before the answer came"); return 0; } if (r == IDYES) { for (int i = 0; i < 40 && saves_running(); i++) Sleep(100); finish(FROZEN, "the game froze and shall start again"); } if (r) log("the player waits"); return 0;
}
// Counts its own rests and not the clock: a PC that slept has not frozen. A sign of life is a new picture, or that the game stands still where our menu holds it; an open menu alone is none, it runs on a thread of its own and opens over a frozen game too
static bool never(u32, u32, gpu::Cover&) { log("TMX_FREEZE_FIRST: the first picture never comes"); for (;;) Sleep(1000); }
static DWORD WINAPI watch(void*) {
    SetThreadDescription(GetCurrentThread(), L"guard"); const double limit = number("TMX_FREEZE_SECONDS", 20); static std::atomic<bool> over; u64 seen = ~0ull; double still = 0, longest = 5; bool told = false, asked = false, written = false;
    for (;; Sleep(250)) {
        if (stopped_already) return 0;                                // stop() has a report of its own, and its message waits for the player
        const u64 n = gpu::chip_stats.frames, life = n + gpu::game_held; if (life != seen) {
            if (told) { log("the pictures go on after %.1f seconds", still); over = true; } else if (still > longest) { longest = still; log("no new picture for %.1f seconds", still); } seen = life; still = 0; told = asked = false; continue; }
        still += 0.25; if (!n && !gpu::statistics.chains) { still = 0; continue; }      // before the window's first picture is begun: the start has reports of its own. From then on it counts too: a first picture that never comes is a black window for ever (issue 1, 29 December 2026)
        if (still >= limit && !told) { told = true; over = false; const fs::path d = report(still); if (!written) { written = true; memory_file(d / "memory.dmp"); } }
        if (still >= limit + 2 && !asked) { asked = true; CloseHandle(CreateThread(nullptr, 0, question, &over, 0, nullptr)); }
    }
}
// Stutter: a picture that takes much longer than the ones before it is caught while it happens. The log gets what every thread is doing at that moment, and afterwards how long it was. At most 400 lines in one start
std::string threads_now();                                            // threads.cpp
static DWORD WINAPI stutter(void*) {
    SetThreadDescription(GetCurrentThread(), L"stutter"); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST); const double least = number("TMX_STUTTER_MS", 34); u64 seen = 0, since = micros(), held = 0; double usual = 16; std::string what; bool caught = false; u32 told = 0;
    for (;; Sleep(3)) {
        if (stopped_already || told >= 400) return 0; const u64 n = gpu::chip_stats.frames, now = micros(), h = gpu::game_held; if (h != held) { held = h; since = now; caught = false; seen = n; continue; } const double ms = (now - since) / 1e3;
        if (n != seen) { if (caught) { told++; log("STUTTER %.0f ms (usual %.0f): %s", ms, usual, what.c_str()); caught = false; } else if (ms < 200) usual += (ms / (double)std::max<u64>(1, n - seen) - usual) * .02; seen = n; since = now; continue; }
        if (n && !caught && ms > std::max(least, usual * 2)) { caught = true; what = threads_now(); }
    }
}
static const char* const kSaves[] = { "dev_hdd0/game/BCES00001/USRDIR/quick.sav", "dev_hdd0/home/00000001/savedata/BCES00001_PROFILE", "dev_hdd1/cache/PROFILE.SAV" };
struct Part { fs::path name; u64 time = 0, bytes = 0; bool operator==(const Part&) const = default; }; using State = std::vector<Part>;
static State state(const fs::path& of) {                              // times and sizes; a copy keeps the times, so it is known again after a new start
    State s; std::error_code e; auto add = [&](const fs::path& p) { WIN32_FILE_ATTRIBUTE_DATA d; if (GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d) && !(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) s.push_back({ p.lexically_relative(of), (u64)d.ftLastWriteTime.dwHighDateTime << 32 | d.ftLastWriteTime.dwLowDateTime, (u64)d.nFileSizeHigh << 32 | d.nFileSizeLow }); };
    for (auto* k : kSaves) { const fs::path p = of / k; if (fs::is_directory(p, e)) { for (auto i = fs::directory_iterator(p, e); !e && i != fs::directory_iterator(); i.increment(e)) add(i->path()); } else add(p); } std::sort(s.begin(), s.end(), [](auto& a, auto& b) { return a.name < b.name; }); return s;
}
static bool copy_of(const fs::path& from, const fs::path& to) {          // never in the way of the game: it may write, replace or delete the file while it is read here (then the copy is thrown away, the state has changed)
    HANDLE f = CreateFileW(from.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; std::string all; char b[65536]; DWORD n; bool ok; while ((ok = ReadFile(f, b, sizeof b, &n, nullptr)) && n) all.append(b, n); FILETIME t{}; ok = ok && GetFileTime(f, nullptr, nullptr, &t); CloseHandle(f); if (!ok) return false;
    std::error_code e; fs::create_directories(to.parent_path(), e); f = CreateFileW(to.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; ok = WriteFile(f, all.data(), (DWORD)all.size(), &n, nullptr) && n == all.size() && SetFileTime(f, nullptr, nullptr, &t); CloseHandle(f); return ok;
}
static bool is_copy(const std::string& n) { return n.size() == 19 && n[4] == '-' && n[7] == '-' && n[13] == '.' && n[16] == '.'; }      // nothing else that lies there is touched
static void thin(const fs::path& to) {                                // the newest 60 all stay, before them one of every ten minutes, 3,000 at most (about 700 MB)
    std::error_code e; std::vector<fs::path> all; for (auto i = fs::directory_iterator(to, e); !e && i != fs::directory_iterator(); i.increment(e)) if (is_copy(i->path().filename().string())) all.push_back(i->path()); std::sort(all.begin(), all.end());
    std::string last; const size_t old = all.size() > 60 ? all.size() - 60 : 0; for (size_t i = 0; i < old; i++) { const std::string tens = all[i].filename().string().substr(0, 15); if (tens == last || i + 3000 < all.size()) fs::remove_all(all[i], e); last = tens; }
}
static DWORD WINAPI keep(void*) {
    SetThreadDescription(GetCurrentThread(), L"older saves"); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE); const fs::path to = beside("TMX_OLDER_SAVES", "older saves"), u = wide_path(paths.user); State kept, last = state(u);
    { std::error_code e; fs::path newest; for (auto i = fs::directory_iterator(to, e); !e && i != fs::directory_iterator(); i.increment(e)) if (is_copy(i->path().filename().string())) newest = std::max(newest, i->path()); if (!newest.empty()) kept = state(newest); }      // from the last start, or from the game's other program
    for (;; Sleep(2000)) {
        State s = state(u); if (s.empty() || s == kept) { last = s; continue; } if (!(s == last) || saves_running()) { last = s; continue; }      // it is being written: later
        std::error_code e; const fs::path d = to / time_name(), part = to / "~new"; fs::remove_all(part, e); bool ok = true; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL); for (auto& x : s) ok = ok && !saves_running() && copy_of(u / x.name, part / x.name); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE);      // quickly: while a file is open here the game cannot rename the folder of its profile
        if (!ok || !(state(u) == s)) { fs::remove_all(part, e); last = {}; continue; } fs::rename(part, d, e); if (e) { log("the saves could not be copied: %s", e.message().c_str()); fs::remove_all(part, e); Sleep(60000); continue; } kept = s; thin(to); log("a copy of the saves is in %s", d.string().c_str());
    }
}
static void (*start_was)();
static void start() { if (start_was) start_was(); freeze_at = number("TMX_FREEZE_AT", 0); freeze_for = number("TMX_FREEZE_FOR", 0); if (freeze_at) { flip_was = game.flip; game.flip = flip; } if (number("TMX_FREEZE_FIRST", 0)) gpu::window_hooks.cover = never; if (number("TMX_GUARD", 1)) for (auto f : { watch, keep, stutter }) CloseHandle(CreateThread(nullptr, 0, f, nullptr, 0, nullptr)); }
[[maybe_unused]] static const bool on = [] { start_was = game.start; game.start = start; return true; }();
}
