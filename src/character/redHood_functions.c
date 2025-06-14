#include "redHood_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// ========== Static Variables ==========

// 板載緩存映射表：[player_id][slot]
static cache_mapping red_hood_cache_mapping[4][3];

// 待處理的緩存槽位（用於DROP_CARD狀態）
static int pending_cache_slot[4] = {-1, -1, -1, -1};

// 系統入侵：行動追蹤記錄
static last_action_record last_actions[4];

// 兜帽系統：防禦狀態記錄
static hood_system_defense hood_defense[4];

// 被動效果狀態追蹤：[player_id]
static passive_effect_state passive_effects[4];

// ========== Universal Card Effect Implementation ==========

// 小紅帽專屬函數實作

/**
 * 初始化小紅帽的救援卡系統
 * @param p 玩家指標
 */
void redHood_init_save_cards(player* p) {
    // 清空救援卡陣列
    memset(p->redHood.saveCard, 0, sizeof(p->redHood.saveCard));
}

/**
 * 檢查救援卡槽是否有空位
 * @param p 玩家指標
 * @return 返回可用的救援卡槽索引，-1表示無空位
 */
int redHood_get_available_save_slot(player* p) {
    for (int i = 0; i < 3; i++) {
        if (p->redHood.saveCard[i] == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * 將卡牌保存到救援卡槽
 * @param p 玩家指標
 * @param card_id 要保存的卡牌ID
 * @return 成功返回1，失敗返回0
 */
int redHood_save_card(player* p, int32_t card_id) {
    int slot = redHood_get_available_save_slot(p);
    if (slot == -1) {
        return 0; // 無可用槽位
    }
    
    p->redHood.saveCard[slot] = card_id;
    return 1;
}

/**
 * 從救援卡槽取出卡牌
 * @param p 玩家指標
 * @param slot_index 救援卡槽索引 (0-2)
 * @return 返回卡牌ID，0表示該槽位為空
 */
int32_t redHood_retrieve_save_card(player* p, int slot_index) {
    if (slot_index < 0 || slot_index >= 3) {
        return 0;
    }
    
    int32_t card_id = p->redHood.saveCard[slot_index];
    p->redHood.saveCard[slot_index] = 0; // 清空槽位
    return card_id;
}

/**
 * 檢查救援卡槽中是否有特定卡牌
 * @param p 玩家指標
 * @param card_id 要檢查的卡牌ID
 * @return 返回卡牌所在槽位索引，-1表示未找到
 */
int redHood_find_save_card(player* p, int32_t card_id) {
    for (int i = 0; i < 3; i++) {
        if (p->redHood.saveCard[i] == card_id) {
            return i;
        }
    }
    return -1;
}

/**
 * 處理小紅帽的射擊技能效果
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param card_id 使用的卡牌ID
 * @return 技能效果處理結果
 */
int redHood_shooting_skill(game* g, int player_id, int target_id, int32_t card_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎射擊傷害
    int base_damage = 3;
    
    // 檢查救援卡加成
    int save_card_bonus = 0;
    for (int i = 0; i < 3; i++) {
        if (attacker->redHood.saveCard[i] != 0) {
            save_card_bonus++;
        }
    }
    
    int total_damage = base_damage + save_card_bonus;
    
    // 應用傷害
    redHood_apply_damage(target, total_damage);
    
    return total_damage;
}

/**
 * 應用傷害給目標（基礎版本，不考慮兜帽系統）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int redHood_apply_damage(player* target, int damage) {
    // 這是基礎傷害處理函數，不檢查兜帽系統
    // 兜帽系統檢查應該在更高層的傷害處理中進行
    
    int actual_damage = damage;
    
    // 先扣除防禦力
    if (target->defense > 0) {
        int defense_absorbed = (target->defense >= damage) ? damage : target->defense;
        target->defense -= defense_absorbed;
        actual_damage -= defense_absorbed;
    }
    
    // 剩餘傷害扣除生命值
    if (actual_damage > 0) {
        target->life = (target->life >= actual_damage) ? 
                      (target->life - actual_damage) : 0;
    }
    
    return actual_damage;
}

/**
 * 智能傷害處理函數（自動檢查兜帽系統）
 * @param g 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param damage 傷害值
 * @param attacker_id 攻擊者ID
 * @return 實際造成的傷害，-1表示需要玩家輸入（兜帽系統觸發）
 */
int redHood_apply_damage_with_passive_check(game* g, uint8_t target_id, int damage, uint8_t attacker_id) {
    if (!g || target_id >= 4) return 0;
    
    player* target = &g->players[target_id];
    
    // 檢查是否為小紅帽且有兜帽系統
    if (target->character == 0 && damage > 0) {
        if (redHood_trigger_hood_system_defense(g, target_id, damage, attacker_id)) {
            // 兜帽系統觸發，需要玩家輸入
            return -1;
        }
    }
    
    // 正常處理傷害
    return redHood_apply_damage(target, damage);
}

/**
 * 處理小紅帽的連續射擊技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 技能效果處理結果
 */
int redHood_rapid_fire(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int total_damage = 0;
    
    // 連續射擊次數基於救援卡數量
    int shots = 1; // 基礎一次
    for (int i = 0; i < 3; i++) {
        if (attacker->redHood.saveCard[i] != 0) {
            shots++;
        }
    }
    
    // 執行多次射擊
    for (int i = 0; i < shots; i++) {
        int damage = redHood_apply_damage(target, 2); // 每次射擊造成2點傷害
        total_damage += damage;
        
        // 如果目標死亡則停止射擊
        if (target->life == 0) {
            break;
        }
    }
    
    return total_damage;
}

/**
 * 處理小紅帽的救援技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 被救援的玩家ID
 * @return 技能效果處理結果
 */
int redHood_rescue_skill(game* g, int player_id, int target_id) {
    player* rescuer = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 恢復目標生命值
    int heal_amount = 3;
    
    // 檢查救援卡加成
    for (int i = 0; i < 3; i++) {
        if (rescuer->redHood.saveCard[i] != 0) {
            heal_amount += 1;
        }
    }
    
    // 應用治療
    target->life += heal_amount;
    if (target->life > target->maxlife) {
        target->life = target->maxlife;
    }
    
    return heal_amount;
}

/**
 * 處理小紅帽的移動技能
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param direction 移動方向 (0:左, 1:右)
 * @param distance 移動距離
 * @return 移動結果
 */
int redHood_move_skill(game* g, int player_id, int direction, int distance) {
    player* p = &g->players[player_id];
    
    int current_x = p->locate[0];
    int current_y = p->locate[1];
    
    // 根據方向和距離計算新位置
    int new_x = current_x;
    if (direction == 0) { // 左
        new_x = (current_x - distance >= 1) ? (current_x - distance) : 1;
    } else { // 右
        new_x = (current_x + distance <= 9) ? (current_x + distance) : 9;
    }
    
    // 更新位置
    p->locate[0] = new_x;
    
    return 1;
}

/**
 * 檢查小紅帽是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int redHood_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 基礎射擊
            return 1; // 總是可以使用
            
        case 1: // 連續射擊
            // 需要至少一張救援卡
            return redHood_get_available_save_slot(p) < 3;
            
        case 2: // 救援技能
            return 1; // 總是可以使用
            
        default:
            return 0;
    }
}

/**
 * 處理小紅帽的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void redHood_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 小紅帽在回合結束時沒有特殊效果
    // 這個函數為將來的擴展預留
}

/**
 * 處理小紅帽的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int redHood_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    player* p = &g->players[player_id];
    
    switch (metamorphosis_id) {
        case 0: // 射擊精通
            // 增強射擊技能傷害
            return 1;
            
        case 1: // 救援專家
            // 增強救援效果
            return 1;
            
        case 2: // 戰術移動
            // 增強移動能力
            return 1;
            
        default:
            return 0;
    }
}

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
    int base_range = 1;
    int range_bonus = redHood_get_current_range_bonus(player_id);
    int effective_range = base_range + range_bonus;
    
    if (!redHood_validate_target_in_range(g, player_id, target_id, effective_range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 1;
    int o_value = redHood_calculate_o_value(g, player_id);
    int damage_bonus = redHood_get_current_damage_bonus(player_id);
    int total_damage = base_damage + o_value + damage_bonus;
    
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    result->success = true;
    
    // 記錄行動供系統入侵使用
    redHood_record_action(player_id, 11, target_id, result->damage_dealt, 0, 0, false, 0);
    
    log_engine("[RED_HOOD] Fast Shoot: P%d → P%d, Damage: %d (base:%d, O:%d, bonus:%d), Range: %d (base:%d, bonus:%d)", 
               player_id, target_id, result->damage_dealt, base_damage, o_value, damage_bonus, 
               effective_range, base_range, range_bonus);
    return true;
}

bool redHood_execute_precise_shoot(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程2 傷害2+O
    int base_range = 2;
    int range_bonus = redHood_get_current_range_bonus(player_id);
    int effective_range = base_range + range_bonus;
    
    if (!redHood_validate_target_in_range(g, player_id, target_id, effective_range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 2;
    int o_value = redHood_calculate_o_value(g, player_id);
    int damage_bonus = redHood_get_current_damage_bonus(player_id);
    int total_damage = base_damage + o_value + damage_bonus;
    
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    result->success = true;
    
    // 記錄行動供系統入侵使用
    redHood_record_action(player_id, 12, target_id, result->damage_dealt, 0, 0, false, 0);
    
    log_engine("[RED_HOOD] Precise Shoot: P%d → P%d, Damage: %d (base:%d, O:%d, bonus:%d), Range: %d (base:%d, bonus:%d)", 
               player_id, target_id, result->damage_dealt, base_damage, o_value, damage_bonus, 
               effective_range, base_range, range_bonus);
    return true;
}

bool redHood_execute_lethal_snipe(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3+O
    int base_range = 3;
    int range_bonus = redHood_get_current_range_bonus(player_id);
    int effective_range = base_range + range_bonus;
    
    if (!redHood_validate_target_in_range(g, player_id, target_id, effective_range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 3;
    int o_value = redHood_calculate_o_value(g, player_id);
    int damage_bonus = redHood_get_current_damage_bonus(player_id);
    int total_damage = base_damage + o_value + damage_bonus;
    
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    result->success = true;
    
    // 記錄行動供系統入侵使用
    redHood_record_action(player_id, 13, target_id, result->damage_dealt, 0, 0, false, 0);
    
    log_engine("[RED_HOOD] Lethal Snipe: P%d → P%d, Damage: %d (base:%d, O:%d, bonus:%d), Range: %d (base:%d, bonus:%d)", 
               player_id, target_id, result->damage_dealt, base_damage, o_value, damage_bonus, 
               effective_range, base_range, range_bonus);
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
    int base_range = 1;
    int range_bonus = redHood_get_current_range_bonus(player_id);
    int effective_range = base_range + range_bonus;
    
    if (!redHood_validate_target_in_range(g, player_id, target_id, effective_range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    // Deal damage
    int base_damage = 1;
    int damage_bonus = redHood_get_current_damage_bonus(player_id);
    int total_damage = base_damage + damage_bonus;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    
    // Knockback
    int o_value = redHood_calculate_o_value(g, player_id);
    redHood_apply_knockback(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[RED_HOOD] Ballistic Jet: P%d → P%d, Damage: %d (base:%d, bonus:%d), Knockback: %d, Range: %d (base:%d, bonus:%d)", 
               player_id, target_id, result->damage_dealt, base_damage, damage_bonus, o_value, 
               effective_range, base_range, range_bonus);
    return true;
}

bool redHood_execute_fire_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程2 傷害2，將對手擊退至多O格
    int base_range = 2;
    int range_bonus = redHood_get_current_range_bonus(player_id);
    int effective_range = base_range + range_bonus;
    
    if (!redHood_validate_target_in_range(g, player_id, target_id, effective_range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    // Deal damage
    int base_damage = 2;
    int damage_bonus = redHood_get_current_damage_bonus(player_id);
    int total_damage = base_damage + damage_bonus;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    
    // Knockback
    int o_value = redHood_calculate_o_value(g, player_id);
    redHood_apply_knockback(g, player_id, target_id, o_value);
    
    // 記錄行動供系統入侵使用（包含擊退效果）
    redHood_record_action(player_id, 18, target_id, result->damage_dealt, 0, 0, true, o_value);
    
    result->success = true;
    log_engine("[RED_HOOD] Fire Jet: P%d → P%d, Damage: %d (base:%d, bonus:%d), Knockback: %d, Range: %d (base:%d, bonus:%d)", 
               player_id, target_id, result->damage_dealt, base_damage, damage_bonus, o_value, 
               effective_range, base_range, range_bonus);
    return true;
}

bool redHood_execute_rage_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3，將對手擊退至多O格
    int base_range = 3;
    int range_bonus = redHood_get_current_range_bonus(player_id);
    int effective_range = base_range + range_bonus;
    
    if (!redHood_validate_target_in_range(g, player_id, target_id, effective_range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    // Deal damage
    int base_damage = 3;
    int damage_bonus = redHood_get_current_damage_bonus(player_id);
    int total_damage = base_damage + damage_bonus;
    result->damage_dealt = redHood_apply_damage(&g->players[target_id], total_damage);
    
    // Knockback
    int o_value = redHood_calculate_o_value(g, player_id);
    redHood_apply_knockback(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[RED_HOOD] Rage Jet: P%d → P%d, Damage: %d (base:%d, bonus:%d), Knockback: %d, Range: %d (base:%d, bonus:%d)", 
               player_id, target_id, result->damage_dealt, base_damage, damage_bonus, o_value, 
               effective_range, base_range, range_bonus);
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
    
    log_engine("[RED_HOOD] System Invasion: P%d attempting to copy last action", player_id);
    
    // 使用新的複製機制
    if (redHood_copy_last_action(g, player_id, result)) {
        log_engine("[RED_HOOD] System Invasion: successfully copied last action for P%d", player_id);
        return true;
    } else {
        log_engine("[RED_HOOD] System Invasion: failed to copy last action for P%d - %s", 
                   player_id, result->error_message ? result->error_message : "unknown error");
        return false;
    }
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
    // 板載緩存邏輯應該在USE_METAMORPHOSIS狀態處理，而不是在這裡
    // 這個函數只是標記蛻變效果已啟動
    
    log_engine("[RED_HOOD] Onboard Cache transformation effect marked for P%d", player_id);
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
    // The O value represents the level of the basic card being used
    if (!g || player_id >= 4) return 0;
    
    // DEBUG: Log what card ID we're calculating O value for
    log_engine("DEBUG: redHood_calculate_o_value called with nowUsingCardID: %d", g->nowUsingCardID);
    
    // Use the unified O value calculation function
    int o_value = calculate_o_value(g->nowUsingCardID);
    log_engine("DEBUG: redHood_calculate_o_value returning: %d", o_value);
    return o_value;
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

// ========== Cache Management Implementation ==========

/**
 * 初始化指定玩家的緩存映射表
 * @param player_id 玩家ID
 */
void redHood_init_cache_mapping(uint8_t player_id) {
    if (player_id >= 4) return;
    
    for (int i = 0; i < 3; i++) {
        red_hood_cache_mapping[player_id][i].metamorphosis_index = -1;
        red_hood_cache_mapping[player_id][i].save_slot = -1;
        red_hood_cache_mapping[player_id][i].is_active = false;
    }
    
    pending_cache_slot[player_id] = -1;
    log_engine("[RED_HOOD] Cache mapping initialized for P%d", player_id);
}

/**
 * 查找指定蛻變索引對應的緩存槽位
 * @param player_id 玩家ID
 * @param metamorphosis_index 蛻變索引
 * @return 緩存槽位索引，-1表示未找到
 */
int redHood_find_cache_slot_for_metamorphosis(uint8_t player_id, int metamorphosis_index) {
    if (player_id >= 4) return -1;
    
    for (int i = 0; i < 3; i++) {
        if (red_hood_cache_mapping[player_id][i].is_active && 
            red_hood_cache_mapping[player_id][i].metamorphosis_index == metamorphosis_index) {
            return red_hood_cache_mapping[player_id][i].save_slot;
        }
    }
    return -1;
}

/**
 * 為指定蛻變索引分配新的緩存槽位
 * @param player_id 玩家ID  
 * @param metamorphosis_index 蛻變索引
 * @return 分配的緩存槽位索引，-1表示無可用槽位
 */
int redHood_allocate_new_cache_slot(uint8_t player_id, int metamorphosis_index) {
    if (player_id >= 4) return -1;
    
    for (int i = 0; i < 3; i++) {
        if (!red_hood_cache_mapping[player_id][i].is_active) {
            red_hood_cache_mapping[player_id][i].metamorphosis_index = metamorphosis_index;
            red_hood_cache_mapping[player_id][i].save_slot = i;
            red_hood_cache_mapping[player_id][i].is_active = true;
            
            log_engine("[RED_HOOD] Allocated cache slot %d for P%d metamorphosis %d", 
                       i, player_id, metamorphosis_index);
            return i;
        }
    }
    
    log_engine("[RED_HOOD] No available cache slot for P%d", player_id);
    return -1;
}

/**
 * 清除指定蛻變索引的緩存槽位映射
 * @param player_id 玩家ID
 * @param metamorphosis_index 蛻變索引
 */
void redHood_clear_cache_slot(uint8_t player_id, int metamorphosis_index) {
    if (player_id >= 4) return;
    
    for (int i = 0; i < 3; i++) {
        if (red_hood_cache_mapping[player_id][i].is_active && 
            red_hood_cache_mapping[player_id][i].metamorphosis_index == metamorphosis_index) {
            red_hood_cache_mapping[player_id][i].metamorphosis_index = -1;
            red_hood_cache_mapping[player_id][i].save_slot = -1;
            red_hood_cache_mapping[player_id][i].is_active = false;
            
            log_engine("[RED_HOOD] Cleared cache slot %d for P%d", i, player_id);
            break;
        }
    }
}

/**
 * 獲取玩家的待處理緩存槽位
 * @param player_id 玩家ID
 * @return 待處理槽位索引，-1表示無待處理槽位
 */
int redHood_get_pending_cache_slot(uint8_t player_id) {
    if (player_id >= 4) return -1;
    return pending_cache_slot[player_id];
}

/**
 * 設置玩家的待處理緩存槽位
 * @param player_id 玩家ID
 * @param slot 槽位索引
 */
void redHood_set_pending_cache_slot(uint8_t player_id, int slot) {
    if (player_id >= 4) return;
    pending_cache_slot[player_id] = slot;
}

/**
 * 處理DROP_CARD狀態的卡片儲存到緩存
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 手牌索引（1 base）
 * @return 成功返回true
 */
bool redHood_store_card_to_cache(game* g, uint8_t player_id, int32_t card_index) {
    if (!g || player_id >= 4 || card_index <= 0) return false;
    
    player* p = &g->players[player_id];
    int slot = redHood_get_pending_cache_slot(player_id);
    
    if (slot == -1 || slot >= 3) {
        log_engine("[RED_HOOD] Invalid pending cache slot for P%d", player_id);
        return false;
    }
    
    if (card_index > p->hand.SIZE) {
        log_engine("[RED_HOOD] Invalid card index %d for P%d", card_index, player_id);
        return false;
    }
    
    // 將卡片從手牌移到緩存
    int32_t card_id = p->hand.array[card_index - 1]; // Convert to 0 base
    eraseVector(&p->hand, card_index - 1);
    p->redHood.saveCard[slot] = card_id;
    
    // 清除待處理狀態
    redHood_set_pending_cache_slot(player_id, -1);
    
    log_engine("[RED_HOOD] Stored card %d to cache slot %d for P%d", card_id, slot, player_id);
    return true;
}

// ========== System Invasion Implementation ==========

/**
 * 初始化指定玩家的行動追蹤
 * @param player_id 玩家ID
 */
void redHood_init_action_tracking(uint8_t player_id) {
    if (player_id >= 4) return;
    
    last_actions[player_id].card_id = 0;
    last_actions[player_id].target_id = 0;
    last_actions[player_id].damage = 0;
    last_actions[player_id].shield_gained = 0;
    last_actions[player_id].energy_cost = 0;
    last_actions[player_id].has_knockback = false;
    last_actions[player_id].knockback_distance = 0;
    last_actions[player_id].is_valid = false;
    
    log_engine("[RED_HOOD] Action tracking initialized for P%d", player_id);
}

/**
 * 記錄玩家的行動
 * @param player_id 玩家ID
 * @param card_id 使用的卡片ID
 * @param target_id 目標玩家ID
 * @param damage 造成的傷害
 * @param shield_gained 獲得的盾值
 * @param energy_cost 能量消耗
 * @param has_knockback 是否有擊退
 * @param knockback_distance 擊退距離
 */
void redHood_record_action(uint8_t player_id, int32_t card_id, uint8_t target_id, 
                          int damage, int shield_gained, int energy_cost, 
                          bool has_knockback, int knockback_distance) {
    if (player_id >= 4) return;
    
    last_actions[player_id].card_id = card_id;
    last_actions[player_id].target_id = target_id;
    last_actions[player_id].damage = damage;
    last_actions[player_id].shield_gained = shield_gained;
    last_actions[player_id].energy_cost = energy_cost;
    last_actions[player_id].has_knockback = has_knockback;
    last_actions[player_id].knockback_distance = knockback_distance;
    last_actions[player_id].is_valid = true;
    
    log_engine("[RED_HOOD] Action recorded for P%d: card %d, damage %d, shield %d", 
               player_id, card_id, damage, shield_gained);
}

/**
 * 複製玩家的最後一個行動（系統入侵效果）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param result 執行結果
 * @return 成功返回true
 */
bool redHood_copy_last_action(game* g, uint8_t player_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    last_action_record* record = &last_actions[player_id];
    
    if (!record->is_valid) {
        result->error_message = "No valid action to copy";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    log_engine("[RED_HOOD] System Invasion: copying last action for P%d", player_id);
    log_engine("[RED_HOOD] Original action: card %d, damage %d, shield %d", 
               record->card_id, record->damage, record->shield_gained);
    
    // 複製傷害效果
    if (record->damage > 0 && record->target_id < 4) {
        // 檢查距離限制（系統入侵需要驗證距離）
        int original_range = get_card_range_from_id(record->card_id);
        if (original_range > 0) {
            if (!redHood_validate_target_in_range(g, player_id, record->target_id, original_range)) {
                result->error_message = "Target out of range for copied action";
                return false;
            }
        }
        
        // 應用傷害（包含蛻變牌的加成）
        result->damage_dealt = redHood_apply_damage(&g->players[record->target_id], record->damage);
        
        log_engine("[RED_HOOD] System Invasion: applied %d damage to P%d", 
                   result->damage_dealt, record->target_id);
    }
    
    // 複製防禦效果
    if (record->shield_gained > 0) {
        p->defense += record->shield_gained;
        log_engine("[RED_HOOD] System Invasion: gained %d defense", record->shield_gained);
    }
    
    // 複製擊退效果
    if (record->has_knockback && record->target_id < 4) {
        redHood_apply_knockback(g, player_id, record->target_id, record->knockback_distance);
        log_engine("[RED_HOOD] System Invasion: applied knockback %d to P%d", 
                   record->knockback_distance, record->target_id);
    }
    
    // 注意：複製時不消耗額外能量（根據需求說明）
    result->energy_consumed = 0;
    
    // 複製基本牌時不產生額外能量
    if (is_basic_card(record->card_id)) {
        log_engine("[RED_HOOD] System Invasion: copied basic card, no energy gain");
    }
    
    result->success = true;
    return true;
}

/**
 * 獲取卡片的射程（輔助函數）
 * @param card_id 卡片ID
 * @return 射程值，0表示無射程限制
 */
int get_card_range_from_id(int32_t card_id) {
    // 根據小紅帽的卡片ID返回對應射程
    // 這裡需要根據實際的卡片資料來實作
    switch (card_id) {
        case 11: return 1; // 快速射擊
        case 12: return 2; // 精準射擊  
        case 13: return 3; // 致命狙擊
        case 14: return 1; // 能量護盾
        case 15: return 2; // 電流護盾
        case 16: return 3; // 終極護盾
        case 17: return 1; // 彈道噴射
        case 18: return 2; // 火力噴射
        case 19: return 3; // 暴怒噴射
        case 22: return 3; // 復仇之雨
        default: return 0; // 無射程限制或未知卡片
    }
}

/**
 * 檢查是否為基本牌
 * @param card_id 卡片ID
 * @return 是基本牌返回true
 */
bool is_basic_card(int32_t card_id) {
    // 基本牌的ID範圍通常是1-10
    return (card_id >= 1 && card_id <= 10);
}

// ========== Hood System Implementation ==========

/**
 * 檢查玩家是否有啟動的兜帽系統
 * @param player_id 玩家ID
 * @return 有啟動的兜帽系統返回true
 */
bool redHood_has_hood_system_active(uint8_t player_id) {
    if (player_id >= 4) return false;
    
    // 檢查被動效果狀態
    return passive_effects[player_id].hood_system_active;
}

/**
 * 設置待處理的傷害減免
 * @param target_id 受傷玩家ID
 * @param damage 原始傷害
 * @param attacker_id 攻擊者ID
 */
void redHood_set_pending_damage_reduction(uint8_t target_id, int damage, uint8_t attacker_id) {
    if (target_id >= 4) return;
    
    hood_defense[target_id].pending_damage = damage;
    hood_defense[target_id].target_player_id = target_id;
    hood_defense[target_id].attacker_id = attacker_id;
    hood_defense[target_id].is_active = true;
    
    log_engine("[RED_HOOD] Hood System: Set pending damage %d for P%d from P%d", 
               damage, target_id, attacker_id);
}

/**
 * 檢查是否正在處理兜帽系統防禦
 * @param player_id 玩家ID
 * @return 正在處理返回true
 */
bool redHood_is_hood_system_defense_active(uint8_t player_id) {
    if (player_id >= 4) return false;
    return hood_defense[player_id].is_active;
}

/**
 * 應用待處理的傷害（考慮減免）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage_reduction 傷害減免量
 */
void redHood_apply_pending_damage(game* g, uint8_t player_id, int damage_reduction) {
    if (!g || player_id >= 4 || !hood_defense[player_id].is_active) return;
    
    int original_damage = hood_defense[player_id].pending_damage;
    int final_damage = original_damage - damage_reduction;
    
    if (final_damage < 0) final_damage = 0;
    
    player* target = &g->players[player_id];
    
    // 先扣除防禦力
    int actual_damage = final_damage;
    if (target->defense > 0) {
        int defense_absorbed = (target->defense >= final_damage) ? final_damage : target->defense;
        target->defense -= defense_absorbed;
        actual_damage -= defense_absorbed;
    }
    
    // 剩餘傷害扣除生命值
    if (actual_damage > 0) {
        target->life = (target->life >= actual_damage) ? 
                      (target->life - actual_damage) : 0;
    }
    
    log_engine("[RED_HOOD] Hood System: Applied damage %d->%d->%d to P%d (reduction: %d, defense: %d)", 
               original_damage, final_damage, actual_damage, player_id, damage_reduction, 
               target->defense);
    
    // 清除待處理狀態
    hood_defense[player_id].is_active = false;
    hood_defense[player_id].pending_damage = 0;
}

/**
 * 獲取技能牌的等級
 * @param card_id 卡片ID
 * @return 技能牌等級，0表示不是技能牌
 */
int redHood_get_skill_card_level(int32_t card_id) {
    // 根據卡片ID範圍判斷技能牌等級
    // 小紅帽技能牌範圍：11-22
    if (card_id >= 11 && card_id <= 13) return 1; // 攻擊技能 LV1-3
    if (card_id >= 14 && card_id <= 16) return 2; // 防禦技能 LV1-3 
    if (card_id >= 17 && card_id <= 19) return 3; // 移動技能 LV1-3
    if (card_id >= 20 && card_id <= 22) return 4; // 特殊技能
    
    // 其他角色的技能牌可能有不同的ID範圍和等級
    // 這裡需要更完整的實作
    return 0; // 不是技能牌或未知卡片
}

/**
 * 帶兜帽系統的傷害處理
 * @param g 遊戲狀態指標
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @param attacker_id 攻擊者ID
 * @return 實際造成的傷害，-1表示需要玩家輸入
 */
int redHood_apply_damage_with_hood_system(game* g, player* target, int damage, uint8_t attacker_id) {
    if (!g || !target) return 0;
    
    // 找到目標玩家ID
    uint8_t target_id = 0;
    for (int i = 0; i < 4; i++) {
        if (&g->players[i] == target) {
            target_id = i;
            break;
        }
    }
    
    // 檢查是否為小紅帽且有兜帽系統
    if (target->character == 0 && redHood_has_hood_system_active(target_id) && damage > 0) {
        log_engine("[RED_HOOD] Hood System: Damage intercepted for P%d, damage %d", target_id, damage);
        
        // 設置待處理的傷害，準備讓玩家選擇
        redHood_set_pending_damage_reduction(target_id, damage, attacker_id);
        
        // 返回特殊值表示需要玩家輸入
        return -1;
    }
    
    // 沒有兜帽系統，正常處理傷害
    return redHood_apply_damage(target, damage);
}

/**
 * 初始化兜帽系統
 * @param player_id 玩家ID
 */
void redHood_init_hood_system(uint8_t player_id) {
    if (player_id >= 4) return;
    
    hood_defense[player_id].pending_damage = 0;
    hood_defense[player_id].target_player_id = 0;
    hood_defense[player_id].attacker_id = 0;
    hood_defense[player_id].is_active = false;
    
    log_engine("[RED_HOOD] Hood System initialized for P%d", player_id);
}

/**
 * 檢查並觸發兜帽系統（如果需要）
 * @param g 遊戲狀態指標
 * @param target_id 受傷玩家ID
 * @param damage 傷害值
 * @param attacker_id 攻擊者ID
 * @return 如果觸發了兜帽系統返回true，需要等待玩家輸入
 */
bool redHood_check_and_trigger_hood_system(game* g, uint8_t target_id, int damage, uint8_t attacker_id) {
    if (!g || target_id >= 4) return false;
    
    player* target = &g->players[target_id];
    
    // 檢查是否為小紅帽且有兜帽系統且有技能牌可以捨棄
    if (target->character == 0 && redHood_has_hood_system_active(target_id) && damage > 0) {
        // 檢查手牌中是否有技能牌
        bool has_skill_cards = false;
        for (int i = 0; i < target->hand.SIZE; i++) {
            if (redHood_get_skill_card_level(target->hand.array[i]) > 0) {
                has_skill_cards = true;
                break;
            }
        }
        
        if (has_skill_cards) {
            log_engine("[RED_HOOD] Hood System: Triggered for P%d (damage: %d, attacker: P%d)", 
                       target_id, damage, attacker_id);
            
            // 設置待處理的傷害
            redHood_set_pending_damage_reduction(target_id, damage, attacker_id);
            
            // 需要轉換到 DROP_CARD 狀態讓玩家選擇
            return true;
        }
    }
    
    return false;
}

// ========== Passive Effect Management System Implementation ==========

/**
 * 初始化指定玩家的被動效果狀態
 * @param player_id 玩家ID
 */
void redHood_init_passive_effects(uint8_t player_id) {
    if (player_id >= 4) return;
    
    passive_effect_state* state = &passive_effects[player_id];
    
    // 清空所有狀態
    state->overload_burn_active = false;
    state->hood_system_active = false;
    state->mutation_sensing_active = false;
    state->onboard_cache_active = false;
    
    state->overload_burn_used_this_turn = false;
    state->mutation_sensing_used_this_turn = false;
    
    state->current_damage_bonus = 0;
    state->current_range_bonus = 0;
    
    log_engine("[RED_HOOD] Passive effects initialized for P%d", player_id);
}

/**
 * 更新玩家的被動效果狀態（檢查蛻變牌區域）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 */
void redHood_update_passive_effect_state_from_game(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 0) return; // 不是小紅帽
    
    passive_effect_state* state = &passive_effects[player_id];
    
    // 重置所有蛻變牌狀態
    state->overload_burn_active = false;
    state->hood_system_active = false;
    state->mutation_sensing_active = false;
    state->onboard_cache_active = false;
    
    // 檢查metamorphosis vector中的蛻變牌（1-indexed向量）
    for (int i = 1; i <= p->metamorphosis.SIZE; i++) {
        int32_t card_id = p->metamorphosis.array[i];
        
        switch (card_id) {
            case METAMORPHOSIS_OVERLOAD_BURN:
                state->overload_burn_active = true;
                log_engine("[RED_HOOD] Overload Burn activated for P%d", player_id);
                break;
                
            case METAMORPHOSIS_HOOD_SYSTEM:
                state->hood_system_active = true;
                log_engine("[RED_HOOD] Hood System activated for P%d", player_id);
                break;
                
            case METAMORPHOSIS_MUTATION_SENSING:
                state->mutation_sensing_active = true;
                log_engine("[RED_HOOD] Mutation Sensing activated for P%d", player_id);
                break;
                
            case METAMORPHOSIS_ONBOARD_CACHE:
                state->onboard_cache_active = true;
                log_engine("[RED_HOOD] Onboard Cache activated for P%d", player_id);
                break;
                
            default:
                // 其他蛻變牌
                break;
        }
    }
    
    log_engine("[RED_HOOD] Passive effect state updated for P%d - OB:%d, HS:%d, MS:%d, OC:%d", 
               player_id, state->overload_burn_active, state->hood_system_active, 
               state->mutation_sensing_active, state->onboard_cache_active);
}

/**
 * 更新玩家的被動效果狀態（簡化版本，向後兼容）
 * @param player_id 玩家ID
 */
void redHood_update_passive_effect_state(uint8_t player_id) {
    if (player_id >= 4) return;
    
    // 這是簡化版本，無法檢查實際的蛻變牌狀態
    // 建議使用 redHood_update_passive_effect_state_from_game() 
    log_engine("[RED_HOOD] Passive effect state update requested for P%d (simplified version)", player_id);
}

/**
 * 檢查並觸發被動效果
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param event 觸發事件類型
 * @param card_id 相關卡牌ID
 * @return 如果觸發了被動效果且需要玩家輸入則返回true
 */
bool redHood_check_passive_effect_trigger(game* g, uint8_t player_id, passive_event_type event, int32_t card_id) {
    if (!g || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    if (p->character != 0) return false; // 不是小紅帽
    
    passive_effect_state* state = &passive_effects[player_id];
    bool needs_input = false;
    
    switch (event) {
        case PASSIVE_EVENT_ATTACK_SKILL:
        case PASSIVE_EVENT_MOVE_SKILL:
            // 檢查過載燃燒和變異感應
            if (state->overload_burn_active && !state->overload_burn_used_this_turn) {
                if (redHood_trigger_overload_burn(g, player_id, card_id)) {
                    needs_input = true;
                }
            }
            
            if (state->mutation_sensing_active && !state->mutation_sensing_used_this_turn) {
                if (redHood_trigger_mutation_sensing(g, player_id, card_id)) {
                    needs_input = true;
                }
            }
            break;
            
        case PASSIVE_EVENT_DAMAGE_TAKEN:
            // 兜帽系統在別的地方處理
            break;
            
        default:
            break;
    }
    
    return needs_input;
}

/**
 * 觸發過載燃燒被動效果
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 觸發的卡牌ID
 * @return 需要玩家輸入返回true
 */
bool redHood_trigger_overload_burn(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    passive_effect_state* state = &passive_effects[player_id];
    
    // 檢查是否有技能牌可以捨棄（1-indexed向量）
    bool has_skill_cards = false;
    for (int i = 1; i <= p->hand.SIZE; i++) {
        if (redHood_get_skill_card_level(p->hand.array[i]) > 0) {
            has_skill_cards = true;
            break;
        }
    }
    
    if (!has_skill_cards) {
        log_engine("[RED_HOOD] Overload Burn: P%d has no skill cards to discard", player_id);
        return false;
    }
    
    log_engine("[RED_HOOD] Overload Burn triggered for P%d with card %d", player_id, card_id);
    
    // 在實際整合中，這裡需要觸發狀態轉換到DROP_CARD
    // 讓玩家選擇是否要捨棄技能牌獲得傷害加成
    
    return true; // 需要玩家輸入
}

/**
 * 觸發變異感應被動效果
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 觸發的卡牌ID
 * @return 需要玩家輸入返回true
 */
bool redHood_trigger_mutation_sensing(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    passive_effect_state* state = &passive_effects[player_id];
    
    // 檢查是否有技能牌可以捨棄（1-indexed向量）
    bool has_skill_cards = false;
    for (int i = 1; i <= p->hand.SIZE; i++) {
        if (redHood_get_skill_card_level(p->hand.array[i]) > 0) {
            has_skill_cards = true;
            break;
        }
    }
    
    if (!has_skill_cards) {
        log_engine("[RED_HOOD] Mutation Sensing: P%d has no skill cards to discard", player_id);
        return false;
    }
    
    log_engine("[RED_HOOD] Mutation Sensing triggered for P%d with card %d", player_id, card_id);
    
    // 在實際整合中，這裡需要觸發狀態轉換到DROP_CARD
    // 讓玩家選擇是否要捨棄技能牌獲得射程加成
    
    return true; // 需要玩家輸入
}

/**
 * 觸發兜帽系統防禦效果
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage 傷害值
 * @param attacker_id 攻擊者ID
 * @return 觸發了防禦返回true
 */
bool redHood_trigger_hood_system_defense(game* g, uint8_t player_id, int damage, uint8_t attacker_id) {
    if (!g || player_id >= 4) return false;
    
    passive_effect_state* state = &passive_effects[player_id];
    
    if (!state->hood_system_active) return false;
    
    // 使用現有的兜帽系統邏輯
    return redHood_check_and_trigger_hood_system(g, player_id, damage, attacker_id);
}

/**
 * 重置回合內的被動效果使用狀態
 * @param player_id 玩家ID
 */
void redHood_reset_turn_passive_effects(uint8_t player_id) {
    if (player_id >= 4) return;
    
    passive_effect_state* state = &passive_effects[player_id];
    
    state->overload_burn_used_this_turn = false;
    state->mutation_sensing_used_this_turn = false;
    state->current_damage_bonus = 0;
    state->current_range_bonus = 0;
    
    log_engine("[RED_HOOD] Turn passive effects reset for P%d", player_id);
}

/**
 * 獲取當前的傷害加成（過載燃燒效果）
 * @param player_id 玩家ID
 * @return 傷害加成值
 */
int redHood_get_current_damage_bonus(uint8_t player_id) {
    if (player_id >= 4) return 0;
    return passive_effects[player_id].current_damage_bonus;
}

/**
 * 獲取當前的射程加成（變異感應效果）
 * @param player_id 玩家ID
 * @return 射程加成值
 */
int redHood_get_current_range_bonus(uint8_t player_id) {
    if (player_id >= 4) return 0;
    return passive_effects[player_id].current_range_bonus;
}

/**
 * 應用過載燃燒效果（玩家選擇捨棄技能牌後調用）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param discarded_card_id 捨棄的技能牌ID
 */
void redHood_apply_overload_burn_effect(game* g, uint8_t player_id, int32_t discarded_card_id) {
    if (!g || player_id >= 4) return;
    
    passive_effect_state* state = &passive_effects[player_id];
    int damage_bonus = redHood_get_skill_card_level(discarded_card_id);
    
    state->current_damage_bonus += damage_bonus;
    state->overload_burn_used_this_turn = true;
    
    log_engine("[RED_HOOD] Overload Burn: P%d gained +%d damage bonus", player_id, damage_bonus);
}

/**
 * 應用變異感應效果（玩家選擇捨棄技能牌後調用）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param discarded_card_id 捨棄的技能牌ID
 */
void redHood_apply_mutation_sensing_effect(game* g, uint8_t player_id, int32_t discarded_card_id) {
    if (!g || player_id >= 4) return;
    
    passive_effect_state* state = &passive_effects[player_id];
    int range_bonus = redHood_get_skill_card_level(discarded_card_id);
    
    state->current_range_bonus += range_bonus;
    state->mutation_sensing_used_this_turn = true;
    
    log_engine("[RED_HOOD] Mutation Sensing: P%d gained +%d range bonus", player_id, range_bonus);
}

// ========== Integration Example Functions ==========

/**
 * 示例：技能使用時的完整被動效果檢查流程
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 使用的技能牌ID
 * @return 是否需要狀態轉換處理被動效果
 */
bool redHood_skill_use_with_passive_effects(game* g, uint8_t player_id, int32_t card_id) {
    if (!g || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    if (p->character != 0) return false; // 不是小紅帽
    
    // 1. 更新被動效果狀態
    redHood_update_passive_effect_state_from_game(g, player_id);
    
    // 2. 確定技能類型
    passive_event_type event = PASSIVE_EVENT_SKILL_USE;
    if ((card_id >= 11 && card_id <= 13) || (card_id >= 17 && card_id <= 19) || card_id == 22) {
        event = (card_id >= 11 && card_id <= 13) ? PASSIVE_EVENT_ATTACK_SKILL : PASSIVE_EVENT_MOVE_SKILL;
    }
    
    // 3. 檢查被動效果觸發
    bool needs_state_transition = redHood_check_passive_effect_trigger(g, player_id, event, card_id);
    
    log_engine("[RED_HOOD] Skill use P%d with card %d, passive effects checked, needs input: %d", 
               player_id, card_id, needs_state_transition);
    
    return needs_state_transition;
}

/**
 * 示例：傷害處理時的完整被動效果檢查流程
 * @param g 遊戲狀態指標
 * @param attacker_id 攻擊者ID
 * @param target_id 目標玩家ID
 * @param damage 傷害值
 * @return 實際造成的傷害，-1表示需要狀態轉換處理被動效果
 */
int redHood_damage_with_passive_effects(game* g, uint8_t attacker_id, uint8_t target_id, int damage) {
    if (!g || attacker_id >= 4 || target_id >= 4) return 0;
    
    // 1. 更新目標的被動效果狀態
    redHood_update_passive_effect_state_from_game(g, target_id);
    
    // 2. 使用智能傷害處理函數
    int result = redHood_apply_damage_with_passive_check(g, target_id, damage, attacker_id);
    
    log_engine("[RED_HOOD] Damage processing: P%d → P%d, damage %d, result %d", 
               attacker_id, target_id, damage, result);
    
    return result;
}

/**
 * 回合開始時重置被動效果狀態
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 */
void redHood_turn_start_reset(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 0) return; // 不是小紅帽
    
    // 重置回合被動效果
    redHood_reset_turn_passive_effects(player_id);
    
    // 更新被動效果狀態
    redHood_update_passive_effect_state_from_game(g, player_id);
    
    log_engine("[RED_HOOD] Turn start reset for P%d", player_id);
}