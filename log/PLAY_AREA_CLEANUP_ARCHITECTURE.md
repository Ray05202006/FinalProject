# 場區清理函式架構設計

## 📋 設計概述

基於現有技術現實，設計一個全面的場區清理函式架構，處理持續效果機制、白雪公主中毒系統、記憶體安全與優化演算法。

## 🔥 核心問題診斷

### 原始需求的架構思維錯誤

1. **暴力清理（`SIZE = 0`）不是問題**，而是現有系統的設計選擇
2. **持續效果不應該依賴場區卡牌保留**，而應該用狀態管理
3. **至純之毒觸發與場區清理無關**，是棄牌堆事件驅動

### 現況分析

- **資料結構：** [`vector usecards`](API/vector.h:11-14) 使用1-based索引，靜態陣列儲存卡牌ID
- **目前清理方式：** 暴力 `SIZE = 0` 在 [`process_cleanup_phase()`](src/core/game_engine.c:348) 和 [`process_end_phase()`](src/core/game_engine.c:386)
- **白雪公主中毒系統：** 已實作 [`snowWhite_pure_poison_metamorphosis()`](src/character/snowWhite_functions.c:462-478)

## 📊 持續效果卡牌分析

### 需要保留的持續效果卡牌

基於 cardData.json 分析，以下卡牌具有跨回合持續效果：

#### 小紅帽防禦技能
- **ID 14** 「能量護盾」：持續到下個回合開始階段，防禦不為0時造成2點傷害
- **ID 15** 「電流護罩」：持續到下個回合開始階段，防禦不為0時造成4點傷害  
- **ID 16** 「終極護罩」：持續到下個回合開始階段，防禦不為0時造成6點傷害

#### 睡美人特殊
- **ID 45** 「白日夢魘」：持續到下個回合開始，承受傷害時抽牌

#### 輝夜姬移動技能
- **ID 78** 「頓悟的決心」：持續到下個回合開始階段，射程檢查造成傷害
- **ID 79** 「痛徹的淨化」：持續到下個回合開始階段，射程檢查造成傷害

#### 輝夜姬特殊
- **ID 80** 「炙熱的竹刀」：持續到下個回合開始，免疫傷害和生命流失
- **ID 81** 「注定的審判」：持續到下個回合開始階段，防禦值比較造成生命流失
- **ID 82** 「躁動的血性」：持續到下個回合開始階段，可移動對手並造成傷害

#### 山魯佐德防禦技能
- **ID 122-124** 「浸沒/沈迷/消融之網」：持續效果，影響對手購買牌庫的能量消耗

## 🏗️ 資料結構擴展

### 持續效果管理結構

```c
// 持續效果類型枚舉
typedef enum {
    EFFECT_DEFENSE_COUNTER,    // 防禦反擊效果
    EFFECT_DAMAGE_DRAW,        // 受傷抽牌效果
    EFFECT_RANGE_CHECK,        // 射程檢查效果
    EFFECT_IMMUNITY,           // 免疫效果
    EFFECT_DEFENSE_COMPARE,    // 防禦比較效果
    EFFECT_POSITION_CONTROL,   // 位置控制效果
    EFFECT_ENERGY_TAX         // 能量稅收效果
} effect_type_t;

// 持續效果狀態結構
typedef struct {
    int card_id;              // 產生持續效果的卡牌ID
    effect_type_t effect_type; // 效果類型
    int turns_remaining;      // 剩餘回合數（0表示本回合結束清除）
    int value;               // 效果數值
    int range;               // 射程（如適用）
    bool active;             // 是否啟用
    char description[64];     // 效果描述（用於除錯）
} persistent_effect;

// 持續效果管理器
typedef struct {
    persistent_effect effects[32];  // 最多32個持續效果
    int effect_count;              // 當前效果數量
} persistent_effects_manager;
```

### Player結構擴展

```c
// 在現有 player 結構中新增
typedef struct {
    // ... 現有欄位（hand, deck, graveyard, usecards等）
    persistent_effects_manager persistent_effects;  // 持續效果管理器
    bool pure_poison_active;                       // 至純之毒是否啟用
    int pure_poison_stacks;                        // 至純之毒堆疊數
} player;
```

## 🔧 核心函式架構

### 主要清理函式

```c
/**
 * 場區清理主函式
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param phase 清理階段（CLEANUP_PHASE, END_PHASE）
 */
void cleanup_play_area(game* g, int player_id, cleanup_phase_t phase) {
    player* p = &g->players[player_id];
    player* opponent = &g->players[1 - player_id];
    
    log_engine("開始場區清理 - 玩家%d，階段%d，場區大小%d", 
               player_id, phase, p->usecards.SIZE);
    
    // 1. 掃描場區卡牌，分析持續效果
    persistent_effect new_effects[32];
    int new_effect_count = 0;
    int removed_poison_cards = 0;
    
    scan_play_area_for_effects(p, new_effects, &new_effect_count, &removed_poison_cards);
    
    // 2. 執行暴力清理（保持現有高效方式）
    safe_vector_clear(&p->usecards, "場區清理");
    
    // 3. 註冊持續效果到狀態管理器
    register_persistent_effects(p, new_effects, new_effect_count);
    
    // 4. 觸發至純之毒效果（如果有中毒牌被清理且對手有至純之毒）
    if (removed_poison_cards > 0) {
        trigger_pure_poison_for_removed_cards(opponent, p, removed_poison_cards);
    }
    
    // 5. 記錄詳細清理日誌
    log_cleanup_details(player_id, new_effect_count, removed_poison_cards);
}
```

### 持續效果掃描函式

```c
/**
 * 掃描場區卡牌並識別持續效果
 * @param p 玩家指標
 * @param effects 輸出的持續效果陣列
 * @param effect_count 輸出的效果數量
 * @param poison_count 輸出的中毒牌數量
 */
void scan_play_area_for_effects(player* p, persistent_effect* effects, 
                               int* effect_count, int* poison_count) {
    *effect_count = 0;
    *poison_count = 0;
    
    for (int i = 1; i <= p->usecards.SIZE; i++) {  // 1-based索引
        int card_id = p->usecards.array[i];
        
        // 檢查持續效果卡牌
        if (is_persistent_effect_card(card_id)) {
            effects[*effect_count] = create_persistent_effect(card_id);
            (*effect_count)++;
            log_debug("發現持續效果卡牌：ID %d", card_id);
        }
        
        // 檢查中毒牌（ID 131-133）
        if (card_id >= 131 && card_id <= 133) {
            (*poison_count)++;
            log_debug("發現中毒牌：ID %d", card_id);
        }
    }
}

/**
 * 檢查卡牌是否具有持續效果
 * @param card_id 卡牌ID
 * @return 是否為持續效果卡牌
 */
bool is_persistent_effect_card(int card_id) {
    // 基於實際 cardData.json 的持續效果卡牌列表
    static const int persistent_cards[] = {
        14, 15, 16,  // 小紅帽防禦技能
        45,          // 睡美人特殊
        78, 79,      // 輝夜姬移動技能  
        80, 81, 82,  // 輝夜姬特殊
        122, 123, 124 // 山魯佐德防禦技能
    };
    static const int count = sizeof(persistent_cards) / sizeof(int);
    
    for (int i = 0; i < count; i++) {
        if (card_id == persistent_cards[i]) {
            return true;
        }
    }
    return false;
}

/**
 * 創建持續效果物件
 * @param card_id 卡牌ID
 * @return 持續效果物件
 */
persistent_effect create_persistent_effect(int card_id) {
    persistent_effect effect = {0};
    effect.card_id = card_id;
    effect.active = true;
    effect.turns_remaining = 1; // 大部分效果持續到下個回合開始
    
    switch (card_id) {
        case 14: // 能量護盾
            effect.effect_type = EFFECT_DEFENSE_COUNTER;
            effect.value = 2;
            effect.range = 1;
            strcpy(effect.description, "能量護盾反擊");
            break;
            
        case 15: // 電流護罩
            effect.effect_type = EFFECT_DEFENSE_COUNTER;
            effect.value = 4;
            effect.range = 2;
            strcpy(effect.description, "電流護罩反擊");
            break;
            
        case 16: // 終極護罩
            effect.effect_type = EFFECT_DEFENSE_COUNTER;
            effect.value = 6;
            effect.range = 3;
            strcpy(effect.description, "終極護罩反擊");
            break;
            
        case 45: // 白日夢魘
            effect.effect_type = EFFECT_DAMAGE_DRAW;
            effect.value = 6; // 最多6張
            strcpy(effect.description, "白日夢魘受傷抽牌");
            break;
            
        case 78: // 頓悟的決心
            effect.effect_type = EFFECT_RANGE_CHECK;
            effect.value = 4; // 造成4點傷害
            effect.range = 4; // 射程4檢查
            strcpy(effect.description, "頓悟的決心射程檢查");
            break;
            
        case 79: // 痛徹的淨化
            effect.effect_type = EFFECT_RANGE_CHECK;
            effect.value = 6; // 造成6點傷害
            effect.range = 4; // 射程4檢查
            strcpy(effect.description, "痛徹的淨化射程檢查");
            break;
            
        case 80: // 炙熱的竹刀
            effect.effect_type = EFFECT_IMMUNITY;
            effect.value = 1; // 免疫標記
            strcpy(effect.description, "炙熱的竹刀免疫");
            break;
            
        case 81: // 注定的審判
            effect.effect_type = EFFECT_DEFENSE_COMPARE;
            effect.value = 6; // 基礎防禦值
            strcpy(effect.description, "注定的審判防禦比較");
            break;
            
        case 82: // 躁動的血性
            effect.effect_type = EFFECT_POSITION_CONTROL;
            effect.value = 3; // 造成3點傷害
            strcpy(effect.description, "躁動的血性位置控制");
            break;
            
        case 122: case 123: case 124: // 各種之網
            effect.effect_type = EFFECT_ENERGY_TAX;
            effect.value = card_id - 121; // 1-3枚TOKEN
            strcpy(effect.description, "命運之網能量稅收");
            break;
            
        default:
            log_error("未知的持續效果卡牌ID: %d", card_id);
            effect.active = false;
            break;
    }
    
    return effect;
}
```

### 持續效果管理函式

```c
/**
 * 註冊持續效果到狀態管理器
 * @param p 玩家指標
 * @param effects 持續效果陣列
 * @param count 效果數量
 */
void register_persistent_effects(player* p, persistent_effect* effects, int count) {
    for (int i = 0; i < count && p->persistent_effects.effect_count < 32; i++) {
        p->persistent_effects.effects[p->persistent_effects.effect_count] = effects[i];
        p->persistent_effects.effect_count++;
        
        log_engine("註冊持續效果：%s (剩餘%d回合)", 
                   effects[i].description, effects[i].turns_remaining);
    }
}

/**
 * 處理回合開始時的持續效果觸發
 * @param g 遊戲狀態
 * @param player_id 玩家ID
 */
void process_turn_start_persistent_effects(game* g, int player_id) {
    player* p = &g->players[player_id];
    player* opponent = &g->players[1 - player_id];
    
    for (int i = 0; i < p->persistent_effects.effect_count; i++) {
        persistent_effect* effect = &p->persistent_effects.effects[i];
        
        if (!effect->active) continue;
        
        switch (effect->effect_type) {
            case EFFECT_DEFENSE_COUNTER:
                if (p->defense > 0) {
                    // 檢查射程並造成傷害
                    int distance = abs(p->locate[0] - opponent->locate[0]);
                    if (distance <= effect->range) {
                        opponent->life -= effect->value;
                        if (opponent->life < 0) opponent->life = 0;
                        log_engine("%s觸發：對手失去%d點生命", 
                                   effect->description, effect->value);
                    }
                }
                break;
                
            case EFFECT_RANGE_CHECK:
                {
                    int distance = abs(p->locate[0] - opponent->locate[0]);
                    int o_value = calculate_o_value(effect->card_id);
                    if (distance > (effect->range - o_value)) {
                        opponent->life -= effect->value;
                        if (opponent->life < 0) opponent->life = 0;
                        log_engine("%s觸發：對手超出射程，失去%d點生命", 
                                   effect->description, effect->value);
                    }
                }
                break;
                
            case EFFECT_DEFENSE_COMPARE:
                if (opponent->defense < p->defense) {
                    int damage = p->defense - opponent->defense;
                    opponent->life -= damage;
                    if (opponent->life < 0) opponent->life = 0;
                    log_engine("%s觸發：防禦差值%d，對手失去生命", 
                               effect->description, damage);
                }
                break;
                
            case EFFECT_POSITION_CONTROL:
                // 可選擇性觸發，需要UI支援
                log_engine("%s可觸發：可移動對手並造成%d點傷害", 
                           effect->description, effect->value);
                break;
                
            // 其他效果類型...
        }
        
        // 減少剩餘回合數
        effect->turns_remaining--;
        if (effect->turns_remaining <= 0) {
            effect->active = false;
            log_engine("持續效果結束：%s", effect->description);
        }
    }
    
    // 清理已結束的效果
    cleanup_expired_effects(p);
}

/**
 * 清理已過期的持續效果
 * @param p 玩家指標
 */
void cleanup_expired_effects(player* p) {
    int write_index = 0;
    
    for (int read_index = 0; read_index < p->persistent_effects.effect_count; read_index++) {
        if (p->persistent_effects.effects[read_index].active) {
            if (write_index != read_index) {
                p->persistent_effects.effects[write_index] = 
                    p->persistent_effects.effects[read_index];
            }
            write_index++;
        }
    }
    
    p->persistent_effects.effect_count = write_index;
}
```

## 🐍 白雪公主至純之毒整合

### 至純之毒觸發機制

```c
/**
 * 處理場區清理時的中毒牌移除觸發至純之毒
 * @param snow_white 白雪公主玩家
 * @param target 目標玩家
 * @param poison_count 被移除的中毒牌數量
 */
void trigger_pure_poison_for_removed_cards(player* snow_white, player* target, int poison_count) {
    if (!snow_white->pure_poison_active || poison_count <= 0) return;
    
    int total_damage = poison_count * snow_white->pure_poison_stacks;
    target->life -= total_damage;
    if (target->life < 0) target->life = 0;
    
    log_engine("至純之毒觸發（場區清理）：%d張中毒牌 × %d層 = %d點失血", 
               poison_count, snow_white->pure_poison_stacks, total_damage);
}

/**
 * 通用的棄牌堆新增監聽器（用於即時至純之毒觸發）
 * 替換所有直接 pushbackVector(&player->graveyard, card_id) 的呼叫
 * @param owner 棄牌堆擁有者
 * @param snow_white 白雪公主玩家（可能觸發至純之毒）
 * @param card_id 要新增的卡牌ID
 */
void add_to_graveyard_with_poison_check(player* owner, player* snow_white, int card_id) {
    // 先新增到棄牌堆
    pushbackVector(&owner->graveyard, card_id);
    
    // 檢查是否為中毒牌並觸發至純之毒
    if (card_id >= 131 && card_id <= 133 && snow_white && snow_white->pure_poison_active) {
        int damage = snow_white->pure_poison_stacks;
        owner->life -= damage;
        if (owner->life < 0) owner->life = 0;
        
        log_engine("至純之毒觸發（即時）：中毒牌%d進入棄牌堆，造成%d點失血", 
                   card_id, damage);
    }
}

/**
 * 初始化白雪公主至純之毒狀態
 * @param p 白雪公主玩家
 * @param stacks 至純之毒堆疊數
 */
void activate_pure_poison(player* p, int stacks) {
    p->pure_poison_active = true;
    p->pure_poison_stacks = stacks;
    log_engine("白雪公主啟用至純之毒：%d層堆疊", stacks);
}
```

## 🛡️ 記憶體安全與除錯

### 安全的向量操作

```c
/**
 * 安全的向量清理函式
 * @param vec 向量指標
 * @param context 操作上下文（用於除錯）
 */
void safe_vector_clear(vector* vec, const char* context) {
    if (!vec) {
        log_error("空向量指標在 %s", context);
        return;
    }
    
    if (vec->SIZE > 256 || vec->SIZE < 0) {
        log_error("異常SIZE值 %d 在 %s，強制重設為0", vec->SIZE, context);
        vec->SIZE = 0;
        return;
    }
    
    log_debug("清理向量 %s：從 %d 張卡牌到 0", context, vec->SIZE);
    vec->SIZE = 0;
}

/**
 * 邊界檢查的向量存取
 * @param vec 向量指標
 * @param index 索引（1-based）
 * @param context 操作上下文
 * @return 卡牌ID，失敗返回-1
 */
int safe_vector_get(vector* vec, int index, const char* context) {
    if (!vec) {
        log_error("空向量指標在 %s", context);
        return -1;
    }
    
    if (index < 1 || index > vec->SIZE) {
        log_error("索引越界 %d (SIZE=%d) 在 %s", index, vec->SIZE, context);
        return -1;
    }
    
    return vec->array[index];
}
```

### 詳細除錯日誌

```c
/**
 * 記錄詳細的清理日誌
 * @param player_id 玩家ID
 * @param persistent_count 註冊的持續效果數量
 * @param poison_count 移除的中毒牌數量
 */
void log_cleanup_details(int player_id, int persistent_count, int poison_count) {
    log_engine("=== 玩家 %d 場區清理完成 ===", player_id);
    log_engine("  - 註冊持續效果：%d 個", persistent_count);
    log_engine("  - 移除中毒牌：%d 張", poison_count);
    log_engine("  - 場區大小：0 (已清空)");
    log_engine("  - 清理方式：暴力清理 (SIZE = 0)");
    log_engine("================================");
}

/**
 * 記錄持續效果狀態
 * @param p 玩家指標
 * @param player_id 玩家ID
 */
void log_persistent_effects_state(player* p, int player_id) {
    log_debug("玩家 %d 持續效果狀態：", player_id);
    
    if (p->persistent_effects.effect_count == 0) {
        log_debug("  - 無持續效果");
        return;
    }
    
    for (int i = 0; i < p->persistent_effects.effect_count; i++) {
        persistent_effect* effect = &p->persistent_effects.effects[i];
        if (effect->active) {
            log_debug("  - [%d] %s (剩餘%d回合，數值%d)", 
                      effect->card_id, effect->description, 
                      effect->turns_remaining, effect->value);
        }
    }
}
```

## 🔧 與現有系統整合

### 替換現有清理邏輯

#### 1. 更新 [`process_cleanup_phase()`](src/core/game_engine.c:341-359)

```c
void process_cleanup_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing cleanup phase for player %d", g->now_turn_player_id);
    
    // 使用新的清理函式替換暴力清理
    cleanup_play_area(g, g->now_turn_player_id, CLEANUP_PHASE);
    
    // 重設防禦值
    current_player->defense = 0;
    
    // 清理臨時被動效果（保持現有邏輯）
    if (current_player->character == 0) { // Little Red Hood
        redHood_reset_turn_passive_effects(g->now_turn_player_id);
    }
}
```

#### 2. 更新 [`process_end_phase()`](src/core/game_engine.c:370-400)

```c
void process_end_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing end phase for player %d", g->now_turn_player_id);
    
    // 處理能量系統回合結束
    energy_turn_end(g, g->now_turn_player_id);
    
    // 棄掉所有手牌（使用安全的棄牌堆新增）
    player* opponent = &g->players[1 - g->now_turn_player_id];
    for (int i = 1; i <= current_player->hand.SIZE; i++) {
        int card_id = current_player->hand.array[i];
        add_to_graveyard_with_poison_check(current_player, opponent, card_id);
    }
    current_player->hand.SIZE = 0;
    
    // 使用新的清理函式
    cleanup_play_area(g, g->now_turn_player_id, END_PHASE);
    
    // 檢查愛麗絲被動效果（保持現有邏輯）
    alice_check_and_execute_passives(g, g->now_turn_player_id);
    
    // 抽6張牌
    for (int i = 0; i < 6 && current_player->deck.SIZE > 0; i++) {
        int32_t card = current_player->deck.array[current_player->deck.SIZE];
        current_player->deck.SIZE--;
        pushbackVector(&current_player->hand, card);
    }
}
```

#### 3. 新增回合開始處理

```c
void process_turn_start_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing turn start for player %d", g->now_turn_player_id);
    
    // 處理持續效果觸發
    process_turn_start_persistent_effects(g, g->now_turn_player_id);
    
    // 其他回合開始邏輯...
}
```

### 新增標頭檔

#### `src/core/persistent_effects.h`

```c
#ifndef PERSISTENT_EFFECTS_H
#define PERSISTENT_EFFECTS_H

#include "../../API/architecture.h"

// 清理階段類型
typedef enum {
    CLEANUP_PHASE,  // 清理階段
    END_PHASE      // 結束階段
} cleanup_phase_t;

// 持續效果類型
typedef enum {
    EFFECT_DEFENSE_COUNTER,
    EFFECT_DAMAGE_DRAW,
    EFFECT_RANGE_CHECK,
    EFFECT_IMMUNITY,
    EFFECT_DEFENSE_COMPARE,
    EFFECT_POSITION_CONTROL,
    EFFECT_ENERGY_TAX
} effect_type_t;

// 持續效果結構
typedef struct {
    int card_id;
    effect_type_t effect_type;
    int turns_remaining;
    int value;
    int range;
    bool active;
    char description[64];
} persistent_effect;

// 持續效果管理器
typedef struct {
    persistent_effect effects[32];
    int effect_count;
} persistent_effects_manager;

// 核心函式聲明
void cleanup_play_area(game* g, int player_id, cleanup_phase_t phase);
void scan_play_area_for_effects(player* p, persistent_effect* effects, int* effect_count, int* poison_count);
bool is_persistent_effect_card(int card_id);
persistent_effect create_persistent_effect(int card_id);
void register_persistent_effects(player* p, persistent_effect* effects, int count);
void process_turn_start_persistent_effects(game* g, int player_id);
void cleanup_expired_effects(player* p);

// 至純之毒相關
void trigger_pure_poison_for_removed_cards(player* snow_white, player* target, int poison_count);
void add_to_graveyard_with_poison_check(player* owner, player* snow_white, int card_id);
void activate_pure_poison(player* p, int stacks);

// 安全操作與除錯
void safe_vector_clear(vector* vec, const char* context);
int safe_vector_get(vector* vec, int index, const char* context);
void log_cleanup_details(int player_id, int persistent_count, int poison_count);
void log_persistent_effects_state(player* p, int player_id);

#endif // PERSISTENT_EFFECTS_H
```

## 🎯 實作優先級與測試計畫

### 階段一：基礎架構
1. 實作基本的資料結構擴展
2. 實作 `cleanup_play_area()` 核心函式
3. 替換現有的暴力清理邏輯
4. 基本的持續效果掃描與註冊

### 階段二：持續效果系統
1. 實作各種持續效果類型的處理邏輯
2. 實作回合開始時的效果觸發
3. 實作效果過期清理機制
4. 完整的除錯日誌系統

### 階段三：至純之毒整合
1. 實作場區清理時的至純之毒觸發
2. 實作通用的棄牌堆監聽機制
3. 替換所有現有的棄牌堆新增操作
4. 測試至純之毒的各種觸發情境

### 階段四：測試與優化
1. 單元測試：各個持續效果的正確觸發
2. 整合測試：多種效果同時存在的情況
3. 壓力測試：大量持續效果的效能測試
4. 邊界測試：異常情況的安全處理

## 🔍 關鍵技術決策說明

### 1. **保持暴力清理（`SIZE = 0`）**
- **原因：** 對靜態陣列來說，這是最高效的清理方式
- **優勢：** O(1) 時間複雜度，無記憶體分配/釋放開銷
- **風險緩解：** 透過狀態管理器保存必要資訊

### 2. **分離持續效果與場區卡牌**
- **原因：** 避免複雜的卡牌保留邏輯
- **優勢：** 清晰的關注點分離，易於維護
- **實作：** 使用專門的狀態管理器追蹤效果

### 3. **事件驅動的至純之毒觸發**
- **原因：** 至純之毒需要監聽所有棄牌堆新增事件
- **實作：** 包裝所有 `pushbackVector(&graveyard, ...)` 呼叫
- **優勢：** 確保觸發時機的準確性

### 4. **靜態效果類型枚舉**
- **原因：** 避免字串比較的效能開銷
- **優勢：** 型別安全，編譯時檢查
- **擴展性：** 易於新增新的效果類型

### 5. **固定大小的效果陣列**
- **原因：** 避免動態記憶體分配
- **容量：** 32個效果足夠應對實際遊戲情況
- **風險：** 需要適當的邊界檢查

## 📈 效能分析

### 時間複雜度
- **場區清理：** O(n)，其中 n 是場區卡牌數量
- **持續效果掃描：** O(n × m)，其中 m 是持續效果卡牌類型數量
- **效果觸發：** O(k)，其中 k 是當前持續效果數量
- **整體：** O(n + k)，通常 n ≤ 20, k ≤ 10

### 空間複雜度
- **持續效果儲存：** O(1)，固定大小陣列
- **臨時效果陣列：** O(1)，固定大小緩衝區
- **日誌緩衝區：** O(1)，字串常量

### 記憶體使用量估算
- **每個持續效果：** ~80 bytes
- **效果管理器：** ~2.6 KB (32 效果 + 元資料)
- **每個玩家額外開銷：** ~2.7 KB
- **總系統開銷：** ~5.4 KB (雙人遊戲)

## 🚨 風險評估與緩解

### 高風險項目
1. **1-based索引處理錯誤**
   - **風險：** 陣列越界存取
   - **緩解：** 強制邊界檢查，安全存取函式

2. **持續效果數量超限**
   - **風險：** 陣列溢出
   - **緩解：** 嚴格的容量檢查，日誌警告

3. **至純之毒重複觸發**
   - **風險：** 同一張中毒牌多次觸發傷害
   - **緩解：** 明確的觸發時機定義，事件去重

### 中風險項目
1. **效果依賴關係處理**
   - **風險：** 複雜的效果交互產生預期外行為
   - **緩解：** 明確的處理順序，詳細測試

2. **日誌效能影響**
   - **風險：** 過度詳細的日誌影響遊戲效能
   - **緩解：** 條件式日誌，發布版本可關閉

## 📝 後續擴展建議

### 短期改進
1. **UI整合：** 持續效果的視覺化顯示
2. **效果堆疊：** 同類型效果的堆疊處理
3. **優先級系統：** 複雜效果交互的處理順序

### 長期規劃
1. **腳本化效果：** 用腳本語言定義複雜效果
2. **效果模板：** 標準化的效果定義格式
3. **動態載入：** 從配置檔載入新的效果類型

---

**版本：** 1.0  
**建立日期：** 2025-06-14  
**作者：** 架構師模式  
**狀態：** 待實作