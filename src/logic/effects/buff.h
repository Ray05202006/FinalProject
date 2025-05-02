#ifndef LOGIC_BUFF_H
#define LOGIC_BUFF_H

#include "../../core/game_state.h"

// Increase player's defense by amount, cap at maxdefense
void apply_defense_buff(player* p, int amount);

// Increase player's energy by amount
void apply_energy_buff(player* p, int amount);

// Increase player's attack power for next attack by amount
void apply_attack_buff(player* p, int amount);

#endif // LOGIC_BUFF_H