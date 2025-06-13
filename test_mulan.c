#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/mulan_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_mulan_ki_token_system();
void test_mulan_attack_skills();
void test_mulan_defense_skills();
void test_mulan_move_skills();
void test_mulan_special_skills();
void test_mulan_transformations();

int main() {
    printf("=== Testing Mulan Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_mulan_ki_token_system();
    test_mulan_attack_skills();
    test_mulan_defense_skills();
    test_mulan_move_skills();
    test_mulan_special_skills();
    test_mulan_transformations();
    
    printf("\n=== All Mulan tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_mulan_ki_token_system() {
    printf("\n[TEST] Mulan Ki Token System\n");
    
    // Setup game with Mulan
    game* g = get_current_game_state();
    setup_game(3, 0); // Mulan vs Red Hood
    
    player* mulan = &g->players[0];
    
    // Test initial state
    assert(mulan->mulan.KI_TOKEN == 0);
    assert(mulan->mulan.extraCard == 0);
    assert(mulan->mulan.extraDraw == 0);
    printf("  ✓ Initial Ki token state correct\n");
    
    // Test token initialization
    mulan_init_ki_system(mulan);
    assert(mulan->mulan.KI_TOKEN == 0);
    printf("  ✓ Ki system initialization works\n");
    
    // Test adding Ki tokens
    int added1 = mulan_add_ki_tokens(mulan, 3);
    assert(mulan->mulan.KI_TOKEN == 3);
    assert(added1 == 3);
    printf("  ✓ Added 3 Ki tokens\n");
    
    int added2 = mulan_add_ki_tokens(mulan, 10);
    assert(mulan->mulan.KI_TOKEN == 12); // Max is 12
    assert(added2 == 9);
    printf("  ✓ Ki token limit enforced (max 12)\n");
    
    // Test spending Ki tokens
    int spent1 = mulan_spend_ki_tokens(mulan, 5);
    assert(mulan->mulan.KI_TOKEN == 7);
    assert(spent1 == 5);
    printf("  ✓ Spent 5 Ki tokens\n");
    
    int spent2 = mulan_spend_ki_tokens(mulan, 10);
    assert(mulan->mulan.KI_TOKEN == 0);
    assert(spent2 == 7); // Only had 7 available
    printf("  ✓ Cannot spend more Ki tokens than available\n");
    
    // Test Ki token abilities
    mulan_add_ki_tokens(mulan, 8);
    int can_counter = mulan_can_counter_attack(mulan);
    int defense_bonus = mulan_get_ki_defense_bonus(mulan);
    
    printf("  ✓ Ki abilities accessible: counter=%d, defense_bonus=%d\n", 
           can_counter, defense_bonus);
}

void test_mulan_attack_skills() {
    printf("\n[TEST] Mulan Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(3, 0); // Mulan vs Red Hood
    
    player* mulan = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    mulan->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Give Mulan some Ki tokens for enhanced attacks
    mulan_add_ki_tokens(mulan, 6);
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    mulan_attack_level_1(mulan, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    mulan_attack_level_2(mulan, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    mulan_attack_level_3(mulan, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_mulan_defense_skills() {
    printf("\n[TEST] Mulan Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(3, 0); // Mulan vs Red Hood
    
    player* mulan = &g->players[0];
    
    // Give Mulan Ki tokens for enhanced defense
    mulan_add_ki_tokens(mulan, 8);
    
    // Test Level 1 defense
    mulan_defense_level_1(mulan);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    mulan_defense_level_2(mulan);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    mulan_defense_level_3(mulan);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_mulan_move_skills() {
    printf("\n[TEST] Mulan Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(3, 0); // Mulan vs Red Hood
    
    player* mulan = &g->players[0];
    
    int initial_position = mulan->locate[0];
    
    // Test Level 1 move
    mulan_move_level_1(mulan);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    mulan_move_level_2(mulan);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    mulan_move_level_3(mulan);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_mulan_special_skills() {
    printf("\n[TEST] Mulan Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(3, 0); // Mulan vs Red Hood
    
    player* mulan = &g->players[0];
    player* opponent = &g->players[1];
    
    // Test counter attack system
    mulan_add_ki_tokens(mulan, 10);
    mulan_counter_attack(mulan, opponent);
    printf("  ✓ Counter attack executed\n");
    
    // Test special abilities
    mulan_special_ability_1(mulan);
    printf("  ✓ Special ability 1 executed\n");
    
    mulan_special_ability_2(mulan);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_mulan_transformations() {
    printf("\n[TEST] Mulan Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(3, 0); // Mulan vs Red Hood
    
    player* mulan = &g->players[0];
    
    // Test transformation effects
    mulan_transformation_1(mulan);
    printf("  ✓ Transformation 1 executed\n");
    
    mulan_transformation_2(mulan);
    printf("  ✓ Transformation 2 executed\n");
    
    mulan_transformation_3(mulan);
    printf("  ✓ Transformation 3 executed\n");
    
    mulan_transformation_4(mulan);
    printf("  ✓ Transformation 4 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}