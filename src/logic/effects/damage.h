#ifndef LOGIC_DAMAGE_H
#define LOGIC_DAMAGE_H

#include "../../core/game_engine.h"
#include "../../core/game_state.h"

// Apply damage to target player, accounting for defense and special effects
void apply_damage(GameState* gameState, player* target, int damage);

#endif // LOGIC_DAMAGE_H