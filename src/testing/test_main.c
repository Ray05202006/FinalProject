#include "test_framework.h"
#include "../core/game_engine.h"
#include "../tui/tui.h"
#include "../util/card_data.h"
#include "../character/mulan_functions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function declarations
void test_json_parsing();
void test_skill_card_state_machine(game* g);
void test_turn_order_and_hand_size();

// State machine function declarations (from state_machine.c)
bool validate_use_skill(game* g, void* input_data);
void process_use_skill_action(game* g, void* input_data);
enum state get_next_state_use_skill(game* g, void* input_data);
bool validate_usebasic(game* g, void* input_data);
void process_usebasic_action(game* g, void* input_data);
enum state get_next_state_usebasic(game* g, void* input_data);
bool validate_get_ki(game* g, void* input_data);
void process_get_ki_action(game* g, void* input_data);
enum state get_next_state_get_ki(game* g, void* input_data);
void apply_damage_to_player(game* g, uint8_t target_player_id, int damage);

void print_usage() {
    printf("Test Framework for Twisted Fables\n");
    printf("Usage: ./test_main [scenario] [options]\n\n");
    printf("Available test scenarios:\n");
    printf("  1. attack-range      - Test attack range validation\n");
    printf("  2. attack-out-range  - Test out-of-range attack prevention\n");
    printf("  3. movement          - Test movement system\n");
    printf("  4. card-buying       - Test card purchasing\n");
    printf("  5. defense           - Test defense system\n");
    printf("  6. high-damage       - Test high damage scenarios\n");
    printf("  7. ai-behavior       - Test AI behavior\n");
    printf("  8. json-parsing      - Test JSON parsing functionality\n");
    printf("  9. skill-usage       - Test skill card + basic card combo\n");
    printf("  10. mulan-counter    - Test Mulan defensive counter mechanism\n");
    printf("  11. turn-order       - Test random turn order and hand size allocation\n");
    printf("  12. custom           - Custom test scenario\n\n");
    printf("Options:\n");
    printf("  --interactive        - Run interactive TUI test\n");
    printf("  --automated          - Run automated test sequence\n");
    printf("  --report             - Generate detailed test report\n");
    printf("  --help               - Show this help message\n\n");
    printf("Examples:\n");
    printf("  ./test_main attack-range --interactive\n");
    printf("  ./test_main movement --automated --report\n");
    printf("  ./test_main custom --interactive\n");
}

void test_mulan_defensive_counter_mechanism(game* g) {
    printf("\n[TEST] ===== Testing Mulan Defensive Counter Mechanism =====\n");
    
    // Verify initial setup
    printf("[TEST] Initial state verification:\n");
    printf("  P0 (Attacker): Life=%d, Position=(%d,%d)\n", 
           g->players[0].life, g->players[0].locate[0], g->players[0].locate[1]);
    printf("  P1 (Mulan): Character=%d, Life=%d, Position=(%d,%d), KI_TOKEN=%d\n", 
           g->players[1].character, g->players[1].life, 
           g->players[1].locate[0], g->players[1].locate[1], g->players[1].mulan.KI_TOKEN);
    
    // Display Mulan's hand
    // Note: The `hand.array` vector uses 1-based indexing instead of the standard 0-based indexing.
    // This means the first element is at index 1, and the loop iterates from 1 to `hand.SIZE`.
    // Be cautious when working with this array to avoid off-by-one errors. Always adhere to the
    // 1-based indexing convention when accessing or iterating over `hand.array`.
    printf("  Mulan's hand: ");
    for (int i = 1; i <= g->players[1].hand.SIZE; i++) {
        printf("ID%d ", g->players[1].hand.array[i]);
    }
    printf("\n");
    
    // Test 1: Check if Mulan can perform defensive counter
    printf("\n[TEST] Test 1 - Checking defensive counter capability:\n");
    int can_counter = mulan_can_defensive_counter(&g->players[1]);
    printf("  mulan_can_defensive_counter() result: %s\n", can_counter ? "YES" : "NO");
    
    // Test 2: Check card type validation
    printf("\n[TEST] Test 2 - Card type validation:\n");
    for (int i = 1; i <= g->players[1].hand.SIZE; i++) {
        int32_t card_id = g->players[1].hand.array[i];
        int is_valid = mulan_is_defense_or_general_card(card_id);
        printf("  Card ID %d: %s for defensive counter\n", 
               card_id, is_valid ? "VALID" : "INVALID");
    }
    
    // Test 3: Simulate damage and trigger defensive counter
    printf("\n[TEST] Test 3 - Simulating damage to trigger defensive counter:\n");
    printf("  Original Mulan life: %d\n", g->players[1].life);
    
    // Store original values
    int original_life = g->players[1].life;
    int original_ki = g->players[1].mulan.KI_TOKEN;
    
    // Simulate 3 damage to Mulan
    int test_damage = 3;
    printf("  Applying %d damage to Mulan...\n", test_damage);
    
    // This should trigger defensive counter mechanism through apply_damage_to_player
    printf("  Calling apply_damage_to_player() to trigger defensive counter...\n");
    apply_damage_to_player(g, 1, test_damage);
    
    // Check if GET_KI state was triggered
    printf("  Game status after damage: %d (GET_KI=%d)\n", g->status, GET_KI);
    int result = (g->status == GET_KI) ? -1 : test_damage;
    
    if (result == -1) {
        printf("  ✓ Defensive counter mechanism triggered correctly!\n");
        printf("  ✓ totalDamage stored: %d\n", g->totalDamage);
        
        // Test 4: Simulate player choosing to use defensive counter
        printf("\n[TEST] Test 4 - Simulating defensive counter choice:\n");
        
        // Test choosing Defense LV1 (card index 1, should reduce 1 damage and give 1 KI)
        int32_t card_choice = 1; // Choose first card (Defense LV1)
        printf("  Player chooses card index %d (Defense LV1)\n", card_choice);
        
        // Simulate the GET_KI state processing
        printf("  Processing GET_KI action...\n");
        printf("  Current now_turn_player_id: %d\n", g->now_turn_player_id);
        printf("  Current player hand before action: ");
        for (int i = 1; i <= g->players[g->now_turn_player_id].hand.SIZE; i++) {
            printf("ID%d ", g->players[g->now_turn_player_id].hand.array[i]);
        }
        printf("\n");
        process_get_ki_action(g, &card_choice);
        
        printf("  After defensive counter:\n");
        printf("    Mulan life: %d (should be %d)\n", g->players[1].life, original_life - 2); // 3-1=2 damage
        printf("    Mulan KI_TOKEN: %d (should be %d)\n", g->players[1].mulan.KI_TOKEN, original_ki + 1); // +1 KI
        printf("    totalDamage: %d (should be 0)\n", g->totalDamage); // Should be cleared
        
        // Verify results
        bool life_correct = (g->players[1].life == original_life - 2);
        bool ki_correct = (g->players[1].mulan.KI_TOKEN == original_ki + 1);
        bool damage_cleared = (g->totalDamage == 0);
        
        printf("  Results validation:\n");
        printf("    Life reduction: %s\n", life_correct ? "✓ PASS" : "✗ FAIL");
        printf("    KI gain: %s\n", ki_correct ? "✓ PASS" : "✗ FAIL");
        printf("    Damage cleared: %s\n", damage_cleared ? "✓ PASS" : "✗ FAIL");
        
        if (life_correct && ki_correct && damage_cleared) {
            printf("\n[TEST] ✓ Mulan defensive counter mechanism working correctly!\n");
        } else {
            printf("\n[TEST] ✗ Mulan defensive counter mechanism has issues!\n");
        }
    } else {
        printf("  ✗ Defensive counter mechanism failed to trigger!\n");
        printf("  Expected: -1, Got: %d\n", result);
    }
    
    printf("\n[TEST] ===== Mulan Defensive Counter Test Complete =====\n");
}

void run_automated_test_sequence(test_scenario scenario) {
    printf("[TEST] Running automated test sequence for scenario %d\n", scenario);
    
    game* g = get_current_game_state();
    if (!g) {
        printf("[TEST] Error: Could not get game state\n");
        return;
    }
    
    // Apply test configuration
    if (!apply_test_config(g)) {
        printf("[TEST] Error: Failed to apply test configuration\n");
        return;
    }
    
    printf("[TEST] Game state after configuration:\n");
    printf("  Player 0: Life=%d, Energy=%d, Position=(%d,%d), Hand size=%d\n",
           g->players[0].life, g->players[0].energy, 
           g->players[0].locate[0], g->players[0].locate[1],
           g->players[0].hand.SIZE);
    printf("  Player 1: Life=%d, Energy=%d, Position=(%d,%d), Hand size=%d\n",
           g->players[1].life, g->players[1].energy,
           g->players[1].locate[0], g->players[1].locate[1],
           g->players[1].hand.SIZE);
    
    // Run scenario-specific automated tests
    switch (scenario) {
        case TEST_ATTACK_RANGE:
            printf("[TEST] Testing attack range validation...\n");
            // Test valid attack (players adjacent)
            printf("  Players are adjacent - attack should succeed\n");
            break;
            
        case TEST_ATTACK_OUT_OF_RANGE:
            printf("[TEST] Testing out-of-range attack prevention...\n");
            // Test invalid attack (players far apart)
            printf("  Players are far apart - attack should be blocked\n");
            break;
            
        case TEST_MOVEMENT_SYSTEM:
            printf("[TEST] Testing movement system...\n");
            printf("  Initial positions: P0=%d, P1=%d\n", 
                   g->players[0].locate[0], g->players[1].locate[0]);
            break;
            
        case TEST_CARD_BUYING:
            printf("[TEST] Testing card buying system...\n");
            printf("  Basic buy deck sizes:\n");
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    printf("    [%d][%d]: %d cards\n", type, level, g->basicBuyDeck[type][level].SIZE);
                }
            }
            break;
            
        case TEST_DEFENSE_SYSTEM:
            printf("[TEST] Testing defense system...\n");
            printf("  Player 0 has defense cards in hand\n");
            break;
            
        case TEST_HIGH_DAMAGE_SCENARIO:
            printf("[TEST] Testing high damage combat...\n");
            printf("  Both players have high life for extended combat\n");
            break;
            
        case TEST_AI_BEHAVIOR:
            printf("[TEST] Testing AI behavior modifications...\n");
            printf("  AI configured for aggressive behavior\n");
            break;
            
        case TEST_JSON_PARSING:
            printf("[TEST] Testing JSON parsing functionality...\n");
            test_json_parsing();
            break;
            
        case TEST_SKILL_CARD_USAGE:
            printf("[TEST] Testing skill card + basic card combo execution...\n");
            test_skill_card_state_machine(g);
            break;
            
        case TEST_MULAN_DEFENSIVE_COUNTER:
            printf("[TEST] Testing Mulan defensive counter mechanism...\n");
            test_mulan_defensive_counter_mechanism(g);
            break;
            
        case TEST_TURN_ORDER:
            printf("[TEST] Testing random turn order and hand size allocation...\n");
            test_turn_order_and_hand_size();
            break;
            
        default:
            printf("[TEST] Custom test scenario - manual verification required\n");
            break;
    }
    
    printf("[TEST] Automated test sequence completed\n");
}

void test_json_parsing() {
    printf("  Initializing card data from JSON...\n");
    
    if (!init_card_data()) {
        printf("  [FAIL] Failed to initialize card data\n");
        return;
    }
    
    printf("  [PASS] Card data initialized successfully\n");
    
    // Test specific skill cards that were having problems
    printf("\n  Testing skill card effects:\n");
    
    // Test 快速射擊 (ID 11)
    const char* effect1 = get_card_effect(11);
    const char* name1 = get_card_name(11);
    printf("    Card 11 (%s): '%s'\n", name1, effect1);
    if (strstr(effect1, "^C^E^C") != NULL || strstr(effect1, "^B^E^B") != NULL) {
        printf("    [FAIL] Card 11 has control characters in effect\n");
    } else {
        printf("    [PASS] Card 11 effect is clean\n");
    }
    
    // Test 精準射擊 (ID 12)
    const char* effect2 = get_card_effect(12);
    const char* name2 = get_card_name(12);
    printf("    Card 12 (%s): '%s'\n", name2, effect2);
    if (strstr(effect2, "^C^E^C") != NULL || strstr(effect2, "^B^E^B") != NULL) {
        printf("    [FAIL] Card 12 has control characters in effect\n");
    } else {
        printf("    [PASS] Card 12 effect is clean\n");
    }
    
    // Test 致命狙擊 (ID 13)
    const char* effect3 = get_card_effect(13);
    const char* name3 = get_card_name(13);
    printf("    Card 13 (%s): '%s'\n", name3, effect3);
    if (strstr(effect3, "^C^E^C") != NULL || strstr(effect3, "^B^E^B") != NULL) {
        printf("    [FAIL] Card 13 has control characters in effect\n");
    } else {
        printf("    [PASS] Card 13 effect is clean\n");
    }
    
    // Test basic cards
    printf("\n  Testing basic card effects:\n");
    for (int i = 1; i <= 10; i++) {
        const char* effect = get_card_effect(i);
        const char* name = get_card_name(i);
        printf("    Card %d (%s): '%s'\n", i, name, effect);
    }
    
    printf("\n  JSON parsing test completed\n");
}

void run_interactive_test(test_scenario scenario) {
    printf("[TEST] Starting interactive test for scenario %d\n", scenario);
    
    // Initialize the game with test configuration
    setup_game(0, 1); // Default characters
    
    game* g = get_current_game_state();
    if (!g) {
        printf("[TEST] Error: Could not get game state\n");
        return;
    }
    
    // Apply test configuration
    if (!apply_test_config(g)) {
        printf("[TEST] Error: Failed to apply test configuration\n");
        return;
    }
    
    printf("[TEST] Test configuration applied. Starting TUI...\n");
    printf("[TEST] Press 'q' to quit the test\n");
    
    // Initialize TUI and run the test
    // Note: TUI functions need to be called differently in test context
    printf("[TEST] TUI test mode - use ./tui_test for full TUI experience\n");
    printf("[TEST] Test configuration has been applied to game state\n");
    
    printf("[TEST] Interactive test completed\n");
}

void setup_custom_scenario() {
    printf("Custom Test Scenario Setup\n");
    printf("==========================\n");
    
    int choice;
    
    // Player stats configuration
    printf("Configure player stats? (1=yes, 0=no): ");
    char input_buffer[16];
    if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &choice) == 1) {
        if (choice == 1) {
            int life, energy, position;
            for (int i = 0; i < 2; i++) {
                printf("Player %d - Life (current: default): ", i);
                if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &life) == 1) {
                    // Process life value
                }
                printf("Player %d - Energy (current: default): ", i);
                if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &energy) == 1) {
                    // Process energy value
                }
                printf("Player %d - Position 0-8 (current: default): ", i);
                if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &position) == 1) {
                    // Process position value
                }
                set_player_stats(i, life, energy, position);
            }
        }
    }
    
    // Custom deck configuration
    printf("Configure custom deck for player 0? (1=yes, 0=no): ");
    if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &choice) == 1) {
        if (choice == 1) {
            int card_count;
            printf("Number of cards in deck (max %d): ", MAX_STARTING_CARDS);
            if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &card_count) == 1) {
                if (card_count > 0 && card_count <= MAX_STARTING_CARDS) {
                    int32_t cards[MAX_STARTING_CARDS];
                    printf("Enter card IDs (1-10 for basic cards):\n");
                    for (int i = 0; i < card_count; i++) {
                        printf("Card %d: ", i + 1);
                        if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &cards[i]) == 1) {
                            // Process card ID
                        }
                    }
                    set_custom_deck(0, cards, card_count);
                }
            }
        }
    }
    
    // Basic buy deck configuration
    printf("Configure basic buy deck? (1=yes, 0=no): ");
    if (fgets(input_buffer, sizeof(input_buffer), stdin) && sscanf(input_buffer, "%d", &choice) == 1) {
        if (choice == 1) {
            printf("Setting all deck types to 5 cards each for testing...\n");
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    set_basic_buy_deck(type, level, 5);
                }
            }
        }
    }
    
    printf("Custom scenario configured!\n");
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }
    
    // Parse command line arguments
    char* scenario_name = argv[1];
    bool interactive = false;
    bool automated = false;
    bool generate_report = false;
    
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--interactive") == 0) {
            interactive = true;
        } else if (strcmp(argv[i], "--automated") == 0) {
            automated = true;
        } else if (strcmp(argv[i], "--report") == 0) {
            generate_report = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            print_usage();
            return 0;
        }
    }
    
    if (strcmp(scenario_name, "--help") == 0 || strcmp(scenario_name, "-h") == 0) {
        print_usage();
        return 0;
    }
    
    // Default to interactive if no mode specified
    if (!interactive && !automated) {
        interactive = true;
    }
    
    // Initialize test framework
    if (!init_test_framework()) {
        printf("Error: Failed to initialize test framework\n");
        return 1;
    }
    
    // Determine test scenario
    test_scenario scenario;
    if (strcmp(scenario_name, "attack-range") == 0) {
        scenario = TEST_ATTACK_RANGE;
    } else if (strcmp(scenario_name, "attack-out-range") == 0) {
        scenario = TEST_ATTACK_OUT_OF_RANGE;
    } else if (strcmp(scenario_name, "movement") == 0) {
        scenario = TEST_MOVEMENT_SYSTEM;
    } else if (strcmp(scenario_name, "card-buying") == 0) {
        scenario = TEST_CARD_BUYING;
    } else if (strcmp(scenario_name, "defense") == 0) {
        scenario = TEST_DEFENSE_SYSTEM;
    } else if (strcmp(scenario_name, "high-damage") == 0) {
        scenario = TEST_HIGH_DAMAGE_SCENARIO;
    } else if (strcmp(scenario_name, "ai-behavior") == 0) {
        scenario = TEST_AI_BEHAVIOR;
    } else if (strcmp(scenario_name, "json-parsing") == 0) {
        scenario = TEST_JSON_PARSING;
    } else if (strcmp(scenario_name, "skill-usage") == 0) {
        scenario = TEST_SKILL_CARD_USAGE;
    } else if (strcmp(scenario_name, "mulan-counter") == 0) {
        scenario = TEST_MULAN_DEFENSIVE_COUNTER;
    } else if (strcmp(scenario_name, "turn-order") == 0) {
        scenario = TEST_TURN_ORDER;
    } else if (strcmp(scenario_name, "custom") == 0) {
        scenario = TEST_CUSTOM_SCENARIO;
        if (interactive) {
            setup_custom_scenario();
        }
    } else {
        printf("Error: Unknown test scenario '%s'\n", scenario_name);
        print_usage();
        cleanup_test_framework();
        return 1;
    }
    
    // Setup the test scenario
    if (scenario != TEST_CUSTOM_SCENARIO) {
        if (!setup_test_scenario(scenario)) {
            printf("Error: Failed to setup test scenario\n");
            cleanup_test_framework();
            return 1;
        }
    }
    
    // Generate initial report if requested
    if (generate_report) {
        generate_test_report(scenario_name);
    }
    
    // Run the test
    if (interactive) {
        run_interactive_test(scenario);
    } else if (automated) {
        run_automated_test_sequence(scenario);
    }
    
    // Generate final report if requested
    if (generate_report) {
        printf("\n=== FINAL TEST REPORT ===\n");
        generate_test_report(scenario_name);
    }
    
    // Cleanup
    cleanup_test_framework();
    
    printf("Test completed successfully!\n");
    return 0;
}
void test_skill_card_state_machine(game* g) {
    printf("  [TEST] Testing skill card + basic card combo state machine...\n");
    
    if (!g) {
        printf("  [FAIL] Game state is NULL\n");
        return;
    }
    
    // Initialize card data first
    if (!init_card_data()) {
        printf("  [FAIL] Failed to initialize card data\n");
        return;
    }
    
    // Setup test scenario: player with skill cards and basic cards
    player* current_player = &g->players[0];
    
    // Clear existing hand
    current_player->hand.SIZE = 0;
    
    // Add a skill card (attack skill ID 11 - 快速射擊)
    pushbackVector(&current_player->hand, 11);
    
    // Add corresponding basic attack cards (IDs 1, 2, 3)
    pushbackVector(&current_player->hand, 1);  // 基本攻擊 LV1
    pushbackVector(&current_player->hand, 2);  // 基本攻擊 LV2
    
    // Set player energy to sufficient level
    current_player->energy = 10;
    g->now_turn_player_id = 0;
    
    printf("  [TEST] Initial setup:\n");
    printf("    Player 0 hand size: %d\n", current_player->hand.SIZE);
    printf("    Player 0 energy: %d\n", current_player->energy);
    printf("    Cards in hand: ");
    for (int i = 0; i < current_player->hand.SIZE; i++) {
        printf("%d ", current_player->hand.array[i]);
    }
    printf("\n");
    
    // Test USE_SKILL state processing
    printf("\n  [TEST] Testing USE_SKILL state...\n");
    
    // Simulate USE_SKILL state with skill card index 0 (card ID 11)
    int32_t skill_card_index = 0;
    
    // Test validation
    if (validate_use_skill(g, &skill_card_index)) {
        printf("    [PASS] USE_SKILL validation passed\n");
        
        // Process action
        printf("    Processing USE_SKILL action...\n");
        process_use_skill_action(g, &skill_card_index);
        
        // Check nowUsingCardID is set
        if (g->nowUsingCardID == 11) {
            printf("    [PASS] nowUsingCardID correctly set to %d\n", g->nowUsingCardID);
        } else {
            printf("    [FAIL] nowUsingCardID is %d, expected 11\n", g->nowUsingCardID);
        }
        
        // Check hand size decreased
        if (current_player->hand.SIZE == 1) {
            printf("    [PASS] Hand size correctly decreased to %d\n", current_player->hand.SIZE);
        } else {
            printf("    [FAIL] Hand size is %d, expected 1\n", current_player->hand.SIZE);
        }
        
        // Test state transition
        enum state next_state = get_next_state_use_skill(g, &skill_card_index);
        if (next_state == USEBASIC) {
            printf("    [PASS] State transition to USEBASIC\n");
        } else {
            printf("    [FAIL] State transition to %d, expected USEBASIC\n", next_state);
        }
        
    } else {
        printf("    [FAIL] USE_SKILL validation failed\n");
        return;
    }
    
    // Test USEBASIC state processing
    printf("\n  [TEST] Testing USEBASIC state...\n");
    
    // Simulate USEBASIC state with basic card index 0 (should be basic card ID 1)
    int32_t basic_card_index = 0;
    
    // Test validation
    if (validate_usebasic(g, &basic_card_index)) {
        printf("    [PASS] USEBASIC validation passed\n");
        
        // Store initial values for comparison
        int initial_hand_size = current_player->hand.SIZE;
        int initial_usecards_size = current_player->usecards.SIZE;
        
        // Process action
        printf("    Processing USEBASIC action (skill+basic combo execution)...\n");
        process_usebasic_action(g, &basic_card_index);
        
        // Check hand size decreased
        if (current_player->hand.SIZE == initial_hand_size - 1) {
            printf("    [PASS] Hand size correctly decreased to %d\n", current_player->hand.SIZE);
        } else {
            printf("    [FAIL] Hand size is %d, expected %d\n", current_player->hand.SIZE, initial_hand_size - 1);
        }
        
        // Check usecards increased (both skill and basic cards added)
        if (current_player->usecards.SIZE == initial_usecards_size + 2) {
            printf("    [PASS] Usecards size correctly increased to %d (skill + basic)\n", current_player->usecards.SIZE);
        } else {
            printf("    [FAIL] Usecards size is %d, expected %d\n", current_player->usecards.SIZE, initial_usecards_size + 2);
        }
        
        // Check nowUsingCardID reset
        if (g->nowUsingCardID == -1) {
            printf("    [PASS] nowUsingCardID correctly reset to -1\n");
        } else {
            printf("    [FAIL] nowUsingCardID is %d, expected -1\n", g->nowUsingCardID);
        }
        
        // Test state transition
        enum state next_state = get_next_state_usebasic(g, &basic_card_index);
        if (next_state == CHOOSE_MOVE) {
            printf("    [PASS] State transition to CHOOSE_MOVE\n");
        } else {
            printf("    [FAIL] State transition to %d, expected CHOOSE_MOVE\n", next_state);
        }
        
    } else {
        printf("    [FAIL] USEBASIC validation failed\n");
        return;
    }
    
    printf("\n  [TEST] Skill card + basic card combo test completed\n");
    printf("  [INFO] Check the debug logs above to verify proper timing of effect execution\n");
}

void test_turn_order_and_hand_size() {
    printf("\n[TEST] ===== Testing Random Turn Order and Hand Size Allocation =====\n");
    
    int first_player_counts[2] = {0, 0}; // Count how many times each player goes first
    int hand_size_correct_count = 0;
    int total_tests = 10;
    
    printf("[TEST] Running %d games to test random turn order...\n", total_tests);
    
    for (int test_run = 0; test_run < total_tests; test_run++) {
        printf("\n[TEST] --- Test Run %d ---\n", test_run + 1);
        
        // Setup a new game with random turn order
        setup_game(0, 1); // Little Red Riding Hood vs Snow White
        
        game* g = get_current_game_state();
        if (!g) {
            printf("  [FAIL] Could not get game state for test run %d\n", test_run + 1);
            continue;
        }
        
        // Check who goes first
        uint8_t first_player = g->now_turn_player_id;
        first_player_counts[first_player]++;
        
        printf("  First player: Player %d\n", first_player);
        
        // Check hand sizes
        int player0_hand_size = g->players[0].hand.SIZE;
        int player1_hand_size = g->players[1].hand.SIZE;
        
        printf("  Player 0 hand size: %d\n", player0_hand_size);
        printf("  Player 1 hand size: %d\n", player1_hand_size);
        
        // Verify hand size allocation based on turn order
        bool hand_sizes_correct = false;
        if (first_player == 0) {
            // Player 0 goes first: should have 4 cards, Player 1 should have 6
            hand_sizes_correct = (player0_hand_size == 4 && player1_hand_size == 6);
            printf("  Expected: P0=4 cards (first), P1=6 cards (second)\n");
        } else {
            // Player 1 goes first: should have 4 cards, Player 0 should have 6
            hand_sizes_correct = (player0_hand_size == 6 && player1_hand_size == 4);
            printf("  Expected: P0=6 cards (second), P1=4 cards (first)\n");
        }
        
        if (hand_sizes_correct) {
            printf("  [PASS] Hand sizes are correct for this turn order\n");
            hand_size_correct_count++;
        } else {
            printf("  [FAIL] Hand sizes are incorrect for this turn order\n");
        }
        
        // Clean up for next test
        // The game state will be reinitialized in the next setup_game() call
    }
    
    printf("\n[TEST] ===== Test Results Summary =====\n");
    printf("Total tests run: %d\n", total_tests);
    printf("Player 0 went first: %d times (%.1f%%)\n", 
           first_player_counts[0], 
           (first_player_counts[0] * 100.0) / total_tests);
    printf("Player 1 went first: %d times (%.1f%%)\n", 
           first_player_counts[1], 
           (first_player_counts[1] * 100.0) / total_tests);
    printf("Correct hand size allocation: %d/%d (%.1f%%)\n", 
           hand_size_correct_count, total_tests, 
           (hand_size_correct_count * 100.0) / total_tests);
    
    // Evaluate results
    bool randomness_good = (first_player_counts[0] > 0 && first_player_counts[1] > 0);
    bool hand_sizes_perfect = (hand_size_correct_count == total_tests);
    
    printf("\n[TEST] ===== Final Evaluation =====\n");
    if (randomness_good) {
        printf("[PASS] ✓ Turn order randomization is working (both players got to go first)\n");
    } else {
        printf("[FAIL] ✗ Turn order is not random (only one player ever went first)\n");
    }
    
    if (hand_sizes_perfect) {
        printf("[PASS] ✓ Hand size allocation is perfect (all tests correct)\n");
    } else {
        printf("[FAIL] ✗ Hand size allocation has issues (%d/%d tests failed)\n", 
               total_tests - hand_size_correct_count, total_tests);
    }
    
    if (randomness_good && hand_sizes_perfect) {
        printf("\n[TEST] 🎉 OVERALL RESULT: All turn order and hand size tests PASSED!\n");
    } else {
        printf("\n[TEST] ❌ OVERALL RESULT: Some tests FAILED. Check implementation.\n");
    }
    
    printf("\n[TEST] ===== Turn Order and Hand Size Test Complete =====\n");
}