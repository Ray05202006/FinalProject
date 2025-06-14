#include "persistent_effects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

// 全域玩家擴展陣列（因為不能修改 architecture.h）
player_extensions g_player_extensions[4] = {0};

// 日誌函式實作（簡化版本）
void log_engine(const char* format, ...) {
    va_list args;
    va_start(args, format);
    printf("[ENGINE] ");
    vprintf(format, args);
    printf("\n");
    va_end(args);
}

void log_debug(const char* format, ...) {
#ifdef DEBUG
    va_list args;
    va_start(args, format);
    printf("[DEBUG] ");
    vprintf(format, args);
    printf("\n");
    va_end(args);
#endif
}

void log_error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    printf("[ERROR] ");
    vprintf(format, args);
    printf("\n");
    va_end(args);
}

// 計算玩家在遊戲中的ID
int get_player_id_from_game(game* g, player* p) {
    for (int i = 0; i < 4; i++) {
        if (&g->players[i] == p) {
            return i;
        }
    }
    return 0; // 預設返回0，但這不應該發生
}

// 簡化的O值計算函式
int calculate_o_value(int card_id) {
    // 基於卡牌ID計算O值，實際實作需要根據卡牌數據
    if (card_id >= 1 && card_id <= 3) return card_id; // 基本攻擊牌
    if (card_id >= 4 && card_id <= 6) return card_id - 3; // 基本防禦牌
    if (card_id >= 7 && card_id <= 9) return card_id - 6; // 基本移動牌
    return 1; // 預設值
}

/**
 * 安全的向量清理函式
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

/**
 * 檢查卡牌是否具有持續效果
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

/**
 * 掃描場區卡牌並識別持續效果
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
 * 註冊持續效果到狀態管理器
 */
void register_persistent_effects(player* p, persistent_effect* effects, int count) {
    // 透過玩家指標計算玩家ID（簡化方法）
    int player_id = 0; // 實際應該從遊戲狀態計算
    
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    
    for (int i = 0; i < count && manager->effect_count < 32; i++) {
        manager->effects[manager->effect_count] = effects[i];
        manager->effect_count++;
        
        log_engine("註冊持續效果：%s (剩餘%d回合)", 
                   effects[i].description, effects[i].turns_remaining);
    }
}

/**
 * 觸發場區清理時的中毒牌移除至純之毒
 */
void trigger_pure_poison_for_removed_cards(player* snow_white, player* target, int poison_count) {
    // 計算白雪公主玩家ID
    int snow_white_id = 0; // 實際應該從遊戲狀態計算
    
    if (!g_player_extensions[snow_white_id].pure_poison_active || poison_count <= 0) return;
    
    int total_damage = poison_count * g_player_extensions[snow_white_id].pure_poison_stacks;
    target->life -= total_damage;
    if (target->life < 0) target->life = 0;
    
    log_engine("至純之毒觸發（場區清理）：%d張中毒牌 × %d層 = %d點失血", 
               poison_count, g_player_extensions[snow_white_id].pure_poison_stacks, total_damage);
}

/**
 * 通用的棄牌堆新增監聽器（用於即時至純之毒觸發）
 */
void add_to_graveyard_with_poison_check(player* owner, player* snow_white, int card_id) {
    // 先新增到棄牌堆
    pushbackVector(&owner->graveyard, card_id);
    
    // 檢查是否為中毒牌並觸發至純之毒
    if (card_id >= 131 && card_id <= 133 && snow_white) {
        int snow_white_id = 0; // 實際應該從遊戲狀態計算
        
        if (g_player_extensions[snow_white_id].pure_poison_active) {
            int damage = g_player_extensions[snow_white_id].pure_poison_stacks;
            owner->life -= damage;
            if (owner->life < 0) owner->life = 0;
            
            log_engine("至純之毒觸發（即時）：中毒牌%d進入棄牌堆，造成%d點失血", 
                       card_id, damage);
        }
    }
}

/**
 * 啟用白雪公主至純之毒狀態
 */
void activate_pure_poison(player* p, int stacks) {
    int player_id = 0; // 實際應該從遊戲狀態計算
    
    g_player_extensions[player_id].pure_poison_active = true;
    g_player_extensions[player_id].pure_poison_stacks = stacks;
    log_engine("白雪公主啟用至純之毒：%d層堆疊", stacks);
}

/**
 * 清理已過期的持續效果
 */
void cleanup_expired_effects(player* p) {
    int player_id = 0; // 實際應該從遊戲狀態計算
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    
    int write_index = 0;
    
    for (int read_index = 0; read_index < manager->effect_count; read_index++) {
        if (manager->effects[read_index].active) {
            if (write_index != read_index) {
                manager->effects[write_index] = manager->effects[read_index];
            }
            write_index++;
        }
    }
    
    manager->effect_count = write_index;
}

/**
 * 處理回合開始時的持續效果觸發
 */
void process_turn_start_persistent_effects(game* g, int player_id) {
    player* p = &g->players[player_id];
    player* opponent = &g->players[1 - player_id];
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    
    for (int i = 0; i < manager->effect_count; i++) {
        persistent_effect* effect = &manager->effects[i];
        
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
                
            // 其他效果類型可以在這裡擴展
            default:
                log_debug("未處理的效果類型：%d", effect->effect_type);
                break;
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
 * 記錄詳細的清理日誌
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
 */
void log_persistent_effects_state(player* p, int player_id) {
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    
    log_debug("玩家 %d 持續效果狀態：", player_id);
    
    if (manager->effect_count == 0) {
        log_debug("  - 無持續效果");
        return;
    }
    
    for (int i = 0; i < manager->effect_count; i++) {
        persistent_effect* effect = &manager->effects[i];
        if (effect->active) {
            log_debug("  - [%d] %s (剩餘%d回合，數值%d)", 
                      effect->card_id, effect->description, 
                      effect->turns_remaining, effect->value);
        }
    }
}

/**
 * 場區清理主函式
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
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    for (int i = 0; i < new_effect_count && manager->effect_count < 32; i++) {
        manager->effects[manager->effect_count] = new_effects[i];
        manager->effect_count++;
        
        log_engine("註冊持續效果：%s (剩餘%d回合)",
                   new_effects[i].description, new_effects[i].turns_remaining);
    }
    
    // 4. 觸發至純之毒效果（如果有中毒牌被清理且對手有至純之毒）
    if (removed_poison_cards > 0) {
        trigger_pure_poison_for_removed_cards(opponent, p, removed_poison_cards);
    }
    
    // 5. 記錄詳細清理日誌
    log_cleanup_details(player_id, new_effect_count, removed_poison_cards);
}