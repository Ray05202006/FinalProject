#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "API/architecture.h"
#include "src/character/kaguya_functions.h"
#include "src/core/persistent_effects.h"

// 簡化的測試框架
#define TEST_ASSERT(condition, message) \
    if (!(condition)) { \
        printf("FAIL: %s\n", message); \
        return 0; \
    } else { \
        printf("PASS: %s\n", message); \
    }

#define TEST_START(test_name) \
    printf("\n=== Testing %s ===\n", test_name);

#define TEST_END() \
    printf("All tests passed!\n");

// 測試用的遊戲狀態初始化
void init_test_game(game* g) {
    // 清零遊戲狀態
    memset(g, 0, sizeof(game));
    
    // 設置1v1模式
    g->playerMode = 0;
    g->now_turn_player_id = 0;
    
    // 初始化玩家0為輝夜姬
    g->players[0].character = 5;
    g->players[0].life = 20;
    g->players[0].maxlife = 20;
    g->players[0].defense = 5;
    g->players[0].maxdefense = 10;
    g->players[0].locate[0] = 4;
    g->players[0].locate[1] = 1;
    
    // 初始化玩家1
    g->players[1].character = 0;
    g->players[1].life = 20;
    g->players[1].maxlife = 20;
    g->players[1].defense = 3; // 低於輝夜姬的防禦
    g->players[1].maxdefense = 10;
    g->players[1].locate[0] = 5;
    g->players[1].locate[1] = 1;
    
    // 初始化向量
    initVector(&g->players[0].hand);
    initVector(&g->players[0].graveyard);
    initVector(&g->players[1].hand);
    initVector(&g->players[1].graveyard);
    
    // 清空持續效果
    memset(&g_player_extensions[0], 0, sizeof(player_extensions));
    memset(&g_player_extensions[1], 0, sizeof(player_extensions));
}

// 測試上下文系統
int test_context_system() {
    TEST_START("Context System");
    
    game g;
    init_test_game(&g);
    
    // 測試設置和取得上下文
    SET_KAGUYA_CONTEXT(&g, KAGUYA_CONTEXT_SPIRITUAL_INSTINCT);
    kaguya_context_t context = GET_KAGUYA_CONTEXT(&g);
    TEST_ASSERT(context == KAGUYA_CONTEXT_SPIRITUAL_INSTINCT, "Context set and get correctly");
    
    // 測試清除上下文
    SET_KAGUYA_CONTEXT(&g, KAGUYA_CONTEXT_NORMAL);
    context = GET_KAGUYA_CONTEXT(&g);
    TEST_ASSERT(context == KAGUYA_CONTEXT_NORMAL, "Context cleared correctly");
    
    return 1;
}

// 測試靈性本能條件檢查
int test_spiritual_instinct_condition() {
    TEST_START("Spiritual Instinct Condition");
    
    game g;
    init_test_game(&g);
    
    // 測試條件滿足：輝夜姬防禦5 > 對手防禦3
    bool result = kaguya_check_spiritual_instinct_condition(&g, 0, 1);
    TEST_ASSERT(result == true, "Spiritual instinct condition met (5 > 3)");
    
    // 測試條件不滿足：提高對手防禦
    g.players[1].defense = 6;
    result = kaguya_check_spiritual_instinct_condition(&g, 0, 1);
    TEST_ASSERT(result == false, "Spiritual instinct condition not met (5 < 6)");
    
    // 測試已使用標記
    g.players[1].defense = 3; // 恢復條件
    g_player_extensions[0].kaguya_effects.spiritual_instinct_used = 1;
    result = kaguya_check_spiritual_instinct_condition(&g, 0, 1);
    TEST_ASSERT(result == false, "Spiritual instinct already used this turn");
    
    return 1;
}

// 測試移動對手功能
int test_move_opponent_nearby() {
    TEST_START("Move Opponent Nearby");
    
    game g;
    init_test_game(&g);
    
    // 記錄原始位置
    uint8_t old_x = g.players[1].locate[0];
    uint8_t old_y = g.players[1].locate[1];
    
    // 測試向左移動對手
    bool result = kaguya_move_opponent_nearby(&g, 0, 1, -1);
    TEST_ASSERT(result == true, "Successfully moved opponent left");
    
    // 檢查新位置
    uint8_t expected_x = (g.players[0].locate[0] > 0) ? g.players[0].locate[0] - 1 : g.players[0].locate[0] + 1;
    TEST_ASSERT(g.players[1].locate[0] == expected_x, "Opponent moved to correct position (left of Kaguya)");
    TEST_ASSERT(g.players[1].locate[1] == g.players[0].locate[1], "Opponent has same Y coordinate as Kaguya");
    
    return 1;
}

// 測試躁動血性持續效果
int test_restless_bloodlust_effect() {
    TEST_START("Restless Bloodlust Effect");
    
    game g;
    init_test_game(&g);
    
    // 設置躁動血性持續效果
    g_player_extensions[0].kaguya_effects.restless_bloodlust_turns = 1;
    
    // 記錄對手原始生命值
    int old_life = g.players[1].life;
    
    // 觸發回合開始檢查
    kaguya_turn_start_check(&g, 0);
    
    // 檢查傷害是否造成
    TEST_ASSERT(g.players[1].life == old_life - 3, "Restless bloodlust dealt 3 damage");
    
    // 檢查狀態是否正確設置
    TEST_ASSERT(g.status == CHOOSE_MOVE_NEARBY, "Game state changed to CHOOSE_MOVE_NEARBY");
    
    // 檢查上下文是否正確設置
    kaguya_context_t context = GET_KAGUYA_CONTEXT(&g);
    TEST_ASSERT(context == KAGUYA_CONTEXT_RESTLESS_BLOODLUST, "Context set to restless bloodlust");
    
    return 1;
}

// 測試注定審判持續效果
int test_destined_judgment_effect() {
    TEST_START("Destined Judgment Effect");
    
    game g;
    init_test_game(&g);
    
    // 設置注定審判效果
    g_player_extensions[0].kaguya_effects.destined_judgment_active = 1;
    
    // 記錄對手原始生命值
    int old_life = g.players[1].life;
    int defense_diff = g.players[0].defense - g.players[1].defense; // 5 - 3 = 2
    
    // 觸發注定審判效果
    kaguya_trigger_destined_judgment_effect(&g, 0);
    
    // 檢查生命失去是否正確
    TEST_ASSERT(g.players[1].life == old_life - defense_diff, "Destined judgment caused correct life loss");
    
    // 檢查效果是否被清除
    TEST_ASSERT(g_player_extensions[0].kaguya_effects.destined_judgment_active == 0, "Destined judgment effect cleared");
    
    return 1;
}

// 主測試函數
int main() {
    printf("=== Kaguya State Transition System Tests ===\n");
    
    // 執行所有測試
    if (!test_context_system()) return 1;
    if (!test_spiritual_instinct_condition()) return 1;
    if (!test_move_opponent_nearby()) return 1;
    if (!test_restless_bloodlust_effect()) return 1;
    if (!test_destined_judgment_effect()) return 1;
    
    TEST_END();
    
    printf("\n=== All Kaguya State Transition Tests Passed! ===\n");
    return 0;
}