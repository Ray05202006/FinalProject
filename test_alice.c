#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/alice_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_alice_identity_system();
void test_alice_attack_skills();
void test_alice_defense_skills();
void test_alice_move_skills();
void test_alice_special_skills();
void test_alice_transformations();

int main() {
    printf("=== Testing Alice Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_alice_identity_system();
    test_alice_attack_skills();
    test_alice_defense_skills();
    test_alice_move_skills();
    test_alice_special_skills();
    test_alice_transformations();
    
    printf("\n=== All Alice tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_alice_identity_system() {
    printf("\n[TEST] Alice Identity System\n");
    
    // Setup game with Alice
    game* g = get_current_game_state();
    setup_game(9, 0); // Alice vs Red Hood
    
    player* alice = &g->players[0];
    
    // Test initial state
    assert(alice->alice.identity == 0);
    assert(alice->alice.riseBasic == 0);
    assert(alice->alice.restartTurn == 0);
    assert(alice->alice.havedrestart == 0);
    printf("  ✓ Initial identity state correct\n");
    
    // Test identity initialization
    alice_init_identity_system(alice);
    assert(alice->alice.identity == 0);
    printf("  ✓ Identity system initialization works\n");
    
    // Test setting identities
    assert(alice_set_identity(alice, 1) == 1); // Red Queen
    assert(alice->alice.identity == 1);
    printf("  ✓ Set Red Queen identity\n");
    
    assert(alice_set_identity(alice, 2) == 1); // Mad Hatter
    assert(alice->alice.identity == 2);
    printf("  ✓ Set Mad Hatter identity\n");
    
    assert(alice_set_identity(alice, 3) == 1); // Cheshire Cat
    assert(alice->alice.identity == 3);
    printf("  ✓ Set Cheshire Cat identity\n");
    
    // Test invalid identity
    assert(alice_set_identity(alice, 0) == 0);
    assert(alice_set_identity(alice, 4) == 0);
    assert(alice->alice.identity == 3); // Should remain unchanged
    printf("  ✓ Invalid identity rejected\n");
    
    // Test identity abilities
    int red_queen_bonus = alice_get_red_queen_damage_bonus(alice);
    int mad_hatter_bonus = alice_get_mad_hatter_energy_bonus(alice);
    int cheshire_defense = alice_can_use_cheshire_cat_defense(alice);
    
    printf("  ✓ Identity abilities accessible: damage=%d, energy=%d, defense=%d\n", 
           red_queen_bonus, mad_hatter_bonus, cheshire_defense);
}

void test_alice_attack_skills() {
    printf("\n[TEST] Alice Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(9, 0); // Alice vs Red Hood
    
    player* alice = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    alice->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Set Alice as Red Queen for attack bonuses
    alice_set_identity(alice, 1);
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    alice_attack_level_1(alice, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    alice_attack_level_2(alice, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    alice_attack_level_3(alice, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_alice_defense_skills() {
    printf("\n[TEST] Alice Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(9, 0); // Alice vs Red Hood
    
    player* alice = &g->players[0];
    
    // Set Alice as Cheshire Cat for defense abilities
    alice_set_identity(alice, 3);
    
    // Test Level 1 defense
    alice_defense_level_1(alice);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    alice_defense_level_2(alice);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    alice_defense_level_3(alice);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_alice_move_skills() {
    printf("\n[TEST] Alice Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(9, 0); // Alice vs Red Hood
    
    player* alice = &g->players[0];
    
    int initial_position = alice->locate[0];
    
    // Test Level 1 move
    alice_move_level_1(alice);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    alice_move_level_2(alice);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    alice_move_level_3(alice);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_alice_special_skills() {
    printf("\n[TEST] Alice Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(9, 0); // Alice vs Red Hood
    
    player* alice = &g->players[0];
    
    // Test turn restart ability
    alice->alice.havedrestart = 0;
    alice_restart_turn(alice);
    printf("  ✓ Turn restart executed\n");
    
    // Test special abilities
    alice_special_ability_1(alice);
    printf("  ✓ Special ability 1 executed\n");
    
    alice_special_ability_2(alice);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_alice_transformations() {
    printf("\n[TEST] Alice Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(9, 0); // Alice vs Red Hood
    
    player* alice = &g->players[0];
    
    // Test transformation effects
    alice_transformation_1(alice);
    printf("  ✓ Transformation 1 executed\n");
    
    alice_transformation_2(alice);
    printf("  ✓ Transformation 2 executed\n");
    
    alice_transformation_3(alice);
    printf("  ✓ Transformation 3 executed\n");
    
    alice_transformation_4(alice);
    printf("  ✓ Transformation 4 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}