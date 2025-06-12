#include "energy_system.h"
#include "game_engine.h"
#include "../util/card_data.h"
#include <stdio.h>
#include <string.h>

// ========== 內部數據結構 ==========
typedef struct {
    uint8_t energy_spent_for_attack;    // 用於攻擊增強的能量
    uint8_t matches_recycled_this_turn; // 本回合回收的火柴數
    bool infinite_energy_active;        // 無限能量狀態
    uint8_t turn_energy_bonus;          // 回合能量獎勵
} player_energy_state;

// 支援最多4個玩家的能量狀態追蹤
static player_energy_state energy_states[4];
static bool energy_system_initialized = false;

// ========== 內部輔助函數 ==========
static uint8_t clamp_energy_to_limit(uint8_t energy) {
    return (energy > MAX_ENERGY_LIMIT) ? MAX_ENERGY_LIMIT : energy;
}

static bool is_valid_player_id(uint8_t player_id) {
    return player_id < 4;
}

static void log_energy_event(game* g, uint8_t player_id, const char* event, uint8_t amount) {
    if (!g) return;
    
    // 使用遊戲引擎的日誌系統
    log_engine("Energy[P%d]: %s - Amount: %d, Current: %d", 
               player_id, event, amount, g->players[player_id].energy);
}

static uint8_t get_character_energy_modifier(uint8_t character_id, energy_source_type source) {
    // 根據角色和能量來源計算修正值
    switch (character_id) {
        case 7: // Match Girl
            if (source == ENERGY_SOURCE_MATCH_CARD) {
                return 1; // 火柴女孩的火柴牌額外獲得1點能量
            }
            break;
        default:
            break;
    }
    return 0;
}

// ========== 系統初始化 ==========
void energy_system_init() {
    if (energy_system_initialized) return;
    
    // 清空所有玩家的能量狀態
    memset(energy_states, 0, sizeof(energy_states));
    energy_system_initialized = true;
    
    log_engine("Energy system initialized");
}

void energy_system_cleanup() {
    if (!energy_system_initialized) return;
    
    memset(energy_states, 0, sizeof(energy_states));
    energy_system_initialized = false;
    
    log_engine("Energy system cleaned up");
}

// ========== 基礎能量操作 ==========
bool energy_gain(game* g, uint8_t player_id, uint8_t amount, energy_source_type source) {
    if (!g || !is_valid_player_id(player_id) || amount == 0) {
        return false;
    }
    
    player* p = &g->players[player_id];
    uint8_t modifier = get_character_energy_modifier(p->character, source);
    uint8_t total_gain = amount + modifier;
    
    // 應用能量上限
    uint8_t new_energy = clamp_energy_to_limit(p->energy + total_gain);
    uint8_t actual_gain = new_energy - p->energy;
    
    p->energy = new_energy;
    
    // 記錄事件
    const char* source_name = "Unknown";
    switch (source) {
        case ENERGY_SOURCE_ATTACK_CARD: source_name = "Attack Card"; break;
        case ENERGY_SOURCE_DEFENSE_CARD: source_name = "Defense Card"; break;
        case ENERGY_SOURCE_MOVE_CARD: source_name = "Move Card"; break;
        case ENERGY_SOURCE_MATCH_CARD: source_name = "Match Card"; break;
        case ENERGY_SOURCE_SPECIAL_EFFECT: source_name = "Special Effect"; break;
        case ENERGY_SOURCE_MATCH_RECYCLE: source_name = "Match Recycle"; break;
        case ENERGY_SOURCE_TENTACLE_BONUS: source_name = "Tentacle Bonus"; break;
    }
    
    log_energy_event(g, player_id, source_name, actual_gain);
    
    return actual_gain > 0;
}

bool energy_spend(game* g, uint8_t player_id, uint8_t amount, const char* reason) {
    if (!g || !is_valid_player_id(player_id) || amount == 0) {
        return false;
    }
    
    player* p = &g->players[player_id];
    
    if (p->energy < amount) {
        log_engine("Energy[P%d]: Insufficient energy for %s - Required: %d, Available: %d", 
                   player_id, reason ? reason : "action", amount, p->energy);
        return false;
    }
    
    p->energy -= amount;
    
    char event_desc[128];
    snprintf(event_desc, sizeof(event_desc), "Spent for %s", reason ? reason : "action");
    log_energy_event(g, player_id, event_desc, amount);
    
    return true;
}

uint8_t energy_get_current(game* g, uint8_t player_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return 0;
    }
    
    return g->players[player_id].energy;
}

bool energy_has_sufficient(game* g, uint8_t player_id, uint8_t required) {
    if (!g || !is_valid_player_id(player_id)) {
        return false;
    }
    
    return g->players[player_id].energy >= required;
}

// ========== 能量驗證系統 ==========
energy_validation_result energy_validate_cost(game* g, uint8_t player_id, uint8_t base_cost, int32_t card_id) {
    energy_validation_result result = {0};
    
    if (!g || !is_valid_player_id(player_id)) {
        result.error_reason = "Invalid player ID";
        return result;
    }
    
    player* p = &g->players[player_id];
    result.available_energy = p->energy;
    result.required_energy = base_cost;
    
    // 計算命運TOKEN額外消耗 (Scheherazade)
    if (p->character == 9 && card_id > 0) {
        result.additional_cost = energy_calculate_destiny_token_cost(g, player_id, card_id);
        result.required_energy += result.additional_cost;
    }
    
    result.is_valid = (result.available_energy >= result.required_energy);
    
    if (!result.is_valid) {
        result.error_reason = "Insufficient energy";
    }
    
    return result;
}

uint8_t energy_calculate_card_cost(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || !is_valid_player_id(player_id) || card_id <= 0) {
        return 0;
    }
    
    // 獲取卡牌的能量消耗
    int energy_cost = get_card_energy_cost(card_id);
    
    // 基本牌能量消耗為0，技能牌根據cardData.json的energy_cost
    if (energy_cost < 0) {
        log_engine("Warning: Invalid energy cost for card %d", card_id);
        return 0;
    }
    
    // 限制最大消耗值
    if (energy_cost > 255) {
        energy_cost = 255;
    }
    
    return (uint8_t)energy_cost;
}

uint8_t energy_calculate_destiny_token_cost(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || !is_valid_player_id(player_id) || card_id <= 0) {
        return 0;
    }
    
    player* p = &g->players[player_id];
    
    // 只有Scheherazade需要計算命運TOKEN消耗
    if (p->character != 9) {
        return 0;
    }
    
    // 根據命運TOKEN位置計算額外能量消耗
    // 這裡需要根據具體的命運TOKEN機制實作
    uint8_t additional_cost = 0;
    
    // 暫時的實作：每個命運TOKEN增加1點能量消耗
    if (p->scheherazade.destiny_TOKEN_locate.SIZE > 0) {
        additional_cost = (uint8_t)(p->scheherazade.destiny_TOKEN_locate.SIZE / 2);
    }
    
    return additional_cost;
}

// ========== 回合管理 ==========
void energy_turn_start(game* g, uint8_t player_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return;
    }
    
    // 回合開始時重置能量相關狀態
    energy_states[player_id].energy_spent_for_attack = 0;
    energy_states[player_id].matches_recycled_this_turn = 0;
    energy_states[player_id].turn_energy_bonus = 0;
    
    log_energy_event(g, player_id, "Turn started", 0);
}

void energy_turn_end(game* g, uint8_t player_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return;
    }
    
    // 回合結束時重置能量為0
    player* p = &g->players[player_id];
    uint8_t old_energy = p->energy;
    p->energy = ENERGY_RESET_VALUE;
    
    log_engine("Energy[P%d]: Turn ended - Energy reset from %d to %d", 
               player_id, old_energy, ENERGY_RESET_VALUE);
}

void energy_reset_player(game* g, uint8_t player_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return;
    }
    
    player* p = &g->players[player_id];
    p->energy = INITIAL_ENERGY;
    
    // 重置能量狀態
    memset(&energy_states[player_id], 0, sizeof(player_energy_state));
    
    log_energy_event(g, player_id, "Player reset", INITIAL_ENERGY);
}

// ========== 特殊效果處理 ==========
void energy_handle_basic_card_use(game* g, uint8_t player_id, int32_t card_id, uint8_t card_value) {
    if (!g || !is_valid_player_id(player_id) || card_value == 0) {
        return;
    }
    
    // 使用基本牌獲得對應數值的能量
    energy_source_type source = ENERGY_SOURCE_ATTACK_CARD; // 預設為攻擊牌
    
    // 根據卡牌類型確定能量來源
    // 這裡需要與卡牌系統整合來確定卡牌類型
    
    energy_gain(g, player_id, card_value, source);
}

void energy_handle_match_card_use(game* g, uint8_t player_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return;
    }
    
    // 火柴牌使用時給予1點能量
    energy_gain(g, player_id, MATCH_ENERGY_GAIN, ENERGY_SOURCE_MATCH_CARD);
}

uint8_t energy_handle_match_recycle(game* g, uint8_t player_id, uint8_t matches_recycled) {
    if (!g || !is_valid_player_id(player_id) || matches_recycled == 0) {
        return 0;
    }
    
    // 每回收一張火柴獲得1點能量
    uint8_t energy_gained = 0;
    for (uint8_t i = 0; i < matches_recycled; i++) {
        if (energy_gain(g, player_id, 1, ENERGY_SOURCE_MATCH_RECYCLE)) {
            energy_gained++;
        }
    }
    
    energy_states[player_id].matches_recycled_this_turn += matches_recycled;
    
    return energy_gained;
}

uint8_t energy_calculate_attack_enhancement(game* g, uint8_t player_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return 0;
    }
    
    uint8_t current_energy = energy_get_current(g, player_id);
    
    // 每3點能量可以增加1點攻擊力
    return current_energy / ENERGY_ATTACK_THRESHOLD;
}

bool energy_spend_for_attack_enhancement(game* g, uint8_t player_id, uint8_t enhancement_energy) {
    if (!g || !is_valid_player_id(player_id) || enhancement_energy == 0) {
        return false;
    }
    
    // 計算所需的能量 (每1點攻擊增強需要3點能量)
    uint8_t required_energy = enhancement_energy * ENERGY_ATTACK_THRESHOLD;
    
    if (energy_spend(g, player_id, required_energy, "attack enhancement")) {
        energy_states[player_id].energy_spent_for_attack += required_energy;
        
        log_engine("Energy[P%d]: Enhanced attack by %d using %d energy", 
                   player_id, enhancement_energy, required_energy);
        return true;
    }
    
    return false;
}

// ========== 角色特殊能力 ==========
void energy_handle_tentacle_bonus(game* g, uint8_t player_id, bool on_tentacle) {
    if (!g || !is_valid_player_id(player_id)) {
        return;
    }
    
    // 在觸手位置時獲得額外能量
    if (on_tentacle) {
        energy_gain(g, player_id, 1, ENERGY_SOURCE_TENTACLE_BONUS);
    }
}

void energy_handle_character_specific_effects(game* g, uint8_t player_id, uint8_t character_id) {
    if (!g || !is_valid_player_id(player_id)) {
        return;
    }
    
    // 根據角色ID處理特殊能量效果
    switch (character_id) {
        case 7: // Match Girl
            // 火柴女孩的特殊能量處理已在其他函數中實作
            break;
        case 9: // Scheherazade
            // Scheherazade的命運TOKEN能量消耗已在驗證函數中實作
            break;
        default:
            // 其他角色暫無特殊能量效果
            break;
    }
}

// ========== 卡牌購買能量系統 ==========

/**
 * 驗證購買卡牌的能量成本
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 要購買的卡牌ID
 * @return 驗證結果
 */
energy_validation_result energy_validate_card_purchase_cost(game* g, uint8_t player_id, int32_t card_id) {
    energy_validation_result result = {0};
    
    if (!g || !is_valid_player_id(player_id) || card_id <= 0) {
        result.error_reason = "Invalid parameters";
        return result;
    }
    
    player* p = &g->players[player_id];
    result.available_energy = p->energy;
    
    // 獲取卡牌購買成本
    int buy_cost = get_card_buy_cost(card_id);
    if (buy_cost < 0) {
        // 如果沒有buy_cost，使用energy_cost作為購買成本
        buy_cost = get_card_energy_cost(card_id);
    }
    
    result.required_energy = (buy_cost > 0 && buy_cost <= 255) ? (uint8_t)buy_cost : 0;
    
    // 計算Scheherazade命運TOKEN額外成本
    if (p->character == 9) {
        result.additional_cost = energy_calculate_destiny_token_cost(g, player_id, card_id);
        result.required_energy += result.additional_cost;
    }
    
    result.is_valid = (result.available_energy >= result.required_energy);
    
    if (!result.is_valid) {
        result.error_reason = "Insufficient energy for card purchase";
    }
    
    return result;
}

/**
 * 處理購買卡牌的能量消耗
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 購買的卡牌ID
 * @return 成功返回true，失敗返回false
 */
bool energy_consume_card_purchase_cost(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || !is_valid_player_id(player_id) || card_id <= 0) {
        return false;
    }
    
    energy_validation_result validation = energy_validate_card_purchase_cost(g, player_id, card_id);
    
    if (!validation.is_valid) {
        log_engine("Energy[P%d]: Cannot purchase card %d - %s (need %d, have %d)",
                   player_id, card_id, validation.error_reason,
                   validation.required_energy, validation.available_energy);
        return false;
    }
    
    if (validation.required_energy > 0) {
        char reason[64];
        snprintf(reason, sizeof(reason), "Purchase card %d", card_id);
        
        if (energy_spend(g, player_id, validation.required_energy, reason)) {
            log_engine("Energy[P%d]: Successfully purchased card %d for %d energy",
                       player_id, card_id, validation.required_energy);
            return true;
        }
    }
    
    return false;
}

/**
 * 檢查玩家是否可以購買指定卡牌
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @return 可以購買返回true，否則返回false
 */
bool energy_can_afford_card(game* g, uint8_t player_id, int32_t card_id) {
    energy_validation_result validation = energy_validate_card_purchase_cost(g, player_id, card_id);
    return validation.is_valid;
}