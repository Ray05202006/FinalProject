# 角色專屬策略系統使用指南

## 概述

本系統為《扭曲寓言 Twisted Fables》實現了基於角色特性的專屬 AI 策略。系統根據 `Strategy_character.md` 中的角色分析，為6個已實作的角色提供了獨特的 bot 行為模式。

## 已實作角色策略

### 1. 小紅帽 (ID: 0) - 遠程爆發型
- **核心策略**: 優先攻擊牌和移動牌，利用遠程優勢和棄牌機制
- **購牌優先級**: 攻擊 > 移動 > 防禦
- **戰術特點**: 保持最佳射程(2格)，血量低時觸發必殺技
- **行為模式**: 激進型，偏好hit-and-run戰術

### 2. 白雪公主 (ID: 1) - 毒素控制型  
- **核心策略**: 通過防禦技能放置毒牌，保持距離持續傷害
- **購牌優先級**: 防禦 > 移動 > 攻擊
- **戰術特點**: 偏好遠距離(3格)，專注能量管理
- **行為模式**: 控制型，避免近距離接觸

### 3. 睡美人 (ID: 2) - 覺醒爆發型
- **核心策略**: 利用高血量自傷換覺醒標記，覺醒後爆發輸出
- **購牌優先級**: 攻擊 > 防禦 > 移動
- **戰術特點**: 偏好近距離戰鬥，覺醒狀態時極度激進
- **行為模式**: 爆發型，血量管理與時機把握

### 4. 愛麗絲 (ID: 3) - 變身強化型
- **核心策略**: 購買高品質基礎牌，利用身分切換和蛻變清牌
- **購牌優先級**: 平衡配置，重視牌庫質量
- **戰術特點**: 前期Focus清理，後期爆發優勢
- **行為模式**: 成長型，需要時間發育

### 5. 花木蘭 (ID: 4) - 氣息壓制型
- **核心策略**: 棄防禦牌集氣，將對手壓制到場地邊緣
- **購牌優先級**: 移動 > 防禦 > 攻擊
- **戰術特點**: 極重視位置控制，氣滿時爆發
- **行為模式**: 壓制型，控場能力強

### 6. 輝夜姬 (ID: 5) - 防禦反擊型
- **核心策略**: 堆積防禦值，利用防禦觸發反擊機制
- **購牌優先級**: 防禦 > 攻擊 > 移動
- **戰術特點**: 適中距離便於反擊，防禦飽和後轉攻
- **行為模式**: 反擊型，後發制人

## 系統架構

### 核心組件

1. **character_strategies.h/c**: 角色策略系統核心
2. **bot.h/c**: Bot 主控制器，整合角色策略
3. **character_strategy_t**: 角色策略配置結構體
4. **character_strategy_functions_t**: 角色策略函數指針結構體

### 關鍵函數

#### 策略決策函數
- `decide_card_purchase()`: 購牌決策
- `decide_action_priority()`: 行動優先級決策  
- `decide_target_selection()`: 目標選擇決策
- `should_use_ultimate()`: 必殺技使用時機
- `evaluate_position()`: 位置價值評估

#### 輔助函數
- `bot_calculate_distance()`: 計算玩家間距離
- `count_poison_cards_in_opponent_graveyard()`: 統計對手棄牌堆毒牌
- `is_awakened()`: 檢查睡美人覺醒狀態
- `get_qi_tokens()`: 獲取花木蘭氣TOKEN數量
- `can_counter_attack()`: 檢查輝夜姬反擊條件

## 使用方式

### 1. 系統初始化
```c
// 在 init_bot() 中自動調用
init_character_strategies();
```

### 2. 策略獲取
```c
// 獲取角色策略配置
character_strategy_t* strategy = get_character_strategy(character_id);

// 獲取角色策略函數
character_strategy_functions_t* functions = get_character_functions(character_id);
```

### 3. 決策調用
```c
// 購牌決策
int card_type = functions->decide_card_purchase(game_state, player_id);

// 行動決策
int action = functions->decide_action_priority(game_state, player_id);
```

### 4. Interface 整合
系統通過 `send_data()` 介面傳遞決策數據，符合遊戲引擎要求：
```c
// TUI 遊戲循環中的使用示例
int32_t ai_action = character_based_decide_action_priority(game_state);
send_data(&ai_action, sizeof(ai_action));
```

## 配置參數說明

### 策略權重參數
- `attack_card_priority`: 攻擊牌購買優先級 (0.0-1.0)
- `defense_card_priority`: 防禦牌購買優先級 (0.0-1.0)  
- `move_card_priority`: 移動牌購買優先級 (0.0-1.0)
- `aggression_level`: 侵略性水平 (0.0-1.0)
- `defense_preference`: 防禦偏好 (0.0-1.0)
- `positioning_importance`: 位置重要性 (0.0-1.0)

### 特殊機制參數
- `special_ability_threshold`: 特殊能力觸發閾值
- `ultimate_trigger_health_ratio`: 必殺技觸發血量比例
- `preferred_range`: 偏好戰鬥距離
- `prioritize_card_removal`: 是否優先清牌
- `focus_on_energy_management`: 是否專注能量管理
- `use_hit_and_run_tactics`: 是否使用hit-and-run戰術

## 擴展指南

### 添加新角色策略

1. **定義角色策略配置**
```c
character_strategies[new_character_id] = (character_strategy_t){
    .attack_card_priority = 0.7f,
    .defense_card_priority = 0.5f,
    // ... 其他參數
};
```

2. **實作角色專屬函數**
```c
int32_t new_character_decide_card_purchase(game* g, uint8_t player_id) {
    // 角色專屬購牌邏輯
}
```

3. **註冊策略函數**
```c
character_functions[new_character_id] = (character_strategy_functions_t){
    .decide_card_purchase = new_character_decide_card_purchase,
    // ... 其他函數指針
};
```

### 調整現有策略
修改 `init_character_strategies()` 中的配置參數即可調整角色行為。

## 測試與驗證

使用 `test_character_strategies.c` 進行基本功能測試：
```bash
gcc -I./API -I./src/bot -I./src/character -I./src/core -o test_character_strategies test_character_strategies.c src/bot/character_strategies.c API/vector.c -lm
./test_character_strategies
```

## 注意事項

1. **角色ID對應**: 確保角色ID (0-9) 與策略配置一致
2. **備用策略**: 未實作角色自動使用小紅帽策略作為備用
3. **數據一致性**: 所有函數都要正確處理無效輸入
4. **性能考量**: 避免在決策函數中進行複雜計算
5. **Interface 兼容**: 所有決策都通過標準 interface 傳遞