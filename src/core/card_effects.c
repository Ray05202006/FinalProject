#include "game_engine.h"
#include "energy_system.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../character/redHood_functions.h"
#include "../character/snowWhite_functions.h"
#include "../character/sleepingBeauty_functions.h"
#include "../character/alice_functions.h"
#include "../character/mulan_functions.h"
#include "../character/kaguya_functions.h"
#include "../character/mermaid_functions.h"
#include "../character/matchGirl_functions.h"
#include "../character/dorothy_functions.h"
#include "../character/scheherazade_functions.h"

// ========== Universal Card Effect Framework ==========

/**
 * Execute any card effect based on card ID and player
 * @param g Game state pointer
 * @param player_id Player using the card
 * @param card_id Card being used
 * @param target_id Target player (if applicable)
 * @param additional_params Additional parameters for complex effects
 * @return Card effect execution result
 */
card_effect_result execute_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* additional_params) {
    card_effect_result result = {0};
    
    if (!g || player_id >= 4 || card_id <= 0) {
        result.error_message = "Invalid parameters";
        return result;
    }
    
    player* p = &g->players[player_id];
    card_type type = get_card_type(card_id);
    
    // First, validate and consume energy cost for skill cards
    if (type >= CARD_TYPE_SKILL_ATTACK && type <= CARD_TYPE_SPECIAL) {
        if (!validate_skill_card_energy_cost(g, player_id, card_id)) {
            result.error_message = "Insufficient energy";
            return result;
        }
        
        if (!consume_skill_card_energy_cost(g, player_id, card_id)) {
            result.error_message = "Failed to consume energy";
            return result;
        }
        
        result.energy_consumed = get_card_energy_cost(card_id);
    }
    
    // Route to appropriate handler based on card ID and character
    result.success = route_card_effect_to_character(g, player_id, card_id, target_id, additional_params, &result);
    
    return result;
}

/**
 * Route card effect to character-specific implementation
 * @param g Game state pointer
 * @param player_id Player using the card
 * @param card_id Card being used
 * @param target_id Target player
 * @param params Additional parameters
 * @param result Result structure to fill
 * @return Success status
 */
bool route_card_effect_to_character(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result) return false;
    
    player* p = &g->players[player_id];
    
    // Route based on character ID
    switch (p->character) {
        case 0: // Little Red Hood
            return execute_red_hood_card_effect(g, player_id, card_id, target_id, params, result);
        case 1: // Snow White
            return execute_snow_white_card_effect(g, player_id, card_id, target_id, params, result);
        case 2: // Sleeping Beauty
            return execute_sleeping_beauty_card_effect(g, player_id, card_id, target_id, params, result);
        // 暫時註釋掉未實現的角色功能
        // case 3: // Alice
        //     return execute_alice_card_effect(g, player_id, card_id, target_id, params, result);
        // case 4: // Mulan
        //     return execute_mulan_card_effect(g, player_id, card_id, target_id, params, result);
        // case 5: // Kaguya
        //     return execute_kaguya_card_effect(g, player_id, card_id, target_id, params, result);
        // case 6: // Mermaid
        //     return execute_mermaid_card_effect(g, player_id, card_id, target_id, params, result);
        // case 7: // Match Girl
        //     return execute_match_girl_card_effect(g, player_id, card_id, target_id, params, result);
        // case 8: // Dorothy
        //     return execute_dorothy_card_effect(g, player_id, card_id, target_id, params, result);
        // case 9: // Scheherazade
        //     return execute_scheherazade_card_effect(g, player_id, card_id, target_id, params, result);
        default:
            result->error_message = "Character not implemented yet";
            return false;
    }
}

/**
 * Execute card purchase with energy validation
 * @param g Game state pointer
 * @param player_id Player buying the card
 * @param card_id Card being purchased
 * @param supply_deck_type Type of supply deck
 * @return Success status
 */
bool execute_card_purchase(game* g, uint8_t player_id, int32_t card_id, uint8_t supply_deck_type) {
    if (!g || player_id >= 4 || card_id <= 0) {
        log_engine("[CARD_PURCHASE] Invalid parameters");
        return false;
    }
    
    // Validate energy cost for purchase
    if (!energy_can_afford_card(g, player_id, card_id)) {
        log_engine("[CARD_PURCHASE] Player %d cannot afford card %d", player_id, card_id);
        return false;
    }
    
    // Consume energy for purchase
    if (!energy_consume_card_purchase_cost(g, player_id, card_id)) {
        log_engine("[CARD_PURCHASE] Failed to consume energy for card %d", card_id);
        return false;
    }
    
    // Add card to player's discard pile
    player* p = &g->players[player_id];
    pushbackVector(&p->graveyard, card_id);
    
    // Handle metamorphosis unlock for skill decks
    card_type type = get_card_type(card_id);
    if (type >= CARD_TYPE_SKILL_ATTACK && type <= CARD_TYPE_SPECIAL) {
        handle_metamorphosis_unlock(g, player_id, supply_deck_type);
    }
    
    log_engine("[CARD_PURCHASE] Player %d successfully purchased card %d", player_id, card_id);
    return true;
}

/**
 * Handle metamorphosis card unlock when buying from skill decks
 * @param g Game state pointer
 * @param player_id Player who made the purchase
 * @param supply_deck_type Type of skill deck purchased from
 */
void handle_metamorphosis_unlock(game* g, uint8_t player_id, uint8_t supply_deck_type) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    
    // When buying from skill deck, next card (metamorphosis) unlocks to metamorphosis area
    // This is a simplified implementation - in real game, would need to track supply deck states
    log_engine("[METAMORPHOSIS] Player %d unlocked metamorphosis card from supply deck %d", 
               player_id, supply_deck_type);
    
    // Add appropriate metamorphosis card to player's metamorphosis vector
    // This would need more complex logic to determine which metamorphosis card to unlock
}

// ========== Original Card Effect Implementations ==========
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

// ========== Card Effect Validation and Consumption ==========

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

// ========== Sleeping Beauty Card Effect Implementation ==========

// Forward declarations for Sleeping Beauty helper functions
bool execute_sleeping_beauty_attack_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_sleeping_beauty_defense_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_sleeping_beauty_move_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_sleeping_beauty_special_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_sleeping_beauty_transformation(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

/**
 * Execute Sleeping Beauty card effects based on card ID
 * @param g Game state pointer
 * @param player_id Player using the card
 * @param card_id Card being used (35-46 for skills, 143-146 for transformations)
 * @param target_id Target player (for attack/move skills)
 * @param params Additional parameters (self_damage for attack skills)
 * @param result Result structure to fill
 * @return Success status
 */
bool execute_sleeping_beauty_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    if (p->character != 2) { // Must be Sleeping Beauty
        result->error_message = "Card can only be used by Sleeping Beauty";
        return false;
    }
    
    // Card ID routing for Sleeping Beauty
    if (card_id >= 35 && card_id <= 37) {
        // Attack Skills: Heart Tremor (35), Heart Fury (36), Heart Rage (37)
        return execute_sleeping_beauty_attack_skill(g, player_id, card_id, target_id, params, result);
    } else if (card_id >= 38 && card_id <= 40) {
        // Defense Skills: Burst Lock (38), Burst Bone (39), Burst Soul (40)
        return execute_sleeping_beauty_defense_skill(g, player_id, card_id, target_id, params, result);
    } else if (card_id >= 41 && card_id <= 43) {
        // Move Skills: Dark Touch (41), Dark Entangle (42), Dark Strangle (43)
        return execute_sleeping_beauty_move_skill(g, player_id, card_id, target_id, params, result);
    } else if (card_id >= 44 && card_id <= 46) {
        // Special Skills: Awaken Sleep (44), Day Nightmare (45), Blood Recast (46)
        return execute_sleeping_beauty_special_skill(g, player_id, card_id, target_id, params, result);
    } else if (card_id >= 143 && card_id <= 146) {
        // Transformation Cards: Bloodletting Therapy (143), Blood Sacrifice (144), Mental Barrier (145), Forced Treatment (146)
        return execute_sleeping_beauty_transformation(g, player_id, card_id, target_id, params, result);
    } else {
        result->error_message = "Invalid Sleeping Beauty card ID";
        return false;
    }
}

/**
 * Execute Sleeping Beauty attack skills with self-harm mechanics
 */
bool execute_sleeping_beauty_attack_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result) return false;
    
    // Get self-damage parameter (defaults to 0 if not provided)
    int self_damage = 0;
    if (params) {
        self_damage = *((int*)params);
    }
    
    // Validate range
    if (!is_target_in_range(g, target_id)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage_dealt = 0;
    switch (card_id) {
        case 35: // Heart Tremor - Range 1, Damage O, optional self-damage +1 for +damage
            damage_dealt = sleepingBeauty_mind_tremor(g, player_id, target_id, self_damage);
            break;
        case 36: // Heart Fury - Range 1, Damage 2×O, optional self-damage +2 for +damage
            damage_dealt = sleepingBeauty_mind_fury(g, player_id, target_id, self_damage);
            break;
        case 37: // Heart Rage - Range 1, Damage 3×O, optional self-damage +3 for +damage
            damage_dealt = sleepingBeauty_mind_rage(g, player_id, target_id, self_damage);
            break;
        default:
            result->error_message = "Invalid attack skill";
            return false;
    }
    
    result->damage_dealt = damage_dealt;
    result->success = true;
    log_engine("Sleeping Beauty P%d used attack skill %d, dealt %d damage (self-damage: %d)", 
               player_id, card_id, damage_dealt, self_damage);
    return true;
}

/**
 * Execute Sleeping Beauty defense skills with attack enhancement
 */
bool execute_sleeping_beauty_defense_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result) return false;
    
    int enhanced_attacks = 0;
    switch (card_id) {
        case 38: // Burst Lock - Next O+⬖ attacks get +1 damage
            enhanced_attacks = sleepingBeauty_explosive_lock(g, player_id);
            break;
        case 39: // Burst Bone - Next O+⬖ attacks get +2 damage
            enhanced_attacks = sleepingBeauty_explosive_bone(g, player_id);
            break;
        case 40: // Burst Soul - Next O+⬖ attacks get +3 damage
            enhanced_attacks = sleepingBeauty_explosive_soul(g, player_id);
            break;
        default:
            result->error_message = "Invalid defense skill";
            return false;
    }
    
    result->success = true;
    log_engine("Sleeping Beauty P%d used defense skill %d, enhanced next %d attacks", 
               player_id, card_id, enhanced_attacks);
    return true;
}

/**
 * Execute Sleeping Beauty move skills with pull mechanics
 */
bool execute_sleeping_beauty_move_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result) return false;
    
    // Validate range based on skill
    int required_range = (card_id == 41) ? 2 : (card_id == 42) ? 3 : 4;
    int distance = calculate_distance(g->players[player_id].locate[0], g->players[player_id].locate[1],
                                     g->players[target_id].locate[0], g->players[target_id].locate[1]);
    
    if (distance > required_range) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage_dealt = 0;
    switch (card_id) {
        case 41: // Dark Touch - Range 2, Damage O+⬖, pull opponent O grids
            damage_dealt = sleepingBeauty_dark_touch(g, player_id, target_id);
            break;
        case 42: // Dark Entangle - Range 3, Damage O+⬖, pull opponent O grids
            damage_dealt = sleepingBeauty_dark_entangle(g, player_id, target_id);
            break;
        case 43: // Dark Strangle - Range 4, Damage O+⬖, pull opponent O grids
            damage_dealt = sleepingBeauty_dark_strangle(g, player_id, target_id);
            break;
        default:
            result->error_message = "Invalid move skill";
            return false;
    }
    
    result->damage_dealt = damage_dealt;
    result->success = true;
    log_engine("Sleeping Beauty P%d used move skill %d, dealt %d damage and pulled target", 
               player_id, card_id, damage_dealt);
    return true;
}

/**
 * Execute Sleeping Beauty special skills with Awaken system
 */
bool execute_sleeping_beauty_special_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result) return false;
    
    switch (card_id) {
        case 44: // Awaken Sleep - Gain 3 Awaken tokens, enter awaken state if sleeping
            sleepingBeauty_awaken_sleep(g, player_id);
            result->success = true;
            log_engine("Sleeping Beauty P%d used Awaken Sleep, gained 3 awaken tokens", player_id);
            break;
            
        case 45: // Day Nightmare - Persistent effect for damage-triggered card draw
            sleepingBeauty_daymare(g, player_id);
            result->success = true;
            log_engine("Sleeping Beauty P%d used Day Nightmare, set persistent effect", player_id);
            break;
            
        case 46: // Blood Recast - Spend all Awaken tokens to heal 1 life per token
            {
                int healing = sleepingBeauty_blood_reforge(g, player_id);
                result->healing_done = healing;
                result->success = true;
                log_engine("Sleeping Beauty P%d used Blood Recast, healed %d life", player_id, healing);
            }
            break;
            
        default:
            result->error_message = "Invalid special skill";
            return false;
    }
    
    return true;
}

/**
 * Execute Sleeping Beauty transformation cards with passive effects
 */
bool execute_sleeping_beauty_transformation(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result) return false;
    
    switch (card_id) {
        case 143: // Bloodletting Therapy - Once per turn, lose 2/4/6 life for Lv1/2/3 basic card
            {
                int life_cost = params ? *((int*)params) : 2; // Default to 2 life
                int card_level = sleepingBeauty_bloodletting_therapy(g, player_id, life_cost);
                if (card_level > 0) {
                    result->success = true;
                    log_engine("Sleeping Beauty P%d used Bloodletting Therapy, lost %d life for Lv%d basic card", 
                               player_id, life_cost, card_level);
                } else {
                    result->error_message = "Bloodletting Therapy already used this turn or invalid life cost";
                    return false;
                }
            }
            break;
            
        case 144: // Blood Sacrifice - When dealing 2+/4+/6+ damage, retrieve attack card from graveyard
            {
                int damage_dealt = params ? *((int*)params) : 0;
                int success = sleepingBeauty_blood_sacrifice(g, player_id, damage_dealt);
                result->success = (success > 0);
                if (success) {
                    log_engine("Sleeping Beauty P%d used Blood Sacrifice, retrieved attack card from graveyard", player_id);
                } else {
                    result->error_message = "No suitable attack card in graveyard or insufficient damage";
                    return false;
                }
            }
            break;
            
        case 145: // Mental Barrier - When using move skill, gain defense equal to skill level
            {
                int skill_level = params ? *((int*)params) : 1;
                int defense_gained = sleepingBeauty_mental_barrier(g, player_id, skill_level);
                result->success = true;
                log_engine("Sleeping Beauty P%d used Mental Barrier, gained %d defense", player_id, defense_gained);
            }
            break;
            
        case 146: // Forced Treatment - Immediately heal 5 life, remove this card
            {
                int healing = sleepingBeauty_forced_healing(g, player_id);
                result->healing_done = healing;
                result->success = true;
                log_engine("Sleeping Beauty P%d used Forced Treatment, healed %d life", player_id, healing);
            }
            break;
            
        default:
            result->error_message = "Invalid transformation card";
            return false;
    }
    
    return true;
}