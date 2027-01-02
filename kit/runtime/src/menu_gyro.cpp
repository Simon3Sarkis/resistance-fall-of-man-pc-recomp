#include "menu_gyro.h"
#include "input.h"
#include "menu_book.h"
#include "menu_texts.h"
#include "../../launcher/src/pc_settings.h"
namespace tmx::rt::menus {
using std::string;
static More page() {
    More m; m.title = "GYRO CALIBRATION"; const int s = input::gyro_rest_state(); const char* t = s < 0 ? "No controller with motion sensors is connected." : s == 1 ? "Do not touch the controller ..." : s == 2 ? "Done. The controller is calibrated." : s == 3 ? "The controller was moved. Lay it down and try again." : "Lay the controller on a table, choose START and let go of it for some seconds.";
    if (s >= 0 && s != 1) m.lines.push_back({ "gyro!", s ? "ONCE MORE" : "START", "", false, tr(t) }); m.lines.push_back({ "<", "GO BACK", "", false, tr(t) }); return m;
}
void gyro_into(Outside& o) {
    auto after = o.more_after; o.more_after = [after](const string& key) { auto v = after ? after(key) : std::vector<MoreLine>{}; if (key == "gyro_rest" && pc::value("gyro") != "off") v.push_back({ "gyro:", "CALIBRATE NOW", "", false, tr("Measures what the sensors say while the controller lies still. The view does not creep then.") }); return v; };
    auto more = o.more; o.more = [more](const string& id, bool match) { return id == "gyro:" ? page() : more ? more(id, match) : More{}; };
    auto ok = o.more_ok; o.more_ok = [ok](const string& id) { if (id == "gyro:") return id; if (id == "gyro!") { input::gyro_rest_now(); return string(); } return ok ? ok(id) : string(); };
    auto news = o.more_news; o.more_news = [news] { return (news ? news() : 0) * 8 + (unsigned)(input::gyro_rest_state() + 1); };
}
}
