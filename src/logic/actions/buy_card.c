#include "buy_card.h"
#include "../../API/vector.h"
#include "../../../src/core/game_engine.h"
#include <stdio.h>

int select_buy_deck_type(GameState* gameState) {
    int type, lvl;
    printf("Enter buy deck type [0:Atk,1:Def,2:Mov,3:Gen] and level [1-3]: ");
    if (scanf("%d %d", &type, &lvl) != 2) return -1;
    if (type < 0 || type > 3 || lvl < 1 || lvl > 3) return -1;
    return type * 10 + lvl;
}

void handle_buy_card(GameState* state) {
    int choice = select_buy_deck_type(state);
    if (choice < 0) {
        state->status = CHOOSE_MOVE;
        return;
    }
    int type = choice / 10;
    int lvl = choice % 10;
    vector* supply = &state->basicBuyDeck[type][lvl - 1];
    if (supply->SIZE == 0) {
        state->status = CHOOSE_MOVE;
        return;
    }
    int cardId = supply->array[supply->SIZE - 1];
    int cost = getCardCost(cardId);
    player* p = getCurrentPlayer(state);
    if (p->energy < cost) {
        printf("Not enough energy to buy card %d.\n", cardId);
        state->status = CHOOSE_MOVE;
        return;
    }
    popbackVector(supply);
    p->energy -= cost;
    pushbackVector(&p->graveyard, cardId);
    state->status = CHOOSE_MOVE;
}