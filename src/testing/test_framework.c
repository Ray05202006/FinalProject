#include "test_framework.h"
#include "../core/game_engine.h"
#include "../util/card_data.h"
#include "../character/character_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static bool test_framework_initialized = false;
static test_config current_config;

// Initialize test framework
bool init_test_framework() {
    if (test_framework_initialized) {
        return true;
    }
    
    // Initialize card data first
    if (!init_card_data()) {
        printf("[TEST] Error: Failed to initialize card data\n");
        return false;
    }
    
    // Initialize default test configuration
    memset(&current_config, 0, sizeof(test_config));
    
    // Default card deck modifications
    current_config.modify_starting_deck = false;
    current_config.starting_deck_size = 6;
    for (int i = 0; i < MAX_STARTING_CARDS; i++) {
        current_config.starting_deck_cards[i] = 0;
    }
    
    // Default basic buy deck modifications
    current_config.modify_basic_buy_deck = false;
    for (int type = 0; type < 4; type++) {
        for (int level = 0; level < 3; level++) {
            current_config.basic_buy_deck_sizes[type][level] = -1; // -1 means use default
        }
    }
    
    // Default player modifications
    current_config.modify_player_stats = false;
    current_config.player_life[0] = current_config.player_life[1] = -1; // -1 means use default
    current_config.player_energy[0] = current_config.player_energy[1] = -1;
    current_config.player_position[0] = current_config.player_position[1] = -1;
    
    // Default AI behavior
    current_config.modify_ai_behavior = false;
    current_config.ai_always_attack = false;
    current_config.ai_always_defend = false;
    current_config.ai_random_moves = false;
    
    test_framework_initialized = true;
    printf("[TEST] Test framework initialized\n");
    return true;
}

// Set up specific test scenario
bool setup_test_scenario(test_scenario scenario) {
    if (!test_framework_initialized) {
        printf("[TEST] Error: Test framework not initialized\n");
        return false;
    }
    
    printf("[TEST] Setting up test scenario: %d\n", scenario);
    
    switch (scenario) {
        case TEST_ATTACK_RANGE:
            // Set up players adjacent to each other for range testing
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4
            current_config.player_position[1] = 4; // Position 5 (adjacent)
            
            // Give player specific attack cards for testing
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 6;
            current_config.starting_deck_cards[0] = 1; // Attack LV1
            current_config.starting_deck_cards[1] = 2; // Attack LV2
            current_config.starting_deck_cards[2] = 3; // Attack LV3
            current_config.starting_deck_cards[3] = 10; // General card
            current_config.starting_deck_cards[4] = 4; // Defense LV1
            current_config.starting_deck_cards[5] = 7; // Move LV1
            break;
            
        case TEST_ATTACK_OUT_OF_RANGE:
            // Set up players far apart to test range validation
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 0; // Position 1
            current_config.player_position[1] = 8; // Position 9 (far apart)
            
            // Give player attack cards
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 3;
            current_config.starting_deck_cards[0] = 1; // Attack LV1
            current_config.starting_deck_cards[1] = 2; // Attack LV2
            current_config.starting_deck_cards[2] = 3; // Attack LV3
            break;
            
        case TEST_MOVEMENT_SYSTEM:
            // Test movement mechanics
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4
            current_config.player_position[1] = 6; // Position 7
            
            // Give player movement cards
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 6;
            current_config.starting_deck_cards[0] = 7; // Move LV1
            current_config.starting_deck_cards[1] = 8; // Move LV2
            current_config.starting_deck_cards[2] = 9; // Move LV3
            current_config.starting_deck_cards[3] = 10; // General card
            current_config.starting_deck_cards[4] = 1; // Attack LV1
            current_config.starting_deck_cards[5] = 4; // Defense LV1
            break;
            
        case TEST_CARD_BUYING:
            // Test card purchasing system
            current_config.modify_basic_buy_deck = true;
            // Ensure specific cards are available for purchase
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    current_config.basic_buy_deck_sizes[type][level] = 5; // 5 cards of each type
                }
            }
            
            // Give player some energy for buying
            current_config.modify_player_stats = true;
            current_config.player_energy[0] = 10;
            current_config.player_energy[1] = 10;
            break;
            
        case TEST_DEFENSE_SYSTEM:
            // Test defense mechanics
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4
            current_config.player_position[1] = 4; // Position 5 (adjacent)
            
            // Give player defense cards
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 6;
            current_config.starting_deck_cards[0] = 4; // Defense LV1
            current_config.starting_deck_cards[1] = 5; // Defense LV2
            current_config.starting_deck_cards[2] = 6; // Defense LV3
            current_config.starting_deck_cards[3] = 10; // General card
            current_config.starting_deck_cards[4] = 1; // Attack LV1
            current_config.starting_deck_cards[5] = 7; // Move LV1
            break;
            
        case TEST_HIGH_DAMAGE_SCENARIO:
            // Test high damage combat
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4
            current_config.player_position[1] = 4; // Position 5 (adjacent)
            current_config.player_life[0] = 20;
            current_config.player_life[1] = 20;
            
            // Give player high-level attack cards
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 6;
            current_config.starting_deck_cards[0] = 3; // Attack LV3
            current_config.starting_deck_cards[1] = 3; // Attack LV3
            current_config.starting_deck_cards[2] = 3; // Attack LV3
            current_config.starting_deck_cards[3] = 3; // Attack LV3
            current_config.starting_deck_cards[4] = 10; // General card
            current_config.starting_deck_cards[5] = 10; // General card
            break;
            
        case TEST_AI_BEHAVIOR:
            // Test AI decision making
            current_config.modify_ai_behavior = true;
            current_config.ai_always_attack = true;
            
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4
            current_config.player_position[1] = 4; // Position 5 (adjacent)
            break;
            
        case TEST_JSON_PARSING:
            // JSON parsing test doesn't need special game setup
            // Just use default configuration
            printf("[TEST] JSON parsing test - using default configuration\n");
            break;
            
        case TEST_SKILL_CARD_USAGE:
            // Set up players with skill cards and basic cards for combo testing
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4
            current_config.player_position[1] = 4; // Position 5 (adjacent)
            current_config.player_life[0] = 30;
            current_config.player_life[1] = 30;
            current_config.player_energy[0] = 10;
            current_config.player_energy[1] = 10;
            
            // Give player skill and basic cards for testing
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 4;
            current_config.starting_deck_cards[0] = 11; // Skill card (快速射擊)
            current_config.starting_deck_cards[1] = 1;  // Basic attack LV1
            current_config.starting_deck_cards[2] = 2;  // Basic attack LV2
            current_config.starting_deck_cards[3] = 10; // General card
            
            printf("[TEST] Skill card usage test - configured with skill and basic cards\n");
            break;
            
        case TEST_MULAN_DEFENSIVE_COUNTER:
            // Set up Mulan defensive counter test scenario
            current_config.modify_player_stats = true;
            current_config.player_position[0] = 3; // Position 4 (attacker)
            current_config.player_position[1] = 4; // Position 5 (Mulan, adjacent)
            current_config.player_life[0] = 20;
            current_config.player_life[1] = 15; // Mulan with less life to test damage
            current_config.player_energy[0] = 10;
            current_config.player_energy[1] = 8;
            
            // Give attacker (P0) attack cards
            current_config.modify_starting_deck = true;
            current_config.starting_deck_size = 6;
            current_config.starting_deck_cards[0] = 1; // Attack LV1
            current_config.starting_deck_cards[1] = 2; // Attack LV2
            current_config.starting_deck_cards[2] = 3; // Attack LV3
            current_config.starting_deck_cards[3] = 10; // General card
            current_config.starting_deck_cards[4] = 4; // Defense LV1
            current_config.starting_deck_cards[5] = 7; // Move LV1
            
            printf("[TEST] Mulan defensive counter test - P1 (Mulan) will have defense/general cards to counter with\n");
            printf("[TEST] Character setup: P0=Attacker, P1=Mulan(4)\n");
            break;
            
        default:
            printf("[TEST] Unknown test scenario: %d\n", scenario);
            return false;
    }
    
    printf("[TEST] Test scenario %d configured successfully\n", scenario);
    return true;
}

// Apply test configuration to game
bool apply_test_config(game* g) {
    if (!test_framework_initialized || !g) {
        printf("[TEST] Error: Invalid parameters for apply_test_config\n");
        return false;
    }
    
    printf("[TEST] Applying test configuration to game\n");
    
    // Apply player stat modifications
    if (current_config.modify_player_stats) {
        for (int i = 0; i < 2; i++) {
            if (current_config.player_life[i] >= 0) {
                g->players[i].life = current_config.player_life[i];
                printf("[TEST] Set player %d life to %d\n", i, current_config.player_life[i]);
            }
            
            if (current_config.player_energy[i] >= 0) {
                g->players[i].energy = current_config.player_energy[i];
                printf("[TEST] Set player %d energy to %d\n", i, current_config.player_energy[i]);
            }
            
            if (current_config.player_position[i] >= 0) {
                g->players[i].locate[0] = current_config.player_position[i];
                g->players[i].locate[1] = 0;
                printf("[TEST] Set player %d position to %d\n", i, current_config.player_position[i]);
            }
        }
    }
    
    // Apply starting deck modifications (only to player 0 for testing)
    if (current_config.modify_starting_deck) {
        vector* hand = &g->players[0].hand;
        hand->SIZE = 0; // Clear existing hand
        
        for (int i = 0; i < current_config.starting_deck_size && i < MAX_STARTING_CARDS; i++) {
            if (current_config.starting_deck_cards[i] > 0) {
                pushbackVector(hand, current_config.starting_deck_cards[i]);
                printf("[TEST] Added card ID %d to player 0 hand\n", current_config.starting_deck_cards[i]);
            }
        }
    }
    
    // Special setup for Mulan defensive counter test
    // Check if we're testing Mulan by examining the test configuration
    if (current_config.modify_player_stats && 
        current_config.player_life[1] == 15 && 
        current_config.player_position[1] == 4) {
        
        // Set P1 to be Mulan (character 4)
        g->players[1].character = 4;
        
        // Initialize Mulan's KI system
        g->players[1].mulan.KI_TOKEN = 0;
        g->players[1].mulan.extraCard = 0;
        g->players[1].mulan.extraDraw = 0;
        
        // Give Mulan defense and general cards for testing defensive counter
        vector* mulan_hand = &g->players[1].hand;
        mulan_hand->SIZE = 0; // Clear existing hand
        
        // Add cards that can be used for defensive counter
        pushbackVector(mulan_hand, 4);  // Defense LV1
        pushbackVector(mulan_hand, 5);  // Defense LV2
        pushbackVector(mulan_hand, 10); // General card
        pushbackVector(mulan_hand, 7);  // Move LV1 (cannot be used for counter)
        
        printf("[TEST] Special Mulan setup: Character=4, KI_TOKEN=0\n");
        printf("[TEST] Mulan hand: Defense LV1, Defense LV2, General, Move LV1\n");
        printf("[TEST] Expected: Can counter with first 3 cards, not the 4th\n");
    }
    
    // Apply basic buy deck modifications
    if (current_config.modify_basic_buy_deck) {
        for (int type = 0; type < 4; type++) {
            for (int level = 0; level < 3; level++) {
                if (current_config.basic_buy_deck_sizes[type][level] >= 0) {
                    g->basicBuyDeck[type][level].SIZE = current_config.basic_buy_deck_sizes[type][level];
                    printf("[TEST] Set basic buy deck [%d][%d] size to %d\n", 
                           type, level, current_config.basic_buy_deck_sizes[type][level]);
                }
            }
        }
    }
    
    printf("[TEST] Test configuration applied successfully\n");
    return true;
}

// Set custom deck for player
bool set_custom_deck(int player_id, int32_t* cards, int card_count) {
    if (!test_framework_initialized || player_id < 0 || player_id > 1 || !cards || card_count <= 0) {
        printf("[TEST] Error: Invalid parameters for set_custom_deck\n");
        return false;
    }
    
    current_config.modify_starting_deck = true;
    current_config.starting_deck_size = (card_count > MAX_STARTING_CARDS) ? MAX_STARTING_CARDS : card_count;
    
    for (int i = 0; i < current_config.starting_deck_size; i++) {
        current_config.starting_deck_cards[i] = cards[i];
    }
    
    printf("[TEST] Custom deck set for player %d with %d cards\n", player_id, current_config.starting_deck_size);
    return true;
}

// Set player stats
bool set_player_stats(int player_id, int life, int energy, int position) {
    if (!test_framework_initialized || player_id < 0 || player_id > 1) {
        printf("[TEST] Error: Invalid player ID for set_player_stats\n");
        return false;
    }
    
    current_config.modify_player_stats = true;
    
    if (life >= 0) {
        current_config.player_life[player_id] = life;
    }
    if (energy >= 0) {
        current_config.player_energy[player_id] = energy;
    }
    if (position >= 0 && position <= 8) {
        current_config.player_position[player_id] = position;
    }
    
    printf("[TEST] Player %d stats set: life=%d, energy=%d, position=%d\n", 
           player_id, life, energy, position);
    return true;
}

// Set basic buy deck availability
bool set_basic_buy_deck(int type, int level, int count) {
    if (!test_framework_initialized || type < 0 || type > 3 || level < 0 || level > 2 || count < 0) {
        printf("[TEST] Error: Invalid parameters for set_basic_buy_deck\n");
        return false;
    }
    
    current_config.modify_basic_buy_deck = true;
    current_config.basic_buy_deck_sizes[type][level] = count;
    
    printf("[TEST] Basic buy deck [%d][%d] set to %d cards\n", type, level, count);
    return true;
}

// Generate test report
void generate_test_report(const char* test_name) {
    if (!test_framework_initialized) {
        printf("[TEST] Error: Test framework not initialized\n");
        return;
    }
    
    printf("\n========== TEST REPORT: %s ==========\n", test_name);
    printf("Timestamp: %s", ctime(&(time_t){time(NULL)}));
    
    if (current_config.modify_player_stats) {
        printf("Player modifications applied:\n");
        for (int i = 0; i < 2; i++) {
            printf("  Player %d: life=%d, energy=%d, position=%d\n", 
                   i, current_config.player_life[i], current_config.player_energy[i], 
                   current_config.player_position[i]);
        }
    }
    
    if (current_config.modify_starting_deck) {
        printf("Starting deck modified: %d cards\n", current_config.starting_deck_size);
        printf("  Cards: ");
        for (int i = 0; i < current_config.starting_deck_size; i++) {
            printf("%d ", current_config.starting_deck_cards[i]);
        }
        printf("\n");
    }
    
    if (current_config.modify_basic_buy_deck) {
        printf("Basic buy deck modifications applied\n");
        for (int type = 0; type < 4; type++) {
            for (int level = 0; level < 3; level++) {
                if (current_config.basic_buy_deck_sizes[type][level] >= 0) {
                    printf("  [%d][%d]: %d cards\n", type, level, current_config.basic_buy_deck_sizes[type][level]);
                }
            }
        }
    }
    
    if (current_config.modify_ai_behavior) {
        printf("AI behavior modifications:\n");
        printf("  Always attack: %s\n", current_config.ai_always_attack ? "Yes" : "No");
        printf("  Always defend: %s\n", current_config.ai_always_defend ? "Yes" : "No");
        printf("  Random moves: %s\n", current_config.ai_random_moves ? "Yes" : "No");
    }
    
    printf("========================================\n\n");
}

// Cleanup test framework
void cleanup_test_framework() {
    if (test_framework_initialized) {
        memset(&current_config, 0, sizeof(test_config));
        test_framework_initialized = false;
        printf("[TEST] Test framework cleaned up\n");
    }
}