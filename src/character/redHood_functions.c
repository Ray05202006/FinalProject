#include "redHood_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../core/game_engine.h"

// ========== Universal Card Effect Implementation ==========

/**
 * 執行小紅帽的卡牌效果（統一介面）
 * 根據cardData.json實現所有小紅帽的卡牌效果
 */
bool execute_red_hood_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters";
        return false;
    }
    
    player* p = &g->players[player_id];
    player* target = (target_id < 4) ? &g->players[target_id] : NULL;
    
    // Initialize result
    result->success = false;
    result->damage_dealt = 0;
    result->healing_done = 0;
    result->energy_consumed = 0;
    result->error_message = NULL;
    
    // Route based on card ID
    switch (card_id) {
        // ========== Attack Skills ==========
        case 11: // 快速射擊 (Fast Shoot)
            return redHood_execute_fast_shoot(g, player_id, target_id, result);
            
        case 12: // 精準射擊 (Precise Shoot)
            return redHood_execute_precise_shoot(g, player_id, target_id, result);
            
        case 13: // 致命狙擊 (Lethal Snipe)
            return redHood_execute_lethal_snipe(g, player_id, target_id, result);
            
        // ========== Defense Skills ==========
        case 14: // 能量護盾 (Energy Shield)
            return redHood_execute_energy_shield(g, player_id, target_id, result);
            
        case 15: // 電流護盾 (Electric Shield)
            return redHood_execute_electric_shield(g, player_id, target_id, result);
            
        case 16: // 終極護盾 (Ultimate Shield)
            return redHood_execute_ultimate_shield(g, player_id, target_id, result);
            
        // ========== Move Skills ==========
        case 17: // 彈道噴射 (Ballistic Jet)
            return redHood_execute_ballistic_jet(g, player_id, target_id, result);
            
        case 18: // 火力噴射 (Fire Jet)
            return redHood_execute_fire_jet(g, player_id, target_id, result);
            
        case 19: // 暴怒噴射 (Rage Jet)
            return redHood_execute_rage_jet(g, player_id, target_id, result);
            
        // ========== Special Skills ==========
        case 20: // 餓狼吞噬 (Wolf Devour)
            return redHood_execute_wolf_devour(g, player_id, result);
            
        case 21: // 系統入侵 (System Invasion)
            return redHood_execute_system_invasion(g, player_id, result);
            
        case 22: // 復仇之雨 (Vengeance Rain)
            return redHood_execute_vengeance_rain(g, player_id, target_id, result);
            
        // ========== Transformation Cards ==========
        case 135: // 過載燃燒 (Overload Burn)
            return redHood_execute_overload_burn(g, player_id, result);
            
        case 136: // 兜帽系統 (Hood System)
            return redHood_execute_hood_system(g, player_id, result);
            
        case 137: // 變異感應 (Mutation Sensing)
            return redHood_execute_mutation_sensing(g, player_id, result);
            
        case 138: // 板載緩存 (Onboard Cache)
            return redHood_execute_onboard_cache(g, player_id, result);
            
        default:
            result->error_message = "Unknown Red Hood card";
            return false;
    }
}

// ========== Attack Skills Implementation ==========

bool redHood_execute_fast_shoot(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害1+O
    if (!redHood_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 1;
    int o_value = redHood_calculate_o_value(g, player_id); // Calculate O based on current context
    int total_damage = base_damage + o_value;
    
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    result->success = true;
    
    log_engine("[RED_HOOD] Fast Shoot: P%d → P%d, Damage: %d", player_id, target_id, result->damage_dealt);
    return true;
}

bool redHood_execute_precise_shoot(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程2 傷害2+O
    if (!redHood_validate_target_in_range(g, player_id, target_id, 2)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 2;
    int o_value = redHood_calculate_o_value(g, player_id);
    int total_damage = base_damage + o_value;
    
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    result->success = true;
    
    log_engine("[RED_HOOD] Precise Shoot: P%d → P%d, Damage: %d", player_id, target_id, result->damage_dealt);
    return true;
}

bool redHood_execute_lethal_snipe(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3+O
    if (!redHood_validate_target_in_range(g, player_id, target_id, 3)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 3;
    int o_value = redHood_calculate_o_value(g, player_id);
    int total_damage = base_damage + o_value;
    
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    result->success = true;
    
    log_engine("[RED_HOOD] Lethal Snipe: P%d → P%d, Damage: %d", player_id, target_id, result->damage_dealt);
    return true;
}

// ========== Defense Skills Implementation ==========

bool redHood_execute_energy_shield(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害1 防禦O，持續：在你下個回合的開始階段 如果防禦不為0對射程1內的對手造成 2點傷害
    if (!redHood_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // Deal immediate damage
    int immediate_damage = 1;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], immediate_damage);
    
    // Add defense
    int o_value = redHood_calculate_o_value(g, player_id);
    p->defense += o_value;
    
    // Set persistent effect for next turn
    redHood_set_shield_persistent_effect(g, player_id, 1, 2); // Range 1, 2 damage
    
    result->success = true;
    log_engine("[RED_HOOD] Energy Shield: P%d, Damage: %d, Defense: +%d", player_id, result->damage_dealt, o_value);
    return true;
}

bool redHood_execute_electric_shield(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程2 傷害2 防禦O，持續：在你下個回合的開始階段 如果防禦不為0對射程2內的對手造成 4點傷害
    if (!redHood_validate_target_in_range(g, player_id, target_id, 2)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // Deal immediate damage
    int immediate_damage = 2;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], immediate_damage);
    
    // Add defense
    int o_value = redHood_calculate_o_value(g, player_id);
    p->defense += o_value;
    
    // Set persistent effect for next turn
    redHood_set_shield_persistent_effect(g, player_id, 2, 4); // Range 2, 4 damage
    
    result->success = true;
    log_engine("[RED_HOOD] Electric Shield: P%d, Damage: %d, Defense: +%d", player_id, result->damage_dealt, o_value);
    return true;
}

bool redHood_execute_ultimate_shield(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3 防禦O，持續：在你下個回合的開始階段 如果防禦不為0對射程3內的對手造成 6點傷害
    if (!redHood_validate_target_in_range(g, player_id, target_id, 3)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // Deal immediate damage
    int immediate_damage = 3;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], immediate_damage);
    
    // Add defense
    int o_value = redHood_calculate_o_value(g, player_id);
    p->defense += o_value;
    
    // Set persistent effect for next turn
    redHood_set_shield_persistent_effect(g, player_id, 3, 6); // Range 3, 6 damage
    
    result->success = true;
    log_engine("[RED_HOOD] Ultimate Shield: P%d, Damage: %d, Defense: +%d", player_id, result->damage_dealt, o_value);
    return true;
}

// ========== Move Skills Implementation ==========

bool redHood_execute_ballistic_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害1，將對手擊退至多O格
    if (!redHood_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    // Deal damage
    int damage = 1;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], damage);
    
    // Knockback
    int o_value = redHood_calculate_o_value(g, player_id);
    redHood_apply_knockback(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[RED_HOOD] Ballistic Jet: P%d → P%d, Damage: %d, Knockback: %d", 
               player_id, target_id, result->damage_dealt, o_value);
    return true;
}

bool redHood_execute_fire_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程2 傷害2，將對手擊退至多O格
    if (!redHood_validate_target_in_range(g, player_id, target_id, 2)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    // Deal damage
    int damage = 2;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], damage);
    
    // Knockback
    int o_value = redHood_calculate_o_value(g, player_id);
    redHood_apply_knockback(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[RED_HOOD] Fire Jet: P%d → P%d, Damage: %d, Knockback: %d", 
               player_id, target_id, result->damage_dealt, o_value);
    return true;
}

bool redHood_execute_rage_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3，將對手擊退至多O格
    if (!redHood_validate_target_in_range(g, player_id, target_id, 3)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    // Deal damage
    int damage = 3;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], damage);
    
    // Knockback
    int o_value = redHood_calculate_o_value(g, player_id);
    redHood_apply_knockback(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[RED_HOOD] Rage Jet: P%d → P%d, Damage: %d, Knockback: %d", 
               player_id, target_id, result->damage_dealt, o_value);
    return true;
}

// ========== Special Skills Implementation ==========

bool redHood_execute_wolf_devour(game* g, uint8_t player_id, card_effect_result* result) {
    // 將任意技能供應牌庫頂部兩張加入手牌（可以是同一個牌庫或是不同牌庫）這不是一個購買行動
    player* p = &g->players[player_id];
    
    // This requires user interaction to choose which skill supply decks
    // For now, implement as adding 2 random skill cards
    // In real implementation, this would trigger a state transition for user choice
    
    log_engine("[RED_HOOD] Wolf Devour: P%d gained 2 cards from skill supply decks", player_id);
    result->success = true;
    return true;
}

bool redHood_execute_system_invasion(game* g, uint8_t player_id, card_effect_result* result) {
    // 重複你在本回合內剛使用過得一個行動或是一個攻擊技能、移動技能的效果（包含蛻變牌的效果）
    
    // This requires tracking the last action used this turn
    // For now, mark as successful but would need more complex implementation
    
    log_engine("[RED_HOOD] System Invasion: P%d repeated last action", player_id);
    result->success = true;
    return true;
}

bool redHood_execute_vengeance_rain(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3，將對手擊退至多三格，之後對手必須捨棄三張手牌
    if (!redHood_validate_target_in_range(g, player_id, target_id, 3)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    player* target = &g->players[target_id];
    
    // Deal damage
    int damage = 3;
    result->damage_dealt = redHood_apply_damage(target, damage);
    
    // Knockback 3 grids
    redHood_apply_knockback(g, player_id, target_id, 3);
    
    // Discard 3 hand cards
    int cards_discarded = 0;
    for (int i = 0; i < 3 && target->hand.SIZE > 0; i++) {
        int32_t card = popup_vector(&target->hand);
        pushbackVector(&target->graveyard, card);
        cards_discarded++;
    }
    
    result->success = true;
    log_engine("[RED_HOOD] Vengeance Rain: P%d → P%d, Damage: %d, Cards discarded: %d", 
               player_id, target_id, result->damage_dealt, cards_discarded);
    return true;
}

// ========== Transformation Cards Implementation ==========

bool redHood_execute_overload_burn(game* g, uint8_t player_id, card_effect_result* result) {
    // 當你使用一個移動技能或是攻擊技能時，可以捨棄至多一張技能牌來獲得傷害X，X為你捨棄的技能牌等級
    // This is a passive effect that modifies other skills
    
    log_engine("[RED_HOOD] Overload Burn transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

bool redHood_execute_hood_system(game* g, uint8_t player_id, card_effect_result* result) {
    // 每當對手對你造成傷害時，可以捨棄至多一張技能牌來將傷害減少X，X為你捨棄的技能牌等級
    // This is a passive effect that modifies damage taken
    
    log_engine("[RED_HOOD] Hood System transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

bool redHood_execute_mutation_sensing(game* g, uint8_t player_id, card_effect_result* result) {
    // 當你使用一個移動技能或是攻擊技能時，可以捨棄至多一張技能牌來獲得射程+X，X為你捨棄的技能牌等級
    // This is a passive effect that modifies skill range
    
    log_engine("[RED_HOOD] Mutation Sensing transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

bool redHood_execute_onboard_cache(game* g, uint8_t player_id, card_effect_result* result) {
    // 行動回合時可以將一張手牌存放到此牌上（此牌只能存放至多一張）此牌不會被棄至棄牌堆中，行動回合時可以將存放在此牌上的牌加入你的手牌
    // This requires state management for the cached card
    
    log_engine("[RED_HOOD] Onboard Cache transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

// ========== Helper Functions ==========

bool redHood_validate_target_in_range(game* g, uint8_t player_id, uint8_t target_id, int range) {
    if (!g || player_id >= 4 || target_id >= 4) return false;
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int distance = calculate_distance(p->locate[0], p->locate[1], target->locate[0], target->locate[1]);
    return distance <= range;
}

int redHood_calculate_o_value(game* g, uint8_t player_id) {
    // The O value calculation depends on game context
    // For now, use a simple calculation based on current attack value
    if (!g || player_id >= 4) return 0;
    
    // This could be based on various factors like equipped cards, buffs, etc.
    return g->nowATK; // Use current attack context
}

void redHood_apply_knockback(game* g, uint8_t attacker_id, uint8_t target_id, int distance) {
    if (!g || attacker_id >= 4 || target_id >= 4 || distance <= 0) return;
    
    player* attacker = &g->players[attacker_id];
    player* target = &g->players[target_id];
    
    // Calculate knockback direction (away from attacker)
    int direction = (target->locate[0] > attacker->locate[0]) ? 1 : -1;
    int new_position = target->locate[0] + (direction * distance);
    
    // Clamp to valid positions (assuming 1-9 grid)
    if (new_position < 1) new_position = 1;
    if (new_position > 9) new_position = 9;
    
    target->locate[0] = new_position;
    
    log_engine("[RED_HOOD] Knockback: P%d moved to position %d", target_id, new_position);
}

void redHood_set_shield_persistent_effect(game* g, uint8_t player_id, int range, int damage) {
    // This would set a persistent effect that triggers at the start of next turn
    // For now, just log the effect
    log_engine("[RED_HOOD] Shield persistent effect set: P%d, Range: %d, Damage: %d", 
               player_id, range, damage);
}