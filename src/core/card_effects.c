#include "game_engine.h"
#include "../util/card.h"
#include "../util/card_data.h"

// Card effect implementations
void use_skill_card(player* p, int32_t card_id) {
    if (!p) return;
    
    printf("[CARD] Player using skill card %d\n", card_id);
    
    // Remove from hand and add to used cards
    for (uint32_t i = 0; i < p->hand.SIZE; i++) {
        if (p->hand.array[i] == card_id) {
            // Remove from hand
            for (uint32_t j = i; j < p->hand.SIZE - 1; j++) {
                p->hand.array[j] = p->hand.array[j + 1];
            }
            p->hand.SIZE--;
            
            // Add to used cards
            pushbackVector(&p->usecards, card_id);
            break;
        }
    }
}

void use_basic_card(player* p, int32_t card_id) {
    if (!p) return;
    
    printf("[CARD] Player using basic card %d\n", card_id);
    
    // Remove from hand and add to used cards
    for (uint32_t i = 0; i < p->hand.SIZE; i++) {
        if (p->hand.array[i] == card_id) {
            // Remove from hand
            for (uint32_t j = i; j < p->hand.SIZE - 1; j++) {
                p->hand.array[j] = p->hand.array[j + 1];
            }
            p->hand.SIZE--;
            
            // Add to used cards
            pushbackVector(&p->usecards, card_id);
            break;
        }
    }
}

void shuffle_poison_cards(player* p) {
    if (!p) return;
    
    printf("[CARD] Shuffling poison cards for Snow White\n");
    
    // Snow White specific poison shuffling
    if (p->character == 1) { // Snow White
        clearVector(&p->snowWhite.remindPosion);
    }
}

// Helper functions for card values - now using real card data
int get_card_attack_value(int32_t card_id) {
    return get_card_attack_value_real(card_id);
}

int get_card_defense_value(int32_t card_id) {
    return get_card_defense_value_real(card_id);
}

int get_card_move_value(int32_t card_id) {
    return get_card_move_value_real(card_id);
}