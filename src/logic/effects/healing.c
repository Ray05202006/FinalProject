#ifndef LOGIC_HEALING_H
#define LOGIC_HEALING_H

#include "../../core/game_state.h"
#include "../../core/game_engine.h"

// Restore life to player, capped at maxlife
void apply_healing(player* p, int amount);

#endif // LOGIC_HEALING_H