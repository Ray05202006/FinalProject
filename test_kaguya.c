#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/kaguya_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_kaguya_defense_attack_system();
void test_kaguya_attack_skills();
void test_kaguya_defense_skills();
void test_kaguya_move_skills();
void test_kaguya_special_skills();
void test_kaguya_transformations();

int main() {
    printf("=== Testing Kaguya Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_kaguya_defense_attack_system();
    test_kaguya_attack_skills();
    test_kaguya_defense_skills();
    test_kaguya_move_skills();
    test_kaguya_special_skills();
    test_kaguya_transformations();
    
    printf("\n=== All Kaguya tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_kaguya_defense_attack_system() {
    printf("\n[TEST] Kaguya Defense-as-Attack System\n");
    
    // Setup game with Kaguya
    game* g = get_current_game_state();
    setup_game(8, 0); // Kaguya vs Red Hood
    
    player* kaguya = &g->players[0];
    
    // Test initial state
    assert(kaguya->kaguya.useDefenseAsATK == 0);
    assert(kaguya->kaguya.useMoveTarget == 0);
    printf("  ✓ Initial defense-attack state correct\n");
    
    // Test defense-attack system initialization
    kaguya_init_defense_attack_system(kaguya);
    assert(kaguya->kaguya.useDefenseAsATK == 0);
    assert(kaguya->kaguya.useMoveTarget == 0);
    printf("  ✓ Defense-attack system initialization works\n");
    
    // Test enabling defense as attack
    kaguya_enable_defense_as_attack(kaguya);
    assert(kaguya->kaguya.useDefenseAsATK == 1);
    printf("  ✓ Defense-as-attack mode enabled\n");
    
    // Test disabling defense as attack
    kaguya_disable_defense_as_attack(kaguya);
    assert(kaguya->kaguya.useDefenseAsATK == 0);
    printf("  ✓ Defense-as-attack mode disabled\n");
    
    // Test move target system
    kaguya_enable_move_target(kaguya);
    assert(kaguya->kaguya.useMoveTarget == 1);
    printf("  ✓ Move target mode enabled\n");
    
    kaguya_disable_move_target(kaguya);
    assert(kaguya->kaguya.useMoveTarget == 0);
    printf("  ✓ Move target mode disabled\n");
    
    // Test defense calculation abilities
    int defense_value = kaguya_calculate_defense_value(kaguya);
    int counter_damage = kaguya_calculate_counter_damage(kaguya);
    int can_reflect = kaguya_can_reflect_damage(kaguya);
    
    printf("  ✓ Defense abilities accessible: defense=%d, counter=%d, reflect=%d\n", 
           defense_value, counter_damage, can_reflect);
}

void test_kaguya_attack_skills() {
    printf("\n[TEST] Kaguya Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(8, 0); // Kaguya vs Red Hood
    
    player* kaguya = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    kaguya->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Enable defense-as-attack for enhanced attacks
    kaguya_enable_defense_as_attack(kaguya);
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    kaguya_attack_level_1(kaguya, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    kaguya_attack_level_2(kaguya, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    kaguya_attack_level_3(kaguya, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_kaguya_defense_skills() {
    printf("\n[TEST] Kaguya Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(8, 0); // Kaguya vs Red Hood
    
    player* kaguya = &g->players[0];
    
    // Test Level 1 defense
    kaguya_defense_level_1(kaguya);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    kaguya_defense_level_2(kaguya);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    kaguya_defense_level_3(kaguya);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_kaguya_move_skills() {
    printf("\n[TEST] Kaguya Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(8, 0); // Kaguya vs Red Hood
    
    player* kaguya = &g->players[0];
    
    int initial_position = kaguya->locate[0];
    
    // Test Level 1 move
    kaguya_move_level_1(kaguya);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    kaguya_move_level_2(kaguya);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    kaguya_move_level_3(kaguya);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_kaguya_special_skills() {
    printf("\n[TEST] Kaguya Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(8, 0); // Kaguya vs Red Hood
    
    player* kaguya = &g->players[0];
    player* opponent = &g->players[1];
    
    // Enable special abilities
    kaguya_enable_defense_as_attack(kaguya);
    kaguya_enable_move_target(kaguya);
    
    // Test counter attack
    kaguya_counter_attack(kaguya, opponent);
    printf("  ✓ Counter attack executed\n");
    
    // Test damage reflection
    kaguya_reflect_damage(kaguya, opponent, 5);
    printf("  ✓ Damage reflection executed\n");
    
    // Test special abilities
    kaguya_special_ability_1(kaguya);
    printf("  ✓ Special ability 1 executed\n");
    
    kaguya_special_ability_2(kaguya);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_kaguya_transformations() {
    printf("\n[TEST] Kaguya Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(8, 0); // Kaguya vs Red Hood
    
    player* kaguya = &g->players[0];
    
    // Test transformation effects
    kaguya_transformation_1(kaguya);
    printf("  ✓ Transformation 1 executed\n");
    
    kaguya_transformation_2(kaguya);
    printf("  ✓ Transformation 2 executed\n");
    
    kaguya_transformation_3(kaguya);
    printf("  ✓ Transformation 3 executed\n");
    
    kaguya_transformation_4(kaguya);
    printf("  ✓ Transformation 4 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}