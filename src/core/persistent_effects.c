#include "persistent_effects.h"
#include "game_engine.h"
#include "../util/card_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

// 全域玩家擴展陣列（因為不能修改 architecture.h）
player_extensions g_player_extensions[4] = {0};

// 日誌函式實作（簡化版本）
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

// 計算玩家在遊戲中的ID - 修復致命缺陷：確保正確的玩家ID推導
int get_player_id_from_game(game* g, player* p) {
    if (!g || !p) {
        log_error("致命錯誤：空指標傳入 get_player_id_from_game");
        return -1; // 返回無效ID而非預設0
    }
    
    for (int i = 0; i < 4; i++) {
        if (&g->players[i] == p) {
            log_debug("成功推導玩家ID：%d", i);
            return i;
        }
    }
    
    log_error("致命錯誤：無法推導玩家ID，玩家指標 %p 不在遊戲中", (void*)p);
    return -1; // 返回無效ID，避免誤用
}

// 新增：安全的玩家ID推導函式，基於 current_player 指標
int get_current_player_id(game* g) {
    if (!g) {
        log_error("致命錯誤：空遊戲指標");
        return -1;
    }
    
    // 使用 now_turn_player_id 作為主要來源
    if (g->now_turn_player_id >= 0 && g->now_turn_player_id < 4) {
        log_debug("從 now_turn_player_id 取得玩家ID：%d", g->now_turn_player_id);
        return g->now_turn_player_id;
    }
    
    log_error("致命錯誤：now_turn_player_id 超出範圍：%d", g->now_turn_player_id);
    return -1;
}

// 新增：取得對手玩家ID（修復至純之毒機制）
int get_opponent_player_id(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) {
        log_error("致命錯誤：無效參數 get_opponent_player_id (player_id=%d)", player_id);
        return -1;
    }
    
    // 1v1 模式：對手是 1-player_id
    if (g->playerMode == 0) {
        int opponent_id = 1 - player_id;
        if (opponent_id >= 0 && opponent_id < 2) {
            return opponent_id;
        }
    }
    
    log_error("致命錯誤：無法計算對手ID，player_id=%d, mode=%d", player_id, g->playerMode);
    return -1;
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
            snprintf(effect.description, sizeof(effect.description), "能量護盾反擊");
            break;
            
        case 15: // 電流護罩
            effect.effect_type = EFFECT_DEFENSE_COUNTER;
            effect.value = 4;
            effect.range = 2;
            snprintf(effect.description, sizeof(effect.description), "電流護罩反擊");
            break;
            
        case 16: // 終極護罩
            effect.effect_type = EFFECT_DEFENSE_COUNTER;
            effect.value = 6;
            effect.range = 3;
            snprintf(effect.description, sizeof(effect.description), "終極護罩反擊");
            break;
            
        case 45: // 白日夢魘
            effect.effect_type = EFFECT_DAMAGE_DRAW;
            effect.value = 6; // 最多6張
            snprintf(effect.description, sizeof(effect.description), "白日夢魘受傷抽牌");
            break;
            
        case 78: // 頓悟的決心
            effect.effect_type = EFFECT_RANGE_CHECK;
            effect.value = 4; // 造成4點傷害
            effect.range = 4; // 射程4檢查
            snprintf(effect.description, sizeof(effect.description), "頓悟的決心射程檢查");
            break;
            
        case 79: // 痛徹的淨化
            effect.effect_type = EFFECT_RANGE_CHECK;
            effect.value = 6; // 造成6點傷害
            effect.range = 4; // 射程4檢查
            snprintf(effect.description, sizeof(effect.description), "痛徹的淨化射程檢查");
            break;
            
        case 80: // 炙熱的竹刀
            effect.effect_type = EFFECT_IMMUNITY;
            effect.value = 1; // 免疫標記
            snprintf(effect.description, sizeof(effect.description), "炙熱的竹刀免疫");
            break;
            
        case 81: // 注定的審判
            effect.effect_type = EFFECT_DEFENSE_COMPARE;
            effect.value = 6; // 基礎防禦值
            snprintf(effect.description, sizeof(effect.description), "注定的審判防禦比較");
            break;
            
        case 82: // 躁動的血性
            effect.effect_type = EFFECT_POSITION_CONTROL;
            effect.value = 3; // 造成3點傷害
            snprintf(effect.description, sizeof(effect.description), "躁動的血性位置控制");
            break;
            
        case 122: case 123: case 124: // 各種之網
            effect.effect_type = EFFECT_ENERGY_TAX;
            effect.value = card_id - 121; // 1-3枚TOKEN
            snprintf(effect.description, sizeof(effect.description), "命運之網能量稅收");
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
 * 註冊持續效果到狀態管理器 - 修復致命缺陷：正確的玩家ID計算和邊界檢查
 */
void register_persistent_effects(game* g, player* p, persistent_effect* effects, int count) {
    if (!g || !p || !effects) {
        log_error("致命錯誤：空指標傳入 register_persistent_effects");
        return;
    }
    
    if (count < 0 || count > 32) {
        log_error("致命錯誤：effect count 超出範圍：%d", count);
        return;
    }
    
    // 修復：使用正確的玩家ID推導機制
    int player_id = get_player_id_from_game(g, p);
    if (player_id < 0 || player_id >= 4) {
        log_error("致命錯誤：無效的玩家ID：%d", player_id);
        return;
    }
    
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    
    // 修復：加入邊界檢查防止陣列越界
    for (int i = 0; i < count && manager->effect_count < 32; i++) {
        manager->effects[manager->effect_count] = effects[i];
        manager->effect_count++;
        
        log_engine("註冊持續效果[P%d]：%s (剩餘%d回合)",
                   player_id, effects[i].description, effects[i].turns_remaining);
    }
    
    log_debug("玩家 %d 註冊了 %d 個持續效果，總計 %d 個",
              player_id, count, manager->effect_count);
}

/**
 * 觸發場區清理時的中毒牌移除至純之毒 - 修復致命缺陷：角色驗證和正確ID計算
 */
void trigger_pure_poison_for_removed_cards(game* g, player* snow_white, player* target, int poison_count) {
    if (!g || !snow_white || !target) {
        log_error("致命錯誤：空指標傳入 trigger_pure_poison_for_removed_cards");
        return;
    }
    
    if (poison_count <= 0) {
        log_debug("無中毒牌移除，跳過至純之毒觸發");
        return;
    }
    
    // 修復：驗證白雪公主角色（character == 1）
    if (snow_white->character != 1) {
        log_debug("玩家角色 %d 不是白雪公主，跳過至純之毒觸發", snow_white->character);
        return;
    }
    
    // 修復：使用正確的玩家ID推導機制
    int snow_white_id = get_player_id_from_game(g, snow_white);
    if (snow_white_id < 0 || snow_white_id >= 4) {
        log_error("致命錯誤：無效的白雪公主玩家ID：%d", snow_white_id);
        return;
    }
    
    if (!g_player_extensions[snow_white_id].pure_poison_active) {
        log_debug("白雪公主[P%d]至純之毒未啟用", snow_white_id);
        return;
    }
    
    int stacks = g_player_extensions[snow_white_id].pure_poison_stacks;
    if (stacks <= 0) {
        log_debug("白雪公主[P%d]至純之毒堆疊數無效：%d", snow_white_id, stacks);
        return;
    }
    
    int total_damage = poison_count * stacks;
    target->life -= total_damage;
    if (target->life < 0) target->life = 0;
    
    log_engine("至純之毒觸發（場區清理）[P%d→目標]：%d張中毒牌 × %d層 = %d點失血",
               snow_white_id, poison_count, stacks, total_damage);
}

/**
 * 通用的棄牌堆新增監聽器（用於即時至純之毒觸發）- 修復致命缺陷
 */
void add_to_graveyard_with_poison_check(game* g, player* owner, player* snow_white, int card_id) {
    if (!g || !owner) {
        log_error("致命錯誤：空指標傳入 add_to_graveyard_with_poison_check");
        return;
    }
    
    // 先新增到棄牌堆
    pushbackVector(&owner->graveyard, card_id);
    
    // 檢查是否為中毒牌並觸發至純之毒
    if (card_id >= 131 && card_id <= 133 && snow_white) {
        // 修復：驗證白雪公主角色
        if (snow_white->character != 1) {
            log_debug("玩家角色 %d 不是白雪公主，跳過即時至純之毒", snow_white->character);
            return;
        }
        
        // 修復：正確計算白雪公主ID
        int snow_white_id = get_player_id_from_game(g, snow_white);
        if (snow_white_id < 0 || snow_white_id >= 4) {
            log_error("致命錯誤：無效的白雪公主玩家ID：%d", snow_white_id);
            return;
        }
        
        if (g_player_extensions[snow_white_id].pure_poison_active) {
            int damage = g_player_extensions[snow_white_id].pure_poison_stacks;
            if (damage > 0) {
                owner->life -= damage;
                if (owner->life < 0) owner->life = 0;
                
                log_engine("至純之毒觸發（即時）[P%d]：中毒牌%d進入棄牌堆，造成%d點失血",
                           snow_white_id, card_id, damage);
            }
        }
    }
}

/**
 * 啟用白雪公主至純之毒狀態 - 修復致命缺陷
 */
void activate_pure_poison(game* g, player* p, int stacks) {
    if (!g || !p) {
        log_error("致命錯誤：空指標傳入 activate_pure_poison");
        return;
    }
    
    // 修復：驗證白雪公主角色
    if (p->character != 1) {
        log_error("致命錯誤：嘗試對非白雪公主角色 %d 啟用至純之毒", p->character);
        return;
    }
    
    if (stacks <= 0) {
        log_error("致命錯誤：無效的至純之毒堆疊數：%d", stacks);
        return;
    }
    
    // 修復：正確計算玩家ID
    int player_id = get_player_id_from_game(g, p);
    if (player_id < 0 || player_id >= 4) {
        log_error("致命錯誤：無效的玩家ID：%d", player_id);
        return;
    }
    
    g_player_extensions[player_id].pure_poison_active = true;
    g_player_extensions[player_id].pure_poison_stacks = stacks;
    log_engine("白雪公主[P%d]啟用至純之毒：%d層堆疊", player_id, stacks);
}

/**
 * 清理已過期的持續效果 - 修復致命缺陷
 */
void cleanup_expired_effects(game* g, player* p) {
    if (!g || !p) {
        log_error("致命錯誤：空指標傳入 cleanup_expired_effects");
        return;
    }
    
    // 修復：正確計算玩家ID
    int player_id = get_player_id_from_game(g, p);
    if (player_id < 0 || player_id >= 4) {
        log_error("致命錯誤：無效的玩家ID：%d", player_id);
        return;
    }
    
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
    
    int removed_count = manager->effect_count - write_index;
    manager->effect_count = write_index;
    
    if (removed_count > 0) {
        log_debug("玩家 %d 清理了 %d 個過期的持續效果", player_id, removed_count);
    }
}

/**
 * 處理回合開始時的持續效果觸發 - 修復致命缺陷：二維距離計算
 */
void process_turn_start_persistent_effects(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) {
        log_error("致命錯誤：無效參數 process_turn_start_persistent_effects");
        return;
    }
    
    player* p = &g->players[player_id];
    
    // 修復：使用正確的對手ID計算機制
    int opponent_id = get_opponent_player_id(g, player_id);
    if (opponent_id < 0) {
        log_error("致命錯誤：無法取得對手ID，player_id=%d", player_id);
        return;
    }
    
    player* opponent = &g->players[opponent_id];
    persistent_effects_manager* manager = &g_player_extensions[player_id].persistent_effects;
    
    for (int i = 0; i < manager->effect_count; i++) {
        persistent_effect* effect = &manager->effects[i];
        
        if (!effect->active) continue;
        
        switch (effect->effect_type) {
            case EFFECT_DEFENSE_COUNTER:
                if (p->defense > 0) {
                    // 修復：使用二維距離計算取代一維距離
                    int dx = abs((int)p->locate[0] - (int)opponent->locate[0]);
                    int dy = abs((int)p->locate[1] - (int)opponent->locate[1]);
                    int distance = dx + dy; // 曼哈頓距離
                    
                    if (distance <= effect->range) {
                        opponent->life -= effect->value;
                        if (opponent->life < 0) opponent->life = 0;
                        log_engine("%s觸發[P%d→P%d]：距離%d≤%d，造成%d點傷害",
                                   effect->description, player_id, opponent_id,
                                   distance, effect->range, effect->value);
                    } else {
                        log_debug("%s未觸發：距離%d>%d", effect->description, distance, effect->range);
                    }
                }
                break;
                
            case EFFECT_RANGE_CHECK:
                {
                    // 修復：使用二維距離計算和正確的O值邏輯
                    int dx = abs((int)p->locate[0] - (int)opponent->locate[0]);
                    int dy = abs((int)p->locate[1] - (int)opponent->locate[1]);
                    int distance = dx + dy; // 曼哈頓距離
                    int o_value = calculate_o_value(effect->card_id);
                    int effective_range = effect->range - o_value;
                    
                    if (distance > effective_range) {
                        opponent->life -= effect->value;
                        if (opponent->life < 0) opponent->life = 0;
                        log_engine("%s觸發[P%d→P%d]：距離%d>有效射程%d(=%d-%d)，造成%d點傷害",
                                   effect->description, player_id, opponent_id,
                                   distance, effective_range, effect->range, o_value, effect->value);
                    } else {
                        log_debug("%s未觸發：距離%d≤有效射程%d", effect->description, distance, effective_range);
                    }
                }
                break;
                
            case EFFECT_DEFENSE_COMPARE:
                if (opponent->defense < p->defense) {
                    int damage = p->defense - opponent->defense;
                    opponent->life -= damage;
                    if (opponent->life < 0) opponent->life = 0;
                    log_engine("%s觸發[P%d→P%d]：防禦差值%d(=%d-%d)，造成傷害",
                               effect->description, player_id, opponent_id,
                               damage, p->defense, opponent->defense);
                }
                break;
                
            case EFFECT_POSITION_CONTROL:
                // 可選擇性觸發，需要UI支援
                log_engine("%s可觸發[P%d]：可移動對手並造成%d點傷害",
                           effect->description, player_id, effect->value);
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
            log_engine("持續效果結束[P%d]：%s", player_id, effect->description);
        }
    }
    
    // 修復：傳遞正確的參數給 cleanup_expired_effects
    cleanup_expired_effects(g, p);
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
 * 場區清理主函式 - 修復致命缺陷：完整的參數驗證和正確的函式呼叫
 */
void cleanup_play_area(game* g, int player_id, cleanup_phase_t phase) {
    if (!g || player_id < 0 || player_id >= 4) {
        log_error("致命錯誤：無效參數 cleanup_play_area (player_id=%d)", player_id);
        return;
    }
    
    player* p = &g->players[player_id];
    
    // 修復：使用正確的對手ID計算
    int opponent_id = get_opponent_player_id(g, player_id);
    if (opponent_id < 0) {
        log_error("致命錯誤：無法取得對手ID，player_id=%d", player_id);
        return;
    }
    
    player* opponent = &g->players[opponent_id];
    
    log_engine("開始場區清理[P%d] - 階段%d，場區大小%d",
               player_id, phase, p->usecards.SIZE);
    
    // 1. 掃描場區卡牌，分析持續效果
    persistent_effect new_effects[32];
    int new_effect_count = 0;
    int removed_poison_cards = 0;
    
    scan_play_area_for_effects(p, new_effects, &new_effect_count, &removed_poison_cards);
    
    // 2. 修復重大缺陷：將場區卡牌正確轉移到墓地（在清理之前）
    for (int i = 1; i <= p->usecards.SIZE; i++) {
        int card_id = p->usecards.array[i];
        // 將場區卡牌加入墓地並檢查中毒效果
        add_to_graveyard_with_poison_check(g, p, opponent, card_id);
        log_engine("場區卡牌轉移到墓地：玩家[P%d] 卡牌ID %d", player_id, card_id);
    }
    
    // 3. 執行場區清理（現在是安全的，因為卡牌已轉移到墓地）
    safe_vector_clear(&p->usecards, "場區清理");
    
    // 4. 修復：使用正確的 register_persistent_effects 參數
    register_persistent_effects(g, p, new_effects, new_effect_count);
    
    // 5. 修復：觸發至純之毒效果（傳遞正確的參數）
    if (removed_poison_cards > 0) {
        trigger_pure_poison_for_removed_cards(g, opponent, p, removed_poison_cards);
    }
    
    // 6. 記錄詳細清理日誌
    log_cleanup_details(player_id, new_effect_count, removed_poison_cards);
}

/* ============================================================================
 * 火柴女孩被動效果整合函數實作
 * ============================================================================ */

/**
 * 初始化火柴女孩被動效果系統
 * @param player_id 玩家ID
 */
void initialize_match_girl_effects(int player_id) {
    if (player_id < 0 || player_id >= 4) {
        log_error("Invalid player_id for match girl effects: %d", player_id);
        return;
    }
    
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 重設所有被動效果
    memset(&ext->match_girl_effects, 0, sizeof(ext->match_girl_effects));
    memset(&ext->match_deck_system, 0, sizeof(ext->match_deck_system));
    
    // 初始化火柴牌庫
    ext->match_deck_system.match_count = 12;
    for (int i = 0; i < 12; i++) {
        ext->match_deck_system.match_deck[i] = 134; // 火柴牌ID
    }
    ext->match_deck_system.match_deck_visible = true;
    ext->match_deck_system.matches_placed_this_turn = 0;
    
    log_engine("Successfully initialized match girl effects for player %d", player_id);
}

/**
 * 更新蛻變卡被動效果狀態
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID (163-168)
 * @param active 是否啟用
 */
void update_match_girl_metamorphosis_state(int player_id, int metamorphosis_id, bool active) {
    if (player_id < 0 || player_id >= 4) {
        log_error("Invalid player_id for metamorphosis state: %d", player_id);
        return;
    }
    
    player_extensions* ext = &g_player_extensions[player_id];
    int8_t value = active ? 1 : 0;
    
    switch (metamorphosis_id) {
        case 163: // 痛苦的儀式
            ext->match_girl_effects.painful_ritual_active = value;
            log_engine("Player %d: Painful Ritual (163) %s", player_id, active ? "activated" : "deactivated");
            break;
        case 164: // 放縱的渴望
            ext->match_girl_effects.indulgent_desire_active = value;
            log_engine("Player %d: Indulgent Desire (164) %s", player_id, active ? "activated" : "deactivated");
            break;
        case 165: // 魔鬼的凝視
            ext->match_girl_effects.devil_gaze_active = value;
            log_engine("Player %d: Devil's Gaze (165) %s", player_id, active ? "activated" : "deactivated");
            break;
        case 166: // 火焰的捉弄
            ext->match_girl_effects.flame_trickery_active = value;
            log_engine("Player %d: Flame Trickery (166) %s", player_id, active ? "activated" : "deactivated");
            break;
        case 167: // 欲望的捉弄
            ext->match_girl_effects.desire_trickery_active = value;
            log_engine("Player %d: Desire Trickery (167) %s", player_id, active ? "activated" : "deactivated");
            break;
        case 168: // 命運的捉弄
            ext->match_girl_effects.fate_trickery_active = value;
            log_engine("Player %d: Fate Trickery (168) %s", player_id, active ? "activated" : "deactivated");
            break;
        default:
            log_error("Unknown metamorphosis ID: %d", metamorphosis_id);
            break;
    }
}

/**
 * 觸發火柴女孩被動效果
 * @param g 遊戲狀態
 * @param player_id 玩家ID
 * @param trigger_type 觸發類型
 * @param target_id 目標ID
 */
void trigger_match_girl_passive_effects(game* g, int player_id, int trigger_type, int target_id) {
    if (!g || player_id < 0 || player_id >= 4) {
        log_error("Invalid parameters for trigger_match_girl_passive_effects");
        return;
    }
    
    player_extensions* ext = &g_player_extensions[player_id];
    
    switch (trigger_type) {
        case 1: // 攻擊觸發
            if (ext->match_girl_effects.painful_ritual_active) {
                log_engine("Triggering Painful Ritual passive effect for player %d", player_id);
                // 這裡會調用具體的蛻變效果函數
            }
            break;
        case 2: // 防禦觸發
            if (ext->match_girl_effects.indulgent_desire_active) {
                log_engine("Triggering Indulgent Desire passive effect for player %d", player_id);
                // 這裡會調用具體的蛻變效果函數
            }
            break;
        case 3: // 受傷觸發
            if (ext->match_girl_effects.devil_gaze_active) {
                log_engine("Triggering Devil's Gaze passive effect for player %d", player_id);
                // 這裡會調用具體的蛻變效果函數
            }
            break;
        default:
            log_debug("Unknown trigger type: %d", trigger_type);
            break;
    }
}

/**
 * 檢查火柴使用限制
 * @param player_id 玩家ID
 * @param match_use_type 火柴使用類型
 * @return 是否可以使用
 */
bool check_match_restriction(int player_id, int match_use_type) {
    if (player_id < 0 || player_id >= 4) {
        return true; // 預設允許
    }
    
    // 檢查是否有其他火柴女孩玩家限制此玩家的火柴使用
    for (int i = 0; i < 4; i++) {
        if (i == player_id) continue; // 跳過自己
        
        player_extensions* ext = &g_player_extensions[i];
        
        switch (match_use_type) {
            case 0: // 攻擊使用
                if (ext->match_girl_effects.flame_trickery_active) {
                    log_engine("Player %d cannot use match as attack due to Flame Trickery from player %d", player_id, i);
                    return false;
                }
                break;
            case 1: // 防禦使用
                if (ext->match_girl_effects.desire_trickery_active) {
                    log_engine("Player %d cannot use match as defense due to Desire Trickery from player %d", player_id, i);
                    return false;
                }
                break;
            case 2: // 移動使用
                if (ext->match_girl_effects.fate_trickery_active) {
                    log_engine("Player %d cannot use match as move due to Fate Trickery from player %d", player_id, i);
                    return false;
                }
                break;
        }
    }
    
    return true; // 沒有限制
}

// init_match_deck is implemented in matchGirl_functions.c

/**
 * 檢查目標是否相鄰
 * @param g 遊戲狀態
 * @param player_id 玩家ID
 * @param target_id 目標ID
 * @return 是否相鄰
 */
bool is_target_adjacent(game* g, int player_id, int target_id) {
    if (!g || player_id >= 4 || target_id >= 4 || player_id < 0 || target_id < 0) {
        return false;
    }
    
    // 使用 locate[0] 作為主要位置座標
    int player_pos = g->players[player_id].locate[0];
    int target_pos = g->players[target_id].locate[0];
    
    // 簡單的相鄰檢查：位置差距為1
    int distance = abs(player_pos - target_pos);
    bool adjacent = (distance == 1);
    
    log_debug("Adjacency check: Player %d (pos %d) to Player %d (pos %d) = %s", 
              player_id, player_pos, target_id, target_pos, adjacent ? "adjacent" : "not adjacent");
    
    return adjacent;
}

/**
 * 從火柴牌庫放置火柴到對手牌庫頂
 * @param g 遊戲狀態
 * @param match_girl_id 火柴女孩ID
 * @param target_id 目標玩家ID
 * @param count 火柴數量
 * @return 實際放置的火柴數量
 */
int place_match_to_opponent_deck(game* g, int match_girl_id, int target_id, int count) {
    if (!g || match_girl_id >= 4 || target_id >= 4 || match_girl_id < 0 || target_id < 0) {
        log_error("Invalid parameters for place_match_to_opponent_deck");
        return 0;
    }
    
    player_extensions* ext = &g_player_extensions[match_girl_id];
    player* target = &g->players[target_id];
    
    // 檢查相鄰條件
    if (!is_target_adjacent(g, match_girl_id, target_id)) {
        log_engine("Target not adjacent, cannot place matches");
        return 0;
    }
    
    // 檢查每回合限制
    if (ext->match_deck_system.matches_placed_this_turn >= 1) {
        log_engine("Already placed match this turn");
        return 0;
    }
    
    // 計算實際放置數量
    int actual_count = (count < ext->match_deck_system.match_count) ? 
                       count : ext->match_deck_system.match_count;
    
    if (actual_count <= 0) {
        log_engine("No matches available to place");
        return 0;
    }
    
    // 執行放置 - 使用 pushbackVector 而不是 vector_insert
    for (int i = 0; i < actual_count; i++) {
        pushbackVector(&target->deck, 134);
        ext->match_deck_system.match_count--;
    }
    
    ext->match_deck_system.matches_placed_this_turn += actual_count;
    log_engine("Placed %d matches to player %d's deck", actual_count, target_id);
    
    return actual_count;
}

/**
 * 重設回合計數器
 * @param player_id 玩家ID
 */
void reset_turn_counters(int player_id) {
    if (player_id < 0 || player_id >= 4) {
        return;
    }
    
    player_extensions* ext = &g_player_extensions[player_id];
    ext->match_deck_system.matches_placed_this_turn = 0;
    
    log_debug("Reset turn counters for player %d", player_id);
}