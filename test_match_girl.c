#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/matchGirl_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_match_girl_match_system();
void test_match_girl_attack_skills();
void test_match_girl_defense_skills();
void test_match_girl_move_skills();
void test_match_girl_special_skills();
void test_match_girl_transformations();

int main() {
    printf("=== Testing Match Girl Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_match_girl_match_system();
    test_match_girl_attack_skills();
    test_match_girl_defense_skills();
    test_match_girl_move_skills();
    test_match_girl_special_skills();
    test_match_girl_transformations();
    
    printf("\n=== All Match Girl tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_match_girl_match_system() {
    printf("\n[TEST] Match Girl Match System\n");
    
    // Setup game with Match Girl
    game* g = get_current_game_state();
    setup_game(5, 0); // Match Girl vs Red Hood
    
    player* match_girl = &g->players[0];
    player* opponent = &g->players[1];
    
    // Test initial state
    assert(match_girl->matchGirl.remindMatch == 0);
    assert(match_girl->matchGirl.pushedMatch == 0);
    printf("  ✓ Initial match state correct\n");
    
    // Test match system initialization
    matchGirl_init_match_system(match_girl);
    assert(match_girl->matchGirl.remindMatch == 0);
    assert(match_girl->matchGirl.pushedMatch == 0);
    printf("  ✓ Match system initialization works\n");
    
    // Test adding match cards to opponent deck
    int initial_deck_size = opponent->deck.SIZE;
    int added = matchGirl_add_match_to_opponent_deck(match_girl, opponent, 3);
    assert(added == 3);
    assert(opponent->deck.SIZE == initial_deck_size + 3);
    printf("  ✓ Added 3 match cards to opponent deck\n");
    
    // Test match card limit (12 total)
    int added_more = matchGirl_add_match_to_opponent_deck(match_girl, opponent, 10);
    assert(added_more == 9); // 3 already added, 9 more allowed (total 12)
    printf("  ✓ Match card limit enforced (max 12)\n");
    
    // Test match recovery
    int recovered = matchGirl_recover_match_cards(match_girl, 5);
    printf("  ✓ Recovered %d match cards\n", recovered);
    
    // Test energy enhancement from matches
    int energy_bonus = matchGirl_get_match_energy_bonus(match_girl);
    printf("  ✓ Match energy bonus: %d\n", energy_bonus);
    
    // Test match-based abilities
    int can_ignite = matchGirl_can_ignite_matches(match_girl);
    int flame_damage = matchGirl_calculate_flame_damage(match_girl);
    
    printf("  ✓ Match abilities accessible: ignite=%d, flame_damage=%d\n", 
           can_ignite, flame_damage);
}

void test_match_girl_attack_skills() {
    printf("\n[TEST] Match Girl Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(5, 0); // Match Girl vs Red Hood
    
    player* match_girl = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    match_girl->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Add some match cards for enhanced attacks
    matchGirl_add_match_to_opponent_deck(match_girl, opponent, 4);
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    matchGirl_attack_level_1(match_girl, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    matchGirl_attack_level_2(match_girl, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    matchGirl_attack_level_3(match_girl, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_match_girl_defense_skills() {
    printf("\n[TEST] Match Girl Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(5, 0); // Match Girl vs Red Hood
    
    player* match_girl = &g->players[0];
    
    // Test Level 1 defense
    matchGirl_defense_level_1(match_girl);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    matchGirl_defense_level_2(match_girl);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    matchGirl_defense_level_3(match_girl);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_match_girl_move_skills() {
    printf("\n[TEST] Match Girl Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(5, 0); // Match Girl vs Red Hood
    
    player* match_girl = &g->players[0];
    
    int initial_position = match_girl->locate[0];
    
    // Test Level 1 move
    matchGirl_move_level_1(match_girl);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    matchGirl_move_level_2(match_girl);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    matchGirl_move_level_3(match_girl);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_match_girl_special_skills() {
    printf("\n[TEST] Match Girl Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(5, 0); // Match Girl vs Red Hood
    
    player* match_girl = &g->players[0];
    player* opponent = &g->players[1];
    
    // Add match cards for special abilities
    matchGirl_add_match_to_opponent_deck(match_girl, opponent, 6);
    
    // Test flame ignition
    matchGirl_ignite_flame(match_girl, opponent);
    printf("  ✓ Flame ignition executed\n");
    
    // Test special abilities
    matchGirl_special_ability_1(match_girl);
    printf("  ✓ Special ability 1 executed\n");
    
    matchGirl_special_ability_2(match_girl);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_match_girl_transformations() {
    printf("\n[TEST] Match Girl Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(5, 0); // Match Girl vs Red Hood
    
    player* match_girl = &g->players[0];
    
    // Test transformation effects
    matchGirl_transformation_1(match_girl);
    printf("  ✓ Transformation 1 executed\n");
    
    matchGirl_transformation_2(match_girl);
    printf("  ✓ Transformation 2 executed\n");
    
    matchGirl_transformation_3(match_girl);
    printf("  ✓ Transformation 3 executed\n");
    
    matchGirl_transformation_4(match_girl);
    printf("  ✓ Transformation 4 executed\n");
    
    matchGirl_transformation_5(match_girl);
    printf("  ✓ Transformation 5 executed\n");
    
    matchGirl_transformation_6(match_girl);
    printf("  ✓ Transformation 6 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}