#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/redHood_functions.h"
#include <stdio.h>
#include <assert.h>

void test_hood_system_basic() {
    printf("Testing Hood System basic functionality...\n");
    
    // 初始化兜帽系統
    redHood_init_hood_system(0);
    
    // 測試初始狀態
    assert(!redHood_is_hood_system_defense_active(0));
    
    // 設置待處理傷害
    redHood_set_pending_damage_reduction(0, 10, 1);
    assert(redHood_is_hood_system_defense_active(0));
    
    printf("✓ Hood System basic tests passed!\n");
}

void test_skill_card_level() {
    printf("Testing skill card level detection...\n");
    
    // 測試小紅帽技能牌等級
    assert(redHood_get_skill_card_level(11) == 1); // 快速射擊
    assert(redHood_get_skill_card_level(12) == 1); // 精準射擊
    assert(redHood_get_skill_card_level(13) == 1); // 致命狙擊
    
    assert(redHood_get_skill_card_level(14) == 2); // 能量護盾
    assert(redHood_get_skill_card_level(15) == 2); // 電流護盾
    assert(redHood_get_skill_card_level(16) == 2); // 終極護盾
    
    assert(redHood_get_skill_card_level(17) == 3); // 彈道噴射
    assert(redHood_get_skill_card_level(18) == 3); // 火力噴射
    assert(redHood_get_skill_card_level(19) == 3); // 暴怒噴射
    
    assert(redHood_get_skill_card_level(20) == 4); // 特殊技能
    assert(redHood_get_skill_card_level(21) == 4); // 系統入侵
    assert(redHood_get_skill_card_level(22) == 4); // 復仇之雨
    
    // 測試非技能牌
    assert(redHood_get_skill_card_level(5) == 0);  // 基本牌
    assert(redHood_get_skill_card_level(100) == 0); // 未知牌
    
    printf("✓ Skill card level tests passed!\n");
}

void test_hood_system_damage_reduction() {
    printf("Testing Hood System damage reduction...\n");
    
    // 設置模擬遊戲狀態
    game test_game = {0};
    test_game.players[0].character = 0; // Red Hood
    test_game.players[0].life = 20;
    test_game.players[0].defense = 0;
    
    // 初始化兜帽系統
    redHood_init_hood_system(0);
    
    // 設置待處理傷害 (10點傷害)
    redHood_set_pending_damage_reduction(0, 10, 1);
    
    // 測試無減免（選擇0）
    redHood_apply_pending_damage(&test_game, 0, 0);
    assert(test_game.players[0].life == 10); // 20 - 10 = 10
    assert(!redHood_is_hood_system_defense_active(0)); // 應該已清除狀態
    
    // 重置生命值和設置新的待處理傷害
    test_game.players[0].life = 20;
    redHood_set_pending_damage_reduction(0, 10, 1);
    
    // 測試減免3點傷害（丟棄等級3技能牌）
    redHood_apply_pending_damage(&test_game, 0, 3);
    assert(test_game.players[0].life == 13); // 20 - (10-3) = 13
    
    printf("✓ Hood System damage reduction tests passed!\n");
}

void test_hood_system_with_defense() {
    printf("Testing Hood System with defense integration...\n");
    
    // 設置模擬遊戲狀態
    game test_game = {0};
    test_game.players[0].character = 0; // Red Hood
    test_game.players[0].life = 20;
    test_game.players[0].defense = 5;
    
    // 初始化兜帽系統
    redHood_init_hood_system(0);
    
    // 設置待處理傷害 (10點傷害)
    redHood_set_pending_damage_reduction(0, 10, 1);
    
    // 減免2點傷害，最終傷害為8，防禦力5，實際傷害3
    redHood_apply_pending_damage(&test_game, 0, 2);
    assert(test_game.players[0].life == 17); // 20 - 3 = 17
    assert(test_game.players[0].defense == 0); // 5 - 5 = 0 (防禦力被消耗)
    
    printf("✓ Hood System with defense tests passed!\n");
}

void test_hood_system_trigger_check() {
    printf("Testing Hood System trigger conditions...\n");
    
    // 設置模擬遊戲狀態
    game test_game = {0};
    test_game.players[0].character = 0; // Red Hood
    test_game.players[0].hand = initVector();
    
    // 添加技能牌到手牌
    pushbackVector(&test_game.players[0].hand, 11); // 快速射擊
    pushbackVector(&test_game.players[0].hand, 17); // 彈道噴射
    
    // 測試觸發條件
    bool should_trigger = redHood_check_and_trigger_hood_system(&test_game, 0, 5, 1);
    assert(should_trigger == true); // 有技能牌且受到傷害，應該觸發
    
    // 清除手牌，只保留基本牌
    clearVector(&test_game.players[0].hand);
    pushbackVector(&test_game.players[0].hand, 5); // 基本牌
    
    // 再次測試
    redHood_init_hood_system(0); // 重置狀態
    should_trigger = redHood_check_and_trigger_hood_system(&test_game, 0, 5, 1);
    assert(should_trigger == false); // 沒有技能牌，不應該觸發
    
    printf("✓ Hood System trigger tests passed!\n");
}

int main() {
    printf("=== Hood System Test ===\n\n");
    
    test_hood_system_basic();
    printf("\n");
    
    test_skill_card_level();
    printf("\n");
    
    test_hood_system_damage_reduction();
    printf("\n");
    
    test_hood_system_with_defense();
    printf("\n");
    
    test_hood_system_trigger_check();
    printf("\n");
    
    printf("=== All Hood System tests completed! ===\n");
    return 0;
}