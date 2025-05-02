#include "focus.h"
#include "../../../src/core/game_state.h"

void handle_focus(GameState* gameState) {
    // Focus grants no action, simply return to move selection
    gameState->status = CHOOSE_MOVE;
}