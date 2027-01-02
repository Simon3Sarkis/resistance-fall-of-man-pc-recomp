// The rows of a game whose view can be aimed by turning the controller (runtime/src/input_gyro.h; the game calls input::gyro_for). For its options.cpp: gyro_rows(o, "stickedge") puts them behind that row, and its table of numbers takes GYRO_NUMBERS.
#pragma once
#include "options.h"
#include <algorithm>
#define GYRO_NUMBERS { "gyro_speed", 0, 20 }, { "gyro_up", 0, 200 }, { "gyro_steady", 0, 5 }, { "gyro_smooth", 0, 200 }
namespace tmx::ui {
inline void gyro_rows(std::vector<Option>& o, std::string_view behind) {
    std::vector<Value> speeds, ups; for (const char* v : { "0.5", "1", "1.5", "2", "2.5", "3", "3.5", "4", "5", "6", "8", "10" }) speeds.push_back({ v, v, "1: the view turns as far as the controller. 2: twice as far." }); for (int i = 25; i <= 150; i += 25) ups.push_back({ std::to_string(i) + "%", std::to_string(i), "" });
    const char *const way = "Which way the view goes when you turn the controller.", *const turn = "How you turn the controller to look left and right.";
    const std::vector<Option> rows{
        { "gyro", "Controls", "Gyro aiming", "Aims by turning the controller. For those with motion sensors: DualSense, DualShock 4, Switch Pro, 8BitDo and others.", "controls", "gyro", "off", true, true, { { "Off", "off", "Only the right stick turns the view." }, { "Only while aiming", "aiming", "Turning the controller moves the view only while you aim." }, { "While a button is held", "button", "The button for it is chosen on the page Buttons." }, { "Walking and aiming", "always", "Turning the controller always moves the view. The gyro button holds the view still, if you have chosen one on the page Buttons." } } },
        { "gyro_speed", "Controls", "Gyro sensitivity", "How far the view turns with the controller.", "controls", "gyro_speed", "2.5", true, true, speeds },
        { "gyro_up", "Controls", "Gyro up and down", "Part of the gyro sensitivity.", "controls", "gyro_up", "100", true, true, ups },
        { "gyro_invert", "Controls", "Gyro reversed", way, "controls", "gyro_invert", "none", true, true, { { "No", "none", way }, { "Sideways", "sideways", way }, { "Up and down", "up and down", way }, { "Both", "both", way } } },
        { "gyro_space", "Controls", "Gyro turning", turn, "controls", "gyro_space", "player", true, true, { { "Turn or tilt", "player", "However you hold the controller." }, { "Turn, level with the room", "world", "Only turning it around the line to the ground counts." }, { "Turn only", "yaw", "Turned like a plate on a table." }, { "Tilt only", "roll", "Tilted like a steering wheel." } } },
        { "gyro_steady", "Controls", "Gyro steady hand", "Makes the trembling of the hands smaller. Nothing is delayed.", "controls", "gyro_steady", "0.3", true, true, { { "Off", "0", "" }, { "A little", "0.3", "" }, { "Medium", "1", "" }, { "Strong", "2", "" } } },
        { "gyro_smooth", "Controls", "Gyro smoothing", "Makes small, slow movements softer and a little later. A quick turn is not delayed.", "controls", "gyro_smooth", "0", true, true, { { "Off", "0", "" }, { "A little", "30", "" }, { "Medium", "60", "" }, { "Strong", "120", "" } } },
        { "gyro_rest", "Controls", "Gyro calibration", "So that the view does not creep while the controller lies still.", "controls", "gyro_rest", "auto", true, true, { { "By itself", "auto", "Whenever the controller lies still for a moment." }, { "By hand", "hand", "Only when you start it yourself, in the game." } } } };
    auto i = std::find_if(o.begin(), o.end(), [&](const Option& x) { return x.key == behind; }); o.insert(i == o.end() ? i : i + 1, rows.begin(), rows.end());
    i = std::find_if(o.rbegin(), o.rend(), [](const Option& x) { return x.page == "Buttons"; }).base(); o.insert(i, Option{ "pad_gyro", "Buttons", "Gyro button", "For gyro aiming: turns it on while held, or holds the view still.", "buttons", "gyro", "none", true, true, {}, true });
}
}
