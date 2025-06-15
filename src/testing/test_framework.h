#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include "../../API/architecture.h"
#include <stdbool.h>

#define MAX_STARTING_CARDS 20

// Test scenarios
typedef enum {
    TEST_ATTACK_RANGE,
    TEST_ATTACK_OUT_OF_RANGE,
    TEST_MOVEMENT_SYSTEM,
    TEST_CARD_BUYING,
    TEST_DEFENSE_SYSTEM,
    TEST_HIGH_DAMAGE_SCENARIO,
    TEST_AI_BEHAVIOR,
    TEST_JSON_PARSING,
    TEST_CUSTOM_SCENARIO,
    TEST_SKILL_CARD_USAGE,
    TEST_MULAN_DEFENSIVE_COUNTER,
    TEST_TURN_ORDER
} test_scenario;

// Test configuration structure
typedef struct {
    // Starting deck modifications
    bool modify_starting_deck;
    int starting_deck_size;
    int32_t starting_deck_cards[MAX_STARTING_CARDS];
    
    // Basic buy deck modifications
    bool modify_basic_buy_deck;
    int basic_buy_deck_sizes[4][3]; // [type][level]
    
    // Player stat modifications
    bool modify_player_stats;
    int player_life[2];
    int player_energy[2];
    int player_position[2];
    
    // AI behavior modifications
    bool modify_ai_behavior;
    bool ai_always_attack;
    bool ai_always_defend;
    bool ai_random_moves;
} test_config;

// Test framework functions
bool init_test_framework();
bool setup_test_scenario(test_scenario scenario);
bool apply_test_config(game* g);
void cleanup_test_framework();

// Configuration functions
bool set_custom_deck(int player_id, int32_t* cards, int card_count);
bool set_player_stats(int player_id, int life, int energy, int position);
bool set_basic_buy_deck(int type, int level, int count);

// Utility functions
void generate_test_report(const char* test_name);

#endif // TEST_FRAMEWORK_H