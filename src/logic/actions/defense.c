#include "defense.h"
#include "../../../src/core/game_engine.h"
#include "../../../src/logic/effects/buff.h"

void handle_defense(GameState* gameState) {
    vector selected = select_defense_cards(gameState);
    if (selected.SIZE == 0) {
        gameState->status = CHOOSE_MOVE;
        return;
    }
    int defenseValue = calculate_defense_value(selected);
    player* defender = getCurrentPlayer(gameState);
    apply_energy_buff(defender, defenseValue);
    apply_defense_buff(defender, defenseValue);
    moveCardsToPlayArea(gameState, selected);
    gameState->status = CHOOSE_MOVE;
}

vector select_defense_cards(GameState* gameState) {
    return initVector(); // stub: no selection
}

int calculate_defense_value(const vector selected) {
    int total = 0;
    for (uint32_t i = 0; i < selected.SIZE; ++i) {
        total += selected.array[i];
    }
    return total;
}