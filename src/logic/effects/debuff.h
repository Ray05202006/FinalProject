#ifndef LOGIC_DEBUFF_H
#define LOGIC_DEBUFF_H

#include "../../core/game_engine.h"
#include "../../core/game_state.h"

// Reduce target's defense by amount (floor at zero)
void apply_defense_debuff(player* p, int amount);

// Reduce target's energy by amount (floor at zero)
void apply_energy_debuff(player* p, int amount);

// Apply poison debuff (add poison cards and extra damage via Snow White handler)
void apply_poison_debuff(GameState* gameState, player* target, int poisonLevel, int count);

#endif // LOGIC_DEBUFF_H