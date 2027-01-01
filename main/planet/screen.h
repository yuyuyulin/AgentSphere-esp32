#pragma once

#include "esp_err.h"
#include "planet/game.h"

namespace planet::screen {
esp_err_t Start();
bool Draw(const Game& game, bool partial);
bool ReadTouch(int& x, int& y);
Action Hit(int x, int y);
bool Bright(bool on);
}  // namespace planet::screen
