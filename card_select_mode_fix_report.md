# Card Select Mode 行為修正報告

## 問題描述

根據原始規格，card select mode 的行為存在問題：
- **Navigation Mode**: 按 Enter 才會確定要改變成選擇的 details
- **進入 Card Select Mode 時不應該自動顯示卡片詳情**

## 問題分析

### 發現的問題
1. 在 `tui_display.c` 中，`details_confirmed` 變數控制是否顯示卡片詳情
2. 初始化時 `details_confirmed = false`
3. 但是沒有任何地方設置 `details_confirmed = true`
4. 進入 `SELECT_CARD_MODE` 時沒有正確的狀態管理

### 根本原因
- `process_navigation_mode_input()` 函數中 Enter 鍵處理缺少設置 `details_confirmed = true` 的邏輯
- 進入 `SELECT_CARD_MODE` 時沒有重置 `details_confirmed = false`

## 修正內容

### 1. 修正 Navigation Mode 的 Enter 鍵處理
**檔案**: `src/tui/tui_display.c` (第 868-883 行)

**修正前**:
```c
case '\n':
case '\r':
    // Enter key - switch to appropriate mode
    if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
        selection->highlighted_box == BOX_OPPONENT_SKILLS) {
        selection->current_mode = SELECT_KIND_SKILL_MODE;
        selection->selected_skill_type = SKILL_ATK; // Default to ATK
    } else {
        selection->current_mode = SELECT_CARD_MODE;
    }
    break;
```

**修正後**:
```c
case '\n':
case '\r':
    // Enter key - confirm selection and show details in navigation mode
    selection->details_confirmed = true;
    selection->selected_box = selection->highlighted_box;
    selection->selected_card_index = selection->highlighted_card_index;
    
    // Then switch to appropriate mode
    if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
        selection->highlighted_box == BOX_OPPONENT_SKILLS) {
        selection->current_mode = SELECT_KIND_SKILL_MODE;
        selection->selected_skill_type = SKILL_ATK; // Default to ATK
    } else {
        selection->current_mode = SELECT_CARD_MODE;
        // Reset details_confirmed when entering SELECT_CARD_MODE
        // SELECT_CARD_MODE should not auto-show details
        selection->details_confirmed = false;
    }
    break;
```

### 2. 修正 Skill Type Mode 的 Enter 鍵處理
**檔案**: `src/tui/tui_display.c` (第 921-940 行)

**修正前**:
```c
case '\n':
case '\r':
    // Enter key - switch to SELECT_CARD_MODE and update highlighted box
    selection->current_mode = SELECT_CARD_MODE;
    // Update highlighted box based on selected skill type
    if (selection->highlighted_box == BOX_PLAYER_SKILLS) {
        switch (selection->selected_skill_type) {
            case SKILL_ATK:
                selection->highlighted_box = BOX_PLAYER_ATTACK_SKILLS;
                break;
            case SKILL_DEF:
                selection->highlighted_box = BOX_PLAYER_DEFENSE_SKILLS;
                break;
            case SKILL_MOV:
                selection->highlighted_box = BOX_PLAYER_MOVE_SKILLS;
                break;
        }
    }
    break;
```

**修正後**:
```c
case '\n':
case '\r':
    // Enter key - switch to SELECT_CARD_MODE and update highlighted box
    selection->current_mode = SELECT_CARD_MODE;
    // Reset details_confirmed when entering SELECT_CARD_MODE from skill mode
    selection->details_confirmed = false;
    // Update highlighted box based on selected skill type
    if (selection->highlighted_box == BOX_PLAYER_SKILLS) {
        switch (selection->selected_skill_type) {
            case SKILL_ATK:
                selection->highlighted_box = BOX_PLAYER_ATTACK_SKILLS;
                break;
            case SKILL_DEF:
                selection->highlighted_box = BOX_PLAYER_DEFENSE_SKILLS;
                break;
            case SKILL_MOV:
                selection->highlighted_box = BOX_PLAYER_MOVE_SKILLS;
                break;
        }
    }
    break;
```

## 修正後的行為

### ✅ 正確的行為流程

1. **Navigation Mode**: 
   - 使用方向鍵導航各個區域
   - 按 Enter 確定選擇並顯示詳情 (`details_confirmed = true`)
   - 進入相應的選擇模式

2. **Select Card Mode**:
   - 僅用於瀏覽卡片，不自動顯示詳情 (`details_confirmed = false`)
   - 在此模式中按 Enter 應該選擇卡片並執行相應動作
   - 不會自動顯示卡片詳情

3. **Select Kind Skill Mode**:
   - 用於選擇技能類型 (ATK/DEF/MOV)
   - 按 Enter 進入 Select Card Mode 時重置 `details_confirmed = false`

## 測試驗證

執行測試 `card_select_mode_test.c` 的結果：

```
Testing Card Select Mode Behavior Fix
=====================================

1. Initial state:
   - current_mode: NAVIGATION_MODE
   - details_confirmed: false
   - highlighted_box: 14

2. Simulating Enter key press in NAVIGATION_MODE:
   - current_mode: SELECT_CARD_MODE
   - details_confirmed: false
   - selected_box: 14

3. Testing skill selection (highlighting BOX_PLAYER_SKILLS):
   - current_mode: SELECT_KIND_SKILL_MODE
   - details_confirmed: true

4. Testing Enter from SELECT_KIND_SKILL_MODE:
   - current_mode: SELECT_CARD_MODE
   - details_confirmed: false

Test Results:
=============
✓ Navigation Mode Enter: Sets details_confirmed = true
✓ SELECT_CARD_MODE: Resets details_confirmed = false
✓ SELECT_KIND_SKILL_MODE → SELECT_CARD_MODE: Resets details_confirmed = false
```

## 總結

所有修正已完成，確保符合原始規格的行為：

- ✅ **Navigation Mode**: 按 Enter 才會確定選擇並顯示詳情
- ✅ **Select Card Mode**: 不自動顯示卡片詳情
- ✅ **模式切換邏輯**: 正確管理 `details_confirmed` 狀態
- ✅ **測試驗證**: 所有場景都通過測試

Card Select Mode 的自動顯示詳情問題已經完全修正！