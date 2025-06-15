# 輝夜姬狀態轉換完整架構設計方案
## （不修改 architecture.h 限制版本）

## 約束條件
- **嚴格限制**：不能修改 [`architecture.h`](API/architecture.h)，必須使用現有的 56 個狀態
- **核心挑戰**：在現有狀態框架內實作輝夜姬的複雜技能需求

## 問題分析

### 1. CHOOSE_MOVE_NEARBY 狀態衝突問題

**現有邏輯（第 3674-3764 行）：**
- 移動**自己**到對手旁邊（白雪公主、花木蘭、輝夜姬共用）
- 輸入：`int8_t direction` (-1左, 0無移動, 1右)
- 處理：計算並移動當前玩家到目標玩家旁邊

**輝夜姬躁動血性需求：**
- 移動**對手**到自己旁邊
- 必須移動（不允許取消）
- 需要先造成 3 點傷害再移動

**根本衝突：**
同一狀態處理兩種完全相反的移動邏輯，且無法通過修改枚舉解決。

### 2. 輝夜姬技能狀態映射需求

#### 主動技能需求
1. **靈性本能**：條件檢查（對手防禦 < 自己防禦）→ 選擇移動對手方向
2. **移動技能**：選擇是否失去生命 → 選擇移除卡片
3. **防禦技能**：需要基本牌支援檢查

#### 蛻變技能需求
1. **躁動的血性**：造成傷害 → 強制移動對手 → 設置持續效果

#### 被動技能需求
1. **注定審判**：傷害觸發 → 卡片選擇 → 反擊處理

## 架構解決方案

### 1. 現有狀態重用策略

#### 1.1 狀態映射表

| 輝夜姬需求 | 重用現有狀態 | 修改方式 |
|------------|-------------|----------|
| 靈性本能條件檢查 | `KAGUYA_MOVE_TARGET` | 擴展處理邏輯 |
| 選擇移動對手方向 | `CHOOSE_MOVE_NEARBY` | 添加上下文判斷 |
| 移動技能生命選擇 | `LOST_LIFE_FOR_REMOVECARD` | 直接重用 |
| 選擇移除卡片 | `REMOVE_HG` | 直接重用 |
| 反擊卡片選擇 | `DROP_H` | 擴展為反擊模式 |
| 強制移動對手 | `MOVE_TARGET` | 擴展處理邏輯 |

#### 1.2 上下文狀態區分

**利用現有遊戲狀態欄位進行上下文標記：**

```c
// 重用現有欄位作為上下文標記
typedef enum {
    KAGUYA_CONTEXT_NORMAL = 0,
    KAGUYA_CONTEXT_SPIRITUAL_INSTINCT = 1,    // 靈性本能
    KAGUYA_CONTEXT_RESTLESS_BLOODLUST = 2,    // 躁動血性
    KAGUYA_CONTEXT_COUNTER_ATTACK = 3,        // 反擊
    KAGUYA_CONTEXT_MOVE_SKILL = 4             // 移動技能
} kaguya_context_t;

// 使用 nowUsingCardID 的高位作為上下文標記
#define KAGUYA_CONTEXT_MASK 0xF0000000
#define KAGUYA_CONTEXT_SHIFT 28
#define KAGUYA_CARD_ID_MASK 0x0FFFFFFF

// 上下文操作宏
#define SET_KAGUYA_CONTEXT(game, context) \
    ((game)->nowUsingCardID = ((game)->nowUsingCardID & KAGUYA_CARD_ID_MASK) | \
     ((context) << KAGUYA_CONTEXT_SHIFT))

#define GET_KAGUYA_CONTEXT(game) \
    (((game)->nowUsingCardID & KAGUYA_CONTEXT_MASK) >> KAGUYA_CONTEXT_SHIFT)
```

### 2. 狀態轉換流程重設計

#### 2.1 CHOOSE_MOVE_NEARBY 雙重邏輯解決

```mermaid
graph TD
    A[進入 CHOOSE_MOVE_NEARBY] --> B{檢查上下文}
    B -->|普通模式| C[移動自己到對手旁邊]
    B -->|輝夜姬躁動血性| D[移動對手到自己旁邊]
    
    C --> E{方向選擇}
    E -->|取消/無移動| F[CHOOSE_MOVE]
    E -->|選擇方向| G[執行自己移動]
    G --> F
    
    D --> H{強制移動}
    H -->|選擇方向| I[執行對手移動]
    I --> F
```

**實作策略：**
```c
// 在 validate_choose_move_nearby 中添加上下文檢查
bool validate_choose_move_nearby(game* g, void* input_data) {
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_RESTLESS_BLOODLUST) {
        // 躁動血性模式：必須移動，不允許 0
        int8_t* direction = (int8_t*)input_data;
        return (*direction == -1 || *direction == 1);
    }
    
    // 原有邏輯保持不變
    return validate_original_choose_move_nearby(g, input_data);
}

// 在 process_choose_move_nearby_action 中添加上下文處理
void process_choose_move_nearby_action(game* g, void* input_data) {
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_RESTLESS_BLOODLUST) {
        // 移動對手到自己旁邊
        process_kaguya_move_opponent_nearby(g, input_data);
    } else {
        // 原有邏輯：移動自己到對手旁邊
        process_original_move_nearby(g, input_data);
    }
    
    // 清除上下文
    SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_NORMAL);
}
```

#### 2.2 靈性本能完整流程

```mermaid
graph TD
    A[蛻變技能觸發] --> B[設置靈性本能上下文]
    B --> C[KAGUYA_MOVE_TARGET]
    C --> D{防禦條件檢查}
    D -->|對手防禦 < 自己防禦| E[設置躁動血性上下文]
    D -->|條件不滿足| F[CHOOSE_MOVE]
    E --> G[CHOOSE_MOVE_NEARBY]
    G --> H[移動對手處理]
    H --> I[標記已使用]
    I --> F
```

#### 2.3 移動技能流程

```mermaid
graph TD
    A[移動技能使用] --> B[設置移動技能上下文]
    B --> C[LOST_LIFE_FOR_REMOVECARD]
    C --> D{選擇是否失去生命}
    D -->|是| E[REMOVE_HG]
    D -->|否| F[直接造成傷害]
    E --> G[移除卡片+失去生命]
    G --> F
    F --> H[CHOOSE_MOVE]
```

#### 2.4 躁動血性完整流程

```mermaid
graph TD
    A[躁動血性技能] --> B[造成3點傷害]
    B --> C[設置躁動血性上下文]
    C --> D[CHOOSE_MOVE_NEARBY]
    D --> E[強制移動對手]
    E --> F[設置持續效果]
    F --> G[CHOOSE_MOVE]
    
    H[下回合開始] --> I{檢查持續效果}
    I -->|有躁動血性| J[造成3點傷害]
    J --> K[設置躁動血性上下文]
    K --> L[CHOOSE_MOVE_NEARBY]
    L --> M[可選移動對手]
    M --> N[CHOOSE_MOVE]
```

#### 2.5 注定審判反擊流程

```mermaid
graph TD
    A[承受傷害] --> B{檢查輝夜姬反擊條件}
    B -->|有可用攻擊牌| C[設置反擊上下文]
    B -->|無可用卡片| D[正常處理傷害]
    C --> E[DROP_H]
    E --> F{玩家選擇卡片}
    F -->|選擇卡片| G[計算反擊傷害]
    F -->|取消| D
    G --> H[造成反擊傷害]
    H --> I[抽1張牌]
    I --> D
```

### 3. 持續效果整合設計

#### 3.1 利用現有 persistent_effects.c

```c
// 擴展現有的 player_extensions 結構
typedef struct {
    // ... 現有欄位 ...
    
    // 輝夜姬持續效果
    struct {
        int8_t restless_bloodlust_turns;       // 躁動血性剩餘回合
        int8_t destined_judgment_active;       // 注定審判是否啟動
        int8_t spiritual_instinct_used;        // 本回合靈性本能使用狀態
        int8_t blazing_bamboo_turns;           // 炙熱竹刀剩餘回合
        int8_t defense_as_attack_used;         // 本回合防禦轉攻擊使用狀態
    } kaguya_effects;
} player_extensions;
```

#### 3.2 回合管理整合

```c
// 回合開始時檢查
void kaguya_turn_start_check(game* g, int player_id) {
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 檢查躁動血性持續效果
    if (ext->kaguya_effects.restless_bloodlust_turns > 0) {
        // 造成3點傷害並觸發移動選擇
        trigger_kaguya_restless_bloodlust_effect(g, player_id);
        ext->kaguya_effects.restless_bloodlust_turns--;
    }
    
    // 檢查注定審判持續效果
    if (ext->kaguya_effects.destined_judgment_active) {
        trigger_kaguya_destined_judgment_effect(g, player_id);
        ext->kaguya_effects.destined_judgment_active = 0;
    }
    
    // 重置回合使用標記
    ext->kaguya_effects.spiritual_instinct_used = 0;
    ext->kaguya_effects.defense_as_attack_used = 0;
}

// 回合結束時處理
void kaguya_turn_end_check(game* g, int player_id) {
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 減少炙熱竹刀持續時間
    if (ext->kaguya_effects.blazing_bamboo_turns > 0) {
        ext->kaguya_effects.blazing_bamboo_turns--;
    }
}
```

### 4. 具體狀態修改計劃

#### 4.1 KAGUYA_MOVE_TARGET 狀態擴展

```c
bool validate_kaguya_move_target(game* g, void* input_data) {
    // 原有驗證邏輯 + 新增靈性本能檢查
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_SPIRITUAL_INSTINCT) {
        // 檢查防禦條件和使用次數
        return validate_spiritual_instinct_conditions(g);
    }
    
    return validate_original_kaguya_move_target(g, input_data);
}

void process_kaguya_move_target_action(game* g, void* input_data) {
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_SPIRITUAL_INSTINCT) {
        // 設置下一步為移動對手選擇
        SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_RESTLESS_BLOODLUST);
        return;
    }
    
    // 原有邏輯
    process_original_kaguya_move_target(g, input_data);
}

enum state get_next_state_kaguya_move_target(game* g, void* input_data) {
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_SPIRITUAL_INSTINCT) {
        return CHOOSE_MOVE_NEARBY;  // 轉到移動對手狀態
    }
    
    return get_original_next_state_kaguya_move_target(g, input_data);
}
```

#### 4.2 DROP_H 狀態擴展為反擊模式

```c
bool validate_drop_h(game* g, void* input_data) {
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_COUNTER_ATTACK) {
        // 驗證是否為攻擊牌或通用牌
        return validate_kaguya_counter_attack_card(g, input_data);
    }
    
    return validate_original_drop_h(g, input_data);
}

void process_drop_h_action(game* g, void* input_data) {
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_COUNTER_ATTACK) {
        process_kaguya_counter_attack(g, input_data);
        SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_NORMAL);
        return;
    }
    
    process_original_drop_h(g, input_data);
}
```

### 5. 技能觸發整合

#### 5.1 技能卡片ID映射

```c
// 輝夜姬技能卡片ID定義（基於現有卡片資料）
#define KAGUYA_ENLIGHTENED_LIGHT    60   // 領悟的光芒
#define KAGUYA_ENLIGHTENED_GLORY    61   // 領悟的榮耀  
#define KAGUYA_ENLIGHTENED_AVATAR   62   // 領悟的化身
#define KAGUYA_CONFUSED_ECHO        63   // 困惑的回聲
#define KAGUYA_ANCIENT_ECHO         64   // 久遠的回響
#define KAGUYA_DIVINE_SUMMON        65   // 神性的召換
#define KAGUYA_FOCUSED_INTROSPECTION 66  // 專注的自省
#define KAGUYA_ENLIGHTENED_RESOLVE  67   // 頓悟的決心
#define KAGUYA_PAINFUL_PURIFICATION 68   // 痛徹的淨化
#define KAGUYA_BLAZING_BAMBOO_SWORD 69   // 炙熱的竹刀
#define KAGUYA_DESTINED_JUDGMENT    70   // 注定的審判
#define KAGUYA_RESTLESS_BLOODLUST   71   // 躁動的血性

// 蛻變技能ID
#define KAGUYA_PUNISHMENT_TIME      0    // 懲戒時刻
#define KAGUYA_MOONLIGHT_MEDITATION 1    // 月下沉思
#define KAGUYA_BLOOD_MOONLIGHT      2    // 血色月光
#define KAGUYA_SPIRITUAL_INSTINCT   3    // 靈性本能
```

#### 5.2 技能處理函數整合

```c
// 在現有的 USE_SKILL 狀態中整合輝夜姬邏輯
enum state get_next_state_use_skill(game* g, void* input_data) {
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index > 0 && *card_index <= current_player->hand.SIZE) {
        int card_id = current_player->hand.array[*card_index - 1];
        
        // 輝夜姬技能特殊處理
        if (current_player->character == 5) {  // Kaguya
            switch(card_id) {
                case KAGUYA_FOCUSED_INTROSPECTION:
                case KAGUYA_ENLIGHTENED_RESOLVE:
                case KAGUYA_PAINFUL_PURIFICATION:
                    SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_MOVE_SKILL);
                    return LOST_LIFE_FOR_REMOVECARD;
                    
                case KAGUYA_DESTINED_JUDGMENT:
                    return USEBASIC;  // 需要基本牌支援
                    
                default:
                    return USEBASIC;
            }
        }
    }
    
    return get_original_next_state_use_skill(g, input_data);
}

// 在 USE_METAMORPHOSIS 中處理蛻變技能
enum state get_next_state_use_metamorphosis(game* g, void* input_data) {
    int32_t* metamorphosis_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (current_player->character == 5) {  // Kaguya
        if (*metamorphosis_index == KAGUYA_SPIRITUAL_INSTINCT) {
            SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_SPIRITUAL_INSTINCT);
            return KAGUYA_MOVE_TARGET;
        }
    }
    
    return get_original_next_state_use_metamorphosis(g, input_data);
}
```

### 6. 實作步驟計劃

#### 階段一：基礎架構建立（1-2天）
1. **上下文系統實作**
   - 實作上下文宏定義和操作函數
   - 測試上下文設置和讀取功能

2. **持續效果擴展**
   - 擴展 `player_extensions` 結構
   - 實作回合檢查函數

#### 階段二：核心狀態修改（3-4天）
1. **CHOOSE_MOVE_NEARBY 雙重邏輯**
   - 修改驗證、處理、轉換函數
   - 實作對手移動邏輯

2. **KAGUYA_MOVE_TARGET 擴展**
   - 添加靈性本能檢查
   - 實作防禦條件驗證

3. **DROP_H 反擊模式**
   - 添加反擊卡片驗證
   - 實作反擊傷害計算

#### 階段三：技能整合（2-3天）
1. **技能觸發整合**
   - 修改 USE_SKILL 狀態轉換
   - 實作蛻變技能處理

2. **持續效果處理**
   - 實作回合開始/結束檢查
   - 整合傷害觸發機制

#### 階段四：測試和優化（2天）
1. **功能測試**
   - 單元測試各個狀態修改
   - 整合測試完整技能流程

2. **效能優化**
   - 上下文檢查效能優化
   - 記憶體使用優化

### 7. 風險控制

#### 7.1 相容性風險
- **風險**：修改現有狀態可能影響其他角色
- **控制**：使用上下文檢查確保邏輯分離
- **測試**：針對所有角色進行迴歸測試

#### 7.2 複雜度風險
- **風險**：上下文系統增加程式碼複雜度
- **控制**：清晰的命名和註解
- **文檔**：詳細的狀態轉換圖和說明

#### 7.3 效能風險
- **風險**：上下文檢查增加運算開銷
- **控制**：使用位運算和宏定義優化
- **監控**：效能基準測試

### 8. 驗證計劃

#### 8.1 技能驗證清單

**靈性本能**：
- [ ] 防禦條件檢查正確
- [ ] 每回合限一次限制
- [ ] 對手移動邏輯正確
- [ ] 8方向移動支援

**移動技能**：
- [ ] 生命選擇邏輯
- [ ] 卡片移除功能
- [ ] 持續效果設置
- [ ] 射程檢查機制

**躁動血性**：
- [ ] 強制移動實作
- [ ] 傷害計算正確
- [ ] 持續效果觸發
- [ ] 下回合效果

**注定審判**：
- [ ] 傷害觸發檢查
- [ ] 反擊卡片選擇
- [ ] 傷害計算正確
- [ ] 抽牌機制

#### 8.2 整合驗證

- [ ] 與其他角色狀態不衝突
- [ ] 狀態轉換流暢
- [ ] 記憶體管理正確
- [ ] 錯誤處理完善

## 結論

這個重新設計的方案在不修改 [`architecture.h`](API/architecture.h) 的限制下：

1. **巧妙重用現有狀態**：通過上下文系統實現一個狀態多種用途
2. **解決 CHOOSE_MOVE_NEARBY 衝突**：使用上下文區分移動自己vs移動對手
3. **完整支援輝夜姬技能**：所有主動、蛻變、被動技能都有對應處理
4. **保持系統穩定性**：最小化對現有程式碼的影響
5. **提供清晰實作路徑**：分階段的實作計劃和驗證清單

雖然受限於現有架構，但這個方案能夠完整實現輝夜姬的所有技能需求，同時保持程式碼的可維護性和擴展性。