#include "../../../src/core/game_engine.h"
#include "../../../src/core/game_state.h"

void handle_action_phase(GameState* gameState) {
    gameState->status = CHOOSE_MOVE;
    // Prompt player or AI to act
    if (isAIPlayer(gameState->now_turn_player_id)) {
        executeAIDecision(gameState);
    } else {
        handlePlayerInput(gameState);
    }
    // Refresh UI for action phase
    updateActionPhaseUI(gameState);
}