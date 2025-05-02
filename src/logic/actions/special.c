#include "special.h"
#include "../../../src/core/game_engine.h"

void handle_special(GameState* gameState) {
    int metaIdx = select_metamorphosis(gameState);
    if (metaIdx < 0) {
        gameState->status = CHOOSE_MOVE;
        return;
    }
    // Execute metamorphosis effect (stub)
    // TODO: implement metamorphosis logic based on metaIdx
    addCardToPlayArea(gameState, metaIdx);
    gameState->status = CHOOSE_MOVE;
}

int select_metamorphosis(GameState* gameState) {
    // stub: always cancel
    return -1;
}