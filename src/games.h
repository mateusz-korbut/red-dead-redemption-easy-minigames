#pragma once

// One tick function per minigame, called every frame. Each does nothing unless its
// game is being played.
namespace games {

void poker();
void blackjack();
void liarsDice();
void horseshoes();
void fiveFingerFillet();
void armWrestling();

} // namespace games
