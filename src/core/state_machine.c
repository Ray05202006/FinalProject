#include "../../API/architecture.h"
#include "game_engine.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../character/character_manager.h"

// ========== State Machine Implementation ==========

// Forward declarations for state handlers
bool validate_choose_move(game* g, void* input_data);
void process_choose_move_action(game* g, void* input_data);
enum state get_next_state_choose_move(game* g, void* input_data);

bool validate_use_atk(game* g, void* input_data);
void process_use_atk_action(game* g, void* input_data);
enum state get_next_state_use_atk(game* g, void* input_data);

bool validate_use_def(game* g, void* input_data);
void process_use_def_action(game* g, void* input_data);
enum state get_next_state_use_def(game* g, void* input_data);

bool validate_use_mov(game* g, void* input_data);
void process_use_mov_action(game* g, void* input_data);
enum state get_next_state_use_mov(game* g, void* input_data);

bool validate_use_skill(game* g, void* input_data);
void process_use_skill_action(game* g, void* input_data);
enum state get_next_state_use_skill(game* g, void* input_data);

bool validate_buy_card_type(game* g, void* input_data);
void process_buy_card_type_action(game* g, void* input_data);
enum state get_next_state_buy_card_type(game* g, void* input_data);

bool validate_remove_hg(game* g, void* input_data);
void process_remove_hg_action(game* g, void* input_data);
enum state get_next_state_remove_hg(game* g, void* input_data);

bool validate_choose_moving_dir(game* g, void* input_data);
void process_choose_moving_dir_action(game* g, void* input_data);
enum state get_next_state_choose_moving_dir(game* g, void* input_data);

bool validate_usebasic(game* g, void* input_data);
void process_usebasic_action(game* g, void* input_data);
enum state get_next_state_usebasic(game* g, void* input_data);

bool validate_use_metamorphosis(game* g, void* input_data);
void process_use_metamorphosis_action(game* g, void* input_data);
enum state get_next_state_use_metamorphosis(game* g, void* input_data);

// Initialize state machine with handlers
void init_state_machine(state_handler* state_handlers) {
    // Initialize all handlers to NULL first
    memset(state_handlers, 0, sizeof(state_handler) * (USE_METAMORPHOSIS + 1));
    
    // Setup CHOOSE_MOVE state handler
    state_handlers[CHOOSE_MOVE].current_state = CHOOSE_MOVE;
    state_handlers[CHOOSE_MOVE].validate_input = validate_choose_move;
    state_handlers[CHOOSE_MOVE].process_action = process_choose_move_action;
    state_handlers[CHOOSE_MOVE].get_next_state = get_next_state_choose_move;
    
    // Setup USE_ATK state handler
    state_handlers[USE_ATK].current_state = USE_ATK;
    state_handlers[USE_ATK].validate_input = validate_use_atk;
    state_handlers[USE_ATK].process_action = process_use_atk_action;
    state_handlers[USE_ATK].get_next_state = get_next_state_use_atk;
    
    // Setup USE_DEF state handler
    state_handlers[USE_DEF].current_state = USE_DEF;
    state_handlers[USE_DEF].validate_input = validate_use_def;
    state_handlers[USE_DEF].process_action = process_use_def_action;
    state_handlers[USE_DEF].get_next_state = get_next_state_use_def;
    
    // Setup USE_MOV state handler
    state_handlers[USE_MOV].current_state = USE_MOV;
    state_handlers[USE_MOV].validate_input = validate_use_mov;
    state_handlers[USE_MOV].process_action = process_use_mov_action;
    state_handlers[USE_MOV].get_next_state = get_next_state_use_mov;
    
    // Setup USE_SKILL state handler
    state_handlers[USE_SKILL].current_state = USE_SKILL;
    state_handlers[USE_SKILL].validate_input = validate_use_skill;
    state_handlers[USE_SKILL].process_action = process_use_skill_action;
    state_handlers[USE_SKILL].get_next_state = get_next_state_use_skill;
    
    // Setup BUY_CARD_TYPE state handler
    state_handlers[BUY_CARD_TYPE].current_state = BUY_CARD_TYPE;
    state_handlers[BUY_CARD_TYPE].validate_input = validate_buy_card_type;
    state_handlers[BUY_CARD_TYPE].process_action = process_buy_card_type_action;
    state_handlers[BUY_CARD_TYPE].get_next_state = get_next_state_buy_card_type;
    
    // Setup REMOVE_HG state handler (Focus function)
    state_handlers[REMOVE_HG].current_state = REMOVE_HG;
    state_handlers[REMOVE_HG].validate_input = validate_remove_hg;
    state_handlers[REMOVE_HG].process_action = process_remove_hg_action;
    state_handlers[REMOVE_HG].get_next_state = get_next_state_remove_hg;
    
    // Setup CHOOSE_MOVING_DIR state handler
    state_handlers[CHOOSE_MOVING_DIR].current_state = CHOOSE_MOVING_DIR;
    state_handlers[CHOOSE_MOVING_DIR].validate_input = validate_choose_moving_dir;
    state_handlers[CHOOSE_MOVING_DIR].process_action = process_choose_moving_dir_action;
    state_handlers[CHOOSE_MOVING_DIR].get_next_state = get_next_state_choose_moving_dir;

    // Setup USEBASIC state handler
    state_handlers[USEBASIC].current_state = USEBASIC;
    state_handlers[USEBASIC].validate_input = validate_usebasic;
    state_handlers[USEBASIC].process_action = process_usebasic_action;
    state_handlers[USEBASIC].get_next_state = get_next_state_usebasic;
    
    // Setup USE_METAMORPHOSIS state handler
    state_handlers[USE_METAMORPHOSIS].current_state = USE_METAMORPHOSIS;
    state_handlers[USE_METAMORPHOSIS].validate_input = NULL; // No input validation for now
    state_handlers[USE_METAMORPHOSIS].process_action = NULL; // No action processing for now
    state_handlers[USE_METAMORPHOSIS].get_next_state = NULL; // No next state for now

    //
    
    log_engine("State machine initialized");
}

// ========== CHOOSE_MOVE State Implementation ==========

bool validate_choose_move(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* move = (int32_t*)input_data;
    return (*move >= 0 && *move <= 10);
}

void process_choose_move_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* move = (int32_t*)input_data;
    log_engine("DEBUG: Received input_data at address %p", input_data);
    log_engine("DEBUG: Raw bytes: %02x %02x %02x %02x",
               ((unsigned char*)input_data)[0], ((unsigned char*)input_data)[1],
               ((unsigned char*)input_data)[2], ((unsigned char*)input_data)[3]);
    log_engine("DEBUG: Interpreted as int32_t: %d", *move);
    log_engine("Processing CHOOSE_MOVE action: %d", *move);
    
    // Store the move choice for next state determination
    // The actual processing happens in get_next_state
}

enum state get_next_state_choose_move(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVE;
    
    int32_t* move = (int32_t*)input_data;
    log_engine("DEBUG: get_next_state_choose_move received value: %d", *move);
    
    switch(*move) {
        case 0: return REMOVE_HG;      // Focus
        case 1: return USE_ATK;        // Use attack card
        case 2: return USE_DEF;        // Use defense card
        case 3: return USE_MOV;        // Use move card
        case 4: return USE_SKILL;      // Use skill card
        case 5: return CHOOSE_SPECIAL_CARD; // Use special card
        case 6: return BUY_CARD_TYPE;  // Buy card
        case 7: return USE_METAMORPHOSIS; // Metamorphosis
        case 8: // Character special move - depends on character
            // TODO: Implement character-specific states
            return CHOOSE_MOVE;
        case 9: return USE_POSION;     // Use poison (Snow White)
        case 10: // End turn
            next_turn();
            return CHOOSE_MOVE;
        default:
            return CHOOSE_MOVE;
    }
}

// ========== USE_ATK State Implementation ==========

bool validate_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_ATK (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's an attack card (1-based array access)
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_ATTACK && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not an attack or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_atk_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping attack card usage");
        
        // Check if we accumulated attack and if there's an enemy in range
        if (g->nowATK > 0) {
            int target_player_id = 1 - g->now_turn_player_id; // Always target opponent
            
            // Check if target is in range
            if (is_target_in_range(g, target_player_id)) {
                // Execute attack directly
                player* target = &g->players[target_player_id];
                log_engine("Enemy in range - applying damage: ATK %d vs DEF %d", g->nowATK, target->defense);
                
                // Calculate and apply damage
                int final_damage = calculate_final_damage(g->nowATK, target->defense);
                g->totalDamage = final_damage;
                
                if (final_damage > 0) {
                    apply_damage_to_player(g, target_player_id, final_damage);
                } else {
                    log_engine("Attack blocked by defense, no damage dealt");
                }
                
                // Reset attack and defense values after combat
                g->nowATK = 0;
                target->defense = 0; // Defense is consumed after being used
                
                log_engine("Combat resolved - damage: %d, target life: %d", final_damage, target->life);
                
                // Check for game end condition
                check_game_end_condition();
            } else {
                log_engine("No enemy in attack range - attack cancelled");
                g->nowATK = 0; // Reset attack since no valid target
            }
        }
        return;
    }
    
    // Get card from hand (1-based array access)
    int32_t card_id = current_player->hand.array[*card_index];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using attack card %d: %d", card_id, current_player->energy);
    
    // Add to attack value
    g->nowATK += get_card_attack_value_real(card_id);
    
    // Move card from hand to usecards
    pushbackVector(&current_player->usecards, card_id);
    
    // Remove from hand (1-based: shift elements from card_index position)
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Energy system integration for attack cards
    uint8_t card_value = get_card_level(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration added for attack card - energy gained from card value: %d", card_value);
    
    log_engine("Used attack card %d, total ATK: %d", card_id, g->nowATK);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using attack card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return USE_ATK;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Player chose to stop using attack cards
        // Combat is already resolved in process_use_atk_action, so return to main menu
        return CHOOSE_MOVE;
    }
    
    // Continue using attack cards
    return USE_ATK;
}

// ========== USE_DEF State Implementation ==========

bool validate_use_def(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_DEF (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a defense card
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_DEFENSE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a defense or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_def_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping defense card usage");
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using defense card %d: %d", card_id, current_player->energy);
    
    g->nowDEF += get_card_defense_value_real(card_id);
    current_player->defense += get_card_defense_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // DEBUG: Log if energy functions are being called
    log_engine("DEBUG: About to call energy functions for defense card");
    
    // Energy system integration for defense cards - BUG FIX
    uint8_t card_value = get_card_level(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration FIXED - energy gained from card value: %d", card_value);
    
    log_engine("Used defense card %d, total DEF: %d, total energy: %d", card_id, g->nowDEF, current_player->energy);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using defense card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_def(game* g, void* input_data) {
    if (!g || !input_data) return USE_DEF;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        return CHOOSE_MOVE;
    }
    
    return USE_DEF;
}

// ========== USE_MOV State Implementation ==========

bool validate_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_MOV (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a move card
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_MOVE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a move or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_mov_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping move card usage");
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using move card %d: %d", card_id, current_player->energy);
    
    g->nowMOV += get_card_move_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Energy system integration for move cards
    uint8_t card_value = get_card_level(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration added for move card - energy gained from card value: %d", card_value);
    
    log_engine("Used move card %d, total MOV: %d", card_id, g->nowMOV);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using move card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return USE_MOV;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Check if movement direction selection is needed
        if (g->nowMOV > 0) {
            // Player has movement points, need to choose direction
            return CHOOSE_MOVING_DIR;
        } else {
            // No movement points, return to main menu
            return CHOOSE_MOVE;
        }
    }
    
    return USE_MOV;
}

// ========== USE_SKILL State Implementation ==========

bool validate_use_skill(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    // Total skill cards = attackSkill + defenseSkill + moveSkill
    int total_skill_cards = current_player->attackSkill.SIZE + 
                           current_player->defenseSkill.SIZE + 
                           current_player->moveSkill.SIZE;
    
    if (*card_index < 1 || *card_index > total_skill_cards) {
        log_engine("Invalid skill card index %d (total skill cards: %d)", *card_index, total_skill_cards);
        return false;
    }
    
    return true;
}

void process_use_skill_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Should not be 0 here, stopping skill card usage");
        return;
    }
    
    // Get card ID from hand
    int32_t card_id = -1;
    if(current_player->hand.SIZE > 0) card_id = current_player->hand.array[*card_index];
    
    if (card_id != -1) {
        // First, add skill card to usecards (this makes it the "previous card" for effects)
        pushbackVector(&current_player->usecards, card_id);
        
        // Remove from hand
        eraseVector(&current_player->hand, *card_index);
        
        // Update nowUsingCardID
        g->nowUsingCardID = card_id;
        
        // Execute card effect using unified system
        card_effect_result result = execute_card_effect(g, g->now_turn_player_id, card_id, 
                                                       1 - g->now_turn_player_id, NULL);
        
        if (result.success) {
            log_engine("Skill card ID %d executed successfully: %d damage, %d healing, %d energy consumed", 
                       card_id, result.damage_dealt, result.healing_done, result.energy_consumed);
        } else {
            log_engine("Card effect execution failed: %s", result.error_message ? result.error_message : "Unknown error");
            return; // Stop processing if card effect failed
        }
        
        log_engine("Skill card ID %d used from hand", card_id);
    }
}

enum state get_next_state_use_skill(game* g, void* input_data) {
    if (!g || !input_data) return USE_SKILL;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        return CHOOSE_MOVE;
    }
    
    return USEBASIC;
}

// ========== BUY_CARD_TYPE State Implementation ==========

bool validate_buy_card_type(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_type = (int32_t*)input_data;
    
    // Valid card types: -3 to -1 for skill cards, 1-10 for basic cards, 0 for cancel
    return ((*card_type >= -3 && *card_type <= -1) || 
            (*card_type >= 1 && *card_type <= 10) || 
            (*card_type == 0));
}

void process_buy_card_type_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_type = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_type == 0) {
        log_engine("Canceling card purchase");
        return;
    }
    
    log_engine("Processing BUY_CARD_TYPE action: type %d", *card_type);
    
    // Handle basic card purchase (1-10)
    if (*card_type >= 1 && *card_type <= 10) {
        int type_index, level_index;
        
        // Map card_type to deck indices
        if (*card_type >= 1 && *card_type <= 3) {
            // Attack cards: 1=LV1, 2=LV2, 3=LV3
            type_index = 0; // Attack
            level_index = *card_type - 1;
        } else if (*card_type >= 4 && *card_type <= 6) {
            // Defense cards: 4=LV1, 5=LV2, 6=LV3
            type_index = 1; // Defense
            level_index = *card_type - 4;
        } else if (*card_type >= 7 && *card_type <= 9) {
            // Move cards: 7=LV1, 8=LV2, 9=LV3
            type_index = 2; // Move
            level_index = *card_type - 7;
        } else if (*card_type == 10) {
            // General card
            type_index = 3; // General
            level_index = 0; // Only level 1
        } else {
            log_engine("Invalid basic card type: %d", *card_type);
            return;
        }
        
        if (g->basicBuyDeck[type_index][level_index].SIZE > 0) {
            // Get the card from the buy deck
            int32_t bought_card = g->basicBuyDeck[type_index][level_index].array[g->basicBuyDeck[type_index][level_index].SIZE - 1];
            g->basicBuyDeck[type_index][level_index].SIZE--;
            
            // Add to player's graveyard (common practice in deck builders)
            pushbackVector(&current_player->graveyard, bought_card);
            
            log_engine("Bought card ID %d (input %d), added to graveyard", bought_card, *card_type);
        } else {
            log_engine("No cards available for type %d (basicBuyDeck[%d][%d] is empty)", *card_type, type_index, level_index);
        }
    }
    // Handle skill card purchase (-3 to -1)
    else if (*card_type >= -3 && *card_type <= -1) {
        switch (*card_type)  // Using switch for clarity
        {   
        case -1: // Attack skill
            if(g->players[g->now_turn_player_id].attackSkill.SIZE > 0) {
                int32_t bought_card = popup_vector(&g->players[g->now_turn_player_id].attackSkill);
                pushbackVector(&current_player->graveyard, bought_card);
                log_engine("Bought attack skill card ID %d, added to graveyard", bought_card);
            } else {
                log_engine("No attack skill cards available");
            }
            break;
        case -2: // Defense skill
            if(g->players[g->now_turn_player_id].defenseSkill.SIZE > 0) {
                int32_t bought_card = popup_vector(&g->players[g->now_turn_player_id].defenseSkill);
                pushbackVector(&current_player->graveyard, bought_card);
                log_engine("Bought defense skill card ID %d, added to graveyard", bought_card);
            } else {
                log_engine("No defense skill cards available");
            }
            break;
        case -3: // Move skill
            if(g->players[g->now_turn_player_id].moveSkill.SIZE > 0) {
                int32_t bought_card = popup_vector(&g->players[g->now_turn_player_id].moveSkill);
                pushbackVector(&current_player->graveyard, bought_card);
                log_engine("Bought move skill card ID %d, added to graveyard", bought_card);
            } else {
                log_engine("No move skill cards available");
            }
            break;
        default:
            break;
        }
    }
}

enum state get_next_state_buy_card_type(game* g, void* input_data) {
    if (!g || !input_data) return BUY_CARD_TYPE;
    
    int32_t* card_type = (int32_t*)input_data;
    
    if (*card_type == 0) {
        // Cancel purchase, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After buying a card, return to main menu
    return CHOOSE_MOVE;
}

// ========== REMOVE_HG State Implementation (Focus Function) ==========

bool validate_remove_hg(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means cancel
    
    // Check if this is the first action of the turn - Focus can only be used as first action
    // Remove first_action_of_turn check - not in architecture
    if (false) { // Always skip this block
        log_engine("Focus operation rejected: not the first action of the turn");
        return false;
    }
    
    if (*card_index > 0) {
        // Positive: remove from hand (1-based index)
        return (*card_index <= (int32_t)current_player->hand.SIZE);
    } else {
        // Negative: remove from graveyard (1-based index)
        int graveyard_index = -(*card_index);
        return (graveyard_index <= (int32_t)current_player->graveyard.SIZE);
    }
}

void process_remove_hg_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Canceling Focus action");
        return;
    }
    
    log_engine("Processing REMOVE_HG (Focus) action: index %d", *card_index);
    
    if (*card_index > 0) {
        // Remove from hand (positive index, 1-based)
        int hand_index = *card_index - 1; // Convert to 0-based
        int32_t removed_card = current_player->hand.array[hand_index];
        
        // Shift remaining cards down
        for (int i = hand_index; i < (int)current_player->hand.SIZE - 1; i++) {
            current_player->hand.array[i] = current_player->hand.array[i + 1];
        }
        current_player->hand.SIZE--;
        
        log_engine("Focused (removed) card ID %d from hand", removed_card);
    } else {
        // Remove from graveyard (negative index, 1-based)
        int graveyard_index = (-(*card_index)) - 1; // Convert to 0-based
        int32_t removed_card = current_player->graveyard.array[graveyard_index];
        
        // Shift remaining cards down
        for (int i = graveyard_index; i < (int)current_player->graveyard.SIZE - 1; i++) {
            current_player->graveyard.array[i] = current_player->graveyard.array[i + 1];
        }
        current_player->graveyard.SIZE--;
        
        log_engine("Focused (removed) card ID %d from graveyard", removed_card);
    }
}

enum state get_next_state_remove_hg(game* g, void* input_data) {
    if (!g || !input_data) return REMOVE_HG;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Cancel, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After successfully focusing a card, end the turn and switch to next player
    next_turn();
    
    // Return CHOOSE_MOVE state for the next player
    return CHOOSE_MOVE;
}

// ========== Position System Helper Functions ==========

// Convert linear coordinates to 1D grid position (1-9)
int coordinates_to_position(uint8_t x, uint8_t y) {
    return x + 1; // Linear grid: x=0 is position 1, x=1 is position 2, etc.
}

// Note: position_to_coordinates and calculate_distance removed as unused

// Check if a position is valid (within bounds)
bool is_valid_position(uint8_t x, uint8_t y) {
    return (x <= 8 && y == 0); // Linear grid: x=0-8, y always 0 for 1v1 mode
}

// ========== CHOOSE_MOVING_DIR State Implementation ==========

bool validate_choose_moving_dir(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* direction = (int8_t*)input_data;
    // Valid directions: 0 (left) or 1 (right)
    if (*direction != 0 && *direction != 1) return false;
    
    // Check if the move would result in collision with opponent
    player* current_player = &g->players[g->now_turn_player_id];
    player* opponent = &g->players[1 - g->now_turn_player_id];
    
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    
    // Calculate final position after movement
    for (int i = 0; i < g->nowMOV; i++) {
        if (*direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
            } else {
                break; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
            } else {
                break; // Can't move further right
            }
        }
    }
    
    // Check if final position would collide with opponent
    if (opponent->locate[0] == new_x && opponent->locate[1] == new_y) {
        log_engine("Move direction %d blocked: target position (%d,%d) occupied by opponent", 
                   *direction, new_x, new_y);
        return false;
    }
    
    return true;
}

void process_choose_moving_dir_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* direction = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    log_engine("Processing CHOOSE_MOVING_DIR action: direction %d, MOV: %d", *direction, g->nowMOV);
    
    // Calculate new position based on direction and movement points
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    int moves_made = 0;
    
    // Move based on direction and available movement points
    for (int i = 0; i < g->nowMOV; i++) {
        if (*direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
                moves_made++;
            } else {
                log_engine("Can't move further left from position (%d,%d)", new_x, new_y);
                break; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
                moves_made++;
            } else {
                log_engine("Can't move further right from position (%d,%d)", new_x, new_y);
                break; // Can't move further right
            }
        }
    }
    
    // Update position (validation already confirmed this is safe)
    current_player->locate[0] = new_x;
    current_player->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(current_x, current_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    if (moves_made > 0) {
        log_engine("Player %d moved from position %d (%d,%d) to position %d (%d,%d), used %d/%d MOV", 
                  g->now_turn_player_id, old_pos, current_x, current_y, new_pos, new_x, new_y, moves_made, g->nowMOV);
    } else {
        log_engine("Player %d couldn't move from position %d (%d,%d) - blocked by boundary", 
                  g->now_turn_player_id, old_pos, current_x, current_y);
    }
    
    // Reset movement points after using them
    g->nowMOV = 0;
}

enum state get_next_state_choose_moving_dir(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVING_DIR;
    
    // After processing movement, return to main menu
    return CHOOSE_MOVE;
}

// ========== USEBASIC State Implementation ==========

bool validate_usebasic(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Should not be 0 here");
        return false;
    }

    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USEBASIC (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a basic card
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    card_type type_ref = get_card_type(g->nowUsingCardID);
    
    if (type != type_ref - 4 && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a %d or general card (type: %d)", card_id, type_ref, type);
        return false;
    }
    
    return true;
}
void process_usebasic_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index < 0 || *card_index >= current_player->hand.SIZE) {
        log_engine("Invalid card index %d for basic card usage", *card_index);
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index];
    
    if (card_id != -1) {
        // First, add basic card to usecards (this makes it the "previous card" for future effects)
        pushbackVector(&current_player->usecards, card_id);
        
        // Remove from hand
        eraseVector(&current_player->hand, *card_index);
        
        // Update nowUsingCardID
        g->nowUsingCardID = card_id;
        
        // Use unified basic card system with energy integration
        use_basic_card_with_energy(g, g->now_turn_player_id, card_id);
        
        log_engine("Basic card ID %d used from hand", card_id);
    }
}
enum state get_next_state_usebasic(game* g, void* input_data) {
    if (!g || !input_data) return USEBASIC;
    
    int32_t* card_index = (int32_t*)input_data;
    
    // 特例處理

    // return to main menu
    return CHOOSE_MOVE;
}
// ========== USE_METAMORPHOSIS State Implementation ==========
bool validate_use_metamorphosis(game* g, void* input_data) {
    // No input validation needed for now
    return true;
}
void process_use_metamorphosis_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Metamorphosis logic: transform player into a different state
    // For now, just log the action
    log_engine("Processing USE_METAMORPHOSIS action for player %d", g->now_turn_player_id);
    
    // Example transformation: reset all values to 0
    g->nowATK = 0;
    g->nowDEF = 0;
    g->nowMOV = 0;
    
    // Reset player's position (optional)
    current_player->locate[0] = 0; // Reset to starting position
    current_player->locate[1] = 0; // Reset to starting position
    
    log_engine("Player %d transformed - ATK: %d, DEF: %d, MOV: %d, position: (%d,%d)", 
               g->now_turn_player_id, g->nowATK, g->nowDEF, g->nowMOV, 
               current_player->locate[0], current_player->locate[1]);
}
enum state get_next_state_use_metamorphosis(game* g, void* input_data) {
    // No next state for now, just return to main menu
    return CHOOSE_MOVE;
}