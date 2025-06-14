#include "src/testing/test_framework.h"
#include "src/character/redHood_functions.h"
#include "src/core/game_engine.h"
#include "src/util/card_data.h"
#include "API/vector.h"
#include <stdio.h>
#include <assert.h>

// 測試小紅帽被動效果系統
void test_redhood_passive_effects() {
    printf("=== 小紅帽被動效果系統測試 ===\n");
    
    // 初始化遊戲
    setup_game(0, 1); // 小紅帽 vs 白雪公主
    game* g = get_current_game_state();
    
    // 測試1: 過載燃燒被動效果
    printf("\n1. 測試過載燃燒被動效果...\n");
    
    // 給小紅帽添加過載燃燒蛻變牌
    pushbackVector(&g->players[0].metamorphosis, 135); // 過載燃燒
    
    // 更新被動效果狀態（重要！）
    redHood_update_passive_effect_state_from_game(g, 0);
    
    // 給小紅帽手牌添加一張技能牌
    pushbackVector(&g->players[0].hand, 11); // 快速射擊
    
    // 調試：檢查手牌和技能等級
    printf("當前手牌數量: %d\n", g->players[0].hand.SIZE);
    for (int i = 1; i <= g->players[0].hand.SIZE; i++) {
        int32_t card_id = g->players[0].hand.array[i];
        int level = redHood_get_skill_card_level(card_id);
        printf("手牌[%d]: ID=%d, 技能等級=%d\n", i, card_id, level);
    }
    
    // 觸發過載燃燒被動效果（快速射擊是攻擊技能）
    bool triggered = redHood_check_passive_effect_trigger(g, 0, PASSIVE_EVENT_ATTACK_SKILL, 11);
    printf("過載燃燒觸發結果: %s\n", triggered ? "成功" : "失敗");
    
    // 檢查傷害加成
    int damage_bonus = redHood_get_current_damage_bonus(0);
    printf("當前傷害加成: %d\n", damage_bonus);
    
    // 測試2: 變異感應被動效果
    printf("\n2. 測試變異感應被動效果...\n");
    
    // 給小紅帽添加變異感應蛻變牌
    pushbackVector(&g->players[0].metamorphosis, 137); // 變異感應
    
    // 更新被動效果狀態
    redHood_update_passive_effect_state_from_game(g, 0);
    
    // 觸發變異感應被動效果
    triggered = redHood_check_passive_effect_trigger(g, 0, PASSIVE_EVENT_ATTACK_SKILL, 12);
    printf("變異感應觸發結果: %s\n", triggered ? "成功" : "失敗");
    
    // 檢查射程加成
    int range_bonus = redHood_get_current_range_bonus(0);
    printf("當前射程加成: %d\n", range_bonus);
    
    // 測試3: 兜帽系統被動效果
    printf("\n3. 測試兜帽系統被動效果...\n");
    
    // 給小紅帽添加兜帽系統蛻變牌
    pushbackVector(&g->players[0].metamorphosis, 136); // 兜帽系統
    
    // 更新被動效果狀態
    redHood_update_passive_effect_state_from_game(g, 0);
    
    // 模擬受到傷害
    bool hood_triggered = redHood_check_and_trigger_hood_system(g, 0, 5, 1);
    printf("兜帽系統觸發結果: %s\n", hood_triggered ? "成功" : "失敗");
    
    // 測試4: 板載緩存系統
    printf("\n4. 測試板載緩存系統...\n");
    
    // 給小紅帽添加板載緩存蛻變牌
    pushbackVector(&g->players[0].metamorphosis, 138); // 板載緩存
    
    // 更新被動效果狀態
    redHood_update_passive_effect_state_from_game(g, 0);
    
    // 初始化緩存映射
    redHood_init_cache_mapping(0);
    
    // 測試儲存卡片
    bool stored = redHood_store_card_to_cache(g, 0, 1); // 儲存手牌第1張
    printf("卡片儲存結果: %s\n", stored ? "成功" : "失敗");
    
    // 測試5: 技能使用與被動效果整合
    printf("\n5. 測試技能使用與被動效果整合...\n");
    
    // 重新設置手牌
    g->players[0].hand.SIZE = 0;
    pushbackVector(&g->players[0].hand, 11); // 快速射擊
    pushbackVector(&g->players[0].hand, 12); // 精準射擊
    
    // 執行小紅帽卡牌效果（應該觸發被動效果檢查）
    card_effect_result result = {0};
    bool success = execute_red_hood_card_effect(g, 0, 11, 1, NULL, &result);
    printf("技能使用結果: %s\n", success ? "成功" : "失敗");
    printf("造成傷害: %d（包含被動加成）\n", result.damage_dealt);
    
    // 測試6: 回合管理與被動效果重置
    printf("\n6. 測試回合管理與被動效果重置...\n");
    
    // 檢查回合開始重置
    redHood_turn_start_reset(g, 0);
    printf("回合開始重置完成\n");
    
    // 檢查被動效果狀態
    damage_bonus = redHood_get_current_damage_bonus(0);
    range_bonus = redHood_get_current_range_bonus(0);
    printf("重置後傷害加成: %d, 射程加成: %d\n", damage_bonus, range_bonus);
    
    printf("\n=== 小紅帽被動效果系統測試完成 ===\n");
}

// 測試DROP_CARD狀態支援
void test_drop_card_state() {
    printf("\n=== DROP_CARD狀態測試 ===\n");
    
    game* g = get_current_game_state();
    if (!g) {
        printf("錯誤：無法獲取遊戲狀態\n");
        return;
    }
    
    // 設置遊戲狀態為DROP_CARD
    g->status = DROP_CARD;
    g->now_turn_player_id = 0; // 小紅帽
    
    // 給小紅帽手牌添加技能牌
    g->players[0].hand.SIZE = 0;
    pushbackVector(&g->players[0].hand, 11); // 快速射擊
    pushbackVector(&g->players[0].hand, 12); // 精準射擊
    pushbackVector(&g->players[0].hand, 13); // 致命狙擊
    
    printf("當前手牌數量: %d\n", g->players[0].hand.SIZE);
    printf("手牌內容: ");
    for (int i = 1; i <= g->players[0].hand.SIZE; i++) {
        printf("%d ", g->players[0].hand.array[i]);
    }
    printf("\n");
    
    // 模擬選擇第1張手牌
    int32_t choice = 1;
    
    // 測試驗證函數
    extern bool validate_drop_card(game* g, void* input_data);
    bool valid = validate_drop_card(g, &choice);
    printf("選擇驗證結果: %s\n", valid ? "有效" : "無效");
    
    if (valid) {
        // 測試處理函數
        extern void process_drop_card_action(game* g, void* input_data);
        process_drop_card_action(g, &choice);
        printf("處理完成，當前手牌數量: %d\n", g->players[0].hand.SIZE);
        
        // 測試狀態轉換
        extern enum state get_next_state_drop_card(game* g, void* input_data);
        enum state next_state = get_next_state_drop_card(g, &choice);
        printf("下一個狀態: %d\n", next_state);
    }
    
    printf("=== DROP_CARD狀態測試完成 ===\n");
}

int main() {
    printf("開始小紅帽被動效果系統集成測試\n");
    
    // 初始化卡牌數據
    if (!init_card_data()) {
        printf("錯誤：無法初始化卡牌數據\n");
        return 1;
    }
    
    // 執行測試
    test_redhood_passive_effects();
    test_drop_card_state();
    
    printf("\n所有測試完成！\n");
    return 0;
}