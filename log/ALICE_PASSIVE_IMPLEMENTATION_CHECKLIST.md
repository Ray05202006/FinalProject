# Alice被動效果系統實作檢查清單

## 實作概覽

本文檔提供Alice被動效果系統的具體實作步驟，確保所有組件正確整合並且不破壞現有系統。

## 關鍵原則

1. **不修改API/architecture.h**
2. **最小化state_machine.c的修改**
3. **保持向後兼容性**
4. **事件驅動的被動效果**
5. **模組化設計**

## 實作步驟檢查清單

### 第一階段：基礎設施建立

#### ✅ 1.1 創建事件系統核心文件

- [ ] 創建 `src/core/event_system.h`
  - 定義事件類型枚舉
  - 定義事件數據結構
  - 定義回調函數類型
  - 定義事件管理器結構

- [ ] 創建 `src/core/event_system.c`
  - 實作事件管理器初始化
  - 實作事件註冊/移除功能
  - 實作事件觸發機制
  - 實作優先級排序
  - 實作調試功能

#### ✅ 1.2 創建角色被動效果模板

- [ ] 創建 `src/character/character_passive_template.h`
  - 定義通用被動效果狀態結構
  - 定義角色被動效果介面
  - 定義通用工具函數

- [ ] 創建 `src/character/character_passive_template.c`
  - 實作通用工具函數
  - 實作狀態管理功能

### 第二階段：Alice被動效果實作

#### ✅ 2.1 Alice被動效果管理器

- [ ] 創建 `src/character/alice_passive_manager.h`
  - 定義Alice特定的資料結構
  - 定義蛻變牌ID常數
  - 宣告所有Alice被動效果函數

- [ ] 創建 `src/character/alice_passive_manager.c`
  - 實作Alice被動效果初始化
  - 實作蛻變牌計數功能
  - 實作"開始我的表演"被動效果
  - 實作其他蛻變牌被動效果
  - 實作回合狀態管理

#### ✅ 2.2 關鍵函數實作檢查

**Alice初始化函數**
```c
bool alice_init_passive_effects(game* g, uint8_t player_id) {
    // ✅ 檢查玩家是否為Alice (character == 3)
    // ✅ 初始化狀態結構
    // ✅ 註冊所有被動效果回調
    // ✅ 更新蛻變牌計數
    // ✅ 記錄初始化日誌
}
```

**"開始我的表演"被動效果**
```c
bool alice_start_my_show_callback(game* g, game_event* event) {
    // ✅ 檢查事件類型為EVENT_TURN_END_DRAW
    // ✅ 檢查玩家角色為Alice
    // ✅ 獲取蛻變牌數量
    // ✅ 修改抽牌數量 (event->new_value += count)
    // ✅ 設置event->modified = true
    // ✅ 更新統計資料
    // ✅ 記錄觸發日誌
}
```

**蛻變牌計數函數**
```c
int count_metamorphosis_by_id(player* p, int32_t metamorphosis_id) {
    // ✅ 遍歷p->metamorphosis向量
    // ✅ 計算指定ID的蛻變牌數量
    // ✅ 返回正確計數
}
```

### 第三階段：SEND_CARD權限修復

#### ✅ 3.1 修改state_machine.c

**檔案位置：** `src/core/state_machine.c:4714-4746`

**修改內容：**
```c
bool validate_send_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // ✅ 修改：允許Alice和Scheherazade使用
    bool can_use = false;
    if (current_player->character == 9) {
        can_use = true; // Scheherazade
    } else if (current_player->character == 3) {
        can_use = alice_can_use_game_control(g, g->now_turn_player_id); // Alice
    }
    
    if (!can_use) {
        log_engine("SEND_CARD not available for character %d", current_player->character);
        return false;
    }
    
    // ✅ 其餘驗證邏輯保持不變
    // ... 現有代碼 ...
}
```

**檢查項目：**
- [ ] 原有Scheherazade功能不受影響
- [ ] Alice可以在適當條件下使用SEND_CARD
- [ ] 其他角色仍然無法使用
- [ ] 錯誤訊息正確顯示

#### ✅ 3.2 實作Alice權限檢查函數

```c
bool alice_can_use_game_control(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // ✅ 檢查角色為Alice
    if (p->character != 3) return false;
    
    // ✅ 檢查生命值低於必殺技門檻
    if (p->life > p->specialGate) return false;
    
    // ✅ 檢查是否在正確的遊戲狀態
    if (g->status != SEND_CARD) return false;
    
    // ✅ 檢查本回合使用限制（可選）
    alice_specific_data* data = get_alice_data(g, player_id);
    if (data && data->total_cards_sent >= 5) return false;
    
    return true;
}
```

### 第四階段：遊戲引擎整合

#### ✅ 4.1 修改回合結束處理

**檔案位置：** `src/core/game_engine.c:367-391`

**修改內容：**
```c
void process_end_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing end phase for player %d", g->now_turn_player_id);
    
    // ✅ 保持現有的能量和清理邏輯
    energy_turn_end(g, g->now_turn_player_id);
    
    // ✅ 保持現有的棄牌邏輯
    for (int i = 1; i <= current_player->hand.SIZE; i++) {
        pushbackVector(&current_player->graveyard, current_player->hand.array[i]);
    }
    current_player->hand.SIZE = 0;
    current_player->usecards.SIZE = 0;
    
    // ✅ 新增：觸發回合結束抽牌事件
    game_event draw_event = {
        .type = EVENT_TURN_END_DRAW,
        .player_id = g->now_turn_player_id,
        .target_id = 255,
        .card_id = -1,
        .old_value = 6,
        .new_value = 6,
        .additional_data = NULL,
        .cancelled = false,
        .modified = false
    };
    
    // ✅ 觸發被動效果
    event_manager* manager = get_global_event_manager();
    if (manager && manager->initialized) {
        trigger_game_event(manager, g, &draw_event);
    }
    
    // ✅ 使用修改後的抽牌數
    int cards_to_draw = draw_event.cancelled ? 0 : draw_event.new_value;
    
    // ✅ 修改：使用變數而非常數
    for (int i = 0; i < cards_to_draw && current_player->deck.SIZE > 0; i++) {
        int32_t card = current_player->deck.array[current_player->deck.SIZE];
        current_player->deck.SIZE--;
        pushbackVector(&current_player->hand, card);
    }
    
    // ✅ 記錄被動效果觸發
    if (draw_event.modified) {
        log_engine("Player %d drew %d cards (modified by passive effects)", 
                   g->now_turn_player_id, cards_to_draw);
    }
}
```

#### ✅ 4.2 添加遊戲初始化整合

**檔案位置：** `src/core/game_engine.c` 在setup_game函數中

```c
void setup_game(uint8_t player0_character, uint8_t player1_character) {
    // ✅ 保持現有初始化邏輯
    // ... 現有代碼 ...
    
    // ✅ 新增：初始化被動效果系統
    event_manager* manager = get_global_event_manager();
    if (!manager->initialized) {
        event_manager_init(manager);
    }
    
    // ✅ 為Alice玩家初始化被動效果
    if (player0_character == 3) {
        alice_passive_interface.init(&current_game_state, 0);
    }
    if (player1_character == 3) {
        alice_passive_interface.init(&current_game_state, 1);
    }
    
    log_engine("Game setup complete with passive effects system");
}
```

### 第五階段：測試驗證

#### ✅ 5.1 單元測試

- [ ] 創建 `test/test_alice_passive_effects.c`
- [ ] 測試事件系統基本功能
- [ ] 測試Alice被動效果註冊
- [ ] 測試"開始我的表演"效果觸發
- [ ] 測試蛻變牌疊加效果
- [ ] 測試SEND_CARD權限修復

**關鍵測試案例：**
```c
void test_alice_start_my_show() {
    // ✅ 設置Alice玩家
    // ✅ 添加2張"開始我的表演"蛻變牌
    // ✅ 觸發回合結束
    // ✅ 驗證抽牌數從6張變為8張
    // ✅ 驗證統計資料正確更新
}

void test_send_card_alice_permission() {
    // ✅ 設置Alice玩家
    // ✅ 設置必殺技條件 (life <= specialGate)
    // ✅ 嘗試使用SEND_CARD
    // ✅ 驗證validate_send_card返回true
    // ✅ 測試其他角色仍無法使用
}
```

#### ✅ 5.2 整合測試

- [ ] Alice vs 其他角色對戰測試
- [ ] 多輪遊戲穩定性測試
- [ ] 記憶體洩漏檢查
- [ ] 性能基準測試

#### ✅ 5.3 回歸測試

- [ ] 確認現有功能不受影響
- [ ] 確認Scheherazade SEND_CARD功能正常
- [ ] 確認其他角色功能正常
- [ ] 確認存檔/載入兼容性

### 第六階段：文檔和清理

#### ✅ 6.1 代碼文檔

- [ ] 為所有新函數添加詳細註解
- [ ] 更新API文檔
- [ ] 創建使用範例

#### ✅ 6.2 用戶文檔

- [ ] 更新遊戲規則說明
- [ ] 添加Alice被動效果說明
- [ ] 更新故障排除指南

## 驗證檢查清單

### 功能驗證

- [ ] Alice的"開始我的表演"在回合結束時自動觸發
- [ ] 多張"開始我的表演"蛻變牌正確疊加
- [ ] Alice可以在適當條件下使用SEND_CARD功能
- [ ] Scheherazade的SEND_CARD功能不受影響
- [ ] 其他角色無法使用SEND_CARD功能
- [ ] 被動效果不會影響其他角色的遊戲體驗

### 技術驗證

- [ ] 事件系統正確初始化和清理
- [ ] 記憶體使用在合理範圍內
- [ ] 沒有記憶體洩漏
- [ ] 執行效能在可接受範圍內
- [ ] 日誌輸出清晰且有用

### 兼容性驗證

- [ ] 不需要修改existing存檔格式
- [ ] 與現有TUI系統兼容
- [ ] 與現有bot系統兼容
- [ ] 編譯時無警告
- [ ] 在不同平台上運行正常

## 常見問題和解決方案

### Q1: 事件系統初始化失敗
**症狀：** 被動效果不觸發，日誌顯示事件管理器未初始化
**解決：** 確保在setup_game中正確調用get_global_event_manager()

### Q2: 蛻變牌計數不正確
**症狀：** "開始我的表演"效果觸發次數錯誤
**解決：** 檢查count_metamorphosis_by_id函數實作，確保正確遍歷p->metamorphosis向量

### Q3: SEND_CARD權限檢查失敗
**症狀：** Alice無法使用SEND_CARD，或其他角色錯誤獲得權限
**解決：** 檢查alice_can_use_game_control函數的條件邏輯

### Q4: 回合結束抽牌數量錯誤
**症狀：** 抽牌數量不符合預期
**解決：** 檢查process_end_phase中的事件觸發邏輯和cards_to_draw變數使用

### Q5: 記憶體使用過高
**症狀：** 遊戲運行一段時間後記憶體佔用增加
**解決：** 檢查事件註冊是否正確清理，確保沒有重複註冊

## 最終確認

在完成所有實作後，進行最終確認：

- [ ] 所有測試案例通過
- [ ] 代碼審查完成
- [ ] 文檔更新完成
- [ ] 性能測試通過
- [ ] 兼容性測試通過
- [ ] 用戶驗收測試通過

## 部署準備

- [ ] 創建部署文檔
- [ ] 準備回滾計劃
- [ ] 通知相關開發人員
- [ ] 建立監控機制
- [ ] 準備故障排除指南

---

## 實作優先級

**高優先級（必須完成）：**
1. 事件系統核心功能
2. Alice "開始我的表演"被動效果
3. SEND_CARD權限修復
4. 基本測試覆蓋

**中優先級（強烈建議）：**
1. 其他Alice蛻變牌被動效果
2. 完整測試套件
3. 性能優化
4. 詳細文檔

**低優先級（可選）：**
1. 其他角色被動效果模板
2. 高級調試功能
3. 監控和統計功能
4. 用戶界面增強

這個檢查清單確保了Alice被動效果系統的正確實作，同時保持了系統的穩定性和可維護性。