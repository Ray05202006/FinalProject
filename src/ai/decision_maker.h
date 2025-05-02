#ifndef AI_DECISION_MAKER_H
#define AI_DECISION_MAKER_H

#include "../core/game_state.h"

// Returns an action choice code for AI: 0 focus, 1 attack, 2 defense, 3 movement, 4 skill, 6 buy, 10 end
int chooseAIMove(const GameState* state);

#endif // AI_DECISION_MAKER_H