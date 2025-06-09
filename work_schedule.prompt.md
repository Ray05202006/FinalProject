基於您的需求，我現在就為您撰寫一個詳細的步驟明確prompt：

## Twisted Fables 遊戲開發詳細 Prompt

### 專案概述
開發一個基於 C 語言和 ncurses 的 Twisted Fables 卡牌遊戲，採用客戶端-伺服器架構，透過 interface.c 進行通訊。遊戲必須完整實現所有 50+ 種遊戲狀態，並在 TUI 層預防非法操作。

### 一、完整遊戲架構

#### 1.1 系統架構
```
┌─────────────┐     ┌──────────────┐     ┌─────────────┐
│   TUI客戶端  │────▶│  Interface   │────▶│  遊戲引擎   │
│  (ncurses)  │◀────│  (通訊層)    │◀────│  (核心邏輯) │
└─────────────┘     └──────────────┘     └─────────────┘
```

#### 1.2 核心模組職責
1. **遊戲引擎 (game_engine.c)**
   - 維護完整遊戲狀態
   - 處理所有遊戲規則邏輯
   - 驗證行動合法性
   - 管理回合流程與階段轉換
   - 計算卡牌效果與傷害

2. **TUI 客戶端 (tui/)**
   - 顯示完整遊戲狀態（包含所有卡牌資訊）
   - 預先驗證玩家輸入合法性
   - 提供直觀的操作介面
   - 實時更新畫面狀態

3. **通訊介面 (interface.c)**
   - 實現 send_data() 和 receive() 函數
   - 管理狀態同步
   - 處理資料序列化

### 二、檔案架構

```
project/
├── API/
│   ├── architecture.h    # 遊戲資料結構定義
│   ├── vector.h/c        # 動態陣列實現
│   └── unified_client.h  # 統一客戶端介面
├── src/
│   ├── core/
│   │   ├── game_engine.h/c      # 遊戲引擎核心
│   │   ├── state_machine.h/c    # 狀態機管理
│   │   ├── turn_manager.h/c     # 回合與階段管理
│   │   └── effect_processor.h/c # 效果處理器
│   ├── character/
│   │   ├── character_manager.h/c     # 角色管理
│   │   ├── character_abilities.h/c   # 角色特殊能力
│   │   └── characters/
│   │       ├── red_hood.c      # 小紅帽實現
│   │       ├── snow_white.c    # 白雪公主實現
│   │       └── ... (其他8個角色)
│   ├── card/
│   │   ├── card_manager.h/c    # 卡牌管理
│   │   ├── card_effects.h/c    # 卡牌效果
│   │   └── card_validator.h/c  # 卡牌使用驗證
│   ├── tui/
│   │   ├── tui_main.c          # TUI主程式
│   │   ├── tui_display.h/c     # 顯示管理
│   │   ├── tui_input.h/c       # 輸入處理
│   │   ├── tui_validator.h/c   # 輸入驗證
│   │   ├── tui_card_view.h/c   # 卡牌詳細顯示
│   │   └── tui_state_handler.h/c # 狀態處理器
│   └── Interface/
│       └── interface.h/c        # 通訊介面
└── assets/
    └── cardNumber.json         # 卡牌資料
```

### 三、遊戲四階段處理

#### 3.1 回合開始階段 (Turn Start Phase)
```c
void process_turn_start_phase(game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    // 1. 結算持續效果
    process_continuous_effects(g, current_player);
    
    // 2. 角色特定的回合開始效果
    switch(current_player->character) {
        case 2: // 睡美人
            if (current_player->sleepingBeauty.dayNightmareDrawRemind) {
                // 處理白日夢魘效果
            }
            break;
        case 9: // 山魯佐德
            process_destiny_token_damage(g, current_player);
            flip_all_red_tokens_to_blue(current_player);
            break;
    }
}
```

#### 3.2 清理階段 (Cleanup Phase)
```c
void process_cleanup_phase(game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    // 1. 棄掉非持續效果的出牌區域卡牌
    discard_non_continuous_cards(current_player);
    
    // 2. 重置防禦值為0
    current_player->defense = 0;
}
```

#### 3.3 行動階段 (Action Phase)
```c
void process_action_phase(game* g) {
    // 玩家可執行多次行動，直到選擇結束回合
    while (g->status != END_TURN) {
        switch(g->status) {
            case CHOOSE_MOVE:
                // 處理行動選擇
                break;
            case USE_ATK:
            case USE_DEF:
            case USE_MOV:
                // 處理基本牌使用
                break;
            case USE_SKILL:
                // 處理技能牌使用
                break;
            case BUY_CARD_TYPE:
                // 處理購買卡牌
                break;
            // ... 處理所有其他狀態
        }
    }
}
```

#### 3.4 結束階段 (End Phase)
```c
void process_end_phase(game* g) {
    player* current_player = &g->players[g->now_turn_player_id];
    
    // 1. 能量重置為0
    current_player->energy = 0;
    
    // 2. 棄掉所有手牌
    discard_all_hand_cards(current_player);
    
    // 3. 棄掉出牌區域內除持續效果外的牌
    cleanup_play_area(current_player);
    
    // 4. 抽取6張牌
    draw_cards(current_player, 6);
    
    // 5. 結算回合結束效果
    process_end_turn_effects(g, current_player);
}
```

### 四、狀態轉換系統

#### 4.1 狀態機設計
```c
typedef struct {
    enum state current_state;
    bool (*validate_input)(game*, void*);
    void (*process_action)(game*, void*);
    enum state (*get_next_state)(game*, void*);
} state_handler;

// 為每個狀態定義處理器
state_handler state_handlers[USE_METAMORPHOSIS + 1] = {
    [CHOOSE_IDENTITY] = {
        .validate_input = validate_identity_choice,
        .process_action = process_identity_choice,
        .get_next_state = get_next_state_after_identity
    },
    // ... 定義所有50+個狀態的處理器
};
```

#### 4.2 特殊狀態處理範例
```c
// DROP_CARD (小紅帽專用)
void handle_drop_card_red_hood(game* g) {
    player* p = &g->players[g->now_turn_player_id];
    if (p->character != 0) { // 非小紅帽
        g->status = CHOOSE_MOVE;
        return;
    }
    // 處理小紅帽的板載緩存
}

// DROP_H (通用丟手牌)
void handle_drop_hand_general(game* g) {
    // 所有角色都可使用的丟手牌功能
}
```

### 五、UI 操作系統

#### 5.1 畫面配置
```
┌─────────────────────────────────────────────────────────┐
│                    Twisted Fables                        │
├─────────────────────────────────────────────────────────┤
│ 對手資訊區                                               │
│ [角色][生命][防禦][能量][手牌數][牌庫數][墓地數]       │
├─────────────────────────────────────────────────────────┤
│                    戰場區域                              │
│ [位置1][位置2][位置3][位置4][位置5][位置6][位置7]...   │
│                                                          │
│ 出牌區域：[已使用的卡牌詳細資訊]                       │
├─────────────────────────────────────────────────────────┤
│ 玩家資訊區                                               │
│ [角色][生命][防禦][能量]                                │
│                                                          │
│ 手牌區：[顯示所有手牌的ID、名稱、類型、效果]           │
├─────────────────────────────────────────────────────────┤
│ 操作提示區：[根據當前狀態顯示可用操作]                  │
└─────────────────────────────────────────────────────────┘
```

#### 5.2 輸入驗證系統
```c
typedef struct {
    bool (*can_use_card)(game*, player*, int32_t card_id);
    bool (*has_enough_energy)(player*, int cost);
    bool (*is_valid_target)(game*, int target);
    bool (*can_move_to)(game*, player*, int position);
} input_validator;

// 在TUI層預先驗證所有操作
bool validate_action_before_send(game* g, int action_type, void* data) {
    switch(action_type) {
        case ACTION_USE_CARD:
            return validate_card_usage(g, data);
        case ACTION_BUY_CARD:
            return validate_card_purchase(g, data);
        // ... 其他驗證
    }
}
```

#### 5.3 卡牌詳細顯示
```c
void display_card_detail(WINDOW* win, int32_t card_id) {
    card_info* info = get_card_info(card_id);
    
    // 顯示卡牌名稱、類型、費用
    mvwprintw(win, 1, 1, "名稱: %s", info->name);
    mvwprintw(win, 2, 1, "類型: %s", get_card_type_string(info->type));
    mvwprintw(win, 3, 1, "等級: %d", info->level);
    
    // 顯示卡牌效果
    mvwprintw(win, 5, 1, "效果:");
    display_card_effect(win, 6, 1, info->effect);
    
    // 顯示使用限制
    if (info->restrictions) {
        mvwprintw(win, 8, 1, "限制: %s", info->restrictions);
    }
}
```

### 六、效果處理分析

#### 6.1 效果分類
1. **即時效果**：立即結算
2. **持續效果**：標記並在特定時機結算
3. **觸發效果**：滿足條件時自動觸發
4. **被動效果**：永久生效

#### 6.2 效果處理器
```c
typedef struct {
    effect_type type;
    int32_t source_card_id;
    int32_t target_player_id;
    void* effect_data;
    bool (*apply_effect)(game*, void*);
    bool (*remove_effect)(game*, void*);
} effect;

// 效果隊列處理
void process_effect_queue(game* g) {
    while (has_pending_effects(g)) {
        effect* e = pop_next_effect(g);
        
        // 檢查效果是否可以生效
        if (validate_effect_conditions(g, e)) {
            e->apply_effect(g, e->effect_data);
            
            // 檢查是否觸發其他效果
            check_triggered_effects(g, e);
        }
    }
}
```

### 七、開發優先順序

1. **第一階段**：核心框架
   - 實現基本狀態機
   - 完成 CHOOSE_MOVE 狀態
   - 實現基本攻防移動

2. **第二階段**：完整狀態
   - 實現所有 50+ 個狀態
   - 加入卡牌效果系統
   - 完善 UI 顯示

3. **第三階段**：角色特性
   - 實現 10 個角色的特殊能力
   - 加入特殊卡牌（毒藥、火柴等）
   - 實現蛻變牌系統

4. **第四階段**：優化與完善
   - AI 對手實現
   - 錯誤處理完善
   - 性能優化

### 八、關鍵注意事項

1. **狀態同步**：確保 TUI 顯示與引擎狀態完全一致
2. **記憶體管理**：妥善處理 vector 的動態記憶體
3. **編碼問題**：確保中文顯示正確（UTF-8）
4. **特殊判例**：參考 BGG 論壇處理邊界情況
5. **測試覆蓋**：為每個狀態轉換編寫測試

這個 prompt 提供了完整的開發指引，您可以按照這個架構逐步實現整個遊戲系統。