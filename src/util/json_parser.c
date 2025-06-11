#include "json_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// External references to card data arrays
extern card_data basic_cards[];
extern card_data skill_cards[];
extern int basic_card_count;
extern int skill_card_count;

// Helper function to find string value in JSON
char* find_json_string_value(const char* json, const char* key) {
    char search_pattern[64];
    snprintf(search_pattern, sizeof(search_pattern), "\"%s\":", key);
    
    char* start = strstr(json, search_pattern);
    if (!start) return NULL;
    
    start = strchr(start + strlen(search_pattern), '"');
    if (!start) return NULL;
    start++; // Skip opening quote
    
    char* end = strchr(start, '"');
    if (!end) return NULL;
    
    int length = end - start;
    char* result = malloc(length + 1);
    strncpy(result, start, length);
    result[length] = '\0';
    
    return result;
}

// Helper function to find integer value in JSON
int find_json_int_value(const char* json, const char* key) {
    char search_pattern[64];
    snprintf(search_pattern, sizeof(search_pattern), "\"%s\":", key);
    
    char* start = strstr(json, search_pattern);
    if (!start) return 0;
    
    start += strlen(search_pattern);
    while (*start == ' ' || *start == '\t') start++; // Skip whitespace
    
    return atoi(start);
}

// Helper function to find array start in JSON
char* find_json_array_start(const char* json, const char* key) {
    char search_pattern[64];
    snprintf(search_pattern, sizeof(search_pattern), "\"%s\":", key);
    
    char* start = strstr(json, search_pattern);
    if (!start) return NULL;
    
    return strchr(start + strlen(search_pattern), '[');
}

// Helper function to find next JSON object
char* find_next_json_object(const char* json_start) {
    return strchr(json_start, '{');
}

// Convert string to card_type enum
static card_type parse_card_type(const char* type_str) {
    if (!type_str) return CARD_TYPE_UNKNOWN;
    
    if (strcmp(type_str, "attack") == 0) return CARD_TYPE_ATTACK;
    if (strcmp(type_str, "defense") == 0) return CARD_TYPE_DEFENSE;
    if (strcmp(type_str, "move") == 0) return CARD_TYPE_MOVE;
    if (strcmp(type_str, "general") == 0) return CARD_TYPE_GENERAL;
    if (strcmp(type_str, "skill_attack") == 0) return CARD_TYPE_SKILL_ATTACK;
    if (strcmp(type_str, "skill_defense") == 0) return CARD_TYPE_SKILL_DEFENSE;
    if (strcmp(type_str, "skill_move") == 0) return CARD_TYPE_SKILL_MOVE;
    if (strcmp(type_str, "special") == 0) return CARD_TYPE_SPECIAL;
    if (strcmp(type_str, "poison") == 0) return CARD_TYPE_POISON;
    if (strcmp(type_str, "match") == 0) return CARD_TYPE_MATCH;
    if (strcmp(type_str, "metamorphosis") == 0) return CARD_TYPE_METAMORPHOSIS;
    
    return CARD_TYPE_UNKNOWN;
}

// Parse a single card from JSON object
static void parse_single_card(const char* card_json, card_type type, bool is_basic) {
    card_data card = {0};
    
    // Parse required fields
    card.id = find_json_int_value(card_json, "id");
    
    char* name = find_json_string_value(card_json, "name");
    if (name) {
        strncpy(card.name, name, sizeof(card.name) - 1);
        free(name);
    }
    
    char* effect = find_json_string_value(card_json, "effect");
    if (effect) {
        strncpy(card.effect, effect, sizeof(card.effect) - 1);
        free(effect);
    }
    
    card.level = find_json_int_value(card_json, "level");
    
    // Parse type from JSON instead of using parameter
    char* type_str = find_json_string_value(card_json, "type");
    if (type_str) {
        card.type = parse_card_type(type_str);
        free(type_str);
    } else {
        // Fallback to parameter type if JSON doesn't have type field
        card.type = type;
    }
    
    // Parse values based on card type
    if (is_basic) {
        card.attack_value = find_json_int_value(card_json, "attack_value");
        card.defense_value = find_json_int_value(card_json, "defense_value");
        card.move_value = find_json_int_value(card_json, "move_value");
        card.energy_cost = find_json_int_value(card_json, "energy_cost");
        card.buy_cost = find_json_int_value(card_json, "buy_cost");
        
        if (basic_card_count < 50) {
            basic_cards[basic_card_count++] = card;
        }
    } else {
        // For skill cards, use different field names
        card.attack_value = find_json_int_value(card_json, "base_damage");
        card.defense_value = 0; // Skill cards typically don't have defense
        card.move_value = find_json_int_value(card_json, "range");
        card.energy_cost = 0;
        card.buy_cost = find_json_int_value(card_json, "cost");
        
        if (skill_card_count < 200) {
            skill_cards[skill_card_count++] = card;
        }
    }
}

// Parse an array of cards from JSON
static void parse_card_array(const char* array_start, card_type type, bool is_basic) {
    char* current_pos = strchr(array_start, '[');
    if (!current_pos) return;
    
    current_pos++; // Skip '['
    
    while ((current_pos = find_next_json_object(current_pos)) != NULL) {
        char* card_end = strchr(current_pos, '}');
        if (!card_end) break;
        
        // Extract card data
        int length = card_end - current_pos + 1;
        if (length <= 0 || length > 2048) { // Reasonable size limit
            current_pos = card_end + 1;
            continue;
        }
        
        char* card_json = malloc(length + 1);
        if (!card_json) {
            current_pos = card_end + 1;
            continue;
        }
        
        strncpy(card_json, current_pos, length);
        card_json[length] = '\0';
        
        // Parse individual card
        parse_single_card(card_json, type, is_basic);
        
        free(card_json);
        current_pos = card_end + 1;
    }
}

// Parse basic cards section
static void parse_basic_cards_from_json(const char* json_section) {
    // Find the start of basic_cards object
    char* basic_cards_obj = strstr(json_section, "\"basic_cards\":");
    if (!basic_cards_obj) {
        return;
    }
    
    // Parse attack cards - look within basic_cards object
    char* attack_start = strstr(basic_cards_obj, "\"attack\":");
    if (attack_start) {
        parse_card_array(attack_start, CARD_TYPE_ATTACK, true);
    }
    
    // Parse defense cards - look within basic_cards object
    char* defense_start = strstr(basic_cards_obj, "\"defense\":");
    if (defense_start) {
        parse_card_array(defense_start, CARD_TYPE_DEFENSE, true);
    }
    
    // Parse move cards - look within basic_cards object
    char* move_start = strstr(basic_cards_obj, "\"move\":");
    if (move_start) {
        parse_card_array(move_start, CARD_TYPE_MOVE, true);
    }
    
    // Parse general cards - look within basic_cards object
    char* general_start = strstr(basic_cards_obj, "\"general\":");
    if (general_start) {
        parse_card_array(general_start, CARD_TYPE_GENERAL, true);
    }
}

// Parse skill cards section
static void parse_skill_cards_from_json(const char* json_section) {
    // Find characters array
    char* characters_start = strstr(json_section, "\"characters\":");
    if (!characters_start) return;
    
    // Parse each character's skills
    char* current_pos = characters_start;
    while ((current_pos = find_next_json_object(current_pos)) != NULL) {
        char* character_end = strchr(current_pos, '}');
        if (!character_end) break;
        
        // Find attack skills
        char* attack_skills = strstr(current_pos, "\"attack\":");
        if (attack_skills && attack_skills < character_end) {
            parse_card_array(attack_skills, CARD_TYPE_SKILL_ATTACK, false);
        }
        
        // Find defense skills
        char* defense_skills = strstr(current_pos, "\"defense\":");
        if (defense_skills && defense_skills < character_end) {
            parse_card_array(defense_skills, CARD_TYPE_SKILL_DEFENSE, false);
        }
        
        // Find move skills
        char* move_skills = strstr(current_pos, "\"move\":");
        if (move_skills && move_skills < character_end) {
            parse_card_array(move_skills, CARD_TYPE_SKILL_MOVE, false);
        }
        
        current_pos = character_end + 1;
    }
}

// Main JSON parsing function
bool parse_card_data_from_json(const char* json_content) {
    basic_card_count = 0;
    skill_card_count = 0;
    
    // Find the start of each card array
    char* basic_cards_start = strstr(json_content, "\"basic_cards\":");
    char* skill_cards_start = strstr(json_content, "\"skill_cards\":");
    
    if (basic_cards_start) {
        parse_basic_cards_from_json(basic_cards_start);
        printf("[JSON_PARSER] Parsed %d basic cards\n", basic_card_count);
    }
    
    if (skill_cards_start) {
        parse_skill_cards_from_json(skill_cards_start);
        printf("[JSON_PARSER] Parsed %d skill cards\n", skill_card_count);
    }
    
    return (basic_card_count > 0 || skill_card_count > 0);
}