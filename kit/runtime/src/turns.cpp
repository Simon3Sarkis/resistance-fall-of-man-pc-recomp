// A thread that listens to the turns of the screen on which the window lies: some in a row, then it sleeps. Why: turns.h. Only with TMX_TURNS=1 ([picture] screen_clock): measured under load on 1 January 2027 it was not better than the old way, so it is off until it is. Linux: nothing tells us the turns, all is as without.
#include "rt.h"
#include "game.h"
#include "turns.h"
#include <atomic>
#include <mutex>
#include <thread>
namespace tmx::rt {
static std::atomic<bool> wanted{ false }; static std::atomic<void*> window{ nullptr }; static std::mutex lock; static Turns known; static std::atomic<double> waited{ 0 };
static bool allowed() { static const bool on = [] { const char* e = getenv("TMX_TURNS"); return e && atoi(e); }(); return on; }
bool turns_asked() { return wanted && allowed(); }
Turns turns_now() { if (!turns_asked()) return {}; std::lock_guard l(lock); return known; }
void turn_held(double s) { waited = s; } double turn_was_held() { return waited; }
static double clock_now() { static const double f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return (double)x.QuadPart; }(); LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart / f; }      // that of micros(), as long as nobody slows that down
static void tell(const Turns& t) { std::lock_guard l(lock); if ((t.step > 0) != (known.step > 0)) { if (t.step > 0) log("graphics: the pictures go by the screen's own clock, %.3f turns a second", 1 / t.step); else log("graphics: the screen's clock is not known any more; the pictures go as the window takes them"); } known = t; }
#ifdef _WIN32
static void listen() {
    struct Open { WCHAR name[32]; UINT adapter; LUID id; UINT source; }; struct Wait { UINT adapter, device, source; }; struct Close { UINT adapter; }; HMODULE g = GetModuleHandleW(L"gdi32.dll"); auto open = (LONG(WINAPI*)(Open*))(void*)GetProcAddress(g, "D3DKMTOpenAdapterFromGdiDisplayName"); auto turn = (LONG(WINAPI*)(const Wait*))(void*)GetProcAddress(g, "D3DKMTWaitForVerticalBlankEvent"); auto close = (LONG(WINAPI*)(const Close*))(void*)GetProcAddress(g, "D3DKMTCloseAdapter");
    if (!open || !turn || !close) return; SetThreadDescription(GetCurrentThread(), L"listens to the screen"); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); TurnClock clock; std::wstring screen;
    for (;; Sleep(clock.agreed > 6 && !clock.wrong ? 900 : 150)) {
        if (!turns_asked()) { clock.forget(); tell({}); Sleep(200); continue; }
        MONITORINFOEXW i{}; i.cbSize = sizeof i; DEVMODEW m{}; m.dmSize = sizeof m; if (!GetMonitorInfoW(MonitorFromWindow((HWND)window.load(), MONITOR_DEFAULTTOPRIMARY), &i) || !EnumDisplaySettingsW(i.szDevice, ENUM_CURRENT_SETTINGS, &m) || m.dmDisplayFrequency < 30) { clock.forget(); tell({}); continue; }
        if (screen != i.szDevice) { screen = i.szDevice; clock.forget(); tell({}); } Open o{}; wcscpy_s(o.name, i.szDevice); if (open(&o)) { clock.forget(); tell({}); Sleep(2000); continue; }
        const Wait w{ o.adapter, 0, o.source }; std::vector<double> t; const int n = clock.agreed ? 12 : 40; bool ok = !turn(&w); for (int k = 0; k < n && ok; k++) { ok = !turn(&w); t.push_back(clock_now()); } const Close c{ o.adapter }; close(&c);
        if (ok) clock.learn(t, 1. / m.dmDisplayFrequency); else clock.forget(); if (static const bool say = getenv("TMX_TURNS_SAY") != nullptr; say) { double least = 1, most = 0; for (size_t k = 1; k < t.size(); k++) least = std::min(least, t[k] - t[k - 1]), most = std::max(most, t[k] - t[k - 1]); log("turns: %zu counted, %.2f to %.2f ms; agreed %u, wrong %u, %.4f a second", t.size(), least * 1e3, most * 1e3, clock.agreed, clock.wrong, clock.now.step > 0 ? 1 / clock.now.step : 0.); } tell(clock.good() ? clock.now : Turns{});
    }
}
void turns_wanted(bool on, void* w) { window = w; if (on == wanted) return; wanted = on; static bool begun = false; if (on && allowed() && !begun) { begun = true; std::thread(listen).detach(); } }
#else
void turns_wanted(bool on, void* w) { window = w; wanted = on; }
#endif
}
