#include "checkpoints.h"
#include "menu_book.h"
#include "menu_texts.h"
#include "rt.h"
#include <algorithm>
#include <ctime>
#include <fstream>
#include <map>
#include <mutex>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#include <windows.h>
#endif
namespace tmx::rt::checkpoints {
using std::string; namespace fs = std::filesystem; namespace {
struct Held { Spot spot; int worth = 0; }; enum { WELL, AS_IT_WAS, TORN }; const char kSeveral[] = "several players.txt";
Game game; bool ready; int failed; std::mutex lock; std::map<string, Held> known;   // a copy never changes, so each is read once
bool is_copy(const string& n) { static const string like = "0000-00-00 00.00.00"; if (n.size() != like.size()) return false; for (size_t i = 0; i < n.size(); i++) if (like[i] == '0' ? n[i] < '0' || n[i] > '9' : n[i] != like[i]) return false; return true; }
string day(const string& f) { return f.substr(0, 10); } string hour(const string& f) { return f.substr(11, 2) + ":" + f.substr(14, 2); }
string clock_name() { std::tm m{}; const __time64_t x = _time64(nullptr); char b[32]; return _localtime64_s(&m, &x) || !strftime(b, sizeof b, "%Y-%m-%d %H.%M.%S", &m) ? "" : b; }
fs::path wish() { return game.user / "load_checkpoint.txt"; } fs::path begun() { return game.user / "load_checkpoint.now"; }      // the second one: as long as the files are being written
bool bytes(const fs::path& p, string& to) { std::ifstream f(p, std::ios::binary); if (!f) return false; to.assign(std::istreambuf_iterator<char>(f), {}); return !f.bad(); }
bool put(const fs::path& p, const string& what) {                     // it lies on the drive when this comes back, not only in the system's memory: a power cut must not leave an empty file under the right name
    std::error_code e; fs::create_directories(p.parent_path(), e);
#ifdef _WIN32
    FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false; bool ok = fwrite(what.data(), 1, what.size(), f) == what.size() && !fflush(f) && !_commit(_fileno(f));
#else
    FILE* f = fopen(p.c_str(), "wb"); if (!f) return false; bool ok = fwrite(what.data(), 1, what.size(), f) == what.size() && !fflush(f) && !fsync(fileno(f));
#endif
    ok = !fclose(f) && ok; if (!ok) fs::remove(p, e); return ok;
}
bool write(const fs::path& p, const string& what) { fs::path t = p; t += "~"; if (!put(t, what)) return false; std::error_code e; fs::rename(t, p, e); if (e) { std::error_code x; fs::remove(t, x); } return !e; }      // whole or not at all
std::vector<string> copies() { std::vector<string> v; std::error_code e; for (auto i = fs::directory_iterator(game.older, e); !e && i != fs::directory_iterator(); i.increment(e)) if (string n = i->path().filename().string(); is_copy(n)) v.push_back(n); std::sort(v.rbegin(), v.rend()); return v; }
bool same(const fs::path& a, const fs::path& b) { for (auto& f : game.files) { string x, y; const bool p = bytes(a / f, x), q = bytes(b / f, y); if (p != q || x != y) return false; } return true; }
Spot spot_of(const string& folder) { std::error_code e; if (fs::exists(game.older / folder / kSeveral, e)) return {}; for (auto& f : game.files) if (!fs::is_regular_file(game.older / folder / f, e)) return {}; return game.read(game.older / folder); }      // half a copy is none
const char* fetch(const string& folder, std::vector<string>& now, std::vector<char>& was, std::vector<string>& then) {      // both sides, and made to fit. null: all is well
    now.assign(game.files.size(), {}); then = now; was.assign(game.files.size(), 0); if (!is_copy(folder) || !spot_of(folder).there()) return "there is no such copy"; for (size_t i = 0; i < game.files.size(); i++) { was[i] = bytes(game.user / game.files[i], now[i]); if (!bytes(game.older / folder / game.files[i], then[i])) return "the copy cannot be read"; }
    return game.fit && !game.fit(now, then) ? "the copy does not fit the profile of today" : nullptr;
}
bool keep_now(const std::vector<string>& now, const std::vector<char>& was) {      // what lies there now becomes a copy too, under its name only when it is whole
    if (std::none_of(was.begin(), was.end(), [](char x) { return x; })) return true; for (auto& c : copies()) if (same(game.user, game.older / c)) return true; std::error_code e; const fs::path part = game.older / "~now"; fs::remove_all(part, e);
    for (size_t i = 0; i < now.size(); i++) if (was[i] && !put(part / game.files[i], now[i])) { fs::remove_all(part, e); return false; } if (game.several && game.several() && !put(part / kSeveral, "written while several played\n")) return false; string n = clock_name(); while (fs::exists(game.older / n, e)) n.back() = n.back() == '9' ? '0' : n.back() + 1; fs::rename(part, game.older / n, e); return !e;
}
bool carry_out() {
    failed = WELL; std::error_code e; string w; const bool again = bytes(begun(), w); if (!again && !bytes(wish(), w)) return false; fs::remove(wish(), e); if (e) { log("checkpoints: the wish cannot be taken away, so nothing is done: %s", e.message().c_str()); return false; }      // first: it must never come again at every start. What was begun stays noted until it is whole, or cannot become whole
    const auto no_more = [&](int how) { fs::remove(begun(), e); failed = how; return false; };
    while (!w.empty() && (unsigned char)w.back() <= ' ') w.pop_back(); std::vector<string> now, then; std::vector<char> was; if (const char* no = fetch(w, now, was, then)) { log("checkpoints: %s, nothing is done", no); return no_more(again ? TORN : AS_IT_WAS); }
    if (again) log("checkpoints: the program ended while %s was put back, so it is done once more", w.c_str()); else if (!keep_now(now, was)) { log("checkpoints: what is there now could not be kept, nothing is done"); return no_more(AS_IT_WAS); }
    if (!again && !write(begun(), w + "\n")) { log("checkpoints: nothing can be written there, nothing is done"); return no_more(AS_IT_WAS); }      // power gone between two files: the next start does it again, so the files always belong together
    for (size_t i = 0; i < then.size(); i++) if (!write(game.user / game.files[i], then[i])) { log("checkpoints: %s could not be written, the one before comes back", game.files[i].c_str()); for (size_t k = 0; k <= i; k++) if (was[k]) write(game.user / game.files[k], now[k]); else if (k < i) fs::remove(game.user / game.files[k], e); return no_more(again ? TORN : AS_IT_WAS); }
    fs::remove(begun(), e); const Spot s = game.read(game.user); log("checkpoints: level %d, checkpoint %d of %s is there again", s.level, s.number, w.c_str()); return true;
}
string title(const Spot& s) { return game.name(s.level); }
menus::More list() {
    menus::More p; p.title = "CHECKPOINTS"; if (game.rests && game.rests()) { p.lines.push_back({ "<", "GO BACK", "", false, menus::tr("Not while EXTRAS is on: it has a saved game of its own.") }); return p; }
    if (failed) p.lines.push_back({ "<", "GO BACK", "", false, menus::tr(failed == TORN ? "The checkpoint you chose could not be loaded. Please choose one of this list again." : "The checkpoint you chose could not be loaded. Your saved game is as it was.") }); const Spot here = game.read(game.user); for (auto& x : all()) p.lines.push_back({ "cp:" + x.folder, title(x.spot), "#" + std::to_string(x.spot.number + 1) + "  " + day(x.folder) + " " + hour(x.folder), false,
        (x.spot == here ? menus::filled(menus::tr("This is where \"%1\" goes on now."), menus::tr(game.go_on)) + "  " : string()) + menus::filled(menus::tr("%1, checkpoint %2."), title(x.spot), std::to_string(x.spot.number + 1)) + "  " + menus::filled(menus::tr("Reached on %1 at %2."), day(x.folder), hour(x.folder)), x.spot == here });
    if (p.lines.empty()) p.lines.push_back({ "<", "GO BACK", "", false, menus::tr("There is none yet. Each checkpoint you reach is kept here.") }); return p;
}
menus::More question(const string& folder, bool playing) {
    menus::More p; p.title = "LOAD THIS CHECKPOINT?"; const Spot s = game.read(game.older / folder); { std::vector<string> now, then; std::vector<char> was; if (fetch(folder, now, was, then)) { p.lines = { { "<", "GO BACK", "", false, menus::tr("This one cannot be loaded: it does not go together with your saved game of now.") } }; return p; } } p.asks = true; const string t = menus::filled(menus::tr("%1, checkpoint %2."), title(s), std::to_string(s.number + 1)) + "  " + menus::filled(menus::tr("The game starts again; choose \"%1\" in the main menu then."), menus::tr(game.go_on)) + "  " + menus::tr(playing ? "What you did since the last checkpoint is lost. Your saved game of now is kept in this list." : "Your saved game of now is kept in this list.");
    p.lines = { { "cp!" + folder, "YES", "", false, t }, { "<", "NO", "", false, t } }; p.focus = 1; return p;
}
}
bool set(Game g) { { std::lock_guard l(lock); game = std::move(g); ready = true; known.clear(); } return carry_out(); }
void of_several(const fs::path& copy) { if (!put(copy / kSeveral, "written while several played\n")) log("checkpoints: %s could not be marked", copy.filename().string().c_str()); std::lock_guard l(lock); known.erase(copy.filename().string()); }
std::vector<Entry> all() {
    std::vector<Entry> v; std::lock_guard l(lock); if (!ready) return v; std::map<Spot, std::pair<int, string>> best; for (auto& c : copies()) { auto i = known.find(c); if (i == known.end()) { Held h{ spot_of(c) }; if (h.spot.there() && game.worth) h.worth = game.worth(game.older / c); i = known.emplace(c, h).first; } if (const Held& h = i->second; h.spot.there()) if (auto b = best.try_emplace(h.spot, h.worth, c).first; h.worth > b->second.first) b->second = { h.worth, c }; }      // the newest come first
    for (auto& [spot, x] : best) v.push_back({ x.second, spot }); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.folder > b.folder; }); return v;
}
std::set<string> newest() { std::set<string> s; for (auto& x : all()) s.insert(x.folder); return s; }
bool choose(const string& folder) { return ready && is_copy(folder) && !(game.rests && game.rests()) && spot_of(folder).there() && write(wish(), folder + "\n"); }
void into(menus::Outside& o) {
    auto top = o.more_on_top; o.more_on_top = [top] { auto v = top ? top() : std::vector<menus::MoreLine>(); if (ready) v.push_back({ "saves", "CHECKPOINTS", "", false, menus::tr("The checkpoints you have reached. You can go back to them.") }); return v; };
    auto more = o.more; o.more = [more](const string& id, bool playing) { if (id == "cp-") { menus::More p; p.title = "CHECKPOINTS"; p.lines.push_back({ "<", "GO BACK", "", false, menus::tr("That did not work, and nothing was changed. Is there room on the drive?") }); return p; } return id == "saves" ? list() : id.starts_with("cp?") ? question(id.substr(3), playing) : more ? more(id, playing) : menus::More{}; };
    auto ok = o.more_ok; o.more_ok = [ok](const string& id) { if (id == "saves") return id; if (id.starts_with("cp:")) return "cp?" + id.substr(3); if (id.starts_with("cp!")) return string(choose(id.substr(3)) ? "=" : "cp-"); return ok ? ok(id) : string(); };
}
}
