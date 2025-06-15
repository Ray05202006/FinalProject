#ifndef CARD_H
#define CARD_H

#include "../../API/architecture.h" // Adjust path as necessary
#include <stddef.h>



// Function to draw a specific number of cards from deck to hand
void draw_cards(player* p, int count);
// Function to shuffle a deck (vector)
void shuffle_deck(vector* deck);
void setup_character_deck(player* p, int initial_hand_size);
// Make setup_character_special_cards non-static for future use from other files
void setup_character_special_cards(player* p);
#endif // CARD_H