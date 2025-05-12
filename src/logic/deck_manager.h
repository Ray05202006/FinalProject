#ifndef DECK_MANAGER_H
#define DECK_MANAGER_H

#include "../core/game_state.h"

// Initialize all card supplies (basic, skill, special) and prepare decks
void initializeCardSystem(GameState* state);

// Populate a player's starting deck (12 cards: 3 basic attack/defense/move lv1 + 3 skills)
void setupStartingDeck(vector* deck);

// Shuffle a deck
void shuffleDeck(vector* deck);

// Draw 'count' cards from player's deck into hand
void drawCards(player* p, int count);

#endif // DECK_MANAGER_H