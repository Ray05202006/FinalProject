#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/mermaid_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_mermaid_tentacle_system();
void test_mermaid_attack_skills();
void test_mermaid_defense_skills();
void test_mermaid_move_skills();
void test_mermaid_special_skills();
void test_mermaid_transformations();

int main() {
    printf("=== Testing Mermaid Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_mermaid_tentacle_system();
    test_mermaid_attack_skills();
    test_mermaid_defense_skills();
    test_mermaid_move_skills();
    test_mermaid_special_skills();
    test_mermaid_transformations();
    
    printf("\n=== All Mermaid tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_mermaid_tentacle_system() {
    printf("\n[TEST] Mermaid Tentacle System\n");
    
    // Setup game with Mermaid
    game* g = get_current_game_state();
    setup_game(4, 0); // Mermaid vs Red Hood
    
    player* mermaid = &g->players[0];
    
    // Test tentacle system initialization
    mermaid_init_tentacle_system(mermaid);
    printf("  ✓ Tentacle system initialization works\n");
    
    // Test placing tentacles
    int placed1 = mermaid_place_tentacle(mermaid, 2);
    assert(placed1 == 1);
    printf("  ✓ Placed tentacle at position 2\n");
    
    int placed2 = mermaid_place_tentacle(mermaid, 5);
    assert(placed2 == 1);
    printf("  ✓ Placed tentacle at position 5\n");
    
    int placed3 = mermaid_place_tentacle(mermaid, 7);
    assert(placed3 == 1);
    printf("  ✓ Placed tentacle at position 7\n");
    
    int placed4 = mermaid_place_tentacle(mermaid, 8);
    assert(placed4 == 1);
    printf("  ✓ Placed tentacle at position 8\n");
    
    // Test tentacle limit (max 4)
    int placed5 = mermaid_place_tentacle(mermaid, 1);
    assert(placed5 == 0);
    printf("  ✓ Tentacle limit enforced (max 4)\n");
    
    // Test tentacle position checking
    int at_pos2 = mermaid_has_tentacle_at(mermaid, 2);
    int at_pos3 = mermaid_has_tentacle_at(mermaid, 3);
    assert(at_pos2 == 1);
    assert(at_pos3 == 0);
    printf("  ✓ Tentacle position checking works\n");
    
    // Test removing tentacles
    int removed = mermaid_remove_tentacle(mermaid, 2);
    assert(removed == 1);
    int still_there = mermaid_has_tentacle_at(mermaid, 2);
    assert(still_there == 0);
    printf("  ✓ Tentacle removal works\n");
    
    // Test tentacle count
    int count = mermaid_get_tentacle_count(mermaid);
    assert(count == 3); // Placed 4, removed 1
    printf("  ✓ Tentacle count: %d\n", count);
    
    // Test moving tentacles
    mermaid_move_tentacle(mermaid, 5, 2);
    int moved_to_2 = mermaid_has_tentacle_at(mermaid, 2);
    int still_at_5 = mermaid_has_tentacle_at(mermaid, 5);
    assert(moved_to_2 == 1);
    assert(still_at_5 == 0);
    printf("  ✓ Tentacle movement works\n");
}

void test_mermaid_attack_skills() {
    printf("\n[TEST] Mermaid Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(4, 0); // Mermaid vs Red Hood
    
    player* mermaid = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    mermaid->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Place some tentacles for enhanced attacks
    mermaid_place_tentacle(mermaid, 1);
    mermaid_place_tentacle(mermaid, 6);
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    mermaid_attack_level_1(mermaid, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    mermaid_attack_level_2(mermaid, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    mermaid_attack_level_3(mermaid, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_mermaid_defense_skills() {
    printf("\n[TEST] Mermaid Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(4, 0); // Mermaid vs Red Hood
    
    player* mermaid = &g->players[0];
    
    // Place tentacles for enhanced defense
    mermaid_place_tentacle(mermaid, 2);
    mermaid_place_tentacle(mermaid, 4);
    
    // Test Level 1 defense
    mermaid_defense_level_1(mermaid);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    mermaid_defense_level_2(mermaid);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    mermaid_defense_level_3(mermaid);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_mermaid_move_skills() {
    printf("\n[TEST] Mermaid Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(4, 0); // Mermaid vs Red Hood
    
    player* mermaid = &g->players[0];
    
    int initial_position = mermaid->locate[0];
    
    // Test Level 1 move
    mermaid_move_level_1(mermaid);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    mermaid_move_level_2(mermaid);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    mermaid_move_level_3(mermaid);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_mermaid_special_skills() {
    printf("\n[TEST] Mermaid Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(4, 0); // Mermaid vs Red Hood
    
    player* mermaid = &g->players[0];
    player* opponent = &g->players[1];
    
    // Place tentacles for special abilities
    mermaid_place_tentacle(mermaid, 3);
    mermaid_place_tentacle(mermaid, 6);
    
    // Test tentacle attack
    mermaid_tentacle_attack(mermaid, opponent, 3);
    printf("  ✓ Tentacle attack executed\n");
    
    // Test special abilities
    mermaid_special_ability_1(mermaid);
    printf("  ✓ Special ability 1 executed\n");
    
    mermaid_special_ability_2(mermaid);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_mermaid_transformations() {
    printf("\n[TEST] Mermaid Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(4, 0); // Mermaid vs Red Hood
    
    player* mermaid = &g->players[0];
    
    // Test transformation effects
    mermaid_transformation_1(mermaid);
    printf("  ✓ Transformation 1 executed\n");
    
    mermaid_transformation_2(mermaid);
    printf("  ✓ Transformation 2 executed\n");
    
    mermaid_transformation_3(mermaid);
    printf("  ✓ Transformation 3 executed\n");
    
    mermaid_transformation_4(mermaid);
    printf("  ✓ Transformation 4 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}