#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "src/util/card_data.h"

int main() {
    // Initialize card data
    if (!init_card_data()) {
        printf("Failed to initialize card data\n");
        return 1;
    }
    
    // Test card ID 7
    printf("Testing card ID 7:\n");
    printf("Card type: %d\n", get_card_type(7));
    printf("Card name: %s\n", get_card_name(7));
    printf("Move value: %d\n", get_card_move_value_real(7));
    
    // Test validation function
    printf("\nTesting validation:\n");
    card_type type = get_card_type(7);
    printf("CARD_TYPE_MOVE = %d, actual type = %d\n", CARD_TYPE_MOVE, type);
    printf("Is move card? %s\n", (type == CARD_TYPE_MOVE) ? "YES" : "NO");
    
    return 0;
}