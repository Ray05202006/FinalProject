#include "game_engine.h"
#include "energy_system.h"
#include "../util/card.h"
#include "../util/card_data.h"

// Card effect implementations
void use_skill_card(player* p, int32_t card_id) {
    if (!p) return;
    
    printf("[CARD] Player using skill card %d\n", card_id);
    
    // Remove from hand and add to used cards
    for (uint32_t i = 0; i < p->hand.SIZE; i++) {
        if (p->hand.array[i] == card_id) {
            // Remove from hand
            for (uint32_t j = i; j < p->hand.SIZE - 1; j++) {
                p->hand.array[j] = p->hand.array[j + 1];
            }
            p->hand.SIZE--;
            
            // Add to used cards
            pushbackVector(&p->usecards, card_id);
            break;
        }
    }
}

void use_basic_card(player* p, int32_t card_id) {
    if (!p) return;
    
    printf("[CARD] Player using basic card %d\n", card_id);
    
    // Remove from hand and add to used cards
    for (uint32_t i = 0; i < p->hand.SIZE; i++) {
        if (p->hand.array[i] == card_id) {
            // Remove from hand
            for (uint32_t j = i; j < p->hand.SIZE - 1; j++) {
                p->hand.array[j] = p->hand.array[j + 1];
            }
            p->hand.SIZE--;
            
            // Add to used cards
            pushbackVector(&p->usecards, card_id);
            break;
        }
    }
}

// 更新後的基本牌使用函數，整合能量系統
void use_basic_card_with_energy(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    
    // 先使用原有的基本牌邏輯
    use_basic_card(p, card_id);
    
    // 然後處理能量獲得
    handle_basic_card_energy_gain(g, player_id, card_id);
    
    // 處理特殊角色效果
    if (p->character == 7) { // 火柴女孩
        // 檢查是否為火柴牌，如果是則給予額外能量
        handle_match_card_effect(g, player_id);
    }
    
    // 處理觸手位置能量獎勵
    handle_tentacle_energy_bonus(g, player_id);
}

void shuffle_poison_cards(player* p) {
    if (!p) return;
    
    printf("[CARD] Shuffling poison cards for Snow White\n");
    
    // Snow White specific poison shuffling
    if (p->character == 1) { // Snow White
        clearVector(&p->snowWhite.remindPosion);
    }
}

// Helper functions for card values - now using real card data
int get_card_attack_value(int32_t card_id) {
    return get_card_attack_value_real(card_id);
}

int get_card_defense_value(int32_t card_id) {
    return get_card_defense_value_real(card_id);
}

int get_card_move_value(int32_t card_id) {
    return get_card_move_value_real(card_id);
}
// ========== Energy-Related Card Effects ==========

// 處理基本牌使用的能量獲得
void handle_basic_card_energy_gain(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4 || card_id <= 0) return;
    
    // 獲取卡牌數值來決定能量獲得量
    int attack_value = get_card_attack_value(card_id);
    int defense_value = get_card_defense_value(card_id);
    int move_value = get_card_move_value(card_id);
    
    // 根據卡牌類型處理能量獲得
    if (attack_value > 0) {
        energy_handle_basic_card_use(g, player_id, card_id, (uint8_t)attack_value);
    } else if (defense_value > 0) {
        energy_handle_basic_card_use(g, player_id, card_id, (uint8_t)defense_value);
    } else if (move_value > 0) {
        energy_handle_basic_card_use(g, player_id, card_id, (uint8_t)move_value);
    }
}

// 火柴女孩特殊效果：火柴牌能量獲得
void handle_match_card_effect(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    
    // 只有火柴女孩(character 7)才有火柴牌特殊效果
    if (p->character == 7) {
        energy_handle_match_card_use(g, player_id);
        log_engine("Match card used by Match Girl (P%d), gained energy", player_id);
    }
}

// 火柴女孩特殊效果：回收火柴獲得能量
void handle_soul_weightless_effect(game* g, uint8_t player_id, uint8_t matches_recycled) {
    if (!g || player_id >= 4 || matches_recycled == 0) return;
    
    player* p = &g->players[player_id];
    
    // 只有火柴女孩(character 7)才有火柴回收效果
    if (p->character == 7) {
        uint8_t energy_gained = energy_handle_match_recycle(g, player_id, matches_recycled);
        log_engine("Match Girl (P%d) recycled %d matches, gained %d energy", 
                   player_id, matches_recycled, energy_gained);
    }
}

// 能量增強攻擊處理
void handle_energy_enhanced_attack(game* g, uint8_t player_id, uint8_t base_damage) {
    if (!g || player_id >= 4 || base_damage == 0) return;
    
    uint8_t enhancement = energy_calculate_attack_enhancement(g, player_id);
    if (enhancement > 0) {
        // 這裡應該觸發SPEND_ENERGY狀態讓玩家選擇是否使用能量增強
        // 暫時記錄可用的增強值
        log_engine("Player %d can enhance attack from %d to %d using energy", 
                   player_id, base_damage, base_damage + enhancement);
        
        // 在實際遊戲中，這會觸發用戶選擇是否消耗能量
        // 這裡先記錄到遊戲狀態中，讓狀態機處理
        g->totalDamage = base_damage; // 保存基礎傷害
    }
}

// Scheherazade命運TOKEN能量消耗處理
void handle_destiny_token_energy_cost(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4 || card_id <= 0) return;
    
    player* p = &g->players[player_id];
    
    // 只有Scheherazade(character 9)才有命運TOKEN效果
    if (p->character == 9) {
        uint8_t additional_cost = energy_calculate_destiny_token_cost(g, player_id, card_id);
        if (additional_cost > 0) {
            // 檢查是否有足夠能量支付額外消耗
            energy_validation_result result = energy_validate_cost(g, player_id, additional_cost, card_id);
            if (result.is_valid) {
                energy_spend(g, player_id, additional_cost, "Destiny Token cost");
            } else {
                log_engine("Scheherazade (P%d) insufficient energy for destiny token cost: %d", 
                           player_id, additional_cost);
            }
        }
    }
}

// 觸手系統能量獎勵處理
void handle_tentacle_energy_bonus(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    
    // 檢查玩家是否在觸手位置
    bool on_tentacle = false;
    uint8_t player_position = p->locate[0] + p->locate[1] * 3; // 假設3x3網格
    
    for (uint32_t i = 0; i < g->tentacle_TOKEN_locate.SIZE; i++) {
        if (g->tentacle_TOKEN_locate.array[i] == player_position) {
            on_tentacle = true;
            break;
        }
    }
    
    if (on_tentacle) {
        energy_handle_tentacle_bonus(g, player_id, true);
        log_engine("Player %d gained energy bonus for being on tentacle", player_id);
    }
}

// 處理技能牌的能量消耗驗證
bool validate_skill_card_energy_cost(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4 || card_id <= 0) return false;
    
    // 計算技能牌的能量消耗
    uint8_t base_cost = energy_calculate_card_cost(g, player_id, card_id);
    
    energy_validation_result result = energy_validate_cost(g, player_id, base_cost, card_id);
    
    if (!result.is_valid) {
        log_engine("Player %d cannot use skill card %d: %s (need %d, have %d)", 
                   player_id, card_id, result.error_reason, 
                   result.required_energy, result.available_energy);
        return false;
    }
    
    return true;
}

// 消耗技能牌的能量成本
bool consume_skill_card_energy_cost(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4 || card_id <= 0) return false;
    
    uint8_t base_cost = energy_calculate_card_cost(g, player_id, card_id);
    
    energy_validation_result result = energy_validate_cost(g, player_id, base_cost, card_id);
    
    if (result.is_valid && result.required_energy > 0) {
        return energy_spend(g, player_id, result.required_energy, "Skill card cost");
    }
    
    return result.is_valid;
}