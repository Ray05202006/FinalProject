#include "tui_validation.h"
#include "../util/card_data.h"
#include "../core/game_engine.h"
#include <string.h>

// Create a valid result
validation_result create_valid_result() {
    validation_result result;
    result.is_valid = true;
    result.error_message[0] = '\0';
    return result;
}

// Create an invalid result with error message
validation_result create_invalid_result(const char* error_msg) {
    validation_result result;
    result.is_valid = false;
    strncpy(result.error_message, error_msg, sizeof(result.error_message) - 1);
    result.error_message[sizeof(result.error_message) - 1] = '\0';
    return result;
}

// Validate CHOOSE_MOVE state input
validation_result validate_choose_move_input(int action, game* g) {
    if (!g) {
        return create_invalid_result("Game state is NULL");
    }
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    switch (action) {
        case 0: // Focus
            if (current_player->hand.SIZE == 0 && current_player->graveyard.SIZE == 0) {
                return create_invalid_result("No cards to focus (hand and graveyard empty)");
            }
            break;
            
        case 1: // Use attack cards
            if (!has_cards_of_type_in_hand(current_player, USE_ATK)) {
                return create_invalid_result("No attack or general cards in hand");
            }
            break;
            
        case 2: // Use defense cards
            if (!has_cards_of_type_in_hand(current_player, USE_DEF)) {
                return create_invalid_result("No defense or general cards in hand");
            }
            break;
            
        case 3: // Use move cards
            if (!has_cards_of_type_in_hand(current_player, USE_MOV)) {
                return create_invalid_result("No move or general cards in hand");
            }
            break;
            
        case 4: // Use skill card
            // Check if player has skill cards in hand
            // For now, just check if hand is not empty
            if (current_player->hand.SIZE == 0) {
                return create_invalid_result("No cards in hand");
            }
            break;
            
        case 5: // Use special card
            if (current_player->hand.SIZE == 0) {
                return create_invalid_result("No cards in hand");
            }
            break;
            
        case 6: // Buy card
            // Check if any basic buy deck has cards available
            bool any_cards_available = false;
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    if (g->basicBuyDeck[type][level].SIZE > 0) {
                        any_cards_available = true;
                        break;
                    }
                }
                if (any_cards_available) break;
            }
            if (!any_cards_available) {
                return create_invalid_result("No cards available for purchase");
            }
            break;
            
        case 7: // Metamorphosis
            if (current_player->metamorphosis.SIZE == 0) {
                return create_invalid_result("No metamorphosis cards available");
            }
            break;
            
        case 8: // Character special move
            // Character-specific validation would go here
            break;
            
        case 9: // Use poison (Snow White only)
            if (current_player->character != 1) {
                return create_invalid_result("Only Snow White can use poison");
            }
            break;
            
        case 10: // End turn
            // Always valid
            break;
            
        default:
            return create_invalid_result("Invalid action number");
    }
    
    return create_valid_result();
}

// Validate card index input for USE_ATK, USE_DEF, USE_MOV states
validation_result validate_card_index_input(int card_index, game* g) {
    if (!g) {
        return create_invalid_result("Game state is NULL");
    }
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (card_index == 0) {
        // 0 means stop using cards, always valid
        return create_valid_result();
    }
    
    // Check if card index is within valid range (1-based)
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result("Invalid card index - out of range");
    }
    
    // Get the card ID and validate it's appropriate for the current state (1-based array access)
    int32_t card_id = current_player->hand.array[card_index];
    enum state current_state = g->status;
    
    if (!is_valid_card_for_state(card_id, current_state)) {
        switch (current_state) {
            case USE_ATK:
                return create_invalid_result("Selected card is not an attack or general card");
            case USE_DEF:
                return create_invalid_result("Selected card is not a defense or general card");
            case USE_MOV:
                return create_invalid_result("Selected card is not a move or general card");
            default:
                return create_invalid_result("Invalid card for current action");
        }
    }
    
    // Additional validation for attack cards - check if enemy is in range
    if (current_state == USE_ATK) {
        int target_player_id = 1 - g->now_turn_player_id; // Opponent
        if (!is_target_in_range(g, target_player_id)) {
            return create_invalid_result("Enemy is not in attack range (must be adjacent)");
        }
    }
    
    return create_valid_result();
}

// Validate buy card input
validation_result validate_buy_card_input(int card_type, game* g) {
    if (!g) {
        return create_invalid_result("Game state is NULL");
    }
    
    if (card_type == 0) {
        // 0 means cancel, always valid
        return create_valid_result();
    }
    
    // Validate card type range
    if (!((card_type >= -3 && card_type <= -1) || (card_type >= 1 && card_type <= 10))) {
        return create_invalid_result("Invalid card type");
    }
    
    // Check if cards are available for basic card types (1-10)
    if (card_type >= 1 && card_type <= 10) {
        int type_index, level_index;
        
        if (card_type >= 1 && card_type <= 3) {
            // Attack cards
            type_index = 0;
            level_index = card_type - 1;
        } else if (card_type >= 4 && card_type <= 6) {
            // Defense cards
            type_index = 1;
            level_index = card_type - 4;
        } else if (card_type >= 7 && card_type <= 9) {
            // Move cards
            type_index = 2;
            level_index = card_type - 7;
        } else if (card_type == 10) {
            // General card
            type_index = 3;
            level_index = 0;
        }
        
        if (g->basicBuyDeck[type_index][level_index].SIZE == 0) {
            return create_invalid_result("No cards of this type available for purchase");
        }
    }
    
    // For skill cards (-3 to -1), additional validation could be added here
    
    return create_valid_result();
}

// Validate movement direction input
validation_result validate_direction_input(int8_t direction, game* g) {
    if (!g) {
        return create_invalid_result("Game state is NULL");
    }
    
    // Check direction is valid (0 = left, 1 = right)
    if (direction != 0 && direction != 1) {
        return create_invalid_result("Invalid direction (use 0 for left, 1 for right)");
    }
    
    // Check if movement is possible in that direction
    if (!is_movement_possible(g, direction)) {
        if (direction == 0) {
            return create_invalid_result("Cannot move left (blocked or at boundary)");
        } else {
            return create_invalid_result("Cannot move right (blocked or at boundary)");
        }
    }
    
    return create_valid_result();
}

// Validate focus (remove card) input
validation_result validate_focus_input(int card_index, game* g) {
    if (!g) {
        return create_invalid_result("Game state is NULL");
    }
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (card_index == 0) {
        // 0 means cancel, always valid
        return create_valid_result();
    }
    
    if (card_index > 0) {
        // Positive: remove from hand
        if (card_index > (int)current_player->hand.SIZE) {
            return create_invalid_result("Invalid hand card index");
        }
    } else {
        // Negative: remove from graveyard
        int graveyard_index = -card_index;
        if (graveyard_index > (int)current_player->graveyard.SIZE) {
            return create_invalid_result("Invalid graveyard card index");
        }
    }
    
    return create_valid_result();
}

// Helper function: Check if card is valid for the current state
bool is_valid_card_for_state(int32_t card_id, enum state state) {
    card_type type = get_card_type(card_id);
    
    switch (state) {
        case USE_ATK:
            return (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL);
        case USE_DEF:
            return (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL);
        case USE_MOV:
            return (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL);
        default:
            return true; // For other states, assume valid
    }
}

// Helper function: Check if player has cards of specific type in hand
bool has_cards_of_type_in_hand(player* p, enum state state) {
    if (!p || p->hand.SIZE == 0) {
        return false;
    }
    
    // DEBUG: Log hand contents for USE_MOV state
    if (state == USE_MOV) {
        FILE* debug_file = fopen("hand_debug.log", "a");
        if (debug_file) {
            fprintf(debug_file, "DEBUG: Checking hand for USE_MOV, hand size: %d\n", p->hand.SIZE);
            for (uint32_t i = 1; i <= p->hand.SIZE; i++) {
                int32_t card_id = p->hand.array[i];
                card_type type = get_card_type(card_id);
                bool valid = is_valid_card_for_state(card_id, state);
                fprintf(debug_file, "  Card %d: ID %d, type %d, valid for USE_MOV: %s\n", 
                        i, card_id, type, valid ? "YES" : "NO");
            }
            fclose(debug_file);
        }
    }
    
    for (uint32_t i = 1; i <= p->hand.SIZE; i++) {
        if (is_valid_card_for_state(p->hand.array[i], state)) {
            return true;
        }
    }
    
    return false;
}

// Helper function: Check if player can afford a card (placeholder)
bool can_afford_card(player* p, int card_type) {
    // For basic implementation, assume player can always afford
    // This could be extended to check energy costs, etc.
    return true;
}

// Helper function: Check if movement is possible in given direction
bool is_movement_possible(game* g, int8_t direction) {
    if (!g) return false;
    
    player* current_player = &g->players[g->now_turn_player_id];
    player* opponent = &g->players[1 - g->now_turn_player_id];
    
    uint8_t current_x = current_player->locate[0];
    uint8_t new_x = current_x;
    
    // Calculate final position after movement
    for (int i = 0; i < g->nowMOV; i++) {
        if (direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
            } else {
                return false; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
            } else {
                return false; // Can't move further right
            }
        }
    }
    
    // Check if final position would collide with opponent
    if (opponent->locate[0] == new_x && opponent->locate[1] == current_player->locate[1]) {
        return false; // Position occupied by opponent
    }
    
    return true;
}