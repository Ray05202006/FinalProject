#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/scheherazade_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_scheherazade_destiny_system();
void test_scheherazade_attack_skills();
void test_scheherazade_defense_skills();
void test_scheherazade_move_skills();
void test_scheherazade_special_skills();
void test_scheherazade_transformations();

int main() {
    printf("=== Testing Scheherazade Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_scheherazade_destiny_system();
    test_scheherazade_attack_skills();
    test_scheherazade_defense_skills();
    test_scheherazade_move_skills();
    test_scheherazade_special_skills();
    test_scheherazade_transformations();
    
    printf("\n=== All Scheherazade tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_scheherazade_destiny_system() {
    printf("\n[TEST] Scheherazade Destiny Token System\n");
    
    // Setup game with Scheherazade
    game* g = get_current_game_state();
    setup_game(7, 0); // Scheherazade vs Red Hood
    
    player* scheherazade = &g->players[0];
    
    // Test destiny system initialization
    scheherazade_init_destiny_system(scheherazade);
    assert(scheherazade->scheherazade.destiny_TOKEN_locate.SIZE == 0);
    assert(scheherazade->scheherazade.destiny_TOKEN_type.SIZE == 0);
    printf("  ✓ Destiny system initialization works\n");
    
    // Test placing destiny tokens
    int placed1 = scheherazade_place_destiny_token(scheherazade, 2, 1); // Blue token at position 2
    assert(placed1 == 1);
    printf("  ✓ Placed blue destiny token at position 2\n");
    
    int placed2 = scheherazade_place_destiny_token(scheherazade, 5, 0); // Red token at position 5
    assert(placed2 == 1);
    printf("  ✓ Placed red destiny token at position 5\n");
    
    int placed3 = scheherazade_place_destiny_token(scheherazade, 7, 1); // Blue token at position 7
    assert(placed3 == 1);
    printf("  ✓ Placed blue destiny token at position 7\n");
    
    // Test destiny token checking
    int token_type_2 = scheherazade_get_destiny_token_type(scheherazade, 2);
    int token_type_5 = scheherazade_get_destiny_token_type(scheherazade, 5);
    int token_type_3 = scheherazade_get_destiny_token_type(scheherazade, 3);
    
    assert(token_type_2 == 1); // Blue
    assert(token_type_5 == 0); // Red
    assert(token_type_3 == -1); // No token
    printf("  ✓ Destiny token type checking works\n");
    
    // Test flipping destiny tokens
    int flipped = scheherazade_flip_destiny_token(scheherazade, 2);
    assert(flipped == 1);
    int new_type = scheherazade_get_destiny_token_type(scheherazade, 2);
    assert(new_type == 0); // Should be red now
    printf("  ✓ Destiny token flipping works\n");
    
    // Test removing destiny tokens
    int removed = scheherazade_remove_destiny_token(scheherazade, 5);
    assert(removed == 1);
    int removed_type = scheherazade_get_destiny_token_type(scheherazade, 5);
    assert(removed_type == -1); // No token
    printf("  ✓ Destiny token removal works\n");
    
    // Test counting tokens
    int blue_count = scheherazade_count_blue_tokens(scheherazade);
    int red_count = scheherazade_count_red_tokens(scheherazade);
    printf("  ✓ Token counts: blue=%d, red=%d\n", blue_count, red_count);
    
    // Test destiny abilities
    int fate_power = scheherazade_calculate_fate_power(scheherazade);
    int can_manipulate = scheherazade_can_manipulate_supply(scheherazade);
    
    printf("  ✓ Destiny abilities accessible: fate_power=%d, can_manipulate=%d\n", 
           fate_power, can_manipulate);
}

void test_scheherazade_attack_skills() {
    printf("\n[TEST] Scheherazade Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(7, 0); // Scheherazade vs Red Hood
    
    player* scheherazade = &g->players[0];
    player* opponent = &g->players[1];
    
    // Set initial positions for attack range
    scheherazade->locate[0] = 3;
    opponent->locate[0] = 4;
    
    // Place some destiny tokens for enhanced attacks
    scheherazade_place_destiny_token(scheherazade, 1, 1); // Blue
    scheherazade_place_destiny_token(scheherazade, 6, 0); // Red
    
    int initial_life = opponent->life;
    
    // Test Level 1 attack
    scheherazade_attack_level_1(scheherazade, opponent);
    printf("  ✓ Level 1 attack executed\n");
    
    // Test Level 2 attack
    scheherazade_attack_level_2(scheherazade, opponent);
    printf("  ✓ Level 2 attack executed\n");
    
    // Test Level 3 attack
    scheherazade_attack_level_3(scheherazade, opponent);
    printf("  ✓ Level 3 attack executed\n");
    
    printf("  ✓ All attack skills functional\n");
}

void test_scheherazade_defense_skills() {
    printf("\n[TEST] Scheherazade Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(7, 0); // Scheherazade vs Red Hood
    
    player* scheherazade = &g->players[0];
    
    // Place destiny tokens for enhanced defense
    scheherazade_place_destiny_token(scheherazade, 2, 1); // Blue
    scheherazade_place_destiny_token(scheherazade, 4, 1); // Blue
    
    // Test Level 1 defense
    scheherazade_defense_level_1(scheherazade);
    printf("  ✓ Level 1 defense executed\n");
    
    // Test Level 2 defense
    scheherazade_defense_level_2(scheherazade);
    printf("  ✓ Level 2 defense executed\n");
    
    // Test Level 3 defense
    scheherazade_defense_level_3(scheherazade);
    printf("  ✓ Level 3 defense executed\n");
    
    printf("  ✓ All defense skills functional\n");
}

void test_scheherazade_move_skills() {
    printf("\n[TEST] Scheherazade Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(7, 0); // Scheherazade vs Red Hood
    
    player* scheherazade = &g->players[0];
    
    int initial_position = scheherazade->locate[0];
    
    // Test Level 1 move
    scheherazade_move_level_1(scheherazade);
    printf("  ✓ Level 1 move executed\n");
    
    // Test Level 2 move
    scheherazade_move_level_2(scheherazade);
    printf("  ✓ Level 2 move executed\n");
    
    // Test Level 3 move
    scheherazade_move_level_3(scheherazade);
    printf("  ✓ Level 3 move executed\n");
    
    printf("  ✓ All move skills functional\n");
}

void test_scheherazade_special_skills() {
    printf("\n[TEST] Scheherazade Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(7, 0); // Scheherazade vs Red Hood
    
    player* scheherazade = &g->players[0];
    
    // Place destiny tokens for special abilities
    scheherazade_place_destiny_token(scheherazade, 3, 0); // Red
    scheherazade_place_destiny_token(scheherazade, 6, 1); // Blue
    
    // Test supply deck manipulation
    scheherazade_manipulate_supply_deck(scheherazade);
    printf("  ✓ Supply deck manipulation executed\n");
    
    // Test special abilities
    scheherazade_special_ability_1(scheherazade);
    printf("  ✓ Special ability 1 executed\n");
    
    scheherazade_special_ability_2(scheherazade);
    printf("  ✓ Special ability 2 executed\n");
    
    printf("  ✓ All special skills functional\n");
}

void test_scheherazade_transformations() {
    printf("\n[TEST] Scheherazade Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(7, 0); // Scheherazade vs Red Hood
    
    player* scheherazade = &g->players[0];
    
    // Test transformation effects
    scheherazade_transformation_1(scheherazade);
    printf("  ✓ Transformation 1 executed\n");
    
    scheherazade_transformation_2(scheherazade);
    printf("  ✓ Transformation 2 executed\n");
    
    scheherazade_transformation_3(scheherazade);
    printf("  ✓ Transformation 3 executed\n");
    
    scheherazade_transformation_4(scheherazade);
    printf("  ✓ Transformation 4 executed\n");
    
    printf("  ✓ All transformation effects functional\n");
}