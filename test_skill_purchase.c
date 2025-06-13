#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "API/architecture.h"
#include "game_engine.h"
#include "energy_system.h"
#include "card_data.h"

// Forward declarations for functions we need
bool validate_buy_card_type(game* g, void* input_data);
void process_buy_card_type_action(game* g, void* input_data);

void test_skill_card_purchase() {
    printf("=== Testing Skill Card Purchase Implementation ===\n");
    
    // Initialize game
    setup_game(0, 1); // Red Hood vs Snow White
    game* g = get_current_game_state();
    
    // Set current player to player 0
    g->now_turn_player_id = 0;
    player* p = &g->players[0];
    
    // Give player some energy for purchasing
    p->energy = 10;
    
    printf("Initial state:\n");
    printf("  Player energy: %d\n", p->energy);
    printf("  Attack skill deck size: %d\n", p->attackSkill.SIZE);
    printf("  Defense skill deck size: %d\n", p->defenseSkill.SIZE);
    printf("  Move skill deck size: %d\n", p->moveSkill.SIZE);
    printf("  Skill buy decks - Attack: %d, Defense: %d, Move: %d\n", 
           g->skillBuyDeck[0].SIZE, g->skillBuyDeck[1].SIZE, g->skillBuyDeck[2].SIZE);
    
    // Test attack skill purchase (card_type = -1)
    printf("\n--- Testing Attack Skill Purchase ---\n");
    g->status = BUY_CARD_TYPE;
    int32_t attack_skill_type = -1;
    
    if (validate_buy_card_type(g, &attack_skill_type)) {
        printf("Validation passed for attack skill purchase\n");
        
        int initial_attack_skills = p->attackSkill.SIZE;
        int initial_energy = p->energy;
        int initial_supply = g->skillBuyDeck[0].SIZE;
        
        process_buy_card_type_action(g, &attack_skill_type);
        
        printf("After attack skill purchase:\n");
        printf("  Player energy: %d (was %d)\n", p->energy, initial_energy);
        printf("  Attack skill deck size: %d (was %d)\n", p->attackSkill.SIZE, initial_attack_skills);
        printf("  Attack skill supply: %d (was %d)\n", g->skillBuyDeck[0].SIZE, initial_supply);
        
        if (p->attackSkill.SIZE > initial_attack_skills) {
            printf("✓ Attack skill successfully purchased and added to player deck\n");
            printf("  Purchased skill card ID: %d\n", p->attackSkill.array[p->attackSkill.SIZE - 1]);
        } else {
            printf("✗ Attack skill purchase failed\n");
        }
    } else {
        printf("✗ Validation failed for attack skill purchase\n");
    }
    
    // Test defense skill purchase (card_type = -2)
    printf("\n--- Testing Defense Skill Purchase ---\n");
    int32_t defense_skill_type = -2;
    
    if (validate_buy_card_type(g, &defense_skill_type)) {
        printf("Validation passed for defense skill purchase\n");
        
        int initial_defense_skills = p->defenseSkill.SIZE;
        int initial_energy = p->energy;
        int initial_supply = g->skillBuyDeck[1].SIZE;
        
        process_buy_card_type_action(g, &defense_skill_type);
        
        printf("After defense skill purchase:\n");
        printf("  Player energy: %d (was %d)\n", p->energy, initial_energy);
        printf("  Defense skill deck size: %d (was %d)\n", p->defenseSkill.SIZE, initial_defense_skills);
        printf("  Defense skill supply: %d (was %d)\n", g->skillBuyDeck[1].SIZE, initial_supply);
        
        if (p->defenseSkill.SIZE > initial_defense_skills) {
            printf("✓ Defense skill successfully purchased and added to player deck\n");
            printf("  Purchased skill card ID: %d\n", p->defenseSkill.array[p->defenseSkill.SIZE - 1]);
        } else {
            printf("✗ Defense skill purchase failed\n");
        }
    } else {
        printf("✗ Validation failed for defense skill purchase\n");
    }
    
    // Test move skill purchase (card_type = -3)
    printf("\n--- Testing Move Skill Purchase ---\n");
    int32_t move_skill_type = -3;
    
    if (validate_buy_card_type(g, &move_skill_type)) {
        printf("Validation passed for move skill purchase\n");
        
        int initial_move_skills = p->moveSkill.SIZE;
        int initial_energy = p->energy;
        int initial_supply = g->skillBuyDeck[2].SIZE;
        
        process_buy_card_type_action(g, &move_skill_type);
        
        printf("After move skill purchase:\n");
        printf("  Player energy: %d (was %d)\n", p->energy, initial_energy);
        printf("  Move skill deck size: %d (was %d)\n", p->moveSkill.SIZE, initial_move_skills);
        printf("  Move skill supply: %d (was %d)\n", g->skillBuyDeck[2].SIZE, initial_supply);
        
        if (p->moveSkill.SIZE > initial_move_skills) {
            printf("✓ Move skill successfully purchased and added to player deck\n");
            printf("  Purchased skill card ID: %d\n", p->moveSkill.array[p->moveSkill.SIZE - 1]);
        } else {
            printf("✗ Move skill purchase failed\n");
        }
    } else {
        printf("✗ Validation failed for move skill purchase\n");
    }
    
    // Test energy insufficient scenario
    printf("\n--- Testing Insufficient Energy Scenario ---\n");
    p->energy = 0; // Set energy to 0
    printf("Setting player energy to 0\n");
    
    int32_t test_skill_type = -1;
    int initial_skills = p->attackSkill.SIZE;
    
    process_buy_card_type_action(g, &test_skill_type);
    
    if (p->attackSkill.SIZE == initial_skills) {
        printf("✓ Purchase correctly blocked due to insufficient energy\n");
    } else {
        printf("✗ Purchase should have been blocked but wasn't\n");
    }
    
    // Test invalid card type
    printf("\n--- Testing Invalid Card Type ---\n");
    int32_t invalid_type = -4; // Invalid skill type
    
    if (!validate_buy_card_type(g, &invalid_type)) {
        printf("✓ Invalid card type correctly rejected by validation\n");
    } else {
        printf("✗ Invalid card type should have been rejected\n");
    }
    
    printf("\n=== Skill Card Purchase Test Complete ===\n");
}

int main() {
    printf("Starting Skill Card Purchase Test\n\n");
    
    test_skill_card_purchase();
    
    printf("\nTest completed successfully!\n");
    return 0;
}