# 被動效果系統整合指南

## 概述

本文檔提供了完整的被動效果系統技術實作細節，包含代碼模板和其他角色的整合範例。設計原則是最小化對現有state_machine.c的修改，通過外部事件系統來實現被動效果。

## 核心設計原則

1. **最小侵入性**：避免大幅修改state_machine.c
2. **事件驅動**：通過事件系統觸發被動效果
3. **模組化設計**：每個角色的被動效果獨立管理
4. **可擴展性**：提供標準化的整合模板

## 詳細技術規格

### 1. 事件系統核心實作

#### 1.1 頭文件定義 (src/core/event_system.h)

```c
#ifndef EVENT_SYSTEM_H
#define EVENT_SYSTEM_H

#include "../../API/architecture.h"
#include <stdbool.h>
#include <stdint.h>

// 事件類型枚舉 - 可擴展
typedef enum {
    // 基礎遊戲事件
    EVENT_TURN_START = 0,
    EVENT_TURN_END_DRAW,
    EVENT_TURN_END_CLEANUP,
    
    // 卡牌相關事件
    EVENT_CARD_PLAYED,
    EVENT_CARD_ACQUIRED,
    EVENT_CARD_DISCARDED,
    
    // 戰鬥相關事件
    EVENT_DAMAGE_DEALT,
    EVENT_DAMAGE_RECEIVED,
    EVENT_HEAL_APPLIED,
    
    // 移動相關事件
    EVENT_MOVEMENT_STARTED,
    EVENT_MOVEMENT_THROUGH_OPPONENT,
    EVENT_MOVEMENT_COMPLETED,
    
    // 技能相關事件
    EVENT_ATTACK_SKILL_USED,
    EVENT_DEFENSE_SKILL_USED,
    EVENT_MOVE_SKILL_USED,
    EVENT_SPECIAL_SKILL_USED,
    
    // 角色特定事件
    EVENT_IDENTITY_CHANGED,
    EVENT_METAMORPHOSIS_ACTIVATED,
    EVENT_TOKEN_GENERATED,
    
    // 狀態變化事件
    EVENT_ENERGY_CHANGED,
    EVENT_LIFE_CHANGED,
    EVENT_DEFENSE_CHANGED,
    
    EVENT_TYPE_MAX // 用於邊界檢查
} game_event_type;

// 事件優先級
typedef enum {
    PRIORITY_LOWEST = 0,
    PRIORITY_LOW = 1,
    PRIORITY_NORMAL = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_HIGHEST = 4
} event_priority;

// 事件資料結構
typedef struct {
    game_event_type type;
    uint8_t player_id;
    uint8_t target_id;
    int32_t card_id;
    int32_t old_value;       // 變化前的值
    int32_t new_value;       // 變化後的值（可被修改）
    void* additional_data;   // 額外參數
    bool cancelled;          // 事件是否被取消
    bool modified;           // 值是否被修改
} game_event;

// 被動效果回調函數類型
typedef bool (*passive_effect_callback)(game* g, game_event* event);

// 事件註冊結構
typedef struct {
    game_event_type event_type;
    uint8_t player_id;           // 255表示全域監聽
    uint8_t character_id;        // 角色ID
    int32_t effect_id;           // 效果ID（蛻變牌ID或技能ID）
    passive_effect_callback callback;
    event_priority priority;
    bool active;
    char description[64];        // 效果描述，用於調試
} event_registration;

#define MAX_EVENT_REGISTRATIONS 200
#define MAX_TEMP_REGISTRATIONS 50

// 事件管理器結構
typedef struct {
    event_registration registrations[MAX_EVENT_REGISTRATIONS];
    event_registration temp_registrations[MAX_TEMP_REGISTRATIONS]; // 臨時效果
    int registration_count;
    int temp_registration_count;
    bool initialized;
    bool debug_mode;
} event_manager;

// 事件管理器API
bool event_manager_init(event_manager* manager);
void event_manager_cleanup(event_manager* manager);

// 註冊/移除被動效果
bool register_passive_effect(event_manager* manager, 
                            game_event_type event_type,
                            uint8_t player_id,
                            uint8_t character_id,
                            int32_t effect_id,
                            passive_effect_callback callback,
                            event_priority priority,
                            const char* description);

bool register_temporary_effect(event_manager* manager,
                              game_event_type event_type,
                              uint8_t player_id,
                              passive_effect_callback callback,
                              int duration_turns,
                              const char* description);

void unregister_passive_effect(event_manager* manager, 
                               uint8_t player_id, 
                               int32_t effect_id);

void clear_player_effects(event_manager* manager, uint8_t player_id);
void clear_temporary_effects(event_manager* manager);

// 事件觸發
bool trigger_game_event(event_manager* manager, game* g, game_event* event);

// 調試和統計
void event_manager_print_stats(event_manager* manager);
void event_manager_set_debug(event_manager* manager, bool debug);

#endif // EVENT_SYSTEM_H
```

#### 1.2 事件系統實作 (src/core/event_system.c)

```c
#include "event_system.h"
#include "game_engine.h"
#include <stdio.h>
#include <string.h>

// 全域事件管理器
static event_manager g_event_manager = {0};

bool event_manager_init(event_manager* manager) {
    if (!manager) return false;
    
    memset(manager, 0, sizeof(event_manager));
    manager->initialized = true;
    manager->debug_mode = false;
    
    printf("[EVENT] Event manager initialized\n");
    return true;
}

void event_manager_cleanup(event_manager* manager) {
    if (!manager || !manager->initialized) return;
    
    manager->registration_count = 0;
    manager->temp_registration_count = 0;
    manager->initialized = false;
    
    printf("[EVENT] Event manager cleaned up\n");
}

bool register_passive_effect(event_manager* manager, 
                            game_event_type event_type,
                            uint8_t player_id,
                            uint8_t character_id,
                            int32_t effect_id,
                            passive_effect_callback callback,
                            event_priority priority,
                            const char* description) {
    if (!manager || !manager->initialized || !callback) return false;
    if (manager->registration_count >= MAX_EVENT_REGISTRATIONS) return false;
    
    event_registration* reg = &manager->registrations[manager->registration_count];
    reg->event_type = event_type;
    reg->player_id = player_id;
    reg->character_id = character_id;
    reg->effect_id = effect_id;
    reg->callback = callback;
    reg->priority = priority;
    reg->active = true;
    
    if (description) {
        strncpy(reg->description, description, sizeof(reg->description) - 1);
        reg->description[sizeof(reg->description) - 1] = '\0';
    } else {
        snprintf(reg->description, sizeof(reg->description), 
                "Effect_%d_Player_%d", effect_id, player_id);
    }
    
    manager->registration_count++;
    
    if (manager->debug_mode) {
        printf("[EVENT] Registered: %s (priority %d)\n", reg->description, priority);
    }
    
    return true;
}

bool register_temporary_effect(event_manager* manager,
                              game_event_type event_type,
                              uint8_t player_id,
                              passive_effect_callback callback,
                              int duration_turns,
                              const char* description) {
    if (!manager || !manager->initialized || !callback) return false;
    if (manager->temp_registration_count >= MAX_TEMP_REGISTRATIONS) return false;
    
    event_registration* reg = &manager->temp_registrations[manager->temp_registration_count];
    reg->event_type = event_type;
    reg->player_id = player_id;
    reg->character_id = 255; // 臨時效果
    reg->effect_id = duration_turns; // 使用effect_id存儲持續回合數
    reg->callback = callback;
    reg->priority = PRIORITY_NORMAL;
    reg->active = true;
    
    if (description) {
        strncpy(reg->description, description, sizeof(reg->description) - 1);
        reg->description[sizeof(reg->description) - 1] = '\0';
    }
    
    manager->temp_registration_count++;
    return true;
}

void unregister_passive_effect(event_manager* manager, 
                               uint8_t player_id, 
                               int32_t effect_id) {
    if (!manager || !manager->initialized) return;
    
    for (int i = 0; i < manager->registration_count; i++) {
        event_registration* reg = &manager->registrations[i];
        if (reg->player_id == player_id && reg->effect_id == effect_id) {
            reg->active = false;
            if (manager->debug_mode) {
                printf("[EVENT] Unregistered: %s\n", reg->description);
            }
            break;
        }
    }
}

void clear_player_effects(event_manager* manager, uint8_t player_id) {
    if (!manager || !manager->initialized) return;
    
    int cleared = 0;
    for (int i = 0; i < manager->registration_count; i++) {
        if (manager->registrations[i].player_id == player_id) {
            manager->registrations[i].active = false;
            cleared++;
        }
    }
    
    if (manager->debug_mode) {
        printf("[EVENT] Cleared %d effects for player %d\n", cleared, player_id);
    }
}

void clear_temporary_effects(event_manager* manager) {
    if (!manager || !manager->initialized) return;
    
    manager->temp_registration_count = 0;
    if (manager->debug_mode) {
        printf("[EVENT] Cleared all temporary effects\n");
    }
}

bool trigger_game_event(event_manager* manager, game* g, game_event* event) {
    if (!manager || !manager->initialized || !g || !event) return false;
    
    bool any_triggered = false;
    event->modified = false;
    
    if (manager->debug_mode) {
        printf("[EVENT] Triggering event type %d for player %d\n", 
               event->type, event->player_id);
    }
    
    // 收集符合條件的回調函數，按優先級排序
    struct {
        passive_effect_callback callback;
        event_priority priority;
        const char* description;
    } callbacks[MAX_EVENT_REGISTRATIONS];
    int callback_count = 0;
    
    // 收集永久效果
    for (int i = 0; i < manager->registration_count; i++) {
        event_registration* reg = &manager->registrations[i];
        if (!reg->active || reg->event_type != event->type) continue;
        
        // 檢查玩家ID匹配
        if (reg->player_id != 255 && reg->player_id != event->player_id) continue;
        
        if (callback_count < MAX_EVENT_REGISTRATIONS) {
            callbacks[callback_count].callback = reg->callback;
            callbacks[callback_count].priority = reg->priority;
            callbacks[callback_count].description = reg->description;
            callback_count++;
        }
    }
    
    // 收集臨時效果
    for (int i = 0; i < manager->temp_registration_count; i++) {
        event_registration* reg = &manager->temp_registrations[i];
        if (!reg->active || reg->event_type != event->type) continue;
        if (reg->player_id != 255 && reg->player_id != event->player_id) continue;
        
        if (callback_count < MAX_EVENT_REGISTRATIONS) {
            callbacks[callback_count].callback = reg->callback;
            callbacks[callback_count].priority = reg->priority;
            callbacks[callback_count].description = reg->description;
            callback_count++;
        }
    }
    
    // 按優先級排序（簡單泡泡排序）
    for (int i = 0; i < callback_count - 1; i++) {
        for (int j = 0; j < callback_count - i - 1; j++) {
            if (callbacks[j].priority < callbacks[j + 1].priority) {
                // 交換
                auto temp = callbacks[j];
                callbacks[j] = callbacks[j + 1];
                callbacks[j + 1] = temp;
            }
        }
    }
    
    // 執行回調函數
    for (int i = 0; i < callback_count && !event->cancelled; i++) {
        if (manager->debug_mode) {
            printf("[EVENT] Executing: %s\n", callbacks[i].description);
        }
        
        if (callbacks[i].callback(g, event)) {
            any_triggered = true;
        }
    }
    
    // 減少臨時效果的持續時間
    for (int i = manager->temp_registration_count - 1; i >= 0; i--) {
        event_registration* reg = &manager->temp_registrations[i];
        reg->effect_id--; // 減少持續回合數
        if (reg->effect_id <= 0) {
            // 移除過期的臨時效果
            for (int j = i; j < manager->temp_registration_count - 1; j++) {
                manager->temp_registrations[j] = manager->temp_registrations[j + 1];
            }
            manager->temp_registration_count--;
        }
    }
    
    return any_triggered;
}

void event_manager_print_stats(event_manager* manager) {
    if (!manager || !manager->initialized) return;
    
    printf("[EVENT] Event Manager Statistics:\n");
    printf("  Permanent registrations: %d/%d\n", 
           manager->registration_count, MAX_EVENT_REGISTRATIONS);
    printf("  Temporary registrations: %d/%d\n", 
           manager->temp_registration_count, MAX_TEMP_REGISTRATIONS);
    
    printf("  Active effects by type:\n");
    int type_counts[EVENT_TYPE_MAX] = {0};
    
    for (int i = 0; i < manager->registration_count; i++) {
        if (manager->registrations[i].active) {
            type_counts[manager->registrations[i].event_type]++;
        }
    }
    
    for (int i = 0; i < EVENT_TYPE_MAX; i++) {
        if (type_counts[i] > 0) {
            printf("    Type %d: %d effects\n", i, type_counts[i]);
        }
    }
}

void event_manager_set_debug(event_manager* manager, bool debug) {
    if (manager) {
        manager->debug_mode = debug;
        printf("[EVENT] Debug mode %s\n", debug ? "enabled" : "disabled");
    }
}

// 全域事件管理器存取
event_manager* get_global_event_manager() {
    if (!g_event_manager.initialized) {
        event_manager_init(&g_event_manager);
    }
    return &g_event_manager;
}
```

### 2. 角色被動效果模板

#### 2.1 通用角色被動效果管理器模板

```c
// 檔案: src/character/character_passive_template.h

#ifndef CHARACTER_PASSIVE_TEMPLATE_H
#define CHARACTER_PASSIVE_TEMPLATE_H

#include "../core/event_system.h"
#include "../../API/architecture.h"

// 角色被動效果狀態結構模板
typedef struct {
    // 基礎狀態
    bool initialized;
    uint8_t player_id;
    uint8_t character_id;
    
    // 回合狀態
    bool turn_effects_active;
    int effects_triggered_this_turn;
    
    // 蛻變牌/技能計數器
    int metamorphosis_counts[10];  // 最多10種不同蛻變牌
    int skill_usage_counts[20];    // 技能使用計數
    
    // 臨時狀態標記
    bool temporary_flags[32];      // 32個臨時狀態位
    int temporary_counters[16];    // 16個臨時計數器
    
    // 角色特定資料（由各角色自定義）
    void* character_specific_data;
} character_passive_state;

// 通用介面函數
typedef struct {
    // 初始化和清理
    bool (*init)(game* g, uint8_t player_id);
    void (*cleanup)(game* g, uint8_t player_id);
    
    // 回合管理
    void (*turn_start)(game* g, uint8_t player_id);
    void (*turn_end)(game* g, uint8_t player_id);
    
    // 狀態更新
    void (*update_metamorphosis_counts)(game* g, uint8_t player_id);
    void (*update_skill_counts)(game* g, uint8_t player_id);
    
    // 事件回調註冊
    void (*register_passive_effects)(game* g, uint8_t player_id);
    void (*unregister_passive_effects)(game* g, uint8_t player_id);
    
    // 狀態查詢
    character_passive_state* (*get_state)(game* g, uint8_t player_id);
    bool (*can_use_ability)(game* g, uint8_t player_id, int32_t ability_id);
    
} character_passive_interface;

// 通用工具函數
int count_cards_in_zone(vector* zone, int32_t card_id);
int count_metamorphosis_by_id(player* p, int32_t metamorphosis_id);
bool player_has_character(game* g, uint8_t player_id, uint8_t character_id);
void log_passive_effect(const char* character_name, const char* effect_name, 
                       uint8_t player_id, const char* details);

#endif // CHARACTER_PASSIVE_TEMPLATE_H
```

#### 2.2 Alice被動效果實作範例

```c
// 檔案: src/character/alice_passive_manager.h

#ifndef ALICE_PASSIVE_MANAGER_H
#define ALICE_PASSIVE_MANAGER_H

#include "character_passive_template.h"

// Alice特定的蛻變牌ID
#define ALICE_OFF_WITH_HER_HEAD_ID    1001
#define ALICE_WONDERLAND_ARRIVAL_ID   1002  
#define ALICE_WE_ARE_ALL_MAD_ID       1003
#define ALICE_START_MY_SHOW_ID        1004

// Alice特定狀態
typedef struct {
    // 蛻變牌計數
    int start_my_show_count;
    int off_with_her_head_count;
    int wonderland_arrival_count;
    int we_are_all_mad_count;
    
    // 身份系統狀態
    uint8_t current_identity;
    bool identity_changed_this_turn;
    
    // 回合重啟系統
    int restart_count_this_game;
    bool restart_used_this_turn;
    
    // 統計資料
    int total_extra_cards_drawn;
    int total_cards_sent;
    int total_identity_changes;
} alice_specific_data;

// Alice被動效果介面
extern character_passive_interface alice_passive_interface;

// Alice特定函數
bool alice_init_passive_effects(game* g, uint8_t player_id);
void alice_cleanup_passive_effects(game* g, uint8_t player_id);

// 被動效果回調函數
bool alice_start_my_show_callback(game* g, game_event* event);
bool alice_off_with_her_head_callback(game* g, game_event* event);
bool alice_wonderland_arrival_callback(game* g, game_event* event);
bool alice_we_are_all_mad_callback(game* g, game_event* event);

// 工具函數
alice_specific_data* get_alice_data(game* g, uint8_t player_id);
bool alice_can_use_game_control(game* g, uint8_t player_id);
int alice_calculate_extra_draw_cards(game* g, uint8_t player_id);

#endif // ALICE_PASSIVE_MANAGER_H
```

#### 2.3 Alice被動效果實作

```c
// 檔案: src/character/alice_passive_manager.c

#include "alice_passive_manager.h"
#include "../core/event_system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 靜態狀態存儲（因為不能修改architecture.h）
static character_passive_state alice_states[4];
static alice_specific_data alice_data[4];
static bool alice_system_initialized = false;

// 初始化Alice被動效果系統
bool alice_init_passive_effects(game* g, uint8_t player_id) {
    if (player_id >= 4) return false;
    if (g->players[player_id].character != 3) return false; // 不是Alice
    
    // 初始化全域系統
    if (!alice_system_initialized) {
        memset(alice_states, 0, sizeof(alice_states));
        memset(alice_data, 0, sizeof(alice_data));
        alice_system_initialized = true;
    }
    
    // 初始化該玩家的狀態
    character_passive_state* state = &alice_states[player_id];
    alice_specific_data* data = &alice_data[player_id];
    
    memset(state, 0, sizeof(character_passive_state));
    memset(data, 0, sizeof(alice_specific_data));
    
    state->initialized = true;
    state->player_id = player_id;
    state->character_id = 3; // Alice
    state->character_specific_data = data;
    
    // 更新蛻變牌計數
    alice_passive_interface.update_metamorphosis_counts(g, player_id);
    
    // 註冊被動效果
    alice_passive_interface.register_passive_effects(g, player_id);
    
    log_passive_effect("Alice", "System Initialized", player_id, "All passive effects registered");
    return true;
}

void alice_cleanup_passive_effects(game* g, uint8_t player_id) {
    if (player_id >= 4) return;
    
    // 移除所有註冊的被動效果
    alice_passive_interface.unregister_passive_effects(g, player_id);
    
    // 清空狀態
    memset(&alice_states[player_id], 0, sizeof(character_passive_state));
    memset(&alice_data[player_id], 0, sizeof(alice_specific_data));
    
    log_passive_effect("Alice", "System Cleanup", player_id, "All effects unregistered");
}

// 回合開始處理
void alice_turn_start(game* g, uint8_t player_id) {
    if (player_id >= 4) return;
    
    character_passive_state* state = &alice_states[player_id];
    alice_specific_data* data = (alice_specific_data*)state->character_specific_data;
    
    if (!state->initialized) return;
    
    // 重置回合狀態
    state->turn_effects_active = true;
    state->effects_triggered_this_turn = 0;
    data->identity_changed_this_turn = false;
    data->restart_used_this_turn = false;
    
    // 更新蛻變牌計數
    alice_passive_interface.update_metamorphosis_counts(g, player_id);
    
    log_passive_effect("Alice", "Turn Start", player_id, "Turn state reset");
}

// 回合結束處理
void alice_turn_end(game* g, uint8_t player_id) {
    if (player_id >= 4) return;
    
    character_passive_state* state = &alice_states[player_id];
    alice_specific_data* data = (alice_specific_data*)state->character_specific_data;
    
    if (!state->initialized) return;
    
    // 如果沒有使用重啟，重置重啟計數
    if (!data->restart_used_this_turn) {
        // 這裡可以重置重啟相關計數，但要小心不要影響architecture.h中的數據
        // 實際重置應該在alice_functions.c中進行
    }
    
    state->turn_effects_active = false;
    
    char details[64];
    snprintf(details, sizeof(details), "Effects triggered: %d", state->effects_triggered_this_turn);
    log_passive_effect("Alice", "Turn End", player_id, details);
}

// 更新蛻變牌計數
void alice_update_metamorphosis_counts(game* g, uint8_t player_id) {
    if (player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 3) return;
    
    character_passive_state* state = &alice_states[player_id];
    alice_specific_data* data = (alice_specific_data*)state->character_specific_data;
    
    if (!state->initialized) return;
    
    // 計算各種蛻變牌數量
    data->start_my_show_count = count_metamorphosis_by_id(p, ALICE_START_MY_SHOW_ID);
    data->off_with_her_head_count = count_metamorphosis_by_id(p, ALICE_OFF_WITH_HER_HEAD_ID);
    data->wonderland_arrival_count = count_metamorphosis_by_id(p, ALICE_WONDERLAND_ARRIVAL_ID);
    data->we_are_all_mad_count = count_metamorphosis_by_id(p, ALICE_WE_ARE_ALL_MAD_ID);
    
    // 同步到狀態數組中
    state->metamorphosis_counts[0] = data->start_my_show_count;
    state->metamorphosis_counts[1] = data->off_with_her_head_count;
    state->metamorphosis_counts[2] = data->wonderland_arrival_count;
    state->metamorphosis_counts[3] = data->we_are_all_mad_count;
    
    char details[128];
    snprintf(details, sizeof(details), 
             "show=%d, head=%d, wonderland=%d, mad=%d",
             data->start_my_show_count, data->off_with_her_head_count,
             data->wonderland_arrival_count, data->we_are_all_mad_count);
    log_passive_effect("Alice", "Metamorphosis Count Updated", player_id, details);
}

// 註冊Alice的所有被動效果
void alice_register_passive_effects(game* g, uint8_t player_id) {
    event_manager* manager = get_global_event_manager();
    
    // 註冊"開始我的表演"回合結束抽牌效果
    register_passive_effect(manager,
                           EVENT_TURN_END_DRAW,
                           player_id,
                           3, // Alice
                           ALICE_START_MY_SHOW_ID,
                           alice_start_my_show_callback,
                           PRIORITY_HIGH,
                           "Alice Start My Show");
    
    // 註冊其他被動效果...
    register_passive_effect(manager,
                           EVENT_ATTACK_SKILL_USED,
                           player_id,
                           3,
                           ALICE_OFF_WITH_HER_HEAD_ID,
                           alice_off_with_her_head_callback,
                           PRIORITY_NORMAL,
                           "Alice Off With Her Head");
    
    register_passive_effect(manager,
                           EVENT_DEFENSE_SKILL_USED,
                           player_id,
                           3,
                           ALICE_WONDERLAND_ARRIVAL_ID,
                           alice_wonderland_arrival_callback,
                           PRIORITY_NORMAL,
                           "Alice Wonderland Arrival");
    
    register_passive_effect(manager,
                           EVENT_MOVEMENT_THROUGH_OPPONENT,
                           player_id,
                           3,
                           ALICE_WE_ARE_ALL_MAD_ID,
                           alice_we_are_all_mad_callback,
                           PRIORITY_NORMAL,
                           "Alice We Are All Mad");
}

// 移除Alice的所有被動效果
void alice_unregister_passive_effects(game* g, uint8_t player_id) {
    event_manager* manager = get_global_event_manager();
    clear_player_effects(manager, player_id);
}

// 獲取狀態
character_passive_state* alice_get_state(game* g, uint8_t player_id) {
    if (player_id >= 4) return NULL;
    if (!alice_states[player_id].initialized) return NULL;
    return &alice_states[player_id];
}

// 檢查是否可以使用能力
bool alice_can_use_ability(game* g, uint8_t player_id, int32_t ability_id) {
    character_passive_state* state = alice_get_state(g, player_id);
    if (!state) return false;
    
    alice_specific_data* data = (alice_specific_data*)state->character_specific_data;
    
    switch (ability_id) {
        case ALICE_START_MY_SHOW_ID:
            return data->start_my_show_count > 0;
        case ALICE_OFF_WITH_HER_HEAD_ID:
            return data->off_with_her_head_count > 0 && 
                   g->players[player_id].alice.identity == 1; // 紅心皇后
        // 其他能力檢查...
        default:
            return false;
    }
}

// 被動效果實作
bool alice_start_my_show_callback(game* g, game_event* event) {
    if (event->type != EVENT_TURN_END_DRAW) return false;
    
    character_passive_state* state = alice_get_state(g, event->player_id);
    if (!state || !state->turn_effects_active) return false;
    
    alice_specific_data* data = (alice_specific_data*)state->character_specific_data;
    
    if (data->start_my_show_count > 0) {
        // 每張"開始我的表演"蛻變牌增加1張抽牌
        int extra_cards = data->start_my_show_count;
        event->new_value += extra_cards;
        event->modified = true;
        
        // 更新統計
        data->total_extra_cards_drawn += extra_cards;
        state->effects_triggered_this_turn++;
        
        char details[64];
        snprintf(details, sizeof(details), "+%d cards (total: %d)", 
                extra_cards, event->new_value);
        log_passive_effect("Alice", "Start My Show Triggered", 
                          event->player_id, details);
        
        return true;
    }
    
    return false;
}

// 其他被動效果回調函數的實作...
bool alice_off_with_her_head_callback(game* g, game_event* event) {
    // 實作"砍掉她的頭"被動效果
    // 當身份為紅心皇后時，攻擊技能獲得的牌加入手牌而非棄牌堆
    return false; // 暫時返回false
}

bool alice_wonderland_arrival_callback(game* g, game_event* event) {
    // 實作"仙境降臨"被動效果
    // 當身份為瘋帽子時，防禦技能獲得的牌可選擇加入手牌
    return false; // 暫時返回false
}

bool alice_we_are_all_mad_callback(game* g, game_event* event) {
    // 實作"我們全是瘋子"被動效果
    // 當身份為柴郡貓時，穿過對手可抽牌
    if (event->type != EVENT_MOVEMENT_THROUGH_OPPONENT) return false;
    
    player* p = &g->players[event->player_id];
    if (p->alice.identity != 3) return false; // 不是柴郡貓
    
    character_passive_state* state = alice_get_state(g, event->player_id);
    if (!state) return false;
    
    alice_specific_data* data = (alice_specific_data*)state->character_specific_data;
    if (data->we_are_all_mad_count > 0) {
        // 抽1張牌（需要實際的抽牌函數）
        // draw_cards_for_player(g, event->player_id, 1);
        
        state->effects_triggered_this_turn++;
        log_passive_effect("Alice", "We Are All Mad Triggered", 
                          event->player_id, "Drew 1 card");
        return true;
    }
    
    return false;
}

// 工具函數實作
alice_specific_data* get_alice_data(game* g, uint8_t player_id) {
    character_passive_state* state = alice_get_state(g, player_id);
    if (!state) return NULL;
    return (alice_specific_data*)state->character_specific_data;
}

bool alice_can_use_game_control(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    if (p->character != 3) return false;
    if (p->life > p->specialGate) return false;
    
    alice_specific_data* data = get_alice_data(g, player_id);
    if (!data) return false;
    
    // 檢查本回合發送牌數限制
    return data->total_cards_sent < 5; // 假設限制為5張
}

int alice_calculate_extra_draw_cards(game* g, uint8_t player_id) {
    alice_specific_data* data = get_alice_data(g, player_id);
    if (!data) return 0;
    
    return data->start_my_show_count;
}

// Alice被動效果介面實作
character_passive_interface alice_passive_interface = {
    .init = alice_init_passive_effects,
    .cleanup = alice_cleanup_passive_effects,
    .turn_start = alice_turn_start,
    .turn_end = alice_turn_end,
    .update_metamorphosis_counts = alice_update_metamorphosis_counts,
    .update_skill_counts = NULL, // Alice沒有特殊技能計數需求
    .register_passive_effects = alice_register_passive_effects,
    .unregister_passive_effects = alice_unregister_passive_effects,
    .get_state = alice_get_state,
    .can_use_ability = alice_can_use_ability
};
```

### 3. 最小化修改State Machine的整合方案

#### 3.1 在Game Engine中集成事件觸發

```c
// 檔案: src/core/game_engine.c
// 在現有函數中添加最少的事件觸發點

// 修改現有的process_end_phase函數，添加事件觸發
void process_end_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing end phase for player %d", g->now_turn_player_id);
    
    // === 現有代碼保持不變 ===
    energy_turn_end(g, g->now_turn_player_id);
    
    // 棄置所有手牌
    for (int i = 1; i <= current_player->hand.SIZE; i++) {
        pushbackVector(&current_player->graveyard, current_player->hand.array[i]);
    }
    current_player->hand.SIZE = 0;
    
    current_player->usecards.SIZE = 0;
    
    // === 新增：事件觸發代碼 ===
    // 觸發回合結束抽牌事件
    game_event draw_event = {
        .type = EVENT_TURN_END_DRAW,
        .player_id = g->now_turn_player_id,
        .target_id = 255,
        .card_id = -1,
        .old_value = 6,
        .new_value = 6, // 基礎抽牌數
        .additional_data = NULL,
        .cancelled = false,
        .modified = false
    };
    
    // 觸發被動效果（如果事件管理器存在）
    event_manager* manager = get_global_event_manager();
    if (manager && manager->initialized) {
        trigger_game_event(manager, g, &draw_event);
    }
    
    // 使用修改後的抽牌數
    int cards_to_draw = draw_event.cancelled ? 0 : draw_event.new_value;
    
    // === 修改原有抽牌邏輯 ===
    for (int i = 0; i < cards_to_draw && current_player->deck.SIZE > 0; i++) {
        int32_t card = current_player->deck.array[current_player->deck.SIZE];
        current_player->deck.SIZE--;
        pushbackVector(&current_player->hand, card);
    }
    
    // 如果抽牌數被修改，記錄日誌
    if (draw_event.modified) {
        log_engine("Player %d drew %d cards (modified by passive effects)", 
                   g->now_turn_player_id, cards_to_draw);
    }
}

// 添加新的回合開始處理（如果不存在）
void process_turn_start(game* g) {
    if (!g) return;
    
    log_engine("Processing turn start for player %d", g->now_turn_player_id);
    
    // 觸發回合開始事件
    game_event turn_start_event = {
        .type = EVENT_TURN_START,
        .player_id = g->now_turn_player_id,
        .target_id = 255,
        .card_id = -1,
        .old_value = 0,
        .new_value = 0,
        .additional_data = NULL,
        .cancelled = false,
        .modified = false
    };
    
    event_manager* manager = get_global_event_manager();
    if (manager && manager->initialized) {
        trigger_game_event(manager, g, &turn_start_event);
    }
    
    // 為Alice玩家處理回合開始
    player* current_player = &g->players[g->now_turn_player_id];
    if (current_player->character == 3) { // Alice
        alice_passive_interface.turn_start(g, g->now_turn_player_id);
    }
    
    // 可以為其他角色添加類似處理...
}
```

#### 3.2 在Character Manager中整合初始化

```c
// 檔案: src/character/character_manager.c
// 修改初始化函數以包含被動效果系統

void initialize_character(player* p, uint8_t character_id) {
    // === 現有初始化代碼保持不變 ===
    // ... 現有代碼 ...
    
    // === 新增：被動效果系統初始化 ===
    // 注意：這裡需要game指標，可能需要修改函數簽名
    // 或者在setup_game中單獨處理被動效果初始化
}

// 新增：在setup_game中初始化被動效果
void initialize_passive_effects_for_game(game* g) {
    // 初始化全域事件管理器
    event_manager* manager = get_global_event_manager();
    if (!manager->initialized) {
        event_manager_init(manager);
    }
    
    // 為每個玩家初始化對應的被動效果
    for (int i = 0; i < 4; i++) {
        player* p = &g->players[i];
        
        switch (p->character) {
            case 3: // Alice
                alice_passive_interface.init(g, i);
                break;
                
            // 可以為其他角色添加初始化
            // case 0: // Little Red Riding Hood
            //     redhood_passive_interface.init(g, i);
            //     break;
            
            default:
                // 沒有被動效果的角色
                break;
        }
    }
    
    log_engine("Passive effects system initialized for all players");
}
```

#### 3.3 State Machine的最小修改

```c
// 檔案: src/core/state_machine.c
// 只修改SEND_CARD的驗證函數

bool validate_send_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // === 修改：擴展角色權限檢查 ===
    bool can_use_send_card = false;
    
    if (current_player->character == 9) {
        // Scheherazade 總是可以使用
        can_use_send_card = true;
    } else if (current_player->character == 3) {
        // Alice 需要檢查額外條件
        can_use_send_card = alice_can_use_game_control(g, g->now_turn_player_id);
    }
    
    if (!can_use_send_card) {
        log_engine("SEND_CARD not available for current player (character %d)", 
                   current_player->character);
        return false;
    }
    
    // === 其餘代碼保持不變 ===
    if (*card_choice == 0) return true;
    
    if (*card_choice > 0) {
        if (*card_choice > current_player->hand.SIZE) {
            log_engine("Invalid hand card index %d (hand size: %d)", 
                       *card_choice, current_player->hand.SIZE);
            return false;
        }
    } else {
        int graveyard_index = -*card_choice;
        if (graveyard_index > current_player->graveyard.SIZE) {
            log_engine("Invalid graveyard card index %d (graveyard size: %d)", 
                       graveyard_index, current_player->graveyard.SIZE);
            return false;
        }
    }
    
    return true;
}

// 可選：在process_send_card_action中添加事件觸發
void process_send_card_action(game* g, void* input_data) {
    // === 現有代碼保持不變 ===
    // ... 現有的發送卡牌邏輯 ...
    
    // === 新增：觸發卡牌發送事件 ===
    if (*card_choice != 0) {
        game_event send_event = {
            .type = EVENT_CARD_ACQUIRED, // 或者定義新的EVENT_CARD_SENT
            .player_id = 1 - g->now_turn_player_id, // 接收方
            .target_id = g->now_turn_player_id,     // 發送方
            .card_id = card_id,
            .old_value = 0,
            .new_value = 1,
            .additional_data = NULL,
            .cancelled = false,
            .modified = false
        };
        
        event_manager* manager = get_global_event_manager();
        if (manager && manager->initialized) {
            trigger_game_event(manager, g, &send_event);
        }
    }
}
```

### 4. 其他角色整合模板

#### 4.1 小紅帽（Red Hood）被動效果模板

```c
// 檔案: src/character/redhood_passive_manager.h

#ifndef REDHOOD_PASSIVE_MANAGER_H
#define REDHOOD_PASSIVE_MANAGER_H

#include "character_passive_template.h"

// 小紅帽特定狀態
typedef struct {
    // 存儲的卡牌系統
    int32_t saved_cards[3];
    int saved_card_count;
    
    // 狼外婆系統狀態
    bool wolf_mode_active;
    int wolf_mode_turns_remaining;
    
    // 統計資料
    int total_cards_saved;
    int total_wolf_activations;
} redhood_specific_data;

// 小紅帽被動效果介面
extern character_passive_interface redhood_passive_interface;

// 被動效果函數
bool redhood_save_card_callback(game* g, game_event* event);
bool redhood_wolf_mode_callback(game* g, game_event* event);

#endif // REDHOOD_PASSIVE_MANAGER_H
```

#### 4.2 睡美人（Sleeping Beauty）被動效果模板

```c
// 檔案: src/character/sleepingbeauty_passive_manager.h

#ifndef SLEEPINGBEAUTY_PASSIVE_MANAGER_H
#define SLEEPINGBEAUTY_PASSIVE_MANAGER_H

#include "character_passive_template.h"

// 睡美人特定狀態
typedef struct {
    // 覺醒系統
    bool is_awake;
    uint32_t awaken_tokens;
    
    // 攻擊力提升系統
    int attack_boost;
    int attack_boost_turns;
    
    // 夢魘系統
    bool nightmare_mode;
    int nightmare_draw_bonus;
    
    // 蛻變牌使用追蹤
    bool meta1_used_this_turn;
    bool meta2_used_this_turn;
} sleepingbeauty_specific_data;

// 睡美人被動效果介面
extern character_passive_interface sleepingbeauty_passive_interface;

// 被動效果函數
bool sleepingbeauty_awaken_callback(game* g, game_event* event);
bool sleepingbeauty_nightmare_callback(game* g, game_event* event);
bool sleepingbeauty_attack_boost_callback(game* g, game_event* event);

#endif // SLEEPINGBEAUTY_PASSIVE_MANAGER_H
```

### 5. 測試框架整合

#### 5.1 被動效果測試模板

```c
// 檔案: test/test_passive_effects.h

#ifndef TEST_PASSIVE_EFFECTS_H
#define TEST_PASSIVE_EFFECTS_H

#include "../src/core/event_system.h"
#include "../src/character/alice_passive_manager.h"

// 測試用的mock函數
typedef struct {
    game* test_game;
    event_manager* test_manager;
    bool setup_complete;
} test_passive_context;

// 測試設置和清理
bool setup_passive_test_environment(test_passive_context* ctx);
void cleanup_passive_test_environment(test_passive_context* ctx);

// 通用測試函數
bool test_event_registration(test_passive_context* ctx);
bool test_event_triggering(test_passive_context* ctx);
bool test_event_priority_order(test_passive_context* ctx);

// Alice特定測試
bool test_alice_start_my_show(test_passive_context* ctx);
bool test_alice_metamorphosis_counting(test_passive_context* ctx);
bool test_alice_send_card_permission(test_passive_context* ctx);
bool test_alice_multiple_metamorphosis_stacking(test_passive_context* ctx);

// 性能測試
bool test_passive_effects_performance(test_passive_context* ctx);
bool test_memory_usage(test_passive_context* ctx);

// 測試報告
void print_passive_effects_test_report(test_passive_context* ctx);

#endif // TEST_PASSIVE_EFFECTS_H
```

### 6. 文檔和維護指南

#### 6.1 添加新角色被動效果的步驟

1. **創建角色特定頭文件**
   ```c
   // src/character/[character]_passive_manager.h
   // 定義角色特定的資料結構和函數宣告
   ```

2. **實作角色被動效果管理器**
   ```c
   // src/character/[character]_passive_manager.c
   // 實作character_passive_interface介面
   // 實作所有被動效果回調函數
   ```

3. **在事件系統中註冊**
   ```c
   // 在initialize_passive_effects_for_game中添加新角色的初始化
   case [CHARACTER_ID]:
       [character]_passive_interface.init(g, i);
       break;
   ```

4. **添加測試**
   ```c
   // test/test_[character]_passive_effects.c
   // 為新角色創建完整的測試套件
   ```

#### 6.2 調試和故障排除

```c
// 調試工具函數
void debug_print_event_manager_state(event_manager* manager) {
    if (!manager) return;
    
    printf("=== Event Manager Debug Info ===\n");
    printf("Initialized: %s\n", manager->initialized ? "Yes" : "No");
    printf("Debug Mode: %s\n", manager->debug_mode ? "Yes" : "No");
    printf("Registrations: %d/%d\n", manager->registration_count, MAX_EVENT_REGISTRATIONS);
    printf("Temp Registrations: %d/%d\n", manager->temp_registration_count, MAX_TEMP_REGISTRATIONS);
    
    printf("\nActive Registrations:\n");
    for (int i = 0; i < manager->registration_count; i++) {
        event_registration* reg = &manager->registrations[i];
        if (reg->active) {
            printf("  [%d] %s (P%d, C%d, E%d, Pri%d)\n", 
                   i, reg->description, reg->player_id, 
                   reg->character_id, reg->effect_id, reg->priority);
        }
    }
    printf("================================\n");
}

// 性能監控
typedef struct {
    int events_triggered;
    int callbacks_executed;
    int effects_modified;
    double total_execution_time;
} passive_effects_stats;

void reset_passive_effects_stats(passive_effects_stats* stats);
void print_passive_effects_stats(passive_effects_stats* stats);
```

### 7. 結論

這個整合指南提供了：

1. **完整的事件驅動被動效果系統**
2. **最小化的state_machine.c修改**（只修改SEND_CARD驗證）
3. **標準化的角色被動效果模板**
4. **可擴展的架構設計**
5. **完整的測試框架**
6. **詳細的整合指南**

通過這個設計，任何新角色都可以輕鬆整合被動效果系統，而不需要大幅修改核心遊戲邏輯。系統具有高度的模組化和可維護性，同時保持了與現有代碼的兼容性。