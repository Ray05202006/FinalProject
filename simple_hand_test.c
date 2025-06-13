#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "src/util/card_data.h"

// Simplified enums for testing
typedef enum {
    USE_ATK = 9,
    USE_DEF = 10,
    USE_MOV = 11
} state;

// Simplified validation function for testing
bool is_valid_card_for_state_test(int32_t card_id, state state) {
    card_type type = get_card_type(card_id);
    
    switch (state) {
        case USE_ATK:
            return (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL);
        case USE_DEF:
            return (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL);
        case USE_MOV:
            return (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL);
        default:
            return true;
    }
}

// Test hand validation
bool has_cards_of_type_in_hand_test(int32_t* hand_array, uint32_t hand_size, state state) {
    if (!hand_array || hand_size == 0) {
        return false;
    }
    
    for (uint32_t i = 0; i < hand_size; i++) {
        if (is_valid_card_for_state_test(hand_array[i], state)) {
            return true;
        }
    }
    
    return false;
}

int main() {
    // Initialize card data
    if (!init_card_data()) {
        printf("Failed to initialize card data\n");
        return 1;
    }
    
    // Create mock hand as shown in logs
    int32_t hand_array[6] = {4, 1, 4, 1, 1, 7};
    uint32_t hand_size = 6;
    
    printf("Testing hand validation with simplified function:\n");
    printf("Hand size: %d\n", hand_size);
    
    for (uint32_t i = 0; i < hand_size; i++) {
        int32_t card_id = hand_array[i];
        card_type type = get_card_type(card_id);
        printf("Card %d: ID %d, type %d (%s)\n", i+1, card_id, type, get_card_name(card_id));
        
        // Test if it's valid for USE_MOV
        bool valid_for_move = is_valid_card_for_state_test(card_id, USE_MOV);
        printf("  Valid for USE_MOV: %s\n", valid_for_move ? "YES" : "NO");
    }
    
    // Test the validation function
    bool has_move_cards = has_cards_of_type_in_hand_test(hand_array, hand_size, USE_MOV);
    printf("\nhas_cards_of_type_in_hand_test result: %s\n", has_move_cards ? "YES" : "NO");
    
    return 0;
}