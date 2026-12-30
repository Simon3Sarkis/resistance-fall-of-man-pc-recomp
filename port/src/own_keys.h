#pragma once
// in namespace tmx::rt, after input.h; also for launcher/tests
// The keys, by the names of the game's own page of controls
static const input::OwnKey kKeys[input::INPUTS] = {
    { "Journal", { 'J' } }, { "Voice chat", {} }, { "Zoom", { VK_RBUTTON } }, { "Pause", { VK_ESCAPE } }, { "Next grenade", { 'X' } }, { "Spotlight", { 'T' } }, { "Previous grenade", { 'Z' } }, { "Find partner", { 'B' } },
    { "Crouch", { VK_LCONTROL, 'C' } }, { "Choose a weapon", { 'Q', input::WHEEL_UP, input::WHEEL_DOWN } }, { "Second fire", { VK_MBUTTON, 'F' } }, { "Fire", { VK_LBUTTON } }, { "Use / strike", { 'E', 'V' } }, { "Throw a grenade", { 'G' } }, { "Jump", { VK_SPACE } }, { "Reload", { 'R' } },
    { "Left", { 'A' } }, { "Right", { 'D' } }, { "Forward", { 'W' } }, { "Back", { 'S' } }, { "Look left", { VK_LEFT } }, { "Look right", { VK_RIGHT } }, { "Look up", { VK_UP } }, { "Look down", { VK_DOWN } } };
