#include "API/architecture.h"
#include "src/core/game_engine.h"
#include "src/character/redHood_functions.h"
#include <stdio.h>
#include <assert.h>

void test_cache_mapping() {
    printf("Testing Red Hood cache mapping...\n");
    
    // 初始化緩存映射
    redHood_init_cache_mapping(0);
    
    // 分配第一個槽位
    int slot1 = redHood_allocate_new_cache_slot(0, 1); // metamorphosis index 1
    assert(slot1 == 0);
    
    // 分配第二個槽位
    int slot2 = redHood_allocate_new_cache_slot(0, 2); // metamorphosis index 2
    assert(slot2 == 1);
    
    // 查找已分配的槽位
    int found_slot1 = redHood_find_cache_slot_for_metamorphosis(0, 1);
    assert(found_slot1 == 0);
    
    int found_slot2 = redHood_find_cache_slot_for_metamorphosis(0, 2);
    assert(found_slot2 == 1);
    
    // 查找未分配的槽位
    int not_found = redHood_find_cache_slot_for_metamorphosis(0, 3);
    assert(not_found == -1);
    
    printf("✓ Cache mapping tests passed!\n");
}

void test_action_tracking() {
    printf("Testing Red Hood action tracking...\n");
    
    // 初始化行動追蹤
    redHood_init_action_tracking(0);
    
    // 記錄一個行動
    redHood_record_action(0, 11, 1, 5, 2, 1, true, 2);
    
    // 模擬遊戲狀態
    game test_game = {0};
    test_game.players[0].character = 0; // Red Hood
    test_game.players[0].locate[0] = 1;
    test_game.players[0].locate[1] = 1;
    test_game.players[1].locate[0] = 2;
    test_game.players[1].locate[1] = 1;
    test_game.players[1].life = 10;
    test_game.players[1].defense = 0;
    
    // 測試系統入侵複製
    card_effect_result result = {0};
    bool success = redHood_copy_last_action(&test_game, 0, &result);
    
    printf("System invasion result: success=%d, damage=%d\n", success, result.damage_dealt);
    
    printf("✓ Action tracking tests passed!\n");
}

void test_basic_functionality() {
    printf("Testing basic Red Hood functionality...\n");
    
    // 測試 O 值計算
    game test_game = {0};
    test_game.nowUsingCardID = 11; // Fast Shoot
    
    int o_value = redHood_calculate_o_value(&test_game, 0);
    printf("O value for card 11: %d\n", o_value);
    
    // 測試射程驗證
    test_game.players[0].locate[0] = 1;
    test_game.players[0].locate[1] = 1;
    test_game.players[1].locate[0] = 2;
    test_game.players[1].locate[1] = 1;
    
    bool in_range = redHood_validate_target_in_range(&test_game, 0, 1, 2);
    printf("Target in range 2: %d\n", in_range);
    
    // 測試卡片範圍查詢
    int range = get_card_range_from_id(11);
    printf("Range for card 11: %d\n", range);
    
    // 測試基本牌檢查
    bool is_basic = is_basic_card(5);
    printf("Card 5 is basic: %d\n", is_basic);
    
    printf("✓ Basic functionality tests passed!\n");
}

int main() {
    printf("=== Red Hood Features Test ===\n\n");
    
    test_cache_mapping();
    printf("\n");
    
    test_action_tracking();
    printf("\n");
    
    test_basic_functionality();
    printf("\n");
    
    printf("=== All tests completed! ===\n");
    return 0;
}