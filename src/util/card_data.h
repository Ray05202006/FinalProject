#ifndef CARD_DATA_H
#define CARD_DATA_H

#include <stdint.h>
#include <stdbool.h>

// Card type enumeration
typedef enum {
    CARD_TYPE_UNKNOWN = 0,
    CARD_TYPE_ATTACK = 1,
    CARD_TYPE_DEFENSE = 2,
    CARD_TYPE_MOVE = 3,
    CARD_TYPE_GENERAL = 4,
    CARD_TYPE_SKILL_ATTACK = 5,
    CARD_TYPE_SKILL_DEFENSE = 6,
    CARD_TYPE_SKILL_MOVE = 7,
    CARD_TYPE_SPECIAL = 8,
    CARD_TYPE_POISON = 9,
    CARD_TYPE_MATCH = 10,
    CARD_TYPE_METAMORPHOSIS = 11
} card_type;

// Card data structure
typedef struct {
    int32_t id;
    char name[64];
    char effect[512];
    int level;
    card_type type;
    int attack_value;
    int defense_value;
    int move_value;
    int energy_cost;
    int buy_cost;
} card_data;

// ========== Initialization Functions ==========
bool init_card_data();

// ========== Card Value Functions ==========
int get_card_attack_value_real(int32_t card_id);
int get_card_defense_value_real(int32_t card_id);
int get_card_move_value_real(int32_t card_id);

// ========== Card Property Functions ==========
card_type get_card_type(int32_t card_id);
const char* get_card_name(int32_t card_id);
const char* get_card_effect(int32_t card_id);
int get_card_level(int32_t card_id);
int get_card_buy_cost(int32_t card_id);
int get_card_energy_cost(int32_t card_id);

// ========== Utility Functions ==========
void get_basic_cards_by_type_level(card_type type, int level, int32_t* result, int* count);

// ========== O Value Calculation ==========
/**
 * Calculate the O value for card effects
 * O represents the level of the basic card being used
 * @param card_id The ID of the card currently being used
 * @return The level of basic cards (attack/defense/move: 1-3, general: 1), or 0 for non-basic cards
 */
int calculate_o_value(int32_t card_id);

// ========== Card Arrays (External Declaration) ==========
extern card_data basic_cards[];
extern card_data skill_cards[];
extern card_data special_cards[];
extern card_data transformation_cards[];
extern int basic_card_count;
extern int skill_card_count;
extern int special_card_count;
extern int transformation_card_count;

#endif // CARD_DATA_H