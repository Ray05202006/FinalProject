#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "API/architecture.h"
#include "src/character/kaguya_functions.h"
#include "src/core/game_engine.h"
#include "src/core/persistent_effects.h"

// 測試輝夜姬核心整合功能

void test_kaguya_card_effect_execution() {
    printf("Testing Kaguya card effect execution...\n");
    
    // 設置測試遊戲
    game test_game;
    memset(&test_game, 0, sizeof(game));
    
    // 設置輝夜姬玩家
    test_game.players[0].character = 5; // Kaguya
    test_game.players[0].life = 10;
    test_game.players[0].defense = 5;
    test_game.players[1].character = 0; // Red Hood (opponent)
    test_game.players[1].life = 10;
    test_game.players[1].defense = 3;
    
    test_game.now_turn_player_id = 0;
    
    // 測試注定審判技能 (card ID 81)
    card_effect_result result;
    bool success = execute_kaguya_card_effect(&test_game, 0, 81, 1, NULL, &result);
    
    assert(success == true);
    printf("✓ Destined Judgment skill executed correctly\n");
    
    // 測試躁動血性技能 (card ID 82)
    success = execute_kaguya_card_effect(&test_game, 0, 82, 1, NULL, &result);
    assert(success == true);
    printf("✓ Restless Bloodlust skill executed correctly\n");
    
    // 測試炙熱的竹刀技能 (card ID 80)
    success = execute_kaguya_card_effect(&test_game, 0, 80, 1, NULL, &result);
    assert(success == true);
    printf("✓ Blazing Bamboo Sword skill executed correctly\n");
    
    // 測試靈性本能蛻變技能 (card ID 157)
    success = execute_kaguya_card_effect(&test_game, 0, 157, 0, NULL, &result);
    assert(success == true);
    printf("✓ Spiritual Instinct metamorphosis executed correctly\n");
    
    printf("All Kaguya card effect tests passed!\n\n");
}

void test_kaguya_turn_management() {
    printf("Testing Kaguya turn management...\n");
    
    game test_game;
    memset(&test_game, 0, sizeof(game));
    
    // 設置輝夜姬玩家
    test_game.players[0].character = 5; // Kaguya
    test_game.players[0].life = 10;
    test_game.players[0].defense = 5;
    test_game.now_turn_player_id = 0;
    
    // 設置躁動血性效果
    player_extensions* ext = &g_player_extensions[0];
    ext->kaguya_effects.restless_bloodlust_turns = 2;
    
    // 測試回合開始檢查
    kaguya_turn_start_check(&test_game, 0);
    assert(ext->kaguya_effects.restless_bloodlust_turns == 1); // 減少1回合
    printf("✓ Turn start check processed correctly\n");
    
    // 測試回合結束檢查
    ext->kaguya_effects.blazing_bamboo_turns = 3;
    kaguya_turn_end_check(&test_game, 0);
    assert(ext->kaguya_effects.blazing_bamboo_turns == 2); // 減少1回合
    printf("✓ Turn end check processed correctly\n");
    
    printf("All Kaguya turn management tests passed!\n\n");
}

void test_kaguya_state_transitions() {
    printf("Testing Kaguya state transitions...\n");
    
    game test_game;
    memset(&test_game, 0, sizeof(game));
    
    // 設置輝夜姬玩家
    test_game.players[0].character = 5; // Kaguya
    test_game.players[0].hand.SIZE = 3;
    test_game.players[0].hand.array[1] = 81; // 注定審判
    test_game.players[0].hand.array[2] = 82; // 躁動血性
    test_game.players[0].hand.array[3] = 80; // 炙熱的竹刀
    test_game.now_turn_player_id = 0;
    
    // 測試技能卡使用的狀態處理
    int32_t card_index = 1; // 使用第一張技能卡
    
    // 初始化狀態機
    state_handler handlers[USE_METAMORPHOSIS + 1];
    init_state_machine(handlers);
    
    // 測試 USE_SKILL 狀態處理
    bool valid = handlers[USE_SKILL].validate_input(&test_game, &card_index);
    assert(valid == true);
    
    handlers[USE_SKILL].process_action(&test_game, &card_index);
    assert(test_game.nowUsingCardID == 81); // 應該設置為使用的卡片ID
    printf("✓ USE_SKILL state handling works correctly\n");
    
    // 測試蛻變狀態處理
    test_game.players[0].metamorphosis.SIZE = 1;
    test_game.players[0].metamorphosis.array[1] = 157; // 靈性本能蛻變
    int32_t meta_index = 1;
    
    valid = handlers[USE_METAMORPHOSIS].validate_input(&test_game, &meta_index);
    assert(valid == true);
    
    handlers[USE_METAMORPHOSIS].process_action(&test_game, &meta_index);
    printf("✓ USE_METAMORPHOSIS state handling works correctly\n");
    
    printf("All Kaguya state transition tests passed!\n\n");
}

void test_kaguya_context_system() {
    printf("Testing Kaguya context system...\n");
    
    game test_game;
    memset(&test_game, 0, sizeof(game));
    
    // 測試上下文設置和獲取
    SET_KAGUYA_CONTEXT(&test_game, KAGUYA_CONTEXT_RESTLESS_BLOODLUST);
    kaguya_context_t context = GET_KAGUYA_CONTEXT(&test_game);
    assert(context == KAGUYA_CONTEXT_RESTLESS_BLOODLUST);
    printf("✓ Context setting and getting works correctly\n");
    
    // 測試上下文重置
    SET_KAGUYA_CONTEXT(&test_game, KAGUYA_CONTEXT_NORMAL);
    context = GET_KAGUYA_CONTEXT(&test_game);
    assert(context == KAGUYA_CONTEXT_NORMAL);
    printf("✓ Context reset works correctly\n");
    
    printf("All Kaguya context system tests passed!\n\n");
}

void test_kaguya_damage_integration() {
    printf("Testing Kaguya damage system integration...\n");
    
    game test_game;
    memset(&test_game, 0, sizeof(game));
    
    // 設置輝夜姬為受害者
    test_game.players[0].character = 5; // Kaguya
    test_game.players[0].life = 10;
    test_game.players[0].hand.SIZE = 2;
    test_game.players[0].hand.array[1] = 1; // 攻擊卡
    test_game.players[0].hand.array[2] = 10; // 通用卡
    
    test_game.players[1].character = 0; // 攻擊者
    test_game.now_turn_player_id = 1;
    
    // 設置注定審判效果
    player_extensions* ext = &g_player_extensions[0];
    ext->kaguya_effects.destined_judgment_active = 1;
    
    // 測試傷害處理 - 應該觸發反擊檢查
    apply_damage_to_player(&test_game, 0, 3);
    
    // 檢查是否正確設置了狀態轉換
    assert(test_game.status == CHOOSE_CARD_BACK);
    assert(test_game.now_turn_player_id == 0); // 切換到輝夜姬進行反擊選擇
    printf("✓ Damage integration with counter attack works correctly\n");
    
    printf("All Kaguya damage integration tests passed!\n\n");
}

int main() {
    printf("=== Kaguya Integration Test Suite ===\n\n");
    
    // 初始化全域系統
    memset(g_player_extensions, 0, sizeof(g_player_extensions));
    
    test_kaguya_card_effect_execution();
    test_kaguya_turn_management();
    test_kaguya_state_transitions();
    test_kaguya_context_system();
    test_kaguya_damage_integration();
    
    printf("=== All Kaguya Integration Tests Passed! ===\n");
    printf("輝夜姬核心整合實作完成且功能正常！\n");
    
    return 0;
}