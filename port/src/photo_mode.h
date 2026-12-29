// The photo mode and this game (photo_game.cpp)
#pragma once
#include "rt.h"
#include <string>
namespace tmx::rt {
void photo_camera(Ppu& c, u8* memory);                                 // 1B088, once a picture and view: the game's camera is ready
std::string photo_why_not(); void photo_from_menu();                   // for PC SETTINGS in the pause menu: empty: it can be chosen; it opens as soon as the game goes on
bool photo_leaves_menu();                                              // the pause menu is to be left now, said once
bool in_play();                                                        // game.cpp: somebody walks, aims or drives: no menu, no film
bool photo_open();                                                     // the free camera is there
bool drives();                                                         // game.cpp: the player sits in a vehicle or at a gun: the camera is behind them, there is no weapon in their hands
}
