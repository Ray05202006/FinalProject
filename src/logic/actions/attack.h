#ifndef LOGIC_ATTACK_H
#define LOGIC_ATTACK_H

#include "../../../src/core/game_state.h"
#include "../../../API/vector.h"

// Execute an attack action
void handle_attack(GameState* gameState);

// Let player select attack cards for an attack
vector select_attack_cards(GameState* gameState);

// Calculate attack value based on selected cards
int calculate_attack_value(const vector selected);

#endif // LOGIC_ATTACK_H