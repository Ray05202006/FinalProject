#include "card.h"
#include "../core/game_engine.h"

// Function to draw a specific number of cards from deck to hand
void draw_cards(player* p, int count) {
    for (int i = 0; i < count; i++) {
        // Check if deck is empty
        if (p->deck.SIZE == 0) {
            // If no cards in graveyard either, can't draw
            if (p->graveyard.SIZE == 0) {
                break;
            }
            
            // Move all cards from graveyard to deck and shuffle
            for (uint32_t j = 0; j < p->graveyard.SIZE; j++) {
                pushbackVector(&p->deck, p->graveyard.array[j]);
            }
            clearVector(&p->graveyard);
            shuffle_deck(&p->deck);
        }
        
        // Draw top card from deck to hand
        if (p->deck.SIZE > 0) {
            pushbackVector(&p->hand, p->deck.array[p->deck.SIZE - 1]);
            popbackVector(&p->deck);
        }
    }
}

// Function to shuffle a deck (vector)
void shuffle_deck(vector* deck) {
    // Seed random if not already done
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }
    
    for (uint32_t i = deck->SIZE - 1; i > 0; i--) {
        // Generate a random index between 0 and i (inclusive)
        uint32_t j = rand() % (i + 1);
        
        // Swap elements at indices i and j
        int32_t temp = deck->array[i];
        deck->array[i] = deck->array[j];
        deck->array[j] = temp;
    }
}

// Note: setup_basicBuyDeck() moved to game_engine.c
// Helper function to setup character special cards
void setup_character_special_cards(player* p) {
    // Clear special deck first
    clearVector(&p->specialDeck);
    
    // Add 3 special cards based on character type
    // Card IDs for special cards should follow a pattern like:
    // 1000 + (character_id * 10) + card_number
    for (int i = 0; i < 3; i++) {
        int32_t special_card_id = 20 + (p->character * 10) + i;
        pushbackVector(&p->specialDeck, special_card_id);
    }
}

void setup_character_deck(player* p){
    clearVector(&p->deck);
    
    // Add basic starting cards to deck (using correct card IDs)
    // Each character starts with 10 basic cards
    for (int i = 0; i < 3; i++) {
        pushbackVector(&p->deck, 1); // Basic attack card LV1 (ID 1)
        pushbackVector(&p->deck, 4); // Basic defense card LV1 (ID 4)
        pushbackVector(&p->deck, 7); // Basic move card LV1 (ID 7)
    }
    pushbackVector(&p->deck, 10); // General card (ID 10)
    
    // Shuffle the deck
    shuffle_deck(&p->deck);
    
    // Draw initial hand (6 cards)
    draw_cards(p, 6);
}
// If there are Chinese characters or comments, ensure this file is saved in UTF-8 encoding.
