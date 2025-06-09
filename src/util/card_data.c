#include "card_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Card data storage
static card_data basic_cards[50];
static card_data skill_cards[200];
static card_data special_cards[50];
static int basic_card_count = 0;
static int skill_card_count = 0;
static int special_card_count = 0;

// Simple JSON parsing helper functions
char* find_json_value(const char* json, const char* key) {
    char search_pattern[256];
    snprintf(search_pattern, sizeof(search_pattern), "\"%s\":", key);
    
    char* pos = strstr(json, search_pattern);
    if (!pos) return NULL;
    
    pos += strlen(search_pattern);
    
    // Skip whitespace
    while (*pos == ' ' || *pos == '\t' || *pos == '\n') pos++;
    
    if (*pos == '"') {
        pos++; // Skip opening quote
        char* start = pos;
        while (*pos && *pos != '"') pos++;
        if (*pos == '"') {
            // Allocate memory for the result. Caller is responsible for freeing this memory to avoid leaks.
            char* result = malloc(pos - start + 1);
            strncpy(result, start, pos - start);
            result[pos - start] = '\0';
            return result;
        }
    } else {
        char* start = pos;
        while (*pos && *pos != ',' && *pos != '}' && *pos != ']') pos++;
        char* result = malloc(pos - start + 1);
        strncpy(result, start, pos - start);
        result[pos - start] = '\0';
        return result;
    }
    
    return NULL;
}

// Initialize card data from JSON file
bool init_card_data() {
    FILE* file = fopen("assets/cardData.json", "r");
    if (!file) {
        printf("[CARD_DATA] Error: Could not open cardData.json\n");
        return false;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Read file content
    char* json_content = malloc(file_size + 1);
    fread(json_content, 1, file_size, file);
    json_content[file_size] = '\0';
    fclose(file);
    
    // Parse basic cards (simplified parsing for now)
    // For demonstration, we'll hardcode the basic card data
    
    // Attack cards
    basic_cards[basic_card_count++] = (card_data){1, "LV1攻擊牌", 1, CARD_TYPE_ATTACK, 1, 0, 0, 0, 0};
    basic_cards[basic_card_count++] = (card_data){2, "LV2攻擊牌", 2, CARD_TYPE_ATTACK, 2, 0, 0, 0, 2};
    basic_cards[basic_card_count++] = (card_data){3, "LV3攻擊牌", 3, CARD_TYPE_ATTACK, 3, 0, 0, 0, 4};
    
    // Defense cards
    basic_cards[basic_card_count++] = (card_data){4, "LV1防禦牌", 1, CARD_TYPE_DEFENSE, 0, 1, 0, 0, 0};
    basic_cards[basic_card_count++] = (card_data){5, "LV2防禦牌", 2, CARD_TYPE_DEFENSE, 0, 2, 0, 0, 2};
    basic_cards[basic_card_count++] = (card_data){6, "LV3防禦牌", 3, CARD_TYPE_DEFENSE, 0, 3, 0, 0, 4};
    
    // Move cards
    basic_cards[basic_card_count++] = (card_data){7, "LV1移動牌", 1, CARD_TYPE_MOVE, 0, 0, 1, 0, 0};
    basic_cards[basic_card_count++] = (card_data){8, "LV2移動牌", 2, CARD_TYPE_MOVE, 0, 0, 2, 0, 2};
    basic_cards[basic_card_count++] = (card_data){9, "LV3移動牌", 3, CARD_TYPE_MOVE, 0, 0, 3, 0, 4};
    
    // General card
    basic_cards[basic_card_count++] = (card_data){10, "通用牌", 1, CARD_TYPE_GENERAL, 1, 1, 1, 0, 1};
    
    // Little Red Hood skills (example)
    skill_cards[skill_card_count++] = (card_data){11, "快速射擊", 1, CARD_TYPE_SKILL_ATTACK, 1, 0, 0, 0, 0};
    skill_cards[skill_card_count++] = (card_data){12, "精準射擊", 2, CARD_TYPE_SKILL_ATTACK, 2, 0, 0, 0, 2};
    skill_cards[skill_card_count++] = (card_data){13, "致命狙擊", 3, CARD_TYPE_SKILL_ATTACK, 3, 0, 0, 0, 4};
    
    free(json_content);
    
    printf("[CARD_DATA] Loaded %d basic cards, %d skill cards, %d special cards\n", 
           basic_card_count, skill_card_count, special_card_count);
    
    return true;
}

// Get card data by ID
card_data* get_card_data(int32_t card_id) {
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

// Get card buy cost
int get_card_buy_cost(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->buy_cost : 0;
}

// Get card type
card_type get_card_type(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->type : CARD_TYPE_UNKNOWN;
}

// Get card level
int get_card_level(int32_t card_id) {
    card_data* card = get_card_data(card_id);
    return card ? card->level : 0;
}

// Check if card is basic type
bool is_basic_card(int32_t card_id) {
    card_type type = get_card_type(card_id);
    return (type == CARD_TYPE_ATTACK || type == CARD_TYPE_DEFENSE || 
            type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL);
}

// Check if card is skill type
bool is_skill_card(int32_t card_id) {
    card_type type = get_card_type(card_id);
    return (type == CARD_TYPE_SKILL_ATTACK || type == CARD_TYPE_SKILL_DEFENSE || 
            type == CARD_TYPE_SKILL_MOVE);
}

// Get all cards of specific type and level for basic buy deck
void get_basic_cards_by_type_level(card_type type, int level, int32_t* result, int* count) {
    *count = 0;
    for (int i = 0; i < basic_card_count; i++) {
        if (basic_cards[i].type == type && basic_cards[i].level == level) {
            result[(*count)++] = basic_cards[i].id;
        }
    }
}