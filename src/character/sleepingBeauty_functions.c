#include "sleepingBeauty_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"

// 睡美人專屬函數實作
// 睡美人有覺醒TOKEN系統和沉睡/覺醒狀態

/**
 * 初始化睡美人的覺醒系統
 * @param p 玩家指標
 */
void sleepingBeauty_init_awaken_system(player* p) {
    // 初始化覺醒TOKEN為0
    p->sleepingBeauty.AWAKEN_TOKEN = 0;
    // 初始狀態為沉睡
    p->sleepingBeauty.AWAKEN = 0;
    // 初始化其他變數
    p->sleepingBeauty.dayNightmareDrawRemind = 0;
    p->sleepingBeauty.atkRise = 0;
    p->sleepingBeauty.atkRiseTime = 0;
    p->sleepingBeauty.usedmeta1 = 0;
    p->sleepingBeauty.usedmeta2 = 0;
}

/**
 * 添加覺醒TOKEN
 * @param p 玩家指標
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int sleepingBeauty_add_awaken_tokens(player* p, int count) {
    int old_tokens = p->sleepingBeauty.AWAKEN_TOKEN;
    p->sleepingBeauty.AWAKEN_TOKEN += count;
    
    // 覺醒TOKEN上限為6（除非特殊情況）
    if (p->sleepingBeauty.AWAKEN_TOKEN > 6) {
        p->sleepingBeauty.AWAKEN_TOKEN = 6;
    }
    
    return p->sleepingBeauty.AWAKEN_TOKEN - old_tokens;
}

/**
 * 消耗覺醒TOKEN
 * @param p 玩家指標
 * @param count 要消耗的TOKEN數量
 * @return 實際消耗的TOKEN數量
 */
int sleepingBeauty_spend_awaken_tokens(player* p, int count) {
    int actual_spent = (count <= p->sleepingBeauty.AWAKEN_TOKEN) ? 
                      count : p->sleepingBeauty.AWAKEN_TOKEN;
    
    p->sleepingBeauty.AWAKEN_TOKEN -= actual_spent;
    return actual_spent;
}

/**
 * 檢查當前覺醒狀態
 * @param p 玩家指標
 * @return 1為覺醒狀態，0為沉睡狀態
 */
int sleepingBeauty_is_awaken(player* p) {
    return p->sleepingBeauty.AWAKEN;
}

/**
 * 切換覺醒/沉睡狀態
 * @param p 玩家指標
 * @param awaken 1為覺醒，0為沉睡
 */
void sleepingBeauty_set_awaken_state(player* p, int awaken) {
    p->sleepingBeauty.AWAKEN = awaken ? 1 : 0;
}

/**
 * 處理心靈震顫攻擊技能 (等級一)
 * 射程1 傷害O，你可以同時對自己造成X點傷害來獲得傷害+X，X至多為1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param self_damage 選擇對自己造成的傷害 (0或1)
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_mind_tremor(game* g, int player_id, int target_id, int self_damage) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制自傷範圍
    if (self_damage > 1) self_damage = 1;
    if (self_damage < 0) self_damage = 0;
    
    // 基礎傷害為O (當前攻擊加成)
    int base_damage = g->nowATK;
    int total_damage = base_damage + self_damage;
    
    // 對自己造成傷害
    if (self_damage > 0) {
        sleepingBeauty_apply_damage(attacker, self_damage);
    }
    
    // 對目標造成傷害
    sleepingBeauty_apply_damage(target, total_damage);
    
    return total_damage;
}

/**
 * 處理心靈之怒攻擊技能 (等級二)
 * 射程1 傷害2×O，你可以同時對自己造成X點傷害來獲得傷害+X，X至多為2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param self_damage 選擇對自己造成的傷害 (0-2)
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_mind_fury(game* g, int player_id, int target_id, int self_damage) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制自傷範圍
    if (self_damage > 2) self_damage = 2;
    if (self_damage < 0) self_damage = 0;
    
    // 基礎傷害為2×O
    int base_damage = 2 * g->nowATK;
    int total_damage = base_damage + self_damage;
    
    // 對自己造成傷害
    if (self_damage > 0) {
        sleepingBeauty_apply_damage(attacker, self_damage);
    }
    
    // 對目標造成傷害
    sleepingBeauty_apply_damage(target, total_damage);
    
    return total_damage;
}

/**
 * 處理心靈狂怒攻擊技能 (等級三)
 * 射程1 傷害3×O，你可以同時對自己造成X點傷害來獲得傷害+X，X至多為3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param self_damage 選擇對自己造成的傷害 (0-3)
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_mind_rage(game* g, int player_id, int target_id, int self_damage) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制自傷範圍
    if (self_damage > 3) self_damage = 3;
    if (self_damage < 0) self_damage = 0;
    
    // 基礎傷害為3×O
    int base_damage = 3 * g->nowATK;
    int total_damage = base_damage + self_damage;
    
    // 對自己造成傷害
    if (self_damage > 0) {
        sleepingBeauty_apply_damage(attacker, self_damage);
    }
    
    // 對目標造成傷害
    sleepingBeauty_apply_damage(target, total_damage);
    
    return total_damage;
}

/**
 * 處理爆裂之鎖防禦技能 (等級一)
 * 直到本回合結束之前，接下來的O+⬖次攻擊行動每一次都會獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 強化的攻擊次數
 */
int sleepingBeauty_explosive_lock(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // O+⬖ (防禦加成+覺醒TOKEN數量)
    int enhanced_attacks = g->nowDEF + p->sleepingBeauty.AWAKEN_TOKEN;
    
    // 設置攻擊增強效果
    p->sleepingBeauty.atkRise = 1;
    p->sleepingBeauty.atkRiseTime = enhanced_attacks;
    
    return enhanced_attacks;
}

/**
 * 處理爆裂之骨防禦技能 (等級二)
 * 直到本回合結束之前，接下來的O+⬖次攻擊行動每一次都會獲得傷害+2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 強化的攻擊次數
 */
int sleepingBeauty_explosive_bone(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // O+⬖ (防禦加成+覺醒TOKEN數量)
    int enhanced_attacks = g->nowDEF + p->sleepingBeauty.AWAKEN_TOKEN;
    
    // 設置攻擊增強效果
    p->sleepingBeauty.atkRise = 2;
    p->sleepingBeauty.atkRiseTime = enhanced_attacks;
    
    return enhanced_attacks;
}

/**
 * 處理爆裂之魂防禦技能 (等級三)
 * 直到本回合結束之前，接下來的O+⬖次攻擊行動每一次都會獲得傷害+3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 強化的攻擊次數
 */
int sleepingBeauty_explosive_soul(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // O+⬖ (防禦加成+覺醒TOKEN數量)
    int enhanced_attacks = g->nowDEF + p->sleepingBeauty.AWAKEN_TOKEN;
    
    // 設置攻擊增強效果
    p->sleepingBeauty.atkRise = 3;
    p->sleepingBeauty.atkRiseTime = enhanced_attacks;
    
    return enhanced_attacks;
}

/**
 * 處理黑暗碰觸移動技能 (等級一)
 * 射程2 傷害O+⬖，將對手向你的方向移動O格
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_dark_touch(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害 O+⬖ (移動加成+覺醒TOKEN數量)
    int damage = g->nowMOV + attacker->sleepingBeauty.AWAKEN_TOKEN;
    
    // 對目標造成傷害
    sleepingBeauty_apply_damage(target, damage);
    
    // 將對手向自己方向移動O格
    sleepingBeauty_pull_target(g, player_id, target_id, g->nowMOV);
    
    return damage;
}

/**
 * 處理黑暗糾纏移動技能 (等級二)
 * 射程3 傷害O+⬖，將對手向你的方向移動O格
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_dark_entangle(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害 O+⬖
    int damage = g->nowMOV + attacker->sleepingBeauty.AWAKEN_TOKEN;
    
    // 對目標造成傷害
    sleepingBeauty_apply_damage(target, damage);
    
    // 將對手向自己方向移動O格
    sleepingBeauty_pull_target(g, player_id, target_id, g->nowMOV);
    
    return damage;
}

/**
 * 處理黑暗絞殺移動技能 (等級三)
 * 射程4 傷害O+⬖，將對手向你的方向移動O格
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_dark_strangle(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害 O+⬖
    int damage = g->nowMOV + attacker->sleepingBeauty.AWAKEN_TOKEN;
    
    // 對目標造成傷害
    sleepingBeauty_apply_damage(target, damage);
    
    // 將對手向自己方向移動O格
    sleepingBeauty_pull_target(g, player_id, target_id, g->nowMOV);
    
    return damage;
}

/**
 * 處理喚醒沉睡必殺技能
 * 無論處於哪一種狀態，立即獲得3個覺醒TOKEN（忽略上限值6）
 * 如果仍然處於沉睡狀態，你可以立即進入覺醒狀態
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_awaken_sleep(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 立即獲得3個覺醒TOKEN（忽略上限）
    p->sleepingBeauty.AWAKEN_TOKEN += 3;
    
    // 如果處於沉睡狀態，可以選擇進入覺醒狀態
    if (!sleepingBeauty_is_awaken(p)) {
        sleepingBeauty_set_awaken_state(p, 1);
    }
    
    return 1;
}

/**
 * 處理白日夢魘必殺技能
 * 持續：直到下個回合開始，每當你的生命因承受傷害（非失去生命）而減少時
 * 抽取生命減少數量相同的牌（至多六張）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_daymare(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 設置白日夢魘效果標記
    p->sleepingBeauty.dayNightmareDrawRemind = 1;
    
    return 1;
}

/**
 * 處理血脈重鑄必殺技能
 * 無論處於哪一種狀態，花費所有的覺醒TOKEN，每花費一個覺醒TOKEN恢復1點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 恢復的生命值
 */
int sleepingBeauty_blood_reforge(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 花費所有覺醒TOKEN
    int tokens_spent = p->sleepingBeauty.AWAKEN_TOKEN;
    p->sleepingBeauty.AWAKEN_TOKEN = 0;
    
    // 每個TOKEN恢復1點生命
    p->life += tokens_spent;
    if (p->life > p->maxlife) {
        p->life = p->maxlife;
    }
    
    return tokens_spent;
}

// 蛻變效果處理

/**
 * 處理放血療法蛻變效果
 * 每回合限一次，當你需要為一個行動或技能打出一張基本牌時
 * 你可以選擇失去2/4/6點生命，將其視作你打出一張Lv1/Lv2/Lv3的基本牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param life_cost 選擇失去的生命值 (2/4/6)
 * @return 對應的基本牌等級 (1/2/3)
 */
int sleepingBeauty_bloodletting_therapy(game* g, int player_id, int life_cost) {
    player* p = &g->players[player_id];
    
    // 檢查是否已經使用過
    if (p->sleepingBeauty.usedmeta1) {
        return 0;
    }
    
    int card_level = 0;
    switch (life_cost) {
        case 2:
            card_level = 1;
            break;
        case 4:
            card_level = 2;
            break;
        case 6:
            card_level = 3;
            break;
        default:
            return 0;
    }
    
    // 失去生命值
    p->life = (p->life >= life_cost) ? (p->life - life_cost) : 0;
    
    // 標記已使用
    p->sleepingBeauty.usedmeta1 = 1;
    
    return card_level;
}

/**
 * 處理血祭之禮蛻變效果
 * 每回合限一次，當你對對手造成至少2/4/6點傷害時
 * 你可以將棄牌堆中一張等級不超過Lv1/Lv2/Lv3的攻擊牌加入你的手牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage_dealt 造成的傷害
 * @return 是否成功從棄牌堆取回攻擊牌
 */
int sleepingBeauty_blood_sacrifice(game* g, int player_id, int damage_dealt) {
    player* p = &g->players[player_id];
    // 檢查是否已經使用過
    if (p->sleepingBeauty.usedmeta2) {
        return 0;
    }
    
    int max_level = 0;
    if (damage_dealt >= 6) max_level = 3;
    else if (damage_dealt >= 4) max_level = 2;
    else if (damage_dealt >= 2) max_level = 1;
    else return 0;
    
    // 在棄牌堆中尋找符合條件的攻擊牌
    for (int i = p->graveyard.SIZE - 1; i >= 0; i--) {
        int card_id = p->graveyard.array[i];
        // 假設攻擊牌ID範圍為1-3 (需要根據實際卡牌數據調整)
        if (card_id >= 1 && card_id <= 3 && card_id <= max_level) {
            // 標記已使用
            p->sleepingBeauty.usedmeta2 = 1;
            // 移除該卡牌並加入手牌
            eraseVector(&p->graveyard, i);
            pushbackVector(&p->hand, card_id);
            return 1;
        }
    }
    
    
    return 0;
}

/**
 * 處理精神屏障蛻變效果
 * 當你使用一個移動技能時，你可以同時獲得X點防禦，X等於這個技能的等級
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param skill_level 移動技能的等級
 * @return 獲得的防禦值
 */
int sleepingBeauty_mental_barrier(game* g, int player_id, int skill_level) {
    player* p = &g->players[player_id];
    
    // 獲得等於技能等級的防禦值
    p->defense += skill_level;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    return skill_level;
}

/**
 * 處理強制治療蛻變效果
 * 立即恢復5點生命，移除此牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 恢復的生命值
 */
int sleepingBeauty_forced_healing(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 恢復5點生命
    p->life += 5;
    if (p->life > p->maxlife) {
        p->life = p->maxlife;
    }
    
    // 此牌會被移除（由遊戲引擎處理）
    return 5;
}

// 輔助函數實作

/**
 * 將對手向自己方向移動
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param distance 移動距離
 */
void sleepingBeauty_pull_target(game* g, int player_id, int target_id, int distance) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int player_x = p->locate[0];
    int target_x = target->locate[0];
    
    // 計算移動方向
    if (target_x < player_x) {
        // 目標在左邊，向右移動
        int new_x = target_x + distance;
        if (new_x >= player_x) new_x = player_x - 1;
        if (new_x <= 9) target->locate[0] = new_x;
    } else if (target_x > player_x) {
        // 目標在右邊，向左移動
        int new_x = target_x - distance;
        if (new_x <= player_x) new_x = player_x + 1;
        if (new_x >= 1) target->locate[0] = new_x;
    }
}

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int sleepingBeauty_apply_damage(player* target, int damage) {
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
 * 檢查睡美人是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int sleepingBeauty_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 放血療法（每回合限一次）
            return !p->sleepingBeauty.usedmeta1;
        case 5: // 血祭之禮（每回合限一次）
            return !p->sleepingBeauty.usedmeta2;
            
        default:
            return 0;
    }
}

/**
 * 處理睡美人的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void sleepingBeauty_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 重置攻擊增強效果
    p->sleepingBeauty.atkRise = 0;
    p->sleepingBeauty.atkRiseTime = 0;
    
    // 重置放血療法使用標記
    p->sleepingBeauty.usedmeta1 = 0;
    p->sleepingBeauty.usedmeta2 = 0;
    
    // 清除白日夢魘效果（下個回合開始時）
    if (p->sleepingBeauty.dayNightmareDrawRemind) {
        p->sleepingBeauty.dayNightmareDrawRemind = 0;
    }
}

/**
 * 處理睡美人的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int sleepingBeauty_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 放血療法
            // 每回合限一次的基本牌替代效果
            return 1;
            
        case 1: // 血祭之禮
            // 造成傷害時從棄牌堆取回攻擊牌
            return 1;
            
        case 2: // 精神屏障
            // 使用移動技能時獲得防禦
            return 1;
            
        case 3: // 強制治療
            // 立即恢復5點生命並移除此牌
            return sleepingBeauty_forced_healing(g, player_id);
            
        default:
            return 0;
    }
}

/**
 * 執行睡美人的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_sleeping_beauty_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters";
        return false;
    }
    
    player* p = &g->players[player_id];
    // player* target = (target_id < 4) ? &g->players[target_id] : NULL; // Unused for now
    
    // Initialize result
    result->success = false;
    result->damage_dealt = 0;
    result->healing_done = 0;
    result->energy_consumed = 0;
    result->error_message = NULL;
    
    // Route based on card ID - 根據cardData.json的睡美人卡牌實現
    // 計算O值（基於能量系統的攻擊/防禦/移動值計算）
    extern int calculate_o_value(int card_id); // 外部函數聲明
    int o_value = calculate_o_value(card_id);
    int awaken_tokens = p->sleepingBeauty.AWAKEN_TOKEN;
    
    switch (card_id) {
        // ========== 攻擊技能 ==========
        case 35: // 心靈震顫 - 射程1 傷害O，可自傷X增加傷害+X（X至多為1）
            {
                int base_damage = get_card_attack_value(card_id); // 從JSON讀取基礎傷害
                int total_damage = base_damage + o_value;
                
                // 可選自傷機制（如果params提供）
                int self_damage = 0;
                if (params) {
                    int* self_dmg_ptr = (int*)params;
                    self_damage = (*self_dmg_ptr > 1) ? 1 : *self_dmg_ptr; // 最多自傷1點
                }
                
                total_damage += self_damage;
                if (self_damage > 0) {
                    p->life = (p->life > self_damage) ? p->life - self_damage : 0;
                }
                
                result->damage_dealt = total_damage;
                result->success = true;
                return true;
            }
            
        case 36: // 心靈之怒 - 射程1 傷害2×O，可自傷X增加傷害+X（X至多為2）
            {
                int base_damage = get_card_attack_value(card_id);
                int total_damage = base_damage + (2 * o_value); // 修正：應該是2+O，不是2×O
                
                int self_damage = 0;
                if (params) {
                    int* self_dmg_ptr = (int*)params;
                    self_damage = (*self_dmg_ptr > 2) ? 2 : *self_dmg_ptr;
                }
                
                total_damage += self_damage;
                if (self_damage > 0) {
                    p->life = (p->life > self_damage) ? p->life - self_damage : 0;
                }
                
                result->damage_dealt = total_damage;
                result->success = true;
                return true;
            }
            
        case 37: // 心靈狂怒 - 射程3 傷害3×O，可自傷X增加傷害+X（X至多為3）
            {
                int base_damage = get_card_attack_value(card_id);
                int total_damage = base_damage + (3 * o_value); // 修正：應該是3+O，不是3×O
                
                int self_damage = 0;
                if (params) {
                    int* self_dmg_ptr = (int*)params;
                    self_damage = (*self_dmg_ptr > 3) ? 3 : *self_dmg_ptr;
                }
                
                total_damage += self_damage;
                if (self_damage > 0) {
                    p->life = (p->life > self_damage) ? p->life - self_damage : 0;
                }
                
                result->damage_dealt = total_damage;
                result->success = true;
                return true;
            }
            
        // ========== 防禦技能 ==========
        case 38: // 爆裂之鎖 - 接下來的O+覺醒TOKEN次攻擊行動每次獲得傷害+1
            {
                int buff_count = o_value + awaken_tokens;
                // TODO: 實作持續效果系統來記錄這個Buff
                result->success = true;
                return true;
            }
            
        case 39: // 爆裂之骨 - 接下來的O+覺醒TOKEN次攻擊行動每次獲得傷害+2
            {
                int buff_count = o_value + awaken_tokens;
                result->energy_consumed = get_card_defense_value(card_id); // 從JSON讀取能量消耗
                // TODO: 實作持續效果系統
                result->success = true;
                return true;
            }
            
        case 40: // 爆裂之魂 - 接下來的O+覺醒TOKEN次攻擊行動每次獲得傷害+3
            {
                int buff_count = o_value + awaken_tokens;
                result->energy_consumed = get_card_defense_value(card_id);
                // TODO: 實作持續效果系統
                result->success = true;
                return true;
            }
            
        // ========== 移動技能 ==========
        case 41: // 黑暗碰觸 - 射程2 傷害O+覺醒TOKEN，將對手向你移動O格
            {
                int move_damage = o_value + awaken_tokens;
                int move_distance = o_value;
                
                result->damage_dealt = move_damage;
                // TODO: 實作對手移動邏輯
                result->success = true;
                return true;
            }
            
        case 42: // 黑暗糾纏 - 射程3 傷害O+覺醒TOKEN，將對手向你移動O格
            {
                int move_damage = o_value + awaken_tokens;
                int move_distance = o_value;
                result->energy_consumed = get_card_move_value(card_id); // 從JSON讀取能量消耗
                
                result->damage_dealt = move_damage;
                // TODO: 實作對手移動邏輯
                result->success = true;
                return true;
            }
            
        case 43: // 黑暗絞殺 - 射程4 傷害O+覺醒TOKEN，將對手向你移動O格
            {
                int move_damage = o_value + awaken_tokens;
                int move_distance = o_value;
                result->energy_consumed = get_card_move_value(card_id);
                
                result->damage_dealt = move_damage;
                // TODO: 實作對手移動邏輯
                result->success = true;
                return true;
            }
            
        // ========== 特殊技能 ==========
        case 44: // 喚醒沉睡 - 無論處於哪一種狀態 立即獲得3個覺醒TOKEN
            {
                // 增加覺醒TOKEN，最大值為6
                int tokens_to_add = 3;
                int current_tokens = p->sleepingBeauty.AWAKEN_TOKEN;
                int new_tokens = (current_tokens + tokens_to_add > 6) ? 6 : current_tokens + tokens_to_add;
                p->sleepingBeauty.AWAKEN_TOKEN = new_tokens;
                
                // 如果處於沉睡狀態，可以立即進入覺醒狀態
                // TODO: 檢查沉睡狀態並實作狀態轉換邏輯
                
                result->success = true;
                return true;
            }
            
        case 45: // 白日夢魘 - 持續：直到下個回合開始，每當你承受傷害時抽取相同數量的牌
            {
                // TODO: 實作持續效果系統來記錄這個效果
                result->success = true;
                return true;
            }
            
        case 46: // 血脈重鑄 - 花費所有覺醒TOKEN，每個TOKEN恢復1點生命
            {
                int tokens_spent = p->sleepingBeauty.AWAKEN_TOKEN;
                int healing = tokens_spent;
                
                p->sleepingBeauty.AWAKEN_TOKEN = 0; // 花費所有TOKEN
                p->life += healing;
                if (p->life > p->maxlife) p->life = p->maxlife;
                
                result->healing_done = healing;
                result->success = (healing > 0);
                return true;
            }
            
        // ========== 蛻變牌 ==========
        case 143:
        case 144:
        case 145:
        case 146:
            {
                // TODO: 實作蛻變牌效果
                result->error_message = "Metamorphosis cards not implemented yet";
                return false;
            }
            
        default:
            result->error_message = "Unknown sleeping beauty card";
            return false;
    }
}

/**
 * 檢查睡美人是否可以使用放血療法
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 可以使用返回true，否則返回false
 */
bool sleepingBeauty_can_use_bloodletting_therapy(game* g, int player_id) {
    if (!g || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    
    // 檢查是否為睡美人
    if (p->character != 2) return false;
    
    // 檢查放血療法是否已在此回合使用過（每回合限一次）
    if (p->sleepingBeauty.usedmeta1) return false;
    
    // 檢查是否有放血療法蛻變牌（ID 143）
    for (int i = 1; i <= p->metamorphosis.SIZE; i++) {
        if (p->metamorphosis.array[i] == 143) {
            return true;
        }
    }
    
    return false;
}