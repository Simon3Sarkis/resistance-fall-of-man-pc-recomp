// Every checkpoint that the player has reached, as an entry of its own in PC SETTINGS, and the way back to any of them. For a game with one saved checkpoint that is written over again and again, whose guard keeps copies of the saves
// ("older saves/2027-01-01 14.20.05/" with the same paths below it as the player's folder). Nothing of the game is changed: the chosen copy is put in the place of the saved checkpoint before the game opens it, so it needs a restart. What lies there is kept first.
#pragma once
#include <filesystem>
#include <functional>
#include <set>
#include <string>
#include <vector>
namespace tmx::rt { namespace menus { struct Outside; }
namespace checkpoints {
struct Spot { int level = -1, number = -1; auto operator<=>(const Spot&) const = default; bool there() const { return level >= 0 && number >= 0; } };      // number: from 0, as the game counts; the player sees one more
struct Game {
    std::filesystem::path user, older;                                // the player's folder; where the copies lie
    std::vector<std::string> files;                                   // what belongs to a checkpoint, below the player's folder. Only these are put back
    std::function<Spot(const std::filesystem::path& root)> read;      // which one the files below this folder hold
    std::function<std::string(int level)> name;                       // "York, part 2", as it is shown
    std::string go_on = "Continue";                                   // the line of the game's own menu that goes on at the checkpoint, in English
    std::function<bool(const std::vector<std::string>& now, std::vector<std::string>& then)> fit;      // the bytes of the files as they are and as they are in the copy, in the order of files: here the copy is made to fit today's profile, so that what was unlocked since stays. false: these do not go together, nothing is done. Empty: the copy as it is
    std::function<int(const std::filesystem::path& root)> worth;      // of several copies of one checkpoint the one worth most is taken, the newest of these. For a game that writes the same place once more with less in it, when it goes on there. Empty: the newest
    std::function<bool()> several;                                    // true: what lies in the player's folder at the start was written while several played, so the copy made of it is no checkpoint of this player
    std::function<bool()> rests;                                      // true: this start plays with other saved games (EXTRAS), so the list says that and does nothing
};
struct Entry { std::string folder; Spot spot; };
bool set(Game g);                                                     // at the start, before the game opens a file: also carries out what the player chose before the restart. true: a checkpoint was put back just now
void of_several(const std::filesystem::path& copy);                   // this copy is no checkpoint of one player alone: it stays, but is never in the list and holds no place there
std::vector<Entry> all();                                             // the best copy of each checkpoint, the newest first
std::set<std::string> newest();                                       // the names of their folders: whoever clears old copies leaves these
bool choose(const std::string& folder);                               // put this one back at the next start
void into(menus::Outside& o);                                         // the line CHECKPOINTS and its pages. Behind everything that sets more_on_top
}
}
