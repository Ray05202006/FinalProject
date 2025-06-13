#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/sleepingBeauty_functions.h"
#include "src/util/card_data.h"
#include <stdio.h>
#include <assert.h>

void test_sleeping_beauty_awaken_system();
void test_sleeping_beauty_attack_skills();
void test_sleeping_beauty_defense_skills();
void test_sleeping_beauty_move_skills();
void test_sleeping_beauty_special_skills();
void test_sleeping_beauty_transformations();

int main() {
    printf("=== Testing Sleeping Beauty Implementation ===\n");
    
    // Initialize game system
    init_client();
    init_engine_logging();
    init_card_data();
    
    // Run all tests
    test_sleeping_beauty_awaken_system();
    test_sleeping_beauty_attack_skills();
    test_sleeping_beauty_defense_skills();
    test_sleeping_beauty_move_skills();
    test_sleeping_beauty_special_skills();
    test_sleeping_beauty_transformations();
    
    printf("\n=== All Sleeping Beauty tests passed! ===\n");
    
    // Cleanup
    close_engine_logging();
    destroy_client();
    
    return 0;
}

void test_sleeping_beauty_awaken_system() {
    printf("\n[TEST] Sleeping Beauty Awaken System\n");
    
    // Setup game with Sleeping Beauty
    game* g = get_current_game_state();
    setup_game(2, 0); // Sleeping Beauty vs Red Hood
    
    player* sb = &g->players[0];
    
    // Test initial state
    assert(sb->sleepingBeauty.AWAKEN_TOKEN == 0);
    assert(sb->sleepingBeauty.AWAKEN == 0);
    printf("✓ Initial awaken system state correct\n");
    
    // Test adding awaken tokens
    int added = sleepingBeauty_add_awaken_tokens(sb, 3);
    assert(added == 3);
    assert(sb->sleepingBeauty.AWAKEN_TOKEN == 3);
    printf("✓ Adding awaken tokens works\n");
    
    // Test token limit
    sleepingBeauty_add_awaken_tokens(sb, 5);
    assert(sb->sleepingBeauty.AWAKEN_TOKEN == 6); // Should cap at 6
    printf("✓ Awaken token limit enforced\n");
    
    // Test spending tokens
    int spent = sleepingBeauty_spend_awaken_tokens(sb, 2);
    assert(spent == 2);
    assert(sb->sleepingBeauty.AWAKEN_TOKEN == 4);
    printf("✓ Spending awaken tokens works\n");
    
    // Test state switching
    sleepingBeauty_set_awaken_state(sb, 1);
    assert(sleepingBeauty_is_awaken(sb) == 1);
    printf("✓ Awaken state switching works\n");
}

void test_sleeping_beauty_attack_skills() {
    printf("\n[TEST] Sleeping Beauty Attack Skills\n");
    
    game* g = get_current_game_state();
    setup_game(2, 0); // Sleeping Beauty vs Red Hood
    
    player* sb = &g->players[0];
    player* target = &g->players[1];
    
    // Set initial values
    g->nowATK = 2;
    target->life = 30;
    target->defense = 0;
    
    // Test Heart Tremor (ID 35) - no self damage
    card_effect_result result = execute_card_effect(g, 0, 35, 1, NULL);
    assert(result.success);
    printf("✓ Heart Tremor basic attack works\n");
    
    // Test Heart Tremor with self damage
    int self_damage = 1;
    sb->life = 42; // Reset life
    target->life = 30; // Reset target life
    result = execute_card_effect(g, 0, 35, 1, &self_damage);
    assert(result.success);
    assert(sb->life < 42); // Should have taken self damage
    printf("✓ Heart Tremor with self damage works\n");
    
    // Test Heart Fury (ID 36)
    g->nowATK = 1;
    target->life = 30;
    result = execute_card_effect(g, 0, 36, 1, NULL);
    assert(result.success);
    printf("✓ Heart Fury works\n");
    
    // Test Heart Rage (ID 37)
    target->life = 30;
    result = execute_card_effect(g, 0, 37, 1, NULL);
    assert(result.success);
    printf("✓ Heart Rage works\n");
}

void test_sleeping_beauty_defense_skills() {
    printf("\n[TEST] Sleeping Beauty Defense Skills\n");
    
    game* g = get_current_game_state();
    setup_game(2, 0);
    
    player* sb = &g->players[0];
    g->nowDEF = 2;
    sb->sleepingBeauty.AWAKEN_TOKEN = 1;
    
    // Test Burst Lock (ID 38)
    card_effect_result result = execute_card_effect(g, 0, 38, 1, NULL);
    assert(result.success);
    assert(sb->sleepingBeauty.atkRise == 1);
    assert(sb->sleepingBeauty.atkRiseTime == 3); // nowDEF + awaken tokens
    printf("✓ Burst Lock enhancement works\n");
    
    // Test Burst Bone (ID 39)
    result = execute_card_effect(g, 0, 39, 1, NULL);
    assert(result.success);
    assert(sb->sleepingBeauty.atkRise == 2);
    printf("✓ Burst Bone enhancement works\n");
    
    // Test Burst Soul (ID 40)
    result = execute_card_effect(g, 0, 40, 1, NULL);
    assert(result.success);
    assert(sb->sleepingBeauty.atkRise == 3);
    printf("✓ Burst Soul enhancement works\n");
}

void test_sleeping_beauty_move_skills() {
    printf("\n[TEST] Sleeping Beauty Move Skills\n");
    
    game* g = get_current_game_state();
    setup_game(2, 0);
    
    player* sb = &g->players[0];
    player* target = &g->players[1];
    
    // Set positions
    sb->locate[0] = 3;
    target->locate[0] = 6;
    target->life = 30;
    g->nowMOV = 2;
    sb->sleepingBeauty.AWAKEN_TOKEN = 1;
    
    // Test Dark Touch (ID 41) - Range 2
    card_effect_result result = execute_card_effect(g, 0, 41, 1, NULL);
    assert(result.success);
    printf("✓ Dark Touch works\n");
    
    // Test Dark Entangle (ID 42) - Range 3
    target->locate[0] = 6; // Reset position
    result = execute_card_effect(g, 0, 42, 1, NULL);
    assert(result.success);
    printf("✓ Dark Entangle works\n");
    
    // Test Dark Strangle (ID 43) - Range 4
    target->locate[0] = 7; // Reset position
    result = execute_card_effect(g, 0, 43, 1, NULL);
    assert(result.success);
    printf("✓ Dark Strangle works\n");
}

void test_sleeping_beauty_special_skills() {
    printf("\n[TEST] Sleeping Beauty Special Skills\n");
    
    game* g = get_current_game_state();
    setup_game(2, 0);
    
    player* sb = &g->players[0];
    
    // Test Awaken Sleep (ID 44)
    sb->sleepingBeauty.AWAKEN_TOKEN = 2;
    card_effect_result result = execute_card_effect(g, 0, 44, 1, NULL);
    assert(result.success);
    assert(sb->sleepingBeauty.AWAKEN_TOKEN >= 5); // Should have gained 3
    assert(sb->sleepingBeauty.AWAKEN == 1); // Should be awaken
    printf("✓ Awaken Sleep works\n");
    
    // Test Day Nightmare (ID 45)
    result = execute_card_effect(g, 0, 45, 1, NULL);
    assert(result.success);
    assert(sb->sleepingBeauty.dayNightmareDrawRemind == 1);
    printf("✓ Day Nightmare persistent effect set\n");
    
    // Test Blood Recast (ID 46)
    sb->sleepingBeauty.AWAKEN_TOKEN = 4;
    sb->life = 20;
    result = execute_card_effect(g, 0, 46, 1, NULL);
    assert(result.success);
    assert(sb->sleepingBeauty.AWAKEN_TOKEN == 0); // Should have spent all tokens
    assert(sb->life > 20); // Should have healed
    printf("✓ Blood Recast healing works\n");
}

void test_sleeping_beauty_transformations() {
    printf("\n[TEST] Sleeping Beauty Transformations\n");
    
    game* g = get_current_game_state();
    setup_game(2, 0);
    
    player* sb = &g->players[0];
    
    // Test Bloodletting Therapy (ID 143)
    sb->life = 30;
    sb->sleepingBeauty.usedmeta1 = 0;
    int life_cost = 2;
    card_effect_result result = execute_card_effect(g, 0, 143, 1, &life_cost);
    assert(result.success);
    assert(sb->life == 28); // Should have lost 2 life
    assert(sb->sleepingBeauty.usedmeta1 == 1); // Should be marked as used
    printf("✓ Bloodletting Therapy works\n");
    
    // Test Mental Barrier (ID 145)
    sb->defense = 0;
    int skill_level = 2;
    result = execute_card_effect(g, 0, 145, 1, &skill_level);
    assert(result.success);
    assert(sb->defense == 2); // Should have gained defense
    printf("✓ Mental Barrier works\n");
    
    // Test Forced Treatment (ID 146)
    sb->life = 20;
    result = execute_card_effect(g, 0, 146, 1, NULL);
    assert(result.success);
    assert(sb->life == 25); // Should have healed 5
    printf("✓ Forced Treatment works\n");
}