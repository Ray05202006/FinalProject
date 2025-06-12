#include "src/core/energy_system.h"
#include "src/core/game_engine.h"
#include <stdio.h>
#include <assert.h>

// 簡單的能量系統測試
int main() {
    printf("=== Twisted Fables 能量系統測試 ===\n\n");
    
    // 初始化遊戲和能量系統
    setup_game(7, 9); // 火柴女孩 vs Scheherazade
    game* g = get_current_game_state();
    
    printf("1. 測試基礎能量操作\n");
    
    // 測試能量獲得
    bool result = energy_gain(g, 0, 5, ENERGY_SOURCE_ATTACK_CARD);
    printf("   能量獲得測試: %s\n", result ? "成功" : "失敗");
    printf("   玩家0當前能量: %d\n", energy_get_current(g, 0));
    
    // 測試能量消耗
    result = energy_spend(g, 0, 3, "測試消耗");
    printf("   能量消耗測試: %s\n", result ? "成功" : "失敗");
    printf("   玩家0當前能量: %d\n", energy_get_current(g, 0));
    
    // 測試能量上限
    energy_gain(g, 0, 30, ENERGY_SOURCE_SPECIAL_EFFECT);
    printf("   能量上限測試 (應為25): %d\n", energy_get_current(g, 0));
    
    printf("\n2. 測試火柴女孩特殊效果\n");
    
    // 測試火柴牌能量獲得
    energy_handle_match_card_use(g, 0);
    printf("   火柴牌使用後能量: %d\n", energy_get_current(g, 0));
    
    // 測試攻擊增強計算
    uint8_t enhancement = energy_calculate_attack_enhancement(g, 0);
    printf("   可用攻擊增強: %d點\n", enhancement);
    
    printf("\n3. 測試回合結束重置\n");
    
    // 測試回合結束能量重置
    energy_turn_end(g, 0);
    printf("   回合結束後能量: %d\n", energy_get_current(g, 0));
    
    printf("\n4. 測試Scheherazade命運TOKEN效果\n");
    
    // 測試命運TOKEN額外消耗
    uint8_t token_cost = energy_calculate_destiny_token_cost(g, 1, 123);
    printf("   命運TOKEN額外消耗: %d\n", token_cost);
    
    printf("\n5. 測試能量驗證系統\n");
    
    // 測試能量驗證
    energy_validation_result validation = energy_validate_cost(g, 0, 10, -1);
    printf("   消耗10點能量驗證: %s\n", validation.is_valid ? "有效" : "無效");
    printf("   錯誤原因: %s\n", validation.error_reason ? validation.error_reason : "無");
    
    printf("\n=== 能量系統測試完成 ===\n");
    
    return 0;
}