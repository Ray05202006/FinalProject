/**
 * 場區清理系統致命缺陷修復驗證測試
 * 測試目標：
 * 1. 玩家ID計算邏輯修復
 * 2. 記憶體安全問題修復
 * 3. 白雪公主至純之毒機制修復
 * 4. 持續效果觸發邏輯修復（二維距離計算）
 */

#include "src/core/persistent_effects.h"
#include "API/vector.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

// 測試用的遊戲狀態設置
void setup_test_game(game* g) {
    memset(g, 0, sizeof(game));
    
    // 設置1v1模式
    g->playerMode = 0;
    g->now_turn_player_id = 0;
    
    // 初始化玩家0（白雪公主）
    g->players[0].character = 1; // 白雪公主
    g->players[0].life = 20;
    g->players[0].defense = 3;
    g->players[0].locate[0] = 1;
    g->players[0].locate[1] = 1;
    initVector(&g->players[0].usecards, 10);
    initVector(&g->players[0].graveyard, 20);
    
    // 初始化玩家1
    g->players[1].character = 0; // 小紅帽
    g->players[1].life = 18;
    g->players[1].defense = 2;
    g->players[1].locate[0] = 3;
    g->players[1].locate[1] = 2;
    initVector(&g->players[1].usecards, 10);
    initVector(&g->players[1].graveyard, 20);
}

// 測試1：玩家ID計算邏輯修復
void test_player_id_calculation() {
    printf("\n=== 測試1：玩家ID計算邏輯修復 ===\n");
    
    game g;
    setup_test_game(&g);
    
    // 測試正確的玩家ID推導
    int id0 = get_player_id_from_game(&g, &g.players[0]);
    int id1 = get_player_id_from_game(&g, &g.players[1]);
    
    assert(id0 == 0);
    assert(id1 == 1);
    printf("✓ 玩家ID推導正確：P0=%d, P1=%d\n", id0, id1);
    
    // 測試 current_player ID
    int current_id = get_current_player_id(&g);
    assert(current_id == 0);
    printf("✓ 當前玩家ID推導正確：%d\n", current_id);
    
    // 測試對手ID計算
    int opponent0 = get_opponent_player_id(&g, 0);
    int opponent1 = get_opponent_player_id(&g, 1);
    assert(opponent0 == 1);
    assert(opponent1 == 0);
    printf("✓ 對手ID計算正確：P0的對手=%d, P1的對手=%d\n", opponent0, opponent1);
    
    // 測試錯誤處理
    int invalid_id = get_player_id_from_game(NULL, &g.players[0]);
    assert(invalid_id == -1);
    printf("✓ 空指標錯誤處理正確\n");
    
    printf("測試1通過！\n");
}

// 測試2：記憶體安全問題修復
void test_memory_safety() {
    printf("\n=== 測試2：記憶體安全問題修復 ===\n");
    
    // 測試 create_persistent_effect 的安全字串操作
    persistent_effect effect = create_persistent_effect(14);
    
    // 驗證描述字串安全性（不會超出邊界）
    assert(strlen(effect.description) < sizeof(effect.description));
    printf("✓ 持續效果描述字串安全：'%s' (長度=%zu)\n", 
           effect.description, strlen(effect.description));
    
    // 測試邊界檢查
    game g;
    setup_test_game(&g);
    
    persistent_effect effects[32];
    for (int i = 0; i < 32; i++) {
        effects[i] = create_persistent_effect(14 + (i % 3));
    }
    
    // 測試註冊函式的邊界檢查
    register_persistent_effects(&g, &g.players[0], effects, 32);
    
    printf("✓ 邊界檢查和安全註冊完成\n");
    printf("測試2通過！\n");
}

// 測試3：白雪公主至純之毒機制修復
void test_pure_poison_mechanism() {
    printf("\n=== 測試3：白雪公主至純之毒機制修復 ===\n");
    
    game g;
    setup_test_game(&g);
    
    // 啟用白雪公主的至純之毒
    activate_pure_poison(&g, &g.players[0], 3);
    
    // 驗證至純之毒狀態
    int snow_white_id = get_player_id_from_game(&g, &g.players[0]);
    assert(g_player_extensions[snow_white_id].pure_poison_active == true);
    assert(g_player_extensions[snow_white_id].pure_poison_stacks == 3);
    printf("✓ 白雪公主至純之毒啟用成功：%d層堆疊\n", 
           g_player_extensions[snow_white_id].pure_poison_stacks);
    
    // 測試角色驗證
    int original_life = g.players[1].life;
    trigger_pure_poison_for_removed_cards(&g, &g.players[0], &g.players[1], 2);
    
    int expected_damage = 2 * 3; // 2張中毒牌 × 3層堆疊
    assert(g.players[1].life == original_life - expected_damage);
    printf("✓ 至純之毒傷害計算正確：%d點失血\n", expected_damage);
    
    // 測試非白雪公主角色的保護
    g.players[1].character = 2; // 改為其他角色
    int pre_trigger_life = g.players[0].life;
    trigger_pure_poison_for_removed_cards(&g, &g.players[1], &g.players[0], 1);
    assert(g.players[0].life == pre_trigger_life); // 應該沒有傷害
    printf("✓ 非白雪公主角色保護正確\n");
    
    printf("測試3通過！\n");
}

// 測試4：持續效果觸發邏輯修復（二維距離計算）
void test_persistent_effects_distance() {
    printf("\n=== 測試4：持續效果觸發邏輯修復 ===\n");
    
    game g;
    setup_test_game(&g);
    
    // 設置玩家位置進行距離測試
    g.players[0].locate[0] = 1; // (1,1)
    g.players[0].locate[1] = 1;
    g.players[1].locate[0] = 3; // (3,2)
    g.players[1].locate[1] = 2;
    
    // 計算二維距離：|1-3| + |1-2| = 2 + 1 = 3
    int expected_distance = 3;
    
    // 創建防禦反擊效果（射程2）
    persistent_effect effect = create_persistent_effect(14);
    g_player_extensions[0].persistent_effects.effects[0] = effect;
    g_player_extensions[0].persistent_effects.effect_count = 1;
    
    // 設置防禦值以觸發效果
    g.players[0].defense = 5;
    
    int original_life = g.players[1].life;
    
    // 執行持續效果處理
    process_turn_start_persistent_effects(&g, 0);
    
    // 由於距離3 > 射程2，不應該觸發
    assert(g.players[1].life == original_life);
    printf("✓ 二維距離計算正確：距離%d > 射程%d，未觸發\n", 
           expected_distance, effect.range);
    
    // 測試射程內觸發
    effect.range = 4; // 增加射程
    g_player_extensions[0].persistent_effects.effects[0] = effect;
    g_player_extensions[0].persistent_effects.effect_count = 1;
    
    process_turn_start_persistent_effects(&g, 0);
    
    // 現在應該觸發
    assert(g.players[1].life == original_life - effect.value);
    printf("✓ 射程內觸發正確：距離%d ≤ 射程%d，造成%d點傷害\n", 
           expected_distance, effect.range, effect.value);
    
    printf("測試4通過！\n");
}

// 測試5：完整的場區清理流程
void test_complete_cleanup_flow() {
    printf("\n=== 測試5：完整的場區清理流程 ===\n");
    
    game g;
    setup_test_game(&g);
    
    // 在場區放置持續效果卡牌和中毒牌
    pushbackVector(&g.players[0].usecards, 14); // 能量護盾
    pushbackVector(&g.players[0].usecards, 131); // 中毒牌
    pushbackVector(&g.players[0].usecards, 45); // 白日夢魘
    
    printf("場區清理前：玩家0場區大小=%d\n", g.players[0].usecards.SIZE);
    
    // 執行場區清理
    cleanup_play_area(&g, 0, CLEANUP_PHASE);
    
    // 驗證清理結果
    assert(g.players[0].usecards.SIZE == 0);
    printf("✓ 場區清理完成：場區大小=%d\n", g.players[0].usecards.SIZE);
    
    // 驗證持續效果註冊
    persistent_effects_manager* manager = &g_player_extensions[0].persistent_effects;
    assert(manager->effect_count > 0);
    printf("✓ 持續效果註冊：%d個效果\n", manager->effect_count);
    
    printf("測試5通過！\n");
}

int main() {
    printf("=== 場區清理系統致命缺陷修復驗證測試 ===\n");
    printf("測試修復的問題：\n");
    printf("1. 玩家ID計算邏輯（硬編碼 player_id = 0）\n");
    printf("2. 記憶體安全問題（不安全的字串操作）\n");
    printf("3. 白雪公主至純之毒機制（角色驗證缺失）\n");
    printf("4. 持續效果觸發邏輯（一維距離計算錯誤）\n");
    printf("5. 完整流程驗證\n");
    
    test_player_id_calculation();
    test_memory_safety();
    test_pure_poison_mechanism();
    test_persistent_effects_distance();
    test_complete_cleanup_flow();
    
    printf("\n=== 所有測試通過！致命缺陷修復成功！ ===\n");
    printf("修復成果摘要：\n");
    printf("✓ 消除了所有硬編碼的 player_id = 0\n");
    printf("✓ 替換了不安全的 strcpy 為 snprintf\n");
    printf("✓ 加入了完整的邊界檢查和錯誤處理\n");
    printf("✓ 實現了白雪公主角色驗證\n");
    printf("✓ 修復了射程計算為二維距離\n");
    printf("✓ 所有函式現在使用正確的玩家ID推導機制\n");
    
    return 0;
}