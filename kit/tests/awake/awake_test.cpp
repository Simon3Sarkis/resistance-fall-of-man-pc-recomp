// awake.cpp against a desktop that is made up here, on a message bus of its own (tests/awake/run.sh, Linux): the wish is written down while our window is in front, taken back when it is not, at the end, and when the game is killed
#include <windows.h>
#include <dbus/dbus.h>
#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#undef printf
struct xcb_connection_t; xcb_connection_t* tmx_window_connection() { return nullptr; }
static std::atomic<int>* in_front; HWND GetForegroundWindow() { return in_front->load() ? (HWND)1 : nullptr; }
static int checks, wrong; 
#define CHECK(x) do { checks++; if (!(x)) { wrong++; printf("WRONG %d: %s\n", __LINE__, #x); } } while (0)
int main() {
    in_front = (std::atomic<int>*)mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); *in_front = 1;
    auto game = [] { const pid_t p = fork(); if (!p) { SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED); sleep(60); _exit(0); } return p; };
    pid_t p = game();                                                  // first of all the game, before this process has a bus: fork and libdbus do not go together
    DBusConnection* b = dbus_bus_get_private(DBUS_BUS_SESSION, nullptr); if (!b) { printf("no bus\n"); return 2; } CHECK(dbus_bus_request_name(b, "org.freedesktop.ScreenSaver", 0, nullptr) == DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER); CHECK(dbus_bus_request_name(b, "org.gnome.SessionManager", 0, nullptr) == DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER); dbus_bus_add_match(b, "type='signal',member='NameOwnerChanged'", nullptr);
    std::map<std::string, int> held; int asked = 0; std::string why, flags;
    auto hear = [&](double seconds) { for (int i = 0; i < seconds * 20; i++) { dbus_connection_read_write(b, 50); while (DBusMessage* m = dbus_connection_pop_message(b)) {
        if (dbus_message_is_method_call(m, "org.freedesktop.ScreenSaver", "Inhibit") || dbus_message_is_method_call(m, "org.gnome.SessionManager", "Inhibit")) { const char *a = "", *w = ""; dbus_uint32_t x = 0, f = 0, cookie = 7; if (strstr(dbus_message_get_interface(m), "gnome")) { dbus_message_get_args(m, nullptr, 's', &a, 'u', &x, 's', &w, 'u', &f, 0); flags = std::to_string(f); } else dbus_message_get_args(m, nullptr, 's', &a, 's', &w, 0); why = w; asked++; held[dbus_message_get_sender(m)]++; DBusMessage* r = dbus_message_new_method_return(m); dbus_message_append_args(r, 'u', &cookie, 0); dbus_connection_send(b, r, nullptr); dbus_connection_flush(b); dbus_message_unref(r); }
        if (dbus_message_is_signal(m, "org.freedesktop.DBus", "NameOwnerChanged")) { const char *n = "", *o = "", *q = ""; dbus_message_get_args(m, nullptr, 's', &n, 's', &o, 's', &q, 0); if (!*q) held.erase(n); } dbus_message_unref(m); } } };
    // the names are there only now, so the first question may have come too early: the game asks again after half a minute
    hear(34); CHECK(asked == 2); CHECK(held.size() == 1); CHECK(why == "A game is being played"); CHECK(flags == "8"); hear(3); CHECK(asked == 2);
    *in_front = 0; hear(1.2); *in_front = 1; hear(2); CHECK(held.size() == 1 && asked == 2);      // a short moment
    *in_front = 0; hear(6); CHECK(held.empty()); *in_front = 1; hear(3); CHECK(held.size() == 1 && asked == 4);
    kill(p, SIGKILL); waitpid(p, nullptr, 0); hear(1); CHECK(held.empty());      // a crash
    printf("%d checks, %d wrong\n", checks, wrong); return wrong != 0;
}
