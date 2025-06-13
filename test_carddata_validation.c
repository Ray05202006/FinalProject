#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "src/core/game_engine.h"
#include "src/util/card_data.h"
#include "src/core/energy_system.h"
#include "src/testing/test_framework.h"

// Test result structure
typedef struct {
    char test_name[128];
    bool passed;
    char error_message[256];
} test_result;

// Global test results array
test_result test_results[100];
int test_count = 0;

// Helper function to add test result
void add_test_result(const char* test_name, bool passed, const char* error) {
    if (test_count < 100) {
        strcpy(test_results[test_count].test_name, test_name);
        test_results[test_count].passed = passed;
        if (error) {
            strcpy(test_results[test_count].error_message, error);
        } else {
            strcpy(test_results[test_count].error_message, "");
        }
        test_count++;
    }
}

// Test basic card properties against cardData.json
void test_basic_card_properties() {
    printf("\n=== Testing Basic Card Properties ===\n");
    
    // Test LV1 Attack Card (ID: 1)
    int32_t card_id = 1;
    int attack_value = get_card_attack_value_real(card_id);
    int defense_value = get_card_defense_value_real(card_id);
    int move_value = get_card_move_value_real(card_id);
    int energy_cost = get_card_energy_cost(card_id);
    int level = get_card_level(card_id);
    card_type type = get_card_type(card_id);
    
    printf("Testing LV1 Attack Card (ID: %d)\n", card_id);
    printf("  Attack: %d (expected: 1)\n", attack_value);
    printf("  Defense: %d (expected: 0)\n", defense_value);
    printf("  Move: %d (expected: 0)\n", move_value);
    printf("  Energy Cost: %d (expected: 1)\n", energy_cost);
    printf("  Level: %d (expected: 1)\n", level);
    printf("  Type: %d (expected: %d for ATTACK)\n", type, CARD_TYPE_ATTACK);
    
    // Validate against cardData.json specifications
    bool test_passed = true;
    char error_msg[256] = "";
    
    if (attack_value != 1) {
        test_passed = false;
        strcat(error_msg, "Attack value mismatch; ");
    }
    if (defense_value != 0) {
        test_passed = false;
        strcat(error_msg, "Defense value mismatch; ");
    }
    if (move_value != 0) {
        test_passed = false;
        strcat(error_msg, "Move value mismatch; ");
    }
    if (energy_cost != 1) {
        test_passed = false;
        strcat(error_msg, "Energy cost mismatch; ");
    }
    if (level != 1) {
        test_passed = false;
        strcat(error_msg, "Level mismatch; ");
    }
    if (type != CARD_TYPE_ATTACK) {
        test_passed = false;
        strcat(error_msg, "Type mismatch; ");
    }
    
    add_test_result("LV1 Attack Card Properties", test_passed, error_msg);
    
    // Test LV2 Attack Card (ID: 2)
    card_id = 2;
    attack_value = get_card_attack_value_real(card_id);
    energy_cost = get_card_energy_cost(card_id);
    level = get_card_level(card_id);
    
    printf("\nTesting LV2 Attack Card (ID: %d)\n", card_id);
    printf("  Attack: %d (expected: 2)\n", attack_value);
    printf("  Energy Cost: %d (expected: 3)\n", energy_cost);
    printf("  Level: %d (expected: 2)\n", level);
    
    test_passed = (attack_value == 2 && energy_cost == 3 && level == 2);
    add_test_result("LV2 Attack Card Properties", test_passed, 
                   test_passed ? "" : "Value mismatch with cardData.json");
    
    // Test LV3 Attack Card (ID: 3)
    card_id = 3;
    attack_value = get_card_attack_value_real(card_id);
    energy_cost = get_card_energy_cost(card_id);
    level = get_card_level(card_id);
    
    printf("\nTesting LV3 Attack Card (ID: %d)\n", card_id);
    printf("  Attack: %d (expected: 3)\n", attack_value);
    printf("  Energy Cost: %d (expected: 6)\n", energy_cost);
    printf("  Level: %d (expected: 3)\n", level);
    
    test_passed = (attack_value == 3 && energy_cost == 6 && level == 3);
    add_test_result("LV3 Attack Card Properties", test_passed, 
                   test_passed ? "" : "Value mismatch with cardData.json");
}

void test_defense_card_properties() {
    printf("\n=== Testing Defense Card Properties ===\n");
    
    // Test LV1 Defense Card (ID: 4)
    int32_t card_id = 4;
    int attack_value = get_card_attack_value_real(card_id);
    int defense_value = get_card_defense_value_real(card_id);
    int move_value = get_card_move_value_real(card_id);
    int energy_cost = get_card_energy_cost(card_id);
    int level = get_card_level(card_id);
    card_type type = get_card_type(card_id);
    
    printf("Testing LV1 Defense Card (ID: %d)\n", card_id);
    printf("  Attack: %d (expected: 0)\n", attack_value);
    printf("  Defense: %d (expected: 1)\n", defense_value);
    printf("  Move: %d (expected: 0)\n", move_value);
    printf("  Energy Cost: %d (expected: 1)\n", energy_cost);
    printf("  Level: %d (expected: 1)\n", level);
    printf("  Type: %d (expected: %d for DEFENSE)\n", type, CARD_TYPE_DEFENSE);
    
    bool test_passed = (attack_value == 0 && defense_value == 1 && move_value == 0 && 
                       energy_cost == 1 && level == 1 && type == CARD_TYPE_DEFENSE);
    add_test_result("LV1 Defense Card Properties", test_passed, 
                   test_passed ? "" : "Value mismatch with cardData.json");
    
    // Test higher level defense cards
    for (int i = 2; i <= 3; i++) {
        card_id = 3 + i; // IDs 5, 6
        defense_value = get_card_defense_value_real(card_id);
        energy_cost = get_card_energy_cost(card_id);
        level = get_card_level(card_id);
        
        printf("\nTesting LV%d Defense Card (ID: %d)\n", i, card_id);
        printf("  Defense: %d (expected: %d)\n", defense_value, i);
        printf("  Energy Cost: %d (expected: %d)\n", energy_cost, i == 2 ? 3 : 6);
        printf("  Level: %d (expected: %d)\n", level, i);
        
        int expected_energy = (i == 2) ? 3 : 6;
        test_passed = (defense_value == i && energy_cost == expected_energy && level == i);
        
        char test_name[64];
        snprintf(test_name, sizeof(test_name), "LV%d Defense Card Properties", i);
        add_test_result(test_name, test_passed, 
                       test_passed ? "" : "Value mismatch with cardData.json");
    }
}

void test_move_card_properties() {
    printf("\n=== Testing Move Card Properties ===\n");
    
    // Test all move cards (IDs 7, 8, 9)
    for (int i = 1; i <= 3; i++) {
        int32_t card_id = 6 + i; // IDs 7, 8, 9
        int attack_value = get_card_attack_value_real(card_id);
        int defense_value = get_card_defense_value_real(card_id);
        int move_value = get_card_move_value_real(card_id);
        int energy_cost = get_card_energy_cost(card_id);
        int level = get_card_level(card_id);
        card_type type = get_card_type(card_id);
        
        printf("Testing LV%d Move Card (ID: %d)\n", i, card_id);
        printf("  Attack: %d (expected: 0)\n", attack_value);
        printf("  Defense: %d (expected: 0)\n", defense_value);
        printf("  Move: %d (expected: %d)\n", move_value, i);
        printf("  Energy Cost: %d (expected: %d)\n", energy_cost, i == 1 ? 1 : (i == 2 ? 3 : 6));
        printf("  Level: %d (expected: %d)\n", level, i);
        printf("  Type: %d (expected: %d for MOVE)\n", type, CARD_TYPE_MOVE);
        
        int expected_energy = (i == 1) ? 1 : (i == 2 ? 3 : 6);
        bool test_passed = (attack_value == 0 && defense_value == 0 && move_value == i && 
                           energy_cost == expected_energy && level == i && type == CARD_TYPE_MOVE);
        
        char test_name[64];
        snprintf(test_name, sizeof(test_name), "LV%d Move Card Properties", i);
        add_test_result(test_name, test_passed, 
                       test_passed ? "" : "Value mismatch with cardData.json");
    }
}

void test_general_card_properties() {
    printf("\n=== Testing General Card Properties ===\n");
    
    // Test General Card (ID: 10)
    int32_t card_id = 10;
    int attack_value = get_card_attack_value_real(card_id);
    int defense_value = get_card_defense_value_real(card_id);
    int move_value = get_card_move_value_real(card_id);
    int energy_cost = get_card_energy_cost(card_id);
    int level = get_card_level(card_id);
    card_type type = get_card_type(card_id);
    
    printf("Testing General Card (ID: %d)\n", card_id);
    printf("  Attack: %d (expected: 1)\n", attack_value);
    printf("  Defense: %d (expected: 1)\n", defense_value);
    printf("  Move: %d (expected: 1)\n", move_value);
    printf("  Energy Cost: %d (expected: 2)\n", energy_cost);
    printf("  Level: %d (expected: 1)\n", level);
    printf("  Type: %d (expected: %d for GENERAL)\n", type, CARD_TYPE_GENERAL);
    
    bool test_passed = (attack_value == 1 && defense_value == 1 && move_value == 1 && 
                       energy_cost == 2 && level == 1 && type == CARD_TYPE_GENERAL);
    add_test_result("General Card Properties", test_passed, 
                   test_passed ? "" : "Value mismatch with cardData.json");
}

void test_skill_card_properties() {
    printf("\n=== Testing Skill Card Properties ===\n");
    
    // Test Little Red Hood Attack Skills (IDs 11, 12, 13)
    struct {
        int32_t id;
        int level;
        int energy_cost;
        const char* name;
    } red_hood_attack_skills[] = {
        {11, 1, 0, "Quick Shot"},
        {12, 2, 2, "Precise Shot"},
        {13, 3, 4, "Deadly Snipe"}
    };
    
    for (int i = 0; i < 3; i++) {
        int32_t card_id = red_hood_attack_skills[i].id;
        int level = get_card_level(card_id);
        int energy_cost = get_card_energy_cost(card_id);
        card_type type = get_card_type(card_id);
        const char* name = get_card_name(card_id);
        
        printf("Testing %s (ID: %d)\n", red_hood_attack_skills[i].name, card_id);
        printf("  Level: %d (expected: %d)\n", level, red_hood_attack_skills[i].level);
        printf("  Energy Cost: %d (expected: %d)\n", energy_cost, red_hood_attack_skills[i].energy_cost);
        printf("  Type: %d (expected: %d for SKILL_ATTACK)\n", type, CARD_TYPE_SKILL_ATTACK);
        printf("  Name: %s\n", name);
        
        bool test_passed = (level == red_hood_attack_skills[i].level && 
                           energy_cost == red_hood_attack_skills[i].energy_cost && 
                           type == CARD_TYPE_SKILL_ATTACK);
        
        char test_name[64];
        snprintf(test_name, sizeof(test_name), "Red Hood Attack Skill LV%d", red_hood_attack_skills[i].level);
        add_test_result(test_name, test_passed, 
                       test_passed ? "" : "Skill card property mismatch");
    }
}

void test_special_card_properties() {
    printf("\n=== Testing Special Card Properties ===\n");
    
    // Test Poison Cards (IDs 131, 132, 133)
    for (int i = 1; i <= 3; i++) {
        int32_t card_id = 130 + i;
        int level = get_card_level(card_id);
        int energy_cost = get_card_energy_cost(card_id);
        card_type type = get_card_type(card_id);
        const char* name = get_card_name(card_id);
        
        printf("Testing Poison LV%d (ID: %d)\n", i, card_id);
        printf("  Level: %d (expected: %d)\n", level, i);
        printf("  Energy Cost: %d (expected: 0)\n", energy_cost);
        printf("  Type: %d (expected: %d for POISON)\n", type, CARD_TYPE_POISON);
        printf("  Name: %s\n", name);
        
        bool test_passed = (level == i && energy_cost == 0 && type == CARD_TYPE_POISON);
        
        char test_name[64];
        snprintf(test_name, sizeof(test_name), "Poison Card LV%d", i);
        add_test_result(test_name, test_passed, 
                       test_passed ? "" : "Poison card property mismatch");
    }
    
    // Test Match Card (ID: 134)
    int32_t card_id = 134;
    int level = get_card_level(card_id);
    int energy_cost = get_card_energy_cost(card_id);
    card_type type = get_card_type(card_id);
    const char* name = get_card_name(card_id);
    
    printf("\nTesting Match Card (ID: %d)\n", card_id);
    printf("  Level: %d (expected: 1)\n", level);
    printf("  Energy Cost: %d (expected: 0)\n", energy_cost);
    printf("  Type: %d (expected: %d for MATCH)\n", type, CARD_TYPE_MATCH);
    printf("  Name: %s\n", name);
    
    bool test_passed = (level == 1 && energy_cost == 0 && type == CARD_TYPE_MATCH);
    add_test_result("Match Card Properties", test_passed, 
                   test_passed ? "" : "Match card property mismatch");
}

void test_energy_system_integration() {
    printf("\n=== Testing Energy System Integration ===\n");
    
    // Setup test game
    game* g = get_current_game_state();
    if (!g) {
        add_test_result("Energy System Game Setup", false, "Failed to get game state");
        return;
    }
    
    // Test energy gain from basic cards
    uint8_t player_id = 0;
    g->players[player_id].energy = 0; // Reset energy
    
    // Test LV1 attack card energy gain
    int32_t card_id = 1; // LV1 Attack
    uint8_t initial_energy = g->players[player_id].energy;
    energy_handle_basic_card_use(g, player_id, card_id, 1);
    uint8_t final_energy = g->players[player_id].energy;
    
    printf("Testing energy gain from LV1 Attack card:\n");
    printf("  Initial energy: %d\n", initial_energy);
    printf("  Final energy: %d\n", final_energy);
    printf("  Expected gain: 1\n");
    
    bool test_passed = (final_energy == initial_energy + 1);
    add_test_result("Basic Card Energy Gain", test_passed, 
                   test_passed ? "" : "Energy gain doesn't match card level");
    
    // Test skill card energy consumption
    g->players[player_id].energy = 5; // Set enough energy
    
    // Test LV2 skill card (energy cost 2)
    card_id = 12; // Quick Shot LV2 (energy cost 2)
    initial_energy = g->players[player_id].energy;
    
    bool can_afford = energy_can_afford_card(g, player_id, card_id);
    printf("\nTesting skill card energy consumption:\n");
    printf("  Card ID: %d (expected energy cost: 2)\n", card_id);
    printf("  Player energy: %d\n", initial_energy);
    printf("  Can afford: %s\n", can_afford ? "Yes" : "No");
    
    if (can_afford) {
        consume_skill_card_energy_cost(g, player_id, card_id);
        final_energy = g->players[player_id].energy;
        printf("  Energy after consumption: %d\n", final_energy);
        test_passed = (final_energy == initial_energy - 2);
    } else {
        test_passed = false;
    }
    
    add_test_result("Skill Card Energy Consumption", test_passed, 
                   test_passed ? "" : "Energy consumption for skill card usage mismatch");
}

void test_card_type_validation() {
    printf("\n=== Testing Card Type Validation ===\n");
    
    // Test that cards are correctly categorized
    struct {
        int32_t id;
        card_type expected_type;
        const char* description;
    } test_cards[] = {
        {1, CARD_TYPE_ATTACK, "LV1 Attack"},
        {4, CARD_TYPE_DEFENSE, "LV1 Defense"},
        {7, CARD_TYPE_MOVE, "LV1 Move"},
        {10, CARD_TYPE_GENERAL, "General Card"},
        {11, CARD_TYPE_SKILL_ATTACK, "Red Hood Attack Skill"},
        {131, CARD_TYPE_POISON, "Poison Card"},
        {134, CARD_TYPE_MATCH, "Match Card"}
    };
    
    for (int i = 0; i < sizeof(test_cards) / sizeof(test_cards[0]); i++) {
        card_type actual_type = get_card_type(test_cards[i].id);
        bool test_passed = (actual_type == test_cards[i].expected_type);
        
        printf("Testing %s (ID: %d)\n", test_cards[i].description, test_cards[i].id);
        printf("  Expected type: %d, Actual type: %d\n", test_cards[i].expected_type, actual_type);
        
        char test_name[64];
        snprintf(test_name, sizeof(test_name), "%s Type Validation", test_cards[i].description);
        add_test_result(test_name, test_passed, 
                       test_passed ? "" : "Card type mismatch");
    }
}

void test_o_value_calculation() {
    printf("\n=== Testing O Value Calculation ===\n");
    
    // O value should equal card level for basic cards, 0 for skill cards
    struct {
        int32_t id;
        int expected_o;
        const char* description;
    } test_cards[] = {
        {1, 1, "LV1 Attack"},
        {2, 2, "LV2 Attack"},
        {3, 3, "LV3 Attack"},
        {4, 1, "LV1 Defense"},
        {5, 2, "LV2 Defense"},
        {6, 3, "LV3 Defense"},
        {7, 1, "LV1 Move"},
        {8, 2, "LV2 Move"},
        {9, 3, "LV3 Move"},
        {10, 1, "General Card"},
        {11, 0, "Red Hood Skill (should be 0)"},
        {131, 0, "Poison Card (should be 0)"}
    };
    
    for (int i = 0; i < sizeof(test_cards) / sizeof(test_cards[0]); i++) {
        int actual_o = calculate_o_value(test_cards[i].id);
        bool test_passed = (actual_o == test_cards[i].expected_o);
        
        printf("Testing O value for %s (ID: %d)\n", test_cards[i].description, test_cards[i].id);
        printf("  Expected O: %d, Actual O: %d\n", test_cards[i].expected_o, actual_o);
        
        char test_name[64];
        snprintf(test_name, sizeof(test_name), "O Value - %s", test_cards[i].description);
        add_test_result(test_name, test_passed, 
                       test_passed ? "" : "O value calculation error");
    }
}

void print_test_results() {
    printf("\n\n=== TEST RESULTS SUMMARY ===\n");
    
    int passed = 0;
    int failed = 0;
    
    for (int i = 0; i < test_count; i++) {
        printf("%s: %s", test_results[i].test_name, 
               test_results[i].passed ? "PASS" : "FAIL");
        
        if (!test_results[i].passed && strlen(test_results[i].error_message) > 0) {
            printf(" - %s", test_results[i].error_message);
        }
        printf("\n");
        
        if (test_results[i].passed) {
            passed++;
        } else {
            failed++;
        }
    }
    
    printf("\n=== FINAL SUMMARY ===\n");
    printf("Total tests: %d\n", test_count);
    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);
    printf("Success rate: %.1f%%\n", test_count > 0 ? (100.0 * passed / test_count) : 0.0);
    
    if (failed == 0) {
        printf("\n✅ ALL TESTS PASSED! cardData.json implementation is correct.\n");
    } else {
        printf("\n❌ Some tests failed. Please check cardData.json implementation.\n");
    }
}

int main() {
    printf("=== CardData.json Validation Test Suite ===\n");
    printf("This test validates that the card implementation matches cardData.json specifications.\n");
    
    // Initialize card data system
    if (!init_card_data()) {
        printf("❌ Failed to initialize card data system!\n");
        printf("Make sure assets/cardData.json exists and is properly formatted.\n");
        return 1;
    }
    
    printf("✅ Card data system initialized successfully.\n");
    
    // Initialize game engine for energy system tests
    setup_game(0, 1); // Little Red Hood vs Snow White
    
    // Run all test suites
    test_basic_card_properties();
    test_defense_card_properties();
    test_move_card_properties();
    test_general_card_properties();
    test_skill_card_properties();
    test_special_card_properties();
    test_energy_system_integration();
    test_card_type_validation();
    test_o_value_calculation();
    
    // Print comprehensive results
    print_test_results();
    
    // Clean up
    close_engine_logging();
    
    return (test_count > 0 && test_results[test_count-1].passed) ? 0 : 1;
}
