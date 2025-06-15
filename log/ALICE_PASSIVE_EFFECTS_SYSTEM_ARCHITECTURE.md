# Alice被動效果系統架構設計

## 問題分析總結

基於Debug模式發現的關鍵問題：

### 1. 發現的核心問題
- **SEND_CARD狀態權限限制**：`src/core/state_machine.c:4721`行明確限制只有Scheherazade（character 9）可以使用
- **"開始我的表演"非被動性質**：`alice_functions.c`中的實作需要手動調用，未整合到回合結束流程
- **缺乏事件驅動機制**：現有系統沒有統一的事件觸發框架
- **回合結束抽牌邏輯**：`game_engine.c:385-390`行只是簡單的6張牌抽取，沒有被動效果檢查

### 2. 根本原因分析
1. 系統缺乏真正的被動效果機制
2. 角色權限驗證過於嚴格且不完整
3. 事件觸發點未統一管理
4. 蛻變牌效果疊加機制未實現

## 系統架構設計

### 整體架構圖

```mermaid
graph TB
    subgraph "事件驅動被動效果系統"
        EventManager[事件管理器]
        EventRegistry[事件註冊表]
        PassiveEffectHandler[被動效果處理器]
    end
    
    subgraph "遊戲核心系統"
        GameEngine[遊戲引擎]
        StateMachine[狀態機]
        TurnEndPhase[回合結束階段]
    end
    
    subgraph "Alice特化組件"
        AlicePassiveManager[Alice被動管理器]
        MetamorphosisTracker[蛻變牌追蹤器]
        IdentitySystem[身份系統]
    end
    
    subgraph "狀態修復"
        SendCardFix[SEND_CARD權限修復]
        CardEffectRouter[卡牌效果路由器]
    end
    
    GameEngine --> EventManager
    TurnEndPhase --> EventManager
    EventManager --> EventRegistry
    EventManager --> PassiveEffectHandler
    PassiveEffectHandler --> AlicePassiveManager
    AlicePassiveManager --> MetamorphosisTracker
    AlicePassiveManager --> IdentitySystem
    StateMachine --> SendCardFix
    SendCardFix --> CardEffectRouter
```

## 詳細設計方案

### 1. 事件驅動系統核心

#### 1.1 核心資料結構

```c
// 檔案位置: src/core/event_system.h

// 事件類型定義
typedef enum {
    EVENT_TURN_START,
    EVENT_TURN_END_DRAW,
    EVENT_CARD_PLAYED,
    EVENT_DAMAGE_DEALT,
    EVENT_MOVEMENT_THROUGH_OPPONENT,
    EVENT_CARD_ACQUIRED,
    EVENT_IDENTITY_CHANGED,
    EVENT_ATTACK_SKILL_USED,
    EVENT_DEFENSE_SKILL_USED,
    EVENT_MOVE_SKILL_USED
} game_event_type;

// 事件數據結構
typedef struct {
    game_event_type type;
    uint8_t player_id;
    uint8_t target_id;
    int32_t card_id;
    int32_t value;           // 可修改的數值（如抽牌數、傷害值等）
    void* additional_data;   // 額外參數
    bool cancelled;          // 事件是否被取消
} game_event;

// 被動效果回調函數類型
typedef bool (*passive_effect_callback)(game* g, game_event* event);

// 事件註冊項
typedef struct {
    game_event_type event_type;
    uint8_t player_id;
    uint8_t character_id;
    int32_t metamorphosis_id;  // -1表示非蛻變效果
    passive_effect_callback callback;
    bool active;
    int priority;              // 觸發優先級
} event_registration;

#define MAX_EVENT_REGISTRATIONS 100

// 事件管理器
typedef struct {
    event_registration registrations[MAX_EVENT_REGISTRATIONS];
    int registration_count;
    bool initialized;
} event_manager;
```

#### 1.2 事件管理器介面

```c
// 檔案位置: src/core/event_system.c

// 初始化事件管理器
bool init_event_manager(event_manager* manager);

// 註冊被動效果
bool register_passive_effect(event_manager* manager, 
                            game_event_type event_type,
                            uint8_t player_id,
                            uint8_t character_id,
                            int32_t metamorphosis_id,
                            passive_effect_callback callback,
                            int priority);

// 觸發遊戲事件
bool trigger_game_event(event_manager* manager, game* g, game_event* event);

// 移除被動效果註冊
bool unregister_passive_effect(event_manager* manager, 
                              uint8_t player_id, 
                              int32_t metamorphosis_id);

// 清理玩家所有被動效果
void clear_player_passive_effects(event_manager* manager, uint8_t player_id);
```

### 2. Alice被動效果管理器

#### 2.1 Alice特化資料結構

```c
// 檔案位置: src/character/alice_passive_manager.h

// Alice蛻變牌ID定義
#define ALICE_OFF_WITH_HER_HEAD_ID    1001  // 砍掉她的頭
#define ALICE_WONDERLAND_ARRIVAL_ID   1002  // 仙境降臨
#define ALICE_WE_ARE_ALL_MAD_ID       1003  // 我們全是瘋子
#define ALICE_START_MY_SHOW_ID        1004  // 開始我的表演

// Alice蛻變牌計數器
typedef struct {
    int start_my_show_count;        // "開始我的表演"數量
    int off_with_her_head_count;    // "砍掉她的頭"數量  
    int wonderland_arrival_count;   // "仙境降臨"數量
    int we_are_all_mad_count;       // "我們全是瘋子"數量
} alice_metamorphosis_counter;

// Alice被動效果狀態
typedef struct {
    alice_metamorphosis_counter metamorphosis_count;
    bool identity_changed_this_turn;
    bool restart_used_this_turn;
    int cards_drawn_this_turn;
    int cards_sent_this_turn;       // 用於"遊戲盡在掌控"計數
} alice_passive_state;
```

#### 2.2 Alice被動管理器介面

```c
// 檔案位置: src/character/alice_passive_manager.c

// 初始化Alice被動效果系統
bool alice_passive_manager_init(game* g, uint8_t player_id);

// 更新蛻變牌計數
bool alice_passive_manager_update_metamorphosis_count(game* g, uint8_t player_id);

// 處理回合結束抽牌
bool alice_passive_manager_handle_turn_end_draw(game* g, uint8_t player_id, int* draw_count);

// 重置回合狀態
void alice_passive_manager_reset_turn_state(game* g, uint8_t player_id);

// 檢查是否可以使用"遊戲盡在掌控"
bool alice_can_use_game_control(game* g, uint8_t player_id);

// 獲取Alice被動狀態
alice_passive_state* get_alice_passive_state(game* g, uint8_t player_id);
```

### 3. SEND_CARD狀態權限修復

#### 3.1 修復方案

```c
// 檔案位置: src/core/state_machine.c
// 修改位置: validate_send_card函數 (第4714行)

bool validate_send_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // 修復：允許Scheherazade（9）和Alice（3）使用
    if (current_player->character != 9 && current_player->character != 3) {
        log_engine("SEND_CARD can only be used by Scheherazade (9) or Alice (3)");
        return false;
    }
    
    // Alice使用時需要額外檢查條件
    if (current_player->character == 3) {
        if (!alice_can_use_game_control(g, g->now_turn_player_id)) {
            log_engine("Alice cannot use SEND_CARD: Game Control skill conditions not met");
            return false;
        }
    }
    
    // 0 means stop sending
    if (*card_choice == 0) return true;
    
    // 其餘驗證邏輯保持不變...
    if (*card_choice > 0) {
        if (*card_choice > current_player->hand.SIZE) {
            log_engine("Invalid hand card index %d (hand size: %d)", *card_choice, current_player->hand.SIZE);
            return false;
        }
    } else {
        int graveyard_index = -*card_choice;
        if (graveyard_index > current_player->graveyard.SIZE) {
            log_engine("Invalid graveyard card index %d (graveyard size: %d)", graveyard_index, current_player->graveyard.SIZE);
            return false;
        }
    }
    
    return true;
}
```

#### 3.2 Alice"遊戲盡在掌控"條件檢查

```c
// 檔案位置: src/character/alice_passive_manager.c

bool alice_can_use_game_control(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 確認是Alice
    if (p->character != 3) return false;
    
    // 檢查生命值是否達到必殺技門檻
    if (p->life > p->specialGate) return false;
    
    // 檢查是否在適當的遊戲狀態
    if (g->status != SEND_CARD) return false;
    
    // 可以添加額外條件檢查
    alice_passive_state* state = get_alice_passive_state(g, player_id);
    if (!state) return false;
    
    // 檢查本回合是否已經使用過太多次
    if (state->cards_sent_this_turn >= 5) return false;
    
    return true;
}
```

### 4. 回合結束被動效果觸發機制

#### 4.1 修改回合結束處理

```c
// 檔案位置: src/core/game_engine.c
// 修改位置: process_end_phase函數 (第367行)

void process_end_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing end phase for player %d", g->now_turn_player_id);
    
    // 處理能量系統回合結束
    energy_turn_end(g, g->now_turn_player_id);
    
    // 棄置所有手牌
    discard_all_hand_cards(g, g->now_turn_player_id);
    
    // 清理使用區域
    current_player->usecards.SIZE = 0;
    
    // 觸發回合結束抽牌事件（包含被動效果）
    game_event draw_event = {
        .type = EVENT_TURN_END_DRAW,
        .player_id = g->now_turn_player_id,
        .target_id = 255, // 無目標
        .card_id = -1,
        .value = 6, // 基礎抽牌數
        .additional_data = NULL,
        .cancelled = false
    };
    
    // 觸發被動效果（這裡會處理Alice的"開始我的表演"）
    trigger_game_event(&global_event_manager, g, &draw_event);
    
    // 執行實際抽牌（包含被動效果加成）
    if (!draw_event.cancelled) {
        int final_draw_count = draw_event.value;
        draw_cards_for_player(g, g->now_turn_player_id, final_draw_count);
        log_engine("Player %d drew %d cards (including passive effects)", 
                   g->now_turn_player_id, final_draw_count);
    }
    
    // 重置Alice回合狀態
    if (current_player->character == 3) {
        alice_passive_manager_reset_turn_state(g, g->now_turn_player_id);
    }
}

// 新增：棄牌函數
void discard_all_hand_cards(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 將所有手牌移至棄牌堆
    for (int i = 1; i <= p->hand.SIZE; i++) {
        pushbackVector(&p->graveyard, p->hand.array[i]);
    }
    p->hand.SIZE = 0;
    
    log_engine("Player %d discarded all hand cards", player_id);
}

// 新增：抽牌函數
void draw_cards_for_player(game* g, uint8_t player_id, int count) {
    player* p = &g->players[player_id];
    int actually_drawn = 0;
    
    for (int i = 0; i < count && p->deck.SIZE > 0; i++) {
        int32_t card = p->deck.array[p->deck.SIZE];
        p->deck.SIZE--;
        pushbackVector(&p->hand, card);
        actually_drawn++;
    }
    
    log_engine("Player %d drew %d/%d cards", player_id, actually_drawn, count);
}
```

#### 4.2 Alice"開始我的表演"被動效果實作

```c
// 檔案位置: src/character/alice_passive_manager.c

// "開始我的表演"被動效果回調
bool alice_start_my_show_passive(game* g, game_event* event) {
    if (event->type != EVENT_TURN_END_DRAW) return false;
    
    player* p = &g->players[event->player_id];
    if (p->character != 3) return false; // 不是Alice
    
    // 計算"開始我的表演"蛻變牌數量
    int show_count = count_metamorphosis_cards(p, ALICE_START_MY_SHOW_ID);
    if (show_count > 0) {
        event->value += show_count; // 每張牌額外抽1張
        log_engine("Alice's Start My Show: +%d cards (total: %d)", 
                   show_count, event->value);
        
        // 更新統計
        alice_passive_state* state = get_alice_passive_state(g, event->player_id);
        if (state) {
            state->cards_drawn_this_turn += show_count;
        }
        
        return true;
    }
    
    return false;
}

// 蛻變牌計數函數
int count_metamorphosis_cards(player* p, int32_t metamorphosis_id) {
    int count = 0;
    for (int i = 0; i < p->metamorphosis.SIZE; i++) {
        if (p->metamorphosis.array[i] == metamorphosis_id) {
            count++;
        }
    }
    return count;
}

// 更新所有蛻變牌計數
void update_alice_metamorphosis_counts(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    if (p->character != 3) return;
    
    alice_passive_state* state = get_alice_passive_state(g, player_id);
    if (!state) return;
    
    state->metamorphosis_count.start_my_show_count = 
        count_metamorphosis_cards(p, ALICE_START_MY_SHOW_ID);
    state->metamorphosis_count.off_with_her_head_count = 
        count_metamorphosis_cards(p, ALICE_OFF_WITH_HER_HEAD_ID);
    state->metamorphosis_count.wonderland_arrival_count = 
        count_metamorphosis_cards(p, ALICE_WONDERLAND_ARRIVAL_ID);
    state->metamorphosis_count.we_are_all_mad_count = 
        count_metamorphosis_cards(p, ALICE_WE_ARE_ALL_MAD_ID);
        
    log_engine("Alice metamorphosis counts updated: show=%d, head=%d, wonderland=%d, mad=%d",
               state->metamorphosis_count.start_my_show_count,
               state->metamorphosis_count.off_with_her_head_count,
               state->metamorphosis_count.wonderland_arrival_count,
               state->metamorphosis_count.we_are_all_mad_count);
}
```

### 5. 狀態管理系統

#### 5.1 全局狀態管理（不修改architecture.h）

```c
// 檔案位置: src/core/game_engine.c

// 全局狀態變數（因為不能修改architecture.h）
static alice_passive_state alice_states[4]; // 支持4個玩家
static event_manager global_event_manager;
static bool passive_system_initialized = false;

// 初始化被動效果系統
bool init_passive_effects_system() {
    if (passive_system_initialized) return true;
    
    // 清空Alice狀態
    memset(alice_states, 0, sizeof(alice_states));
    
    // 初始化事件管理器
    if (!init_event_manager(&global_event_manager)) {
        log_engine("Failed to initialize event manager");
        return false;
    }
    
    passive_system_initialized = true;
    log_engine("Passive effects system initialized");
    return true;
}

// 獲取Alice被動狀態
alice_passive_state* get_alice_passive_state(game* g, uint8_t player_id) {
    if (player_id >= 4) return NULL;
    if (!passive_system_initialized) {
        init_passive_effects_system();
    }
    return &alice_states[player_id];
}

// 註冊Alice被動效果
bool register_alice_passive_effects(game* g, uint8_t player_id) {
    if (!passive_system_initialized) {
        init_passive_effects_system();
    }
    
    player* p = &g->players[player_id];
    if (p->character != 3) return false; // 不是Alice
    
    // 註冊"開始我的表演"被動效果
    register_passive_effect(&global_event_manager,
                           EVENT_TURN_END_DRAW,
                           player_id,
                           3, // Alice
                           ALICE_START_MY_SHOW_ID,
                           alice_start_my_show_passive,
                           1); // 高優先級
    
    // 可以註冊其他被動效果...
    
    log_engine("Alice passive effects registered for player %d", player_id);
    return true;
}
```

#### 5.2 狀態持久化機制

```c
// 檔案位置: src/character/alice_passive_manager.c

// 重置回合狀態
void alice_passive_manager_reset_turn_state(game* g, uint8_t player_id) {
    alice_passive_state* state = get_alice_passive_state(g, player_id);
    if (!state) return;
    
    // 重置回合相關狀態
    state->identity_changed_this_turn = false;
    state->restart_used_this_turn = false;
    state->cards_drawn_this_turn = 0;
    state->cards_sent_this_turn = 0;
    
    // 更新蛻變牌計數
    update_alice_metamorphosis_counts(g, player_id);
    
    log_engine("Alice turn state reset for player %d", player_id);
}

// 初始化Alice被動效果
bool alice_passive_manager_init(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    if (p->character != 3) return false;
    
    // 重置狀態
    alice_passive_manager_reset_turn_state(g, player_id);
    
    // 註冊被動效果
    register_alice_passive_effects(g, player_id);
    
    log_engine("Alice passive manager initialized for player %d", player_id);
    return true;
}
```

### 6. 事件觸發流程

#### 6.1 事件觸發序列圖

```mermaid
sequenceDiagram
    participant GE as 遊戲引擎
    participant EM as 事件管理器
    participant APM as Alice被動管理器
    participant P as 玩家
    
    Note over GE: 回合結束階段開始
    GE->>GE: 棄置手牌
    GE->>GE: 清理使用區域
    GE->>EM: 觸發EVENT_TURN_END_DRAW(基礎6張)
    EM->>APM: 檢查Alice被動效果
    APM->>APM: 計算"開始我的表演"數量
    APM->>EM: 修改抽牌數量(+蛻變牌數)
    EM->>GE: 返回最終抽牌數
    GE->>P: 執行抽牌操作
    GE->>APM: 重置回合狀態
```

#### 6.2 其他被動效果觸發點

```c
// 檔案位置: src/core/game_engine.c

// 在適當位置添加事件觸發
void trigger_attack_skill_used_event(game* g, uint8_t player_id, int32_t card_id, int damage) {
    game_event event = {
        .type = EVENT_ATTACK_SKILL_USED,
        .player_id = player_id,
        .target_id = 255,
        .card_id = card_id,
        .value = damage,
        .additional_data = NULL,
        .cancelled = false
    };
    
    trigger_game_event(&global_event_manager, g, &event);
}

void trigger_movement_through_opponent_event(game* g, uint8_t player_id, uint8_t target_id) {
    game_event event = {
        .type = EVENT_MOVEMENT_THROUGH_OPPONENT,
        .player_id = player_id,
        .target_id = target_id,
        .card_id = -1,
        .value = 1,
        .additional_data = NULL,
        .cancelled = false
    };
    
    trigger_game_event(&global_event_manager, g, &event);
}
```

### 7. 與現有系統整合

#### 7.1 狀態機整合

```c
// 檔案位置: src/core/state_machine.c
// 在setup_game函數中添加初始化

void setup_game(uint8_t player0_character, uint8_t player1_character) {
    // ... 現有初始化代碼 ...
    
    // 初始化被動效果系統
    if (!init_passive_effects_system()) {
        log_engine("Warning: Failed to initialize passive effects system");
    }
    
    // 為Alice玩家註冊被動效果
    if (player0_character == 3) {
        alice_passive_manager_init(&current_game_state, 0);
    }
    if (player1_character == 3) {
        alice_passive_manager_init(&current_game_state, 1);
    }
    
    // ... 其餘初始化代碼 ...
}
```

#### 7.2 能量系統整合

```c
// 檔案位置: src/core/energy_system.c
// 確保被動效果與能量系統協調

void energy_turn_end(game* g, uint8_t player_id) {
    // ... 現有能量重置邏輯 ...
    
    // 如果是Alice，觸發相關事件
    if (g->players[player_id].character == 3) {
        // 可以在這裡觸發Alice特定的能量相關被動效果
    }
}
```

### 8. 實作優先順序建議

#### 第一階段：基礎修復（1-2天）
1. **SEND_CARD權限修復**
   - 修改`validate_send_card`函數
   - 實作`alice_can_use_game_control`檢查
   - 測試Alice和Scheherazade都能正常使用

#### 第二階段：事件系統建立（3-4天）
2. **建立基礎事件系統**
   - 實作`event_system.h`和`event_system.c`
   - 建立全局事件管理器
   - 實作事件註冊和觸發機制

3. **Alice被動管理器**
   - 實作`alice_passive_manager.h`和`alice_passive_manager.c`
   - 建立狀態追蹤機制
   - 實作蛻變牌計數系統

#### 第三階段：被動效果實作（2-3天）
4. **"開始我的表演"自動觸發**
   - 修改`process_end_phase`函數
   - 實作自動抽牌被動效果
   - 確保蛻變牌疊加正確運作

#### 第四階段：完整性測試（2-3天）
5. **其他被動效果實作**
   - "砍掉她的頭"攻擊技能被動效果
   - "仙境降臨"防禦技能被動效果
   - "我們全是瘋子"移動被動效果

#### 第五階段：整合優化（1-2天）
6. **系統整合測試**
   - 與現有系統兼容性測試
   - 性能優化
   - 文檔完善

### 9. 測試計劃

#### 9.1 單元測試
```c
// 檔案位置: test/test_alice_passive_effects.c

void test_start_my_show_passive() {
    // 測試"開始我的表演"被動效果
    // 1. 設置Alice玩家
    // 2. 添加蛻變牌
    // 3. 觸發回合結束
    // 4. 驗證額外抽牌
}

void test_send_card_permission() {
    // 測試SEND_CARD權限修復
    // 1. 測試Alice可以使用
    // 2. 測試Scheherazade可以使用
    // 3. 測試其他角色無法使用
}

void test_metamorphosis_counting() {
    // 測試蛻變牌計數
    // 1. 添加多張相同蛻變牌
    // 2. 驗證計數正確
    // 3. 測試效果疊加
}
```

#### 9.2 整合測試
- Alice vs 其他角色的完整對戰測試
- 多張蛻變牌疊加效果測試
- 回合結束流程完整性測試
- 性能壓力測試

### 10. 注意事項

#### 10.1 兼容性考慮
- 不修改`API/architecture.h`文件
- 保持現有函數簽名不變
- 向後兼容現有存檔格式

#### 10.2 性能考慮
- 事件觸發機制避免過度複雜化
- 被動效果檢查優化
- 記憶體使用控制

#### 10.3 擴展性設計
- 事件系統支援其他角色被動效果
- 蛻變牌系統可擴展到其他角色
- 狀態管理系統模組化設計

## 結論

這個設計確保了：
1. **真正的被動效果機制**：自動觸發，無需手動操作
2. **可擴展的事件驅動架構**：支援未來更多被動效果
3. **與現有系統的無縫整合**：不破壞現有功能
4. **SEND_CARD功能的正確權限管理**：Alice和Scheherazade都能使用
5. **蛻變牌效果的正確疊加**：多張相同蛻變牌累積效果

通過這個架構，Alice的被動效果將真正成為"被動"效果，在適當的時機自動觸發，提供更好的遊戲體驗。