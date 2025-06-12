#include "redHood_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"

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