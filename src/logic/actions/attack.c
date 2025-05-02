#include "attack.h"
#include "../../../src/core/game_engine.h"
#include "../../../src/logic/effects/damage.h"

void handle_attack(GameState* gameState) {
    vector selected = select_attack_cards(gameState);
    if (selected.SIZE == 0) {
        gameState->status = CHOOSE_MOVE;
        return;
    }
    int attackValue = calculate_attack_value(selected);
    player* attacker = getCurrentPlayer(gameState);
    gainEnergy(attacker, attackValue);
    player* target = getTargetPlayer(gameState);
    if (isInRange(attacker, target, 1)) {
        apply_damage(gameState, target, attackValue);
    }
    moveCardsToPlayArea(gameState, selected);
    gameState->status = CHOOSE_MOVE;
}

vector select_attack_cards(GameState* gameState) {
    // stub: return empty vector to cancel
    return initVector();
}

int calculate_attack_value(const vector selected) {
    int total = 0;
    for (uint32_t i = 0; i < selected.SIZE; ++i) {
        total += selected.array[i];
    }
    return total;
}