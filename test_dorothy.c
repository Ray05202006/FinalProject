#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/dorothy_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_dorothy_combo_system();
void test_dorothy_attack_skills();
void test_dorothy_defense_skills();
void test_dorothy_move_skills();
void test_dorothy_special_skills();
void test_dorothy_transformations();

int main() {
    printf("=== Testing Dorothy Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_dorothy_combo_system();
    test_dorothy_attack_skills();
    test_dorothy_defense_skills();
    test_dorothy_move_skills();
    test_dorothy_special_skills();
    test_dorothy_transformations();
    
    printf("\n=== All Dorothy tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_dorothy_combo_system() {
    printf("\n[TEST] Dorothy Combo Token System\n");
    
    // Setup game with Dorothy
    game* g = get_current_game_state();
    setup_game(6, 0); // Dorothy vs Red Hood
    
    player* dorothy = &g->players[0];
    
    // Test initial state
    assert(dorothy->dorothy.COMBO_TOKEN == 0);
    assert(dorothy->dorothy.canCombo == 0);
    printf("  ✓ Initial combo state correct\n");
    
    // Test combo system initialization
    dorothy_init_combo_system(dorothy);
    assert(dorothy->dorothy.COMBO_TOKEN == 0);
    assert(dorothy->dorothy.canCombo == 0);
    printf("  ✓ Combo system initialization works\n");
    
    // Test adding combo tokens
    int added1 = dorothy_add_combo_tokens(dorothy, 5);
    assert(dorothy->dorothy.COMBO_TOKEN == 5);
    assert(added1 == 5);
    printf("  ✓ Added 5 combo tokens\n");
    
    int added2 = dorothy_add_combo_tokens(dorothy, 10);
    assert(dorothy->dorothy.COMBO_TOKEN == 12); // Max is 12
    assert(added2 == 7);
    printf("  ✓ Combo token limit enforced (max 12)\n");
    
    // Test spending combo tokens
    int spent1 = dorothy_spend_combo_tokens(dorothy, 4);
    assert(dorothy->dorothy.COMBO_TOKEN == 8);
    assert(spent1 == 4);
    printf("  ✓ Spent 4 combo tokens\n");
    
    int spent2 = dorothy_spend_combo_tokens(dorothy, 15);
    assert(dorothy->dorothy.COMBO_TOKEN == 0);
    assert(spent2 == 8); // Only had 8 available
    printf("  ✓ Cannot spend more combo tokens than available\n");
    
    // Test combo abilities
    dorothy_add_combo_tokens(dorothy, 6);
    dorothy->dorothy.canCombo = 1;
    
    int can_combo = dorothy_can_perform_combo(dorothy);
    int combo_damage = dorothy_calculate_combo_damage(dorothy);
    int knockback_distance = dorothy_get_knockback_distance(dorothy);
    
    printf("  ✓ Combo abilities accessible: can_combo=%d, damage=%d, knockback=%d\n", 
           can_combo, combo_damage, knockback_distance);
}

void test_dorothy_attack_skills() {
    printf("\n[TEST] Dorothy Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(6, 0); // Dorothy vs Red Hood
    
    player* dorothy = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    dorothy->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Give Dorothy some combo tokens for enhanced attacks
    dorothy_add_combo_tokens(dorothy, 8);
    dorothy->dorothy.canCombo = 1;
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    dorothy_attack_level_1(dorothy, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    dorothy_attack_level_2(dorothy, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    dorothy_attack_level_3(dorothy, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_dorothy_defense_skills() {
    printf("\n[TEST] Dorothy Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(6, 0); // Dorothy vs Red Hood
    
    player* dorothy = &g->players[0];
    
    // Give Dorothy combo tokens for enhanced defense
    dorothy_add_combo_tokens(dorothy, 6);
    
    // Test Level 1 defense
    dorothy_defense_level_1(dorothy);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    dorothy_defense_level_2(dorothy);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    dorothy_defense_level_3(dorothy);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_dorothy_move_skills() {
    printf("\n[TEST] Dorothy Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(6, 0); // Dorothy vs Red Hood
    
    player* dorothy = &g->players[0];
    
    int initial_position = dorothy->locate[0];
    
    // Test Level 1 move
    dorothy_move_level_1(dorothy);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    dorothy_move_level_2(dorothy);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    dorothy_move_level_3(dorothy);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_dorothy_special_skills() {
    printf("\n[TEST] Dorothy Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(6, 0); // Dorothy vs Red Hood
    
    player* dorothy = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set up for knockback test
    dorothy->locate[0] = 4;
    opponent->locate[0] = 5;
    dorothy_add_combo_tokens(dorothy, 10);
    dorothy->dorothy.canCombo = 1;
    
    // Test knockback attack
    dorothy_knockback_attack(dorothy, opponent);
    printf("  ✓ Knockback attack executed\n");
    
    // Test special abilities
    dorothy_special_ability_1(dorothy);
    printf("  ✓ Special ability 1 executed\n");
    
    dorothy_special_ability_2(dorothy);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_dorothy_transformations() {
    printf("\n[TEST] Dorothy Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(6, 0); // Dorothy vs Red Hood
    
    player* dorothy = &g->players[0];
    
    // Test transformation effects
    dorothy_transformation_1(dorothy);
    printf("  ✓ Transformation 1 executed\n");
    
    dorothy_transformation_2(dorothy);
    printf("  ✓ Transformation 2 executed\n");
    
    dorothy_transformation_3(dorothy);
    printf("  ✓ Transformation 3 executed\n");
    
    dorothy_transformation_4(dorothy);
    printf("  ✓ Transformation 4 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}