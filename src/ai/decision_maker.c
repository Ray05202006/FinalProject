#include "decision_maker.h"
#include "../core/game_state.h"

int chooseAIMove(const GameState* state) {
    int playerId = state->now_turn_player_id;
    const player* p = &state->players[playerId];
    bool hasAttack = false, hasDefense = false, hasMove = false, hasSkill = false;
    // Inspect hand
    for (uint32_t i = 0; i < p->hand.SIZE; ++i) {
        int cardId = p->hand.array[i];
        if (cardId >= 100) {
            hasSkill = true;
        } else if (cardId >= 20) {
            hasMove = true;
        } else if (cardId >= 10) {
            hasDefense = true;
        } else {
            hasAttack = true;
        }
    }
    if (hasAttack) return USE_ATK;
    if (hasDefense) return USE_DEF;
    if (hasMove) return USE_MOV;
    if (hasSkill) return USE_SKILL;
    // If no actions, try buying
    return BUY_CARD_TYPE;
}