// No screen saver and no dark screen while somebody plays: a controller is no keyboard and no mouse for a desktop, so it takes the player for gone (reported with one of our games, 1 January 2027). Windows does this by SetThreadExecutionState, so here too.
// Three ways, each where it is there; what is missing is passed over in silence:
//   org.freedesktop.ScreenSaver (KDE, Xfce and others) and org.gnome.SessionManager (GNOME, Cinnamon, MATE) on the desktop's own message bus. The wish belongs to our connection: the desktop takes it back by itself when that ends, so also when the game crashes or is killed
//   the X server's own timer, set back every half minute: for a plain X desktop without any of them. Nothing to give back
// Only while our window is in front. Who looks at something else has their screen saver
#include <windows.h>
#include <dlfcn.h>
#include <pthread.h>
#include <atomic>
#include <cstdint>
#include <unistd.h>
struct xcb_connection_t; xcb_connection_t* tmx_window_connection();
namespace {
// The few calls of libdbus-1 that this takes, looked up when the game runs: a device without it has no bus either
struct Error { const char *name, *message; unsigned bits; void* pad; }; struct Bus; struct Message;
constexpr int SESSION = 0, TEXT = 's', NUMBER = 'u', END = 0;
struct Calls {
    Bus* (*get)(int, Error*); void (*stay)(Bus*, unsigned); void (*close)(Bus*); void (*unref)(Bus*); unsigned (*there)(Bus*); void (*init)(Error*); void (*free)(Error*);
    Message* (*call)(const char*, const char*, const char*, const char*); unsigned (*append)(Message*, int, ...); void (*no_start)(Message*, unsigned); Message* (*ask)(Bus*, Message*, int, Error*); unsigned (*read)(Message*, Error*, int, ...); void (*drop)(Message*);
    bool ok = false;
    Calls() {
        void* d = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL); if (!d) return; ok = true; auto f = [&](auto& to, const char* name) { to = (std::remove_reference_t<decltype(to)>)dlsym(d, name); ok &= to != nullptr; };
        f(get, "dbus_bus_get_private"); f(stay, "dbus_connection_set_exit_on_disconnect"); f(close, "dbus_connection_close"); f(unref, "dbus_connection_unref"); f(there, "dbus_connection_get_is_connected"); f(init, "dbus_error_init"); f(free, "dbus_error_free");
        f(call, "dbus_message_new_method_call"); f(append, "dbus_message_append_args"); f(no_start, "dbus_message_set_auto_start"); f(ask, "dbus_connection_send_with_reply_and_block"); f(read, "dbus_message_get_args"); f(drop, "dbus_message_unref");
    }
};
struct Desktop { const char *name, *path, *face; bool gnome; } const kDesktops[] = { { "org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver", "org.freedesktop.ScreenSaver", false }, { "org.gnome.SessionManager", "/org/gnome/SessionManager", "org.gnome.SessionManager", true } };
bool ask(Calls& c, Bus* b, const Desktop& d) {                       // true: the desktop has written the wish down
    Message* m = c.call(d.name, d.path, d.face, "Inhibit"); if (!m) return false; c.no_start(m, 0); const char *who = "game", *why = "A game is being played"; uint32_t window = 0, idle = 8, cookie = 0; bool ok = d.gnome ? c.append(m, TEXT, &who, NUMBER, &window, TEXT, &why, NUMBER, &idle, END) : c.append(m, TEXT, &who, TEXT, &why, END);
    Error e; c.init(&e); Message* r = ok ? c.ask(b, m, 2000, &e) : nullptr; c.drop(m); ok = r && c.read(r, &e, NUMBER, &cookie, END); if (r) c.drop(r); c.free(&e); return ok;
}
std::atomic<bool> wanted; std::atomic<unsigned> every{ 1 };
void* run(void*) {
    pthread_setname_np(pthread_self(), "awake"); static Calls c; Bus* b = nullptr; auto timer = (int (*)(xcb_connection_t*, uint8_t))nullptr; auto flush = (int (*)(xcb_connection_t*))nullptr; if (void* d = dlopen("libxcb.so.1", RTLD_NOW | RTLD_LOCAL)) { timer = (decltype(timer))dlsym(d, "xcb_force_screen_saver"); flush = (decltype(flush))dlsym(d, "xcb_flush"); }
    auto leave = [&] { if (b) { c.close(b); c.unref(b); b = nullptr; } }; unsigned since = 30, away = 0, tries = 0;
    for (;; sleep(every)) {
        const bool front = wanted && GetForegroundWindow(); away = front ? 0 : away + 1; if (!front) { if (away > 2) leave(); since = 30; tries = 0; continue; }      // a moment without a window in front is no leaving
        if (b && !c.there(b)) leave();                                // the desktop has begun anew
        if (!b && c.ok && tries < 5 && since >= 30) { tries++; Error e; c.init(&e); b = c.get(SESSION, &e); c.free(&e); if (b) { c.stay(b, 0); bool any = false; for (auto& d : kDesktops) any |= ask(c, b, d); if (!any) leave(); } }
        if (++since > 30) { since = 1; if (auto* x = tmx_window_connection(); x && timer && flush) timer(x, 0), flush(x); }
    }
    return nullptr;
}
}
DWORD SetThreadExecutionState(DWORD wish) {
    static std::atomic<DWORD> state{ ES_CONTINUOUS }; const DWORD was = wish & ES_CONTINUOUS ? state.exchange(wish) : state.load(); if (!(wish & ES_CONTINUOUS)) return was; wanted = wish & ES_DISPLAY_REQUIRED;
    static const bool begun = [] { pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 18); const bool ok = !pthread_create(&t, &a, run, nullptr); pthread_attr_destroy(&a); if (ok) pthread_detach(t); return ok; }(); (void)begun; return was;
}
