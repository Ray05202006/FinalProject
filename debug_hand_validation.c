#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "src/util/card_data.h"
#include "src/tui/tui_validation.h"
#include "API/architecture.h"

int main() {
    // Initialize card data
    if (!init_card_data()) {
        printf("Failed to initialize card data\n");
        return 1;
    }
    
    // Create a mock player with the same hand as shown in logs
    player test_player;
    test_player.hand.SIZE = 6;
    test_player.hand.array[0] = 4;  // Card 1: ID 4 (defense)
    test_player.hand.array[1] = 1;  // Card 2: ID 1 (attack)
    test_player.hand.array[2] = 4;  // Card 3: ID 4 (defense)
    test_player.hand.array[3] = 1;  // Card 4: ID 1 (attack)
    test_player.hand.array[4] = 1;  // Card 5: ID 1 (attack)
    test_player.hand.array[5] = 7;  // Card 6: ID 7 (move)
    
    printf("Testing hand validation:\n");
    printf("Hand size: %d\n", test_player.hand.SIZE);
    
    for (uint32_t i = 0; i < test_player.hand.SIZE; i++) {
        int32_t card_id = test_player.hand.array[i];
        card_type type = get_card_type(card_id);
        printf("Card %d: ID %d, type %d (%s)\n", i+1, card_id, type, get_card_name(card_id));
        
        // Test if it's valid for USE_MOV
        bool valid_for_move = is_valid_card_for_state(card_id, USE_MOV);
        printf("  Valid for USE_MOV: %s\n", valid_for_move ? "YES" : "NO");
    }
    
    // Test the actual validation function
    bool has_move_cards = has_cards_of_type_in_hand(&test_player, USE_MOV);
    printf("\nhas_cards_of_type_in_hand result: %s\n", has_move_cards ? "YES" : "NO");
    
    return 0;
}