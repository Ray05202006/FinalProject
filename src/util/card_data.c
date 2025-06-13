#include "card_data.h"
#include "json_parser.h"
#include "../core/game_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Card data storage
card_data basic_cards[50];
card_data skill_cards[200];
card_data special_cards[50];
card_data transformation_cards[100];
int basic_card_count = 0;
int skill_card_count = 0;
int special_card_count = 0;
int transformation_card_count = 0;

// Note: JSON parsing functions removed as unused (hardcoded card data used instead)

// Initialize card data from JSON file
bool init_card_data() {
    // Debug: log initialization start
    FILE* debug_file = fopen("card_debug.log", "w");
    if (debug_file) {
        fprintf(debug_file, "INIT: Starting card data initialization\n");
        fclose(debug_file);
    }
    
    FILE* file = fopen("assets/cardData.json", "r");
    if (!file) {
        printf("[CARD_DATA] Error: Could not open cardData.json\n");
        debug_file = fopen("card_debug.log", "a");
        if (debug_file) {
            fprintf(debug_file, "ERROR: Could not open cardData.json\n");
            fclose(debug_file);
        }
        return false;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    debug_file = fopen("card_debug.log", "a");
    if (debug_file) {
        fprintf(debug_file, "INIT: JSON file size: %ld bytes\n", file_size);
        fclose(debug_file);
    }
    
    // Read file content
    char* json_content = malloc(file_size + 1);
    fread(json_content, 1, file_size, file);
    json_content[file_size] = '\0';
    fclose(file);
    
    // Parse JSON content
    parse_card_data_from_json(json_content);
    
    free(json_content);
    
    printf("[CARD_DATA] Loaded %d basic cards, %d skill cards, %d special cards, %d transformation cards\n",
           basic_card_count, skill_card_count, special_card_count, transformation_card_count);
    
    debug_file = fopen("card_debug.log", "a");
    if (debug_file) {
        fprintf(debug_file, "INIT: Loaded %d basic cards, %d skill cards, %d special cards, %d transformation cards\n", 
                basic_card_count, skill_card_count, special_card_count, transformation_card_count);
        fclose(debug_file);
    }
    
    return true;
}

// Get card data by ID (internal use only)
static card_data* get_card_data(int32_t card_id) {
    // Search in basic cards
    for (int i = 0; i < basic_card_count; i++) {
        if (basic_cards[i].id == card_id) {
            return &basic_cards[i];
        }
    }
    
    // Search in skill cards
    for (int i = 0; i < skill_card_count; i++) {
        if (skill_cards[i].id == card_id) {
            return &skill_cards[i];
        }
    }
    
    // Search in special cards
    for (int i = 0; i < special_card_count; i++) {
        if (special_cards[i].id == card_id) {
            return &special_cards[i];
        }
    }
    
    // Search in transformation cards
    for (int i = 0; i < transformation_card_count; i++) {
        if (transformation_cards[i].id == card_id) {
            return &transformation_cards[i];
        }
    }
    
    return NULL;
}

// Get card attack value
int get_card_attack_value_real(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->attack_value : 0;
}

// Get card defense value
int get_card_defense_value_real(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->defense_value : 0;
}

// Get card move value
int get_card_move_value_real(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->move_value : 0;
}

// Get card type
card_type get_card_type(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->type : CARD_TYPE_UNKNOWN;
}

// Get card name
const char* get_card_name(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->name : "Unknown Card";
}

// Get card effect description
const char* get_card_effect(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->effect : "No effect description available";
}

// Get card level
int get_card_level(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->level : 0;
}

// Get card buy cost
int get_card_buy_cost(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->buy_cost : 0;
}

// Get card energy cost
int get_card_energy_cost(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->energy_cost : 0;
}

// Get all cards of specific type and level for basic buy deck
void get_basic_cards_by_type_level(card_type type, int level, int32_t* result, int* count) {
    *count = 0;
    // Debug: write to a debug file since printf might not work in TUI mode
    FILE* debug_file = fopen("card_debug.log", "a");
    if (debug_file) {
        fprintf(debug_file, "DEBUG: Searching for type %d, level %d among %d basic cards\n", type, level, basic_card_count);
    }
    
    for (int i = 0; i < basic_card_count && *count < 3; i++) {
        if (debug_file) {
            fprintf(debug_file, "DEBUG: Card %d - ID=%d, type=%d, level=%d\n", i, basic_cards[i].id, basic_cards[i].type, basic_cards[i].level);
        }
        if (basic_cards[i].type == type && basic_cards[i].level == level) {
            result[(*count)++] = basic_cards[i].id;
            if (debug_file) {
                fprintf(debug_file, "DEBUG: Found matching card ID %d\n", basic_cards[i].id);
            }
        }
    }
    if (debug_file) {
        fprintf(debug_file, "DEBUG: Found %d cards of type %d level %d\n", *count, type, level);
        fclose(debug_file);
    }
}

// Calculate the O value for card effects
int calculate_o_value(int32_t card_id) {
    // O represents the level of the basic card being used
    // For basic cards (attack, defense, move, general), return the card's level
    // For non-basic cards, return 0
    
    if (card_id == 0) {
        // No card is being used
        return 0;
    }
    
    card_data* card = get_card_data(card_id);
    if (!card) {
        // Invalid card ID
        return 0;
    }
    
    // Check if this is a basic card type that contributes to O value
    log_engine("DEBUG: calculate_o_value for card ID %d, type: %d", card_id, card->type);
    switch (card->type) {
        case CARD_TYPE_ATTACK:
        case CARD_TYPE_DEFENSE:
        case CARD_TYPE_MOVE:
        case CARD_TYPE_GENERAL:
            // For basic cards, O represents their level
            log_engine("DEBUG: O value for card ID %d is its level: %d", card_id, card->level);
            return card->level;
        default:
            // For skill cards and other card types, O value is 0
            log_engine("DEBUG: O value for card ID %d (non-basic card): 0", card_id);
            return 0;
    }
}