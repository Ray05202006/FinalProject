#include "turn_manager.h"
#include "game_engine.h"
// Decision handling
#include "decision_manager.h"

// Phase handlers call into logic modules
void handle_beginning_phase(GameState* state) {
    // Resolve all start-of-turn effects
    resolveBeginningEffects(state);
    player* p = getCurrentPlayer(state);
    // Scheherazade destiny token effect
    if (p->character == 9) {
        handleDestinyTokensEffect(state);
    }
    resolveCharacterSpecialStatus(state, p);
}

void handle_refresh_phase(GameState* state) {
    // Discard used cards and reset defense and temporary statuses
    discardUsedCards(state);
    player* p = getCurrentPlayer(state);
    p->defense = 0;
    clearTemporaryEffects(state);
}

void handle_action_phase(GameState* state) {
    // Prepare for action selection
    state->status = CHOOSE_MOVE;
    // Player or AI decision
    if (isAIPlayer(state->now_turn_player_id)) {
        executeAIDecision(state);
    } else {
        processGameDecision(state);
    }
    // Update UI after action
    updateActionPhaseUI(state);
}

void handle_end_phase(GameState* state) {
    player* p = getCurrentPlayer(state);
    // Reset energy
    p->energy = 0;
    // Discard hand
    discardAllHandCards(p);
    // Resolve end-of-turn effects
    resolveEndingEffects(state);
    // Draw six cards
    for (int i = 0; i < 6; ++i) {
        drawCards(p, 1);
    }
    // Replenish relics if enabled
    if (state->relicMode) {
        replenishRelics(state);
    }
}