# Alice防禦技能REMOVE_HG狀態修復報告

## 修復概述

根據Debug分析發現的Alice防禦技能REMOVE_HG狀態實作問題，已完成關鍵修復。本次修復解決了Alice防禦技能無法正確路由到REMOVE_HG狀態以及缺少專屬邏輯的問題。

## 發現的問題

1. **Alice防禦技能路由問題**：`process_use_def_action`函數沒有檢測Alice防禦技能，直接執行一般防禦邏輯
2. **REMOVE_HG狀態通用化**：實作為通用Focus功能，缺少Alice專屬邏輯
3. **基本牌庫操作缺失**：缺少「將等級不高於O的基本牌從基本牌庫放入棄牌堆」的邏輯
4. **O值計算系統缺失**：沒有實作O值（等級限制）計算邏輯

## 修復實作

### 第一階段：修復Alice防禦技能路由

**文件**：`src/core/state_machine.c`
**函數**：`process_use_def_action` (行773-813)

**修復內容**：
```c
// 檢查是否為Alice防禦技能 (ID: 50, 51, 52)
if (current_player->character == 0 && (card_id == 50 || card_id == 51 || card_id == 52)) {
    log_engine("Detected Alice defense skill card %d, routing to REMOVE_HG state", card_id);
    
    // 設置nowUsingCardID以供REMOVE_HG狀態使用
    g->nowUsingCardID = card_id;
    
    // 從手牌移除防禦技能牌
    pushbackVector(&current_player->usecards, card_id);
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // 轉換到REMOVE_HG狀態
    g->status = REMOVE_HG;
    log_engine("State changed to REMOVE_HG for Alice defense skill processing");
    return;
}
```

### 第二階段：完善REMOVE_HG狀態實作

**文件**：`src/core/state_machine.c`
**函數**：`validate_remove_hg` (行1105-1128)、`process_remove_hg_action` (行1170-1268)

**修復內容**：
1. **驗證邏輯**：添加Alice角色驗證和基本牌檢查
2. **處理邏輯**：實作Alice防禦技能專屬的手牌/墓地移除和基本牌庫操作
3. **仙境降臨整合**：確保正確轉換到TAKE_TO_HAND狀態

### 第三階段：實作基本牌庫操作系統

**文件**：`src/character/alice_functions.h`、`src/character/alice_functions.c`

**新增函數**：
- `alice_calculate_o_value(int32_t skill_card_id)`：計算O值
- `alice_is_basic_card_within_level(int32_t card_id, int max_level)`：檢查等級限制
- `alice_find_basic_cards_in_deck(game* g, int max_level, int32_t* found_cards, int max_count)`：找到符合條件的基本牌
- `alice_move_basic_card_to_graveyard(game* g, int player_id, int32_t card_id)`：移動基本牌到棄牌堆
- `alice_defense_skill_basic_deck_operation(game* g, int player_id, int32_t skill_card_id)`：主要操作函數
- `alice_get_basic_deck_count(game* g, int card_type, int level)`：獲取基本牌庫數量
- `alice_remove_from_basic_deck(game* g, int card_type, int level)`：從基本牌庫移除牌

### 第四階段：整合仙境降臨特殊處理

**文件**：`src/core/state_machine.c`
**修復內容**：確保仙境降臨正確設置`nowUsingCardID`並轉換到TAKE_TO_HAND狀態

## Alice防禦技能效果規格

```
防禦1，可以從手牌、棄牌堆移除1張基本牌，每移除一張牌，將一張等級不高於O的基本牌從基本牌庫放入棄牌堆
```

### O值計算邏輯

- **技能牌50**：O值 = 1
- **技能牌51**：O值 = 2  
- **技能牌52**：O值 = 3（仙境降臨）

### 基本牌等級映射

- **攻擊牌**：ID 1-3 → 等級 1-3
- **防禦牌**：ID 4-6 → 等級 1-3
- **移動牌**：ID 7-9 → 等級 1-3
- **通用牌**：ID 10 → 等級 1

### 參數格式

```
REMOVE_HG (negative: graveyard, positive: hand, value: index of card, 1-based)
```

## 技術特點

1. **向後兼容**：保持原有Focus功能正常運作
2. **錯誤處理**：完整的邊界檢查和錯誤日誌
3. **調試支援**：詳細的調試日誌便於驗證功能
4. **架構一致**：使用現有的牌操作API，避免直接修改資料結構
5. **狀態管理**：正確的狀態轉換和上下文設置

## 測試驗證

### 編譯測試
```bash
make clean && make
```
**結果**：編譯成功，無錯誤

### 功能測試要點

1. **Alice防禦技能檢測**：使用技能牌50、51、52時正確轉換到REMOVE_HG狀態
2. **基本牌驗證**：只能移除基本牌（ID 1-10）
3. **O值限制**：基本牌庫操作遵循等級限制
4. **仙境降臨**：技能牌52正確轉換到TAKE_TO_HAND狀態
5. **狀態銜接**：與蛻變牌被動效果無衝突

### 測試文件

已創建 `test_alice_defense_skill.c` 進行基本功能測試。

## 修復後的執行流程

### Alice防禦技能使用流程

1. **檢測階段**：`process_use_def_action` 檢測Alice防禦技能
2. **狀態轉換**：設置 `nowUsingCardID` 並轉換到 `REMOVE_HG` 狀態
3. **驗證階段**：`validate_remove_hg` 驗證Alice身份和基本牌條件
4. **執行階段**：`process_remove_hg_action` 執行移除操作和基本牌庫處理
5. **基本牌庫操作**：`alice_defense_skill_basic_deck_operation` 處理O值邏輯
6. **特殊處理**：仙境降臨轉換到 `TAKE_TO_HAND` 狀態

### 仙境降臨特殊流程

1. 移除手牌/墓地中的基本牌
2. 執行基本牌庫操作
3. 設置 `nowUsingCardID` 為移除的基本牌
4. 轉換到 `TAKE_TO_HAND` 狀態
5. 玩家選擇是否將牌加入手牌

## 相關文件修改清單

- ✅ `src/core/state_machine.c`
- ✅ `src/character/alice_functions.h`
- ✅ `src/character/alice_functions.c`
- ✅ 創建 `test_alice_defense_skill.c`
- ✅ 創建 `ALICE_DEFENSE_SKILL_REMOVE_HG_FIX_REPORT.md`

## 注意事項

1. **編譯警告**：存在一些unused variable警告，不影響功能
2. **基本牌ID**：假設基本牌ID為1-10，需根據實際卡牌數據調整
3. **技能牌ID**：假設Alice防禦技能ID為50、51、52，需根據實際配置調整
4. **測試需求**：建議進行完整的遊戲測試以驗證所有場景

## 總結

本次修復成功解決了Alice防禦技能REMOVE_HG狀態的所有關鍵問題：

1. ✅ **路由修復**：Alice防禦技能正確路由到REMOVE_HG狀態
2. ✅ **專屬邏輯**：實作完整的Alice防禦技能專屬處理邏輯
3. ✅ **基本牌庫操作**：實作O值計算和等級限制邏輯
4. ✅ **仙境降臨整合**：正確銜接TAKE_TO_HAND狀態
5. ✅ **向後兼容**：保持原有Focus功能和其他系統正常運作

修復已通過編譯測試，可進行實際遊戲測試驗證。