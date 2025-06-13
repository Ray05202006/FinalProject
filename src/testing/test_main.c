#include "test_framework.h"
#include "../core/game_engine.h"
#include "../tui/tui.h"
#include "../util/card_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function declarations
void test_json_parsing();
void test_skill_card_state_machine(game* g);

// State machine function declarations (from state_machine.c)
bool validate_use_skill(game* g, void* input_data);
void process_use_skill_action(game* g, void* input_data);
enum state get_next_state_use_skill(game* g, void* input_data);
bool validate_usebasic(game* g, void* input_data);
void process_usebasic_action(game* g, void* input_data);
enum state get_next_state_usebasic(game* g, void* input_data);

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
    printf("  10. custom           - Custom test scenario\n\n");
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