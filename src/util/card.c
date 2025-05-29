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

// Helper function to populate supply decks
void setup_basicBuyDeck() {
    // Initialize basic supply decks (cards available for purchase)
    game* current_game_state = get_current_game_state();
    for (int type = 0; type < 4; type++) { // Attack, Defense, Move, Generic
        for (int level = 0; level < 3; level++) { // Levels 1-3
            clearVector(&current_game_state->basicBuyDeck[type][level]);

            // Add cards to each supply deck (arbitrary number, e.g., 5 per type/level)
            for (int card = 0; card < 5; card++) {
                int32_t card_id = (type + 1) * 100 + (level + 1) * 10 + card;
                pushbackVector(&current_game_state->basicBuyDeck[type][level], card_id);
            }
        }
    }
}
// Helper function to setup character special cards
void setup_character_special_cards(player* p) {
    // Clear special deck first
    clearVector(&p->specialDeck);
    
    // Add 3 special cards based on character type
    // Card IDs for special cards should follow a pattern like:
    // 1000 + (character_id * 10) + card_number
    for (int i = 0; i < 3; i++) {
        int32_t special_card_id = 1000 + (p->character * 10) + i;
        pushbackVector(&p->specialDeck, special_card_id);
    }
}

// If there are Chinese characters or comments, ensure this file is saved in UTF-8 encoding.
