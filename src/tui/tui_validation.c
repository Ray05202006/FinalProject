#include "tui_validation.h"
#include "../util/card_data.h"
#include "../core/game_engine.h"
#include <string.h>

// Create a valid result
validation_result create_valid_result() {
    validation_result result;
    result.is_valid = true;
    result.error_message[0] = '\0';
    result.suggestion[0] = '\0';
    return result;
}

// Create an invalid result with error message
validation_result create_invalid_result(const char* error_msg) {
    validation_result result;
    result.is_valid = false;
    strncpy(result.error_message, error_msg, sizeof(result.error_message) - 1);
    result.error_message[sizeof(result.error_message) - 1] = '\0';
    result.suggestion[0] = '\0';
    return result;
}

// Create an invalid result with error message and suggestion
validation_result create_invalid_result_with_suggestion(const char* error_msg, const char* suggestion) {
    validation_result result;
    result.is_valid = false;
    strncpy(result.error_message, error_msg, sizeof(result.error_message) - 1);
    result.error_message[sizeof(result.error_message) - 1] = '\0';
    strncpy(result.suggestion, suggestion, sizeof(result.suggestion) - 1);
    result.suggestion[sizeof(result.suggestion) - 1] = '\0';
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
            // Focus只能在回合的首次行動時使用
            // 由於無法準確追蹤首次行動，我們使用保守的啟發式方法
            // 檢查是否有跡象表明已經進行過行動
            bool likely_not_first_action = false;
            
            // 如果有任何基礎行動痕跡，很可能不是首次行動
            if (g->nowATK > 0 || g->nowDEF > 0 || g->nowMOV > 0 || g->totalDamage > 0) {
                likely_not_first_action = true;
            }
            
            // 如果玩家能量顯著減少，可能已經進行過購買等行動
            // 這是啟發式判斷，不是完美的
            if (current_player->energy < 6 && current_player->energy > 0) {
                // 中等能量時謹慎允許Focus，但給予警告
                // 實際上應該由玩家自己判斷是否為首次行動
            }
            
            if (likely_not_first_action) {
                return create_invalid_result("Focus can only be used as the first action of the turn");
            }
            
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
            if(current_player->energy <= 0) {
                return create_invalid_result("Not enough energy to buy cards");
            }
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
        case USE_POSION:
            return (type == CARD_TYPE_POISON);
        case USE_SKILL:
            return (type == CARD_TYPE_SKILL_ATTACK || type == CARD_TYPE_SKILL_DEFENSE || type == CARD_TYPE_SKILL_MOVE);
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
    uint8_t current_y = current_player->locate[1];
    uint8_t opponent_x = opponent->locate[0];
    uint8_t opponent_y = opponent->locate[1];
    uint8_t new_x = current_x;
    
    // DEBUG: Log initial state
    printf("[VALIDATION DEBUG] is_movement_possible: player=%d, current_pos=(%d,%d), opponent_pos=(%d,%d), direction=%d, MOV=%d\n",
           g->now_turn_player_id, current_x, current_y, opponent_x, opponent_y, direction, g->nowMOV);
    
    // Calculate final position after movement
    for (int i = 0; i < g->nowMOV; i++) {
        if (direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
                printf("[VALIDATION DEBUG] Step %d: moved left to x=%d\n", i+1, new_x);
            } else {
                printf("[VALIDATION DEBUG] Step %d: BLOCKED - cannot move left from x=%d\n", i+1, new_x);
                return false; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
                printf("[VALIDATION DEBUG] Step %d: moved right to x=%d\n", i+1, new_x);
            } else {
                printf("[VALIDATION DEBUG] Step %d: BLOCKED - cannot move right from x=%d\n", i+1, new_x);
                return false; // Can't move further right
            }
        }
    }
    
    // Check if final position would collide with opponent
    if (opponent->locate[0] == new_x && opponent->locate[1] == current_player->locate[1]) {
        printf("[VALIDATION DEBUG] BLOCKED - final position (%d,%d) occupied by opponent\n", new_x, current_y);
        return false; // Position occupied by opponent
    }
    
    printf("[VALIDATION DEBUG] Movement VALID - final position (%d,%d)\n", new_x, current_y);
    return true;
}

// ========== UNIVERSAL STATE VALIDATION INTERFACE ==========
validation_result validate_state_input(enum state current_state, void* input_data, game* g) {
    if (!g) {
        return create_invalid_result("Game state is NULL");
    }
    
    if (!input_data) {
        return create_invalid_result("Input data is NULL");
    }
    
    // Cast input data based on state requirements
    switch (current_state) {
        case CHOOSE_IDENTITY:
            return validate_choose_identity_input(*(int8_t*)input_data, g);
        case CHOOSE_TENTACLE_LOCATION:
            return validate_choose_tentacle_location_input(*(int32_t*)input_data, g);
        case CHOOSE_SPECIAL_CARD:
            return validate_choose_special_card_input(*(int32_t*)input_data, g);
        case APPEND_DESTINY_TOKEN:
            return validate_append_destiny_token_input(*(int32_t*)input_data, g);
        case SET_TARGET_LOCATE_TO_NEARBY:
            return validate_set_target_locate_to_nearby_input(*(int32_t*)input_data, g);
        case CHOOSE_MOVE:
            return validate_choose_move_input(*(int*)input_data, g);
        case BUY_CARD_TYPE:
            return validate_buy_card_input(*(int32_t*)input_data, g);
        case REMOVE_HG:
            return validate_remove_hg_input(*(int32_t*)input_data, g);
        case DROP_H:
            return validate_drop_h_input(*(int32_t*)input_data, g);
        case USE_ATK:
            return validate_use_atk_input(*(int32_t*)input_data, g);
        case USE_DEF:
            return validate_use_def_input(*(int32_t*)input_data, g);
        case USE_MOV:
            return validate_use_mov_input(*(int32_t*)input_data, g);
        case USE_POSION:
            return validate_use_posion_input(*(int32_t*)input_data, g);
        case CHOOSE_MOVING_DIR:
            return validate_direction_input(*(int8_t*)input_data, g);
        case USE_SKILL:
            return validate_use_skill_input(*(int32_t*)input_data, g);
        case TRIGGER_COMBO:
            return validate_trigger_combo_input(*(int8_t*)input_data, g);
        case USEBASIC:
            return validate_usebasic_input(*(int32_t*)input_data, g);
        case KNOCKBACK:
            return validate_knockback_input(*(int32_t*)input_data, g);
        case MOVE_TARGET:
            return validate_move_target_input(*(int32_t*)input_data, g);
        case PUT_TARGET_POSITION:
            return validate_put_target_position_input(*(int32_t*)input_data, g);
        case SHUFFLE_POSION_TO_DECK:
            return validate_shuffle_posion_to_deck_input(*(int8_t*)input_data, g);
        case CHOOSE_CARD_BACK:
            return validate_choose_card_back_input(*(int32_t*)input_data, g);
        case SLEEP_ATK_HERTSELF:
            return validate_sleep_atk_herself_input(*(int32_t*)input_data, g);
        case USE_AWAKEN_TOKEN:
            return validate_use_awaken_token_input(*(int8_t*)input_data, g);
        case LOST_LIFE_FOR_USESKILL:
            return validate_lost_life_for_useskill_input(*(int8_t*)input_data, g);
        case RECYCLE_CARD:
            return validate_recycle_card_input(*(int32_t*)input_data, g);
        case CHOOSECARDS:
            return validate_choosecards_input(*(int32_t*)input_data, g);
        case TAKE_TO_HAND:
            return validate_take_to_hand_input(*(int8_t*)input_data, g);
        case CHANGE_IDENTITY:
            return validate_change_identity_input(*(int8_t*)input_data, g);
        case CHOOSE_MOVE_DIS:
            return validate_choose_move_dis_input(*(int8_t*)input_data, g);
        case SEND_CARD:
            return validate_send_card_input(*(int32_t*)input_data, g);
        case GET_KI:
            return validate_get_ki_input(*(int32_t*)input_data, g);
        case SPEND_KI_FOR_ATK:
            return validate_spend_ki_for_atk_input(*(int32_t*)input_data, g);
        case SPEND_KI_FOR_DRAW:
            return validate_spend_ki_for_draw_input(*(int32_t*)input_data, g);
        case SPEND_KI_FOR_MOV:
            return validate_spend_ki_for_mov_input(*(int32_t*)input_data, g);
        case DROP_ONE_DRAW_ONE:
            return validate_drop_one_draw_one_input(*(int32_t*)input_data, g);
        case PUT_TO_ANOTHER_SIDE:
            return validate_put_to_another_side_input(*(int8_t*)input_data, g);
        case CHOOSE_MOVE_NEARBY:
            return validate_choose_move_nearby_input(*(int8_t*)input_data, g);
        case KEEP_OR_BACK:
            return validate_keep_or_back_input(*(int8_t*)input_data, g);
        case LOST_LIFE_FOR_REMOVECARD:
            return validate_lost_life_for_removecard_input(*(int8_t*)input_data, g);
        case KAGUYA_MOVE_TARGET:
            return validate_kaguya_move_target_input(*(int8_t*)input_data, g);
        case MOVE_TO_TANTACLE:
            return validate_move_to_tantacle_input(*(int32_t*)input_data, g);
        case CHOOSE_TANTACLE:
            return validate_choose_tantacle_input(*(int32_t*)input_data, g);
        case MOVE_TANTACLE:
            return validate_move_tantacle_input(*(int32_t*)input_data, g);
        case DROPCARD_MOVE_TANTACLE:
            return validate_dropcard_move_tantacle_input(*(int32_t*)input_data, g);
        case SPEND_ENERGY:
            return validate_spend_energy_input(*(int32_t*)input_data, g);
        case SPEND_LIFE:
            return validate_spend_life_input(*(int32_t*)input_data, g);
        case RECYCLE_MATCH:
            return validate_recycle_match_input(*(int32_t*)input_data, g);
        case DROP_CARD:
            return validate_drop_card_input(*(int32_t*)input_data, g);
        case SPEND_COMBO:
            return validate_spend_combo_input(*(int32_t*)input_data, g);
        case FLIP_TOKEN_TO_RED:
            return validate_flip_token_to_red_input(*(int8_t*)input_data, g);
        case CHOOSE_TOKEN:
            return validate_choose_token_input(*(int8_t*)input_data, g);
        case TOKEN_GOAL:
            return validate_token_goal_input(*(int8_t*)input_data, g);
        case GET_ULTRA:
            return validate_get_ultra_input(*(int8_t*)input_data, g);
        case USE_METAMORPHOSIS:
            return validate_use_metamorphosis_input(*(int32_t*)input_data, g);
        default:
            return create_invalid_result("Unknown game state");
    }
}

// ========== CHARACTER-SPECIFIC VALIDATION FUNCTIONS ==========

// Alice identity validation (愛麗絲身份變換)
validation_result validate_choose_identity_input(int8_t identity, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->character != 3) {
        return create_invalid_result("Only Alice can change identity");
    }
    
    if (identity < 1 || identity > 3) {
        return create_invalid_result_with_suggestion("Invalid identity", "選擇 1:紅心皇后 2:瘋帽子 3:柴郡貓");
    }
    
    // Check if already has this identity
    if (current_player->alice.identity == identity) {
        return create_invalid_result("Already has this identity");
    }
    
    return create_valid_result();
}

// Mermaid tentacle location validation (美人魚觸手位置)
validation_result validate_choose_tentacle_location_input(int32_t location, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->character != 6) {
        return create_invalid_result("Only Mermaid can place tentacles");
    }
    
    if (location < 1 || location > 9) {
        return create_invalid_result_with_suggestion("Invalid location", "選擇位置 1-9");
    }
    
    // Check if location is already occupied by a tentacle
    for (uint32_t i = 1; i <= g->tentacle_TOKEN_locate.SIZE; i++) {
        if (g->tentacle_TOKEN_locate.array[i] == location) {
            return create_invalid_result("Location already has a tentacle");
        }
    }
    
    return create_valid_result();
}

// Special card selection validation
validation_result validate_choose_special_card_input(int32_t card_id, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->hand.SIZE == 0) {
        return create_invalid_result("No cards in hand");
    }
    
    // Check if card exists in hand
    bool card_found = false;
    for (uint32_t i = 1; i <= current_player->hand.SIZE; i++) {
        if (current_player->hand.array[i] == card_id) {
            card_found = true;
            break;
        }
    }
    
    if (!card_found) {
        return create_invalid_result("Card not found in hand");
    }
    
    return create_valid_result();
}

// Scheherazade destiny token validation (山魯佐德命運TOKEN)
validation_result validate_append_destiny_token_input(int32_t token_type, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->character != 9) {
        return create_invalid_result("Only Scheherazade can use destiny tokens");
    }
    
    bool valid_token = false;
    if ((token_type >= -3 && token_type <= -1) || (token_type >= 1 && token_type <= 10)) {
        valid_token = true;
    }
    
    if (!valid_token) {
        return create_invalid_result_with_suggestion("Invalid token type", "選擇 -3~-1(技能牌) 或 1~10(基礎牌)");
    }
    
    return create_valid_result();
}

// Target location nearby validation
validation_result validate_set_target_locate_to_nearby_input(int32_t location, game* g) {
    if (location < 1 || location > 9) {
        return create_invalid_result_with_suggestion("Invalid location", "選擇位置 1-9");
    }
    
    return create_valid_result();
}

// Remove from hand or graveyard validation
validation_result validate_remove_hg_input(int32_t card_index, game* g) {
    return validate_focus_input(card_index, g);  // Same logic as focus
}

// Drop from hand validation
validation_result validate_drop_h_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置 1 到 手牌數量");
    }
    
    return create_valid_result();
}

// Attack card usage validation
validation_result validate_use_atk_input(int32_t card_index, game* g) {
    return validate_card_index_input(card_index, g);  // Use existing logic
}

// Defense card usage validation
validation_result validate_use_def_input(int32_t card_index, game* g) {
    return validate_card_index_input(card_index, g);  // Use existing logic
}

// Move card usage validation
validation_result validate_use_mov_input(int32_t card_index, game* g) {
    return validate_card_index_input(card_index, g);  // Use existing logic
}

// Snow White poison usage validation
validation_result validate_use_posion_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->character != 1) {
        return create_invalid_result("Only Snow White can use poison");
    }
    
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置");
    }
    
    return create_valid_result();
}

// Skill card usage validation
validation_result validate_use_skill_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (card_index < 0 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置");
    }
    
    return create_valid_result();
}

// Dorothy combo validation
validation_result validate_trigger_combo_input(int8_t trigger, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->character != 8) {
        return create_invalid_result("Only Dorothy can trigger combo");
    }
    
    if (trigger != 0 && trigger != 1) {
        return create_invalid_result_with_suggestion("Invalid trigger value", "選擇 0:否 1:是");
    }
    
    if (trigger == 1 && current_player->dorothy.COMBO_TOKEN == 0) {
        return create_invalid_result("No combo tokens available");
    }
    
    return create_valid_result();
}

// Basic card selection for skill validation
validation_result validate_usebasic_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置");
    }
    
    return create_valid_result();
}

// ========== SIMPLIFIED IMPLEMENTATIONS FOR REMAINING STATES ==========

validation_result validate_knockback_input(int32_t distance, game* g) {
    if (distance < 0) return create_invalid_result("Distance cannot be negative");
    return create_valid_result();
}

validation_result validate_move_target_input(int32_t new_location, game* g) {
    if (new_location < 1 || new_location > 9) return create_invalid_result_with_suggestion("Invalid location", "選擇位置 1-9");
    return create_valid_result();
}

validation_result validate_put_target_position_input(int32_t poison_count, game* g) {
    if (poison_count < 0) return create_invalid_result("Count cannot be negative");
    return create_valid_result();
}

validation_result validate_shuffle_posion_to_deck_input(int8_t shuffle, game* g) {
    if (shuffle != 0 && shuffle != 1) return create_invalid_result_with_suggestion("Invalid value", "選擇 0:否 1:是");
    return create_valid_result();
}

validation_result validate_choose_card_back_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (card_index == 0) return create_valid_result();
    if (card_index < 1 || card_index > (int)current_player->graveyard.SIZE) {
        return create_invalid_result_with_suggestion("Invalid graveyard index", "選擇墓地卡牌位置或 0 取消");
    }
    return create_valid_result();
}

validation_result validate_sleep_atk_herself_input(int32_t damage, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 2) return create_invalid_result("Only Sleeping Beauty can use this action");
    if (damage < 0) return create_invalid_result("Damage cannot be negative");
    return create_valid_result();
}

validation_result validate_use_awaken_token_input(int8_t token_count, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 2) return create_invalid_result("Only Sleeping Beauty can use awaken tokens");
    if (token_count < 0 || token_count > 3) return create_invalid_result_with_suggestion("Invalid token count", "選擇 0-3 個覺醒TOKEN");
    if (token_count > (int)current_player->sleepingBeauty.AWAKEN_TOKEN) return create_invalid_result("Not enough awaken tokens");
    return create_valid_result();
}

validation_result validate_lost_life_for_useskill_input(int8_t life_cost, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (life_cost < 0) return create_invalid_result("Life cost cannot be negative");
    if (life_cost > current_player->life) return create_invalid_result("Not enough life");
    return create_valid_result();
}

validation_result validate_recycle_card_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (card_index == 0) return create_valid_result();
    if (card_index < 1 || card_index > (int)current_player->graveyard.SIZE) {
        return create_invalid_result_with_suggestion("Invalid graveyard index", "選擇墓地卡牌位置或 0 不觸發");
    }
    return create_valid_result();
}

validation_result validate_choosecards_input(int32_t card_id, game* g) {
    bool card_found = false;
    for (uint32_t i = 1; i <= g->nowShowingCards.SIZE; i++) {
        if (g->nowShowingCards.array[i] == card_id) {
            card_found = true;
            break;
        }
    }
    if (!card_found) return create_invalid_result("Card not available in current selection");
    return create_valid_result();
}

validation_result validate_take_to_hand_input(int8_t take, game* g) {
    if (take != 0 && take != 1) return create_invalid_result_with_suggestion("Invalid value", "選擇 0:否 1:是");
    return create_valid_result();
}

validation_result validate_change_identity_input(int8_t change, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 3) return create_invalid_result("Only Alice can change identity");
    if (change != 0 && change != 1) return create_invalid_result_with_suggestion("Invalid value", "選擇 0:否 1:是");
    return create_valid_result();
}

validation_result validate_choose_move_dis_input(int8_t distance, game* g) {
    if (distance < 0) return create_invalid_result("Distance cannot be negative");
    if (distance > g->nowMOV) return create_invalid_result("Distance exceeds available movement");
    return create_valid_result();
}

validation_result validate_send_card_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (card_index == 0) return create_valid_result();
    if (card_index > 0) {
        if (card_index > (int)current_player->hand.SIZE) return create_invalid_result("Invalid hand card index");
    } else {
        int graveyard_index = -card_index;
        if (graveyard_index > (int)current_player->graveyard.SIZE) return create_invalid_result("Invalid graveyard card index");
    }
    return create_valid_result();
}

validation_result validate_get_ki_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 4) return create_invalid_result("Only Mulan can get KI tokens");
    if (card_index == 0) return create_valid_result();
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置或 0 不使用");
    }
    return create_valid_result();
}

validation_result validate_spend_ki_for_atk_input(int32_t ki_amount, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 4) return create_invalid_result("Only Mulan can spend KI tokens");
    if (ki_amount < 0) return create_invalid_result("KI amount cannot be negative");
    if (ki_amount > (int)current_player->mulan.KI_TOKEN) return create_invalid_result("Not enough KI tokens");
    return create_valid_result();
}

validation_result validate_spend_ki_for_draw_input(int32_t ki_amount, game* g) {
    return validate_spend_ki_for_atk_input(ki_amount, g);
}

validation_result validate_spend_ki_for_mov_input(int32_t ki_amount, game* g) {
    return validate_spend_ki_for_atk_input(ki_amount, g);
}

validation_result validate_drop_one_draw_one_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (card_index == 0) return create_valid_result();
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置或 0 不執行");
    }
    return create_valid_result();
}

validation_result validate_put_to_another_side_input(int8_t move, game* g) {
    if (move != 0 && move != 1) return create_invalid_result_with_suggestion("Invalid value", "選擇 0:否 1:是");
    return create_valid_result();
}

validation_result validate_choose_move_nearby_input(int8_t direction, game* g) {
    if (direction < -1 || direction > 1) return create_invalid_result_with_suggestion("Invalid direction", "選擇 -1:左 0:不移動 1:右");
    return create_valid_result();
}

validation_result validate_keep_or_back_input(int8_t keep, game* g) {
    if (keep != 0 && keep != 1) return create_invalid_result_with_suggestion("Invalid value", "選擇 0:棄牌 1:保留");
    return create_valid_result();
}

validation_result validate_lost_life_for_removecard_input(int8_t lose_life, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 5) return create_invalid_result("Only Kaguya can use this action");
    if (lose_life != 0 && lose_life != 1) return create_invalid_result_with_suggestion("Invalid value", "選擇 0:否 1:是");
    return create_valid_result();
}

validation_result validate_kaguya_move_target_input(int8_t move_direction, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 5) return create_invalid_result("Only Kaguya can use this action");
    return create_valid_result();
}

validation_result validate_move_to_tantacle_input(int32_t location, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 6) return create_invalid_result("Only Mermaid can move to tentacles");
    if (location < 1 || location > 9) return create_invalid_result_with_suggestion("Invalid location", "選擇位置 1-9");
    return create_valid_result();
}

validation_result validate_choose_tantacle_input(int32_t tentacle_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 6) return create_invalid_result("Only Mermaid can choose tentacles");
    if (tentacle_index < 1 || tentacle_index > (int)g->tentacle_TOKEN_locate.SIZE) return create_invalid_result("Invalid tentacle index");
    return create_valid_result();
}

validation_result validate_move_tantacle_input(int32_t new_location, game* g) {
    if (new_location < 1 || new_location > 9) return create_invalid_result_with_suggestion("Invalid location", "選擇位置 1-9");
    return create_valid_result();
}

validation_result validate_dropcard_move_tantacle_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置");
    }
    return create_valid_result();
}

validation_result validate_spend_energy_input(int32_t energy_amount, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (energy_amount < 0) return create_invalid_result("Energy amount cannot be negative");
    if (energy_amount > current_player->energy) return create_invalid_result("Not enough energy");
    return create_valid_result();
}

validation_result validate_spend_life_input(int32_t life_amount, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (life_amount < 0) return create_invalid_result("Life amount cannot be negative");
    if (life_amount > current_player->life) return create_invalid_result("Not enough life");
    return create_valid_result();
}

validation_result validate_recycle_match_input(int32_t match_count, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 7) return create_invalid_result("Only Match Girl can recycle matches");
    if (match_count < 0) return create_invalid_result("Match count cannot be negative");
    return create_valid_result();
}

validation_result validate_drop_card_input(int32_t card_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (card_index == 0) return create_valid_result();
    if (card_index < 1 || card_index > (int)current_player->hand.SIZE) {
        return create_invalid_result_with_suggestion("Invalid card index", "選擇手牌位置或 0 結束");
    }
    return create_valid_result();
}

validation_result validate_spend_combo_input(int32_t combo_count, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 8) return create_invalid_result("Only Dorothy can spend combo tokens");
    if (combo_count < 0) return create_invalid_result("Combo count cannot be negative");
    if (combo_count > (int)current_player->dorothy.COMBO_TOKEN) return create_invalid_result("Not enough combo tokens");
    return create_valid_result();
}

validation_result validate_flip_token_to_red_input(int8_t token_type, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 9) return create_invalid_result("Only Scheherazade can flip tokens");
    if (token_type == 0) return create_valid_result();
    bool valid_token = (token_type >= -3 && token_type <= -1) || (token_type >= 1 && token_type <= 10);
    if (!valid_token) return create_invalid_result_with_suggestion("Invalid token type", "選擇 -3~-1(技能牌) 或 1~10(基礎牌) 或 0 不翻轉");
    return create_valid_result();
}

validation_result validate_choose_token_input(int8_t token_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character != 9) return create_invalid_result("Only Scheherazade can choose tokens");
    if (token_index == -1) return create_valid_result();
    if (token_index < 0 || token_index >= (int)current_player->scheherazade.destiny_TOKEN_locate.SIZE) {
        return create_invalid_result_with_suggestion("Invalid token index", "選擇TOKEN位置或 -1 放棄");
    }
    return create_valid_result();
}

validation_result validate_token_goal_input(int8_t goal_location, game* g) {
    bool valid_goal = (goal_location >= -3 && goal_location <= -1) || (goal_location >= 1 && goal_location <= 10);
    if (!valid_goal) return create_invalid_result_with_suggestion("Invalid goal location", "選擇 -3~-1(技能牌) 或 1~10(基礎牌)");
    return create_valid_result();
}

validation_result validate_get_ultra_input(int8_t card_choice, game* g) {
    return create_valid_result(); // Ultra card selection logic would go here
}

validation_result validate_use_metamorphosis_input(int32_t metamorphosis_index, game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    if (metamorphosis_index < 0 || metamorphosis_index >= (int)current_player->metamorphosis.SIZE) {
        return create_invalid_result("Invalid metamorphosis index");
    }
    return create_valid_result();
}

// ========== CHARACTER-SPECIFIC HELPER FUNCTIONS ==========

bool validate_character_specific_action(game* g, uint8_t character, enum state state, void* input_data) {
    return true; // Can be extended for complex character-specific validations
}

bool has_required_tokens(player* p, uint8_t character, enum state state, int32_t required_amount) {
    switch (character) {
        case 2: return p->sleepingBeauty.AWAKEN_TOKEN >= required_amount;
        case 4: return p->mulan.KI_TOKEN >= required_amount;
        case 8: return p->dorothy.COMBO_TOKEN >= required_amount;
        default: return true;
    }
}

bool is_identity_change_valid(player* p, int8_t new_identity) {
    if (p->character != 3) return false;
    return new_identity >= 1 && new_identity <= 3 && p->alice.identity != new_identity;
}

bool can_use_tentacle_action(game* g, uint8_t player_id) {
    return g->players[player_id].character == 6;
}