#include "movement.h"
#include "../../../src/core/game_engine.h"
#include "../../../src/logic/effects/buff.h"

void handle_movement(GameState* gameState) {
    vector selected = select_movement_cards(gameState);
    if (selected.SIZE == 0) {
        gameState->status = CHOOSE_MOVE;
        return;
    }
    int moveValue = calculate_movement_value(selected);
    player* mover = getCurrentPlayer(gameState);
    apply_energy_buff(mover, moveValue);
    int dir = select_movement_direction(gameState);
    executeMovement(gameState, mover, dir, moveValue);
    moveCardsToPlayArea(gameState, selected);
    gameState->status = CHOOSE_MOVE;
}

vector select_movement_cards(GameState* gameState) {
    // stub: return empty
    return initVector();
}

int calculate_movement_value(const vector selected) {
    int total = 0;
    for (uint32_t i = 0; i < selected.SIZE; ++i) {
        total += selected.array[i];
    }
    return total;
}

int select_movement_direction(GameState* gameState) {
    // stub: no move
    return 0;
}