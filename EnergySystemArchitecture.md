# 🔋 Twisted Fables 能量系統架構設計

## 📋 項目概述

本文檔詳細說明了 Twisted Fables 遊戲中能量系統的完整架構設計，包含需求分析、技術實作方案和與現有系統的整合策略。

## 🎯 現有架構分析

### 核心發現
- **遊戲引擎**: [`src/core/game_engine.h`](src/core/game_engine.h) 和 [`src/core/game_engine.c`](src/core/game_engine.c) 提供核心遊戲邏輯
- **玩家結構**: [`API/architecture.h`](API/architecture.h) 中定義的 `player` 結構已包含 `uint8_t energy` 字段
- **狀態機系統**: 支援 `USE_ATK`、`USE_DEF`、`USE_MOV` 等遊戲狀態
- **卡牌系統**: [`assets/cardData.json`](assets/cardData.json) 包含能量相關的卡牌效果定義
- **約束條件**: 不可修改 [`API/architecture.h`](API/architecture.h) 文件

### 現有能量相關機制
1. 基本能量字段: `player.energy` (uint8_t)
2. 卡牌能量消耗: `energy_cost` 字段在卡牌數據中
3. 特殊能量狀態: `SPEND_ENERGY` 已定義在狀態機中

## 🔧 能量系統需求規格

### 基礎需求
- **能量上限**: 每個角色25點能量 (使用 `#define` 定義)
- **初始能量**: 遊戲開始時為0點
- **回合重置**: 每回合結束時重置為0點
- **能量獲得**: 使用基本牌獲得對應數值的能量
- **能量消耗**: 使用技能牌時消耗相應能量

### 進階功能需求
1. **火柴女孩特殊機制**
   - 火柴牌使用時給予1點能量
   - 從對手棄牌堆回收火柴獲得能量
   - 能量增強攻擊 (每3點能量增加1點傷害)

2. **命運TOKEN機制** (Scheherazade)
   - 購買卡牌時額外能量消耗
   - TOKEN位置影響能量計算

3. **其他角色能量效果**
   - 觸手相關的能量獲得
   - 蛻變牌的能量限制效果

## 🏗️ 系統架構設計

### 核心模組結構

```mermaid
graph TB
    subgraph "能量系統核心"
        A[Energy Manager] --> B[能量獲取]
        A --> C[能量消耗]
        A --> D[能量驗證]
        A --> E[特殊效果處理]
    end
    
    subgraph "現有系統整合"
        F[Game Engine] --> A
        G[State Machine] --> A
        H[Card Effects] --> A
        I[Character System] --> A
    end
    
    subgraph "外部數據"
        J[cardData.json] --> A
        K[Player Structure] --> A
    end
```

### 文件組織結構

#### 新增檔案
```
src/core/
├── energy_system.h          # 能量系統頭文件
├── energy_system.c          # 能量系統核心實作
├── energy_effects.h         # 特殊能量效果頭文件
└── energy_effects.c         # 特殊能量效果實作
```

#### 修改檔案
```
src/core/
├── game_engine.h            # 添加能量系統函數聲明
├── game_engine.c            # 整合能量系統調用
└── card_effects.c           # 添加能量相關卡牌效果
```

## 📊 數據結構設計

### 核心常數定義
```c
// src/core/energy_system.h
#define MAX_ENERGY_LIMIT 25
#define INITIAL_ENERGY 0
#define ENERGY_RESET_VALUE 0
#define MATCH_ENERGY_GAIN 1
#define ENERGY_ATTACK_THRESHOLD 3  // 每3點能量增加1攻擊
```

### 能量事件結構
```c
typedef enum {
    ENERGY_SOURCE_ATTACK_CARD,     // 攻擊牌獲得能量
    ENERGY_SOURCE_DEFENSE_CARD,    // 防禦牌獲得能量
    ENERGY_SOURCE_MOVE_CARD,       // 移動牌獲得能量
    ENERGY_SOURCE_MATCH_CARD,      // 火柴牌獲得能量
    ENERGY_SOURCE_SPECIAL_EFFECT,  // 特殊效果獲得能量
    ENERGY_SOURCE_MATCH_RECYCLE,   // 回收火柴獲得能量
    ENERGY_SOURCE_TENTACLE_BONUS   // 觸手位置獎勵能量
} energy_source_type;

typedef struct {
    energy_source_type source;
    uint8_t amount;
    int32_t related_card_id;
    uint8_t player_id;
    bool apply_modifiers;
} energy_gain_event;

typedef struct {
    bool is_valid;
    uint8_t required_energy;
    uint8_t available_energy;
    uint8_t additional_cost;      // 命運TOKEN額外消耗
    const char* error_reason;
} energy_validation_result;
```

### 特殊效果追蹤結構
```c
// 存儲在 energy_system.c 中的靜態結構
typedef struct {
    uint8_t energy_spent_for_attack;    // 用於攻擊增強的能量
    uint8_t matches_recycled_this_turn; // 本回合回收的火柴數
    bool infinite_energy_active;        // 無限能量狀態
    uint8_t turn_energy_bonus;          // 回合能量獎勵
} player_energy_state;

static player_energy_state energy_states[4]; // 支援最多4個玩家
```

## 🔌 API 介面設計

### 核心能量管理
```c
// ========== 基礎能量操作 ==========
bool energy_gain(game* g, uint8_t player_id, uint8_t amount, energy_source_type source);
bool energy_spend(game* g, uint8_t player_id, uint8_t amount, const char* reason);
uint8_t energy_get_current(game* g, uint8_t player_id);
bool energy_has_sufficient(game* g, uint8_t player_id, uint8_t required);

// ========== 能量驗證系統 ==========
energy_validation_result energy_validate_cost(game* g, uint8_t player_id, uint8_t base_cost, int32_t card_id);
uint8_t energy_calculate_card_cost(game* g, uint8_t player_id, int32_t card_id);
uint8_t energy_calculate_destiny_token_cost(game* g, uint8_t player_id, int32_t card_id);

// ========== 回合管理 ==========
void energy_turn_start(game* g, uint8_t player_id);
void energy_turn_end(game* g, uint8_t player_id);
void energy_reset_player(game* g, uint8_t player_id);

// ========== 特殊效果處理 ==========
void energy_handle_basic_card_use(game* g, uint8_t player_id, int32_t card_id, uint8_t card_value);
void energy_handle_match_card_use(game* g, uint8_t player_id);
uint8_t energy_handle_match_recycle(game* g, uint8_t player_id, uint8_t matches_recycled);
uint8_t energy_calculate_attack_enhancement(game* g, uint8_t player_id);
bool energy_spend_for_attack_enhancement(game* g, uint8_t player_id, uint8_t enhancement_energy);

// ========== 角色特殊能力 ==========
void energy_handle_tentacle_bonus(game* g, uint8_t player_id, bool on_tentacle);
void energy_handle_character_specific_effects(game* g, uint8_t player_id, uint8_t character_id);
```

### 內部輔助函數
```c
// ========== 內部實作函數 ==========
static uint8_t clamp_energy_to_limit(uint8_t energy);
static bool is_valid_player_id(uint8_t player_id);
static void log_energy_event(game* g, uint8_t player_id, const char* event, uint8_t amount);
static uint8_t get_character_energy_modifier(uint8_t character_id, energy_source_type source);
```

## 🔄 系統整合策略

### 遊戲引擎整合

#### 1. 遊戲初始化
```c
// 在 setup_game() 中添加
void setup_game(uint8_t player0_character, uint8_t player1_character) {
    // ... 現有初始化代碼 ...
    
    // 初始化能量系統
    energy_reset_player(&current_game_state, 0);
    energy_reset_player(&current_game_state, 1);
    
    log_engine("Energy system initialized for both players");
}
```

#### 2. 回合管理整合
```c
// 在 process_turn_start_phase() 中添加
void process_turn_start_phase(game* g) {
    energy_turn_start(g, g->now_turn_player_id);
    // ... 現有回合開始邏輯 ...
}

// 在 process_end_phase() 中添加
void process_end_phase(game* g) {
    // ... 現有回合結束邏輯 ...
    energy_turn_end(g, g->now_turn_player_id);
}
```

### 狀態機整合

#### 基本牌使用狀態
```c
// 修改 USE_ATK、USE_DEF、USE_MOV 狀態處理
void handle_use_attack_state(game* g, int32_t card_index) {
    if (card_index > 0) {
        int32_t card_id = /* 獲取卡牌ID */;
        uint8_t attack_value = get_card_attack_value(card_id);
        
        // 處理攻擊邏輯 ...
        
        // 獲得能量
        energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, attack_value);
    }
}
```

#### 能量消耗狀態
```c
// 處理 SPEND_ENERGY 狀態
void handle_spend_energy_state(game* g, int32_t energy_amount) {
    if (energy_amount > 0) {
        energy_validation_result result = energy_validate_cost(g, g->now_turn_player_id, energy_amount, -1);
        if (result.is_valid) {
            energy_spend(g, g->now_turn_player_id, energy_amount, "Player choice");
        }
    }
}
```

### 卡牌效果整合

#### 火柴女孩特殊效果
```c
// 在 card_effects.c 中添加
void handle_match_card_effect(game* g, uint8_t player_id) {
    // 火柴牌基本效果
    energy_handle_match_card_use(g, player_id);
    log_engine("Match card used by player %d, gained 1 energy", player_id);
}

void handle_soul_weightless_effect(game* g, uint8_t player_id, uint8_t matches_recycled) {
    // 失重的靈魂效果：每回收一張火柴獲得能量
    uint8_t energy_gained = energy_handle_match_recycle(g, player_id, matches_recycled);
    log_engine("Player %d recycled %d matches, gained %d energy", player_id, matches_recycled, energy_gained);
}
```

#### 能量增強攻擊
```c
void handle_energy_enhanced_attack(game* g, uint8_t player_id, uint8_t base_damage) {
    uint8_t enhancement = energy_calculate_attack_enhancement(g, player_id);
    if (enhancement > 0) {
        // 詢問玩家是否使用能量增強
        // 這會觸發 SPEND_ENERGY 狀態
        uint8_t total_damage = base_damage + enhancement;
        log_engine("Attack enhanced from %d to %d using energy", base_damage, total_damage);
    }
}
```

## 📋 實作階段規劃

### 階段一：核心能量系統 (優先級: 高)
**時程**: 2-3 天
**內容**:
- 創建 `src/core/energy_system.h` 和 `src/core/energy_system.c`
- 實作基礎能量操作函數
- 整合到遊戲引擎的回合管理
- 實作基本牌使用的能量獲得機制

**交付成果**:
- 基礎能量獲得和消耗功能
- 能量上限和重置機制
- 簡單的能量驗證系統

### 階段二：狀態機整合 (優先級: 高)
**時程**: 2 天
**內容**:
- 修改 `USE_ATK`、`USE_DEF`、`USE_MOV` 狀態處理
- 實作 `SPEND_ENERGY` 狀態的完整處理
- 添加能量不足的錯誤處理

**交付成果**:
- 完整的狀態機能量整合
- 能量消耗驗證機制
- 錯誤處理和用戶反饋

### 階段三：火柴女孩特殊機制 (優先級: 中)
**時程**: 3 天
**內容**:
- 實作火柴牌的特殊能量效果
- 實作能量增強攻擊系統
- 實作火柴回收的能量獲得機制

**交付成果**:
- 火柴女孩完整的能量相關能力
- 能量增強攻擊的用戶界面
- 火柴回收機制

### 階段四：其他角色和特殊效果 (優先級: 中)
**時程**: 3-4 天
**內容**:
- 實作 Scheherazade 的命運TOKEN額外能量消耗
- 實作觸手相關的能量獎勵機制
- 實作其他角色的能量相關能力

**交付成果**:
- 所有角色的能量特殊能力
- 命運TOKEN的能量影響
- 觸手系統的能量整合

### 階段五：優化和測試 (優先級: 低)
**時程**: 2 天
**內容**:
- 性能優化和記憶體使用優化
- 添加詳細的日誌和調試功能
- 全面的單元測試和整合測試

**交付成果**:
- 優化後的能量系統
- 完整的測試覆蓋
- 詳細的文檔和日誌

## 🧪 測試策略

### 單元測試
```c
// 測試基礎能量操作
void test_energy_gain_basic();
void test_energy_spend_validation();
void test_energy_limit_enforcement();
void test_energy_reset_mechanism();

// 測試特殊效果
void test_match_card_energy_gain();
void test_energy_enhanced_attack();
void test_destiny_token_cost_calculation();
```

### 整合測試
```c
// 測試完整遊戲流程
void test_full_turn_energy_cycle();
void test_multiple_player_energy_states();
void test_character_specific_energy_abilities();
```

### 邊界條件測試
- 能量溢出處理 (超過25點)
- 能量不足時的操作限制
- 無效玩家ID的錯誤處理
- 極端情況下的記憶體使用

## 🔧 C語言最佳實踐

### 記憶體管理
- 使用靜態分配避免動態記憶體問題
- 固定大小的數據結構提高性能
- 明確的初始化和清理流程

### 錯誤處理
```c
// 統一的錯誤處理模式
typedef enum {
    ENERGY_SUCCESS = 0,
    ENERGY_ERROR_INVALID_PLAYER,
    ENERGY_ERROR_INSUFFICIENT_ENERGY,
    ENERGY_ERROR_EXCEED_LIMIT,
    ENERGY_ERROR_INVALID_AMOUNT
} energy_result_code;
```

### 性能考量
- 內聯函數處理頻繁調用
- 最小化函數調用開銷
- 有效的數據結構設計

### 可維護性
- 清晰的命名規範 (`energy_` 前綴)
- 完整的函數註釋和文檔
- 模組化設計便於擴展

## 📈 性能分析

### 預期性能指標
- **能量操作延遲**: < 1ms
- **記憶體使用**: < 1KB 額外空間
- **CPU 開銷**: < 5% 遊戲總開銷

### 優化策略
- 緩存頻繁計算的結果
- 使用位操作進行快速數值檢查
- 減少不必要的函數調用

## 🔮 未來擴展考量

### 可能的擴展方向
1. **能量類型系統**: 如攻擊能量、防禦能量等
2. **能量持續效果**: 跨回合的能量狀態
3. **能量相關遺物**: 影響能量機制的特殊道具
4. **多人模式支援**: 2v2模式下的能量互動

### 架構彈性設計
- 擴展性強的枚舉定義
- 模組化的效果處理系統
- 可配置的能量參數

## 📋 總結

本能量系統設計在不修改現有 `API/architecture.h` 的約束下，提供了完整的能量管理功能。設計重點包括：

1. **兼容性**: 完全兼容現有代碼結構
2. **功能完整性**: 支援所有已知的能量相關卡牌效果
3. **可維護性**: 清晰的模組化設計
4. **性能優化**: 高效的數據結構和算法
5. **擴展性**: 為未來功能預留接口

這個設計為 Twisted Fables 的能量系統提供了堅實的技術基礎，可以支援當前所有的遊戲需求，同時為未來的功能擴展保留了足夠的彈性。