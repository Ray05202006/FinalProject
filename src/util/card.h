#ifndef CARD_H
#define CARD_H

#include "../../API/architecture.h" // Adjust path as necessary
#include <stddef.h>



// Function to draw a specific number of cards from deck to hand
void draw_cards(player* p, int count);
// Function to shuffle a deck (vector)
static void shuffle_deck(vector* deck);
// Make setup_basicBuyDeck non-static so it can be called from game_engine.c
void setup_basicBuyDeck();
// Make setup_character_special_cards non-static for future use from other files
void setup_character_special_cards(player* p);
#endif // CARD_H