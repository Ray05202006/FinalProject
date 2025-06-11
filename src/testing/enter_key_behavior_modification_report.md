# Enter 鍵行為邏輯修改報告

## 修改概述

根據需求對 Enter 鍵的行為邏輯進行了修改，實現以下行為：

- **手牌區域 (BOX_PLAYER_HAND)** 按 Enter → 進入 card selection mode
- **SKILL Type mode (SELECT_KIND_SKILL_MODE)** 按 Enter → 進入 card selection mode  
- **其他所有情況** 按 Enter → 只顯示詳細資訊在 card detail

## 具體修改內容

### 1. `src/tui/tui_display.c` - `process_navigation_mode_input()` 函數 (第 471-489 行)

**修改前邏輯:**
```c
// Enter key - 確認選擇並顯示詳細資訊或切換模式
selection->details_confirmed = true;
selection->selected_box = selection->highlighted_box;
selection->selected_card_index = selection->highlighted_card_index;

// 根據選擇的區域決定切換到哪種模式
if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
    selection->highlighted_box == BOX_OPPONENT_SKILLS) {
    // 技能牌庫 -> SELECT_KIND_SKILL_MODE
    selection->current_mode = SELECT_KIND_SKILL_MODE;
    selection->selected_skill_type = SKILL_ATK; // 預設為 ATK
} else {
    // 其他區域 -> SELECT_CARD_MODE 或顯示詳細資訊
    selection->current_mode = SELECT_CARD_MODE;
    selection->details_confirmed = true;
}
```

**修改後邏輯:**
```c
// Enter key - 根據區域決定行為
selection->selected_box = selection->highlighted_box;
selection->selected_card_index = selection->highlighted_card_index;

if (selection->highlighted_box == BOX_PLAYER_HAND) {
    // 手牌區域 -> 進入 SELECT_CARD_MODE
    selection->current_mode = SELECT_CARD_MODE;
    selection->details_confirmed = false;
} else if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
           selection->highlighted_box == BOX_OPPONENT_SKILLS) {
    // 技能牌庫 -> SELECT_KIND_SKILL_MODE (保持不變)
    selection->current_mode = SELECT_KIND_SKILL_MODE;
    selection->selected_skill_type = SKILL_ATK; // 預設為 ATK
    selection->details_confirmed = false;
} else {
    // 其他所有區域 -> 只顯示詳細資訊
    selection->details_confirmed = true;
}
```

**主要變更:**
- 只有 `BOX_PLAYER_HAND` 才進入 `SELECT_CARD_MODE`
- 技能牌庫的行為保持不變
- 其他區域只設置 `details_confirmed = true`，保持在 `NAVIGATION_MODE`

### 2. `src/tui/tui_display.c` - `process_select_kind_skill_mode_input()` 函數 (第 514-527 行)

**維持不變:** SELECT_KIND_SKILL_MODE 下 Enter 鍵進入 SELECT_CARD_MODE 的行為保持原樣。

### 3. `src/tui/tui_display.c` - `process_select_card_mode_input()` 函數

**新增 Enter 鍵處理邏輯:**
```c
case '\n':
case '\r':
    // Enter key in SELECT_CARD_MODE - 顯示詳細資訊
    selection->details_confirmed = true;
    selection->selected_card_index = selection->highlighted_card_index;
    break;
```

**功能:** 在 SELECT_CARD_MODE 中按 Enter 鍵會顯示選中卡片的詳細資訊。

## 測試結果

創建了完整的測試程式 `enter_key_behavior_test.c` 來驗證所有修改：

### 測試案例及結果:

1. **手牌區域 (BOX_PLAYER_HAND) 按 Enter** ✓ 通過
   - 預期: 進入 SELECT_CARD_MODE
   - 實際: current_mode = SELECT_CARD_MODE, details_confirmed = false

2. **技能牌庫 (BOX_PLAYER_SKILLS) 按 Enter** ✓ 通過
   - 預期: 進入 SELECT_KIND_SKILL_MODE
   - 實際: current_mode = SELECT_KIND_SKILL_MODE, details_confirmed = false

3. **其他區域 (BOX_PLAYER_DECK) 按 Enter** ✓ 通過
   - 預期: 保持 NAVIGATION_MODE，details_confirmed = true
   - 實際: current_mode = NAVIGATION_MODE, details_confirmed = true

4. **SELECT_KIND_SKILL_MODE 下按 Enter** ✓ 通過
   - 預期: 進入 SELECT_CARD_MODE
   - 實際: current_mode = SELECT_CARD_MODE, highlighted_box = BOX_PLAYER_ATTACK_SKILLS

5. **SELECT_CARD_MODE 下按 Enter** ✓ 通過 (模擬)
   - 預期: details_confirmed = true, selected_card_index = highlighted_card_index
   - 實際: details_confirmed = true, selected_card_index = 2

## 編譯驗證

- ✓ 所有修改通過編譯，無語法錯誤
- ✓ 所有功能測試通過
- ✓ 邏輯清晰且符合需求

## 建議的進一步測試

在實際遊戲環境中建議測試以下場景：

1. **手牌操作流程:**
   - 進入手牌區域 → 按 Enter → 應進入卡片選擇模式
   - 在卡片選擇模式中瀏覽卡片 → 按 Enter → 應顯示卡片詳細資訊

2. **技能操作流程:**
   - 進入技能區域 → 按 Enter → 應進入技能類型選擇模式
   - 選擇技能類型 → 按 Enter → 應進入對應技能卡片選擇模式

3. **其他區域操作:**
   - 進入牌庫、墓地等區域 → 按 Enter → 應只顯示詳細資訊，不切換模式

## 修改影響評估

- ✅ **功能完整性:** 保持了所有原有功能
- ✅ **程式碼一致性:** 修改遵循現有程式碼風格
- ✅ **向後相容性:** 不破壞現有的其他功能
- ✅ **使用者體驗:** 邏輯更加直觀和一致

## 結論

成功實現了所有需求的 Enter 鍵行為邏輯修改，程式碼通過編譯和功能測試，準備投入使用。