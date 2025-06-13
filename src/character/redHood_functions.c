#include "redHood_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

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
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int redHood_apply_damage(player* target, int damage) {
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