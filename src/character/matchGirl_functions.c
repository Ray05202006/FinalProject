#include "matchGirl_functions.h"
#include "../core/common.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

/* ============================================================================
 * Phase 3-4: 被動效果系統與火柴牌庫管理
 * ============================================================================ */

#include "../core/persistent_effects.h"

// 火柴女孩專屬函數實作
// 使用 API/architecture.h 中定義的 matchGirl.remindMatch 和 pushedMatch

/**
 * 初始化火柴女孩的火柴系統
 * @param p 玩家指標
 */
void matchGirl_init_match_system(player* p) {
    // 初始化火柴系統：12張火柴牌正面朝上放置在一邊
    p->matchGirl.remindMatch = 12; // 可用火柴數量
    p->matchGirl.pushedMatch = 0;  // 已推送給對手的火柴數量
}

/**
 * 從火柴系統放置火柴到對手牌庫頂
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param match_count 火柴數量
 * @return 實際放置的火柴數量
 */
int matchGirl_place_matches_to_target_deck(game* g, int player_id, int target_id, int match_count) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制放置數量不超過可用火柴
    int actual_placed = (match_count <= p->matchGirl.remindMatch) ? 
                       match_count : p->matchGirl.remindMatch;
    
    for (int i = 0; i < actual_placed; i++) {
        // 將火柴牌(ID 134)放入對手牌庫頂
        pushbackVector(&target->deck, 134);
    }
    
    // 更新火柴數量
    p->matchGirl.remindMatch -= actual_placed;
    p->matchGirl.pushedMatch += actual_placed;
    
    return actual_placed;
}

/**
 * 從對手棄牌堆將火柴放回火柴系統
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 實際回收的火柴數量
 */
int matchGirl_return_matches_from_graveyard(game* g, int player_id, int target_id, int max_matches) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int matches_returned = 0;
    for (int i = target->graveyard.SIZE - 1; i >= 0 && matches_returned < max_matches; i--) {
        if (target->graveyard.array[i] == 134) { // 火柴牌ID
            eraseVector(&target->graveyard, i);
            matches_returned++;
        }
    }
    
    // 回收的火柴放回系統
    p->matchGirl.remindMatch += matches_returned;
    if (p->matchGirl.pushedMatch >= matches_returned) {
        p->matchGirl.pushedMatch -= matches_returned;
    } else {
        p->matchGirl.pushedMatch = 0;
    }
    
    return matches_returned;
}

/**
 * 處理虛幻的願望攻擊技能 (等級一)
 * 射程1 傷害1+O，你可以花費能量強化此傷害，每花費三點能量傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param energy_spent 花費的能量
 * @return 造成的傷害值
 */
int matchGirl_illusory_wish(game* g, int player_id, int target_id, int energy_spent) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 1 + o_value;
    
    // 能量強化：每花費三點能量傷害+1
    int energy_bonus = energy_spent / 3;
    damage += energy_bonus;
    
    // 花費能量
    attacker->energy -= energy_spent;
    if (attacker->energy < 0) attacker->energy = 0;
    
    // 造成傷害
    matchGirl_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理隱密的期望攻擊技能 (等級二)
 * 射程1 傷害2+O，你可以花費能量強化此傷害，每花費三點能量傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param energy_spent 花費的能量
 * @return 造成的傷害值
 */
int matchGirl_secret_expectation(game* g, int player_id, int target_id, int energy_spent) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 2 + o_value;
    
    // 能量強化：每花費三點能量傷害+1
    int energy_bonus = energy_spent / 3;
    damage += energy_bonus;
    
    // 花費能量
    attacker->energy -= energy_spent;
    if (attacker->energy < 0) attacker->energy = 0;
    
    // 造成傷害
    matchGirl_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理無厭的奢望攻擊技能 (等級三)
 * 射程1 傷害3+O，你可以花費能量強化此傷害，每花費三點能量傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param energy_spent 花費的能量
 * @return 造成的傷害值
 */
int matchGirl_endless_desire(game* g, int player_id, int target_id, int energy_spent) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 3 + o_value;
    
    // 能量強化：每花費三點能量傷害+1
    int energy_bonus = energy_spent / 3;
    damage += energy_bonus;
    
    // 花費能量
    attacker->energy -= energy_spent;
    if (attacker->energy < 0) attacker->energy = 0;
    
    // 造成傷害
    matchGirl_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理惡魔的祭品防禦技能 (等級一)
 * 防禦1，可以失去X點生命來抽取X張牌，X至多為1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param life_spent 要失去的生命值
 * @return 獲得的防禦值
 */
int matchGirl_demon_sacrifice(game* g, int player_id, int life_spent) {
    player* p = &g->players[player_id];
    
    // 防禦1
    int defense = 1;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 可以失去生命來抽牌，最多1點生命
    if (life_spent > 1) life_spent = 1;
    if (life_spent > 0 && p->life > life_spent) {
        p->life -= life_spent;
        matchGirl_draw_cards(p, life_spent);
    }
    
    return defense;
}

/**
 * 處理惡魔的賭注防禦技能 (等級二)
 * 防禦1，可以失去X點生命來抽取X張牌，X至多為2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param life_spent 要失去的生命值
 * @return 獲得的防禦值
 */
int matchGirl_demon_gamble(game* g, int player_id, int life_spent) {
    player* p = &g->players[player_id];
    
    // 防禦1
    int defense = 1;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 可以失去生命來抽牌，最多2點生命
    if (life_spent > 2) life_spent = 2;
    if (life_spent > 0 && p->life > life_spent) {
        p->life -= life_spent;
        matchGirl_draw_cards(p, life_spent);
    }
    
    return defense;
}

/**
 * 處理惡魔的契約防禦技能 (等級三)
 * 防禦1，可以失去X點生命來抽取X張牌，X至多為3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param life_spent 要失去的生命值
 * @return 獲得的防禦值
 */
int matchGirl_demon_contract(game* g, int player_id, int life_spent) {
    player* p = &g->players[player_id];
    
    // 防禦1
    int defense = 1;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 可以失去生命來抽牌，最多3點生命
    if (life_spent > 3) life_spent = 3;
    if (life_spent > 0 && p->life > life_spent) {
        p->life -= life_spent;
        matchGirl_draw_cards(p, life_spent);
    }
    
    return defense;
}

/**
 * 處理失重的靈魂移動技能 (等級一)
 * 射程1 傷害1，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得1點能量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 造成的傷害值
 */
int matchGirl_weightless_soul(game* g, int player_id, int target_id, int max_matches) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害1
    int damage = 1;
    matchGirl_apply_damage(target, damage);
    
    // 限制最多回收O張火柴
    if (max_matches > g->nowMOV) max_matches = g->nowMOV;
    
    // 回收火柴並獲得能量
    int matches_returned = matchGirl_return_matches_from_graveyard(g, player_id, target_id, max_matches);
    attacker->energy += matches_returned; // 每張火柴獲得1點能量
    if (attacker->energy > 25) attacker->energy = 25;
    
    return damage;
}

/**
 * 處理虧欠的靈魂移動技能 (等級二)
 * 射程2 傷害2，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得2點能量，恢復1點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 造成的傷害值
 */
int matchGirl_indebted_soul(game* g, int player_id, int target_id, int max_matches) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害2
    int damage = 2;
    matchGirl_apply_damage(target, damage);
    
    // 限制最多回收O張火柴
    if (max_matches > g->nowMOV) max_matches = g->nowMOV;
    
    // 回收火柴並獲得能量和生命
    int matches_returned = matchGirl_return_matches_from_graveyard(g, player_id, target_id, max_matches);
    attacker->energy += matches_returned * 2; // 每張火柴獲得2點能量
    if (attacker->energy > 25) attacker->energy = 25;
    
    attacker->life += matches_returned; // 每張火柴恢復1點生命
    if (attacker->life > attacker->maxlife) attacker->life = attacker->maxlife;
    
    return damage;
}

/**
 * 處理殘破的靈魂移動技能 (等級三)
 * 射程3 傷害3，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得3點能量，恢復2點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 造成的傷害值
 */
int matchGirl_broken_soul(game* g, int player_id, int target_id, int max_matches) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害3
    int damage = 3;
    matchGirl_apply_damage(target, damage);
    
    // 限制最多回收O張火柴
    if (max_matches > g->nowMOV) max_matches = g->nowMOV;
    
    // 回收火柴並獲得能量和生命
    int matches_returned = matchGirl_return_matches_from_graveyard(g, player_id, target_id, max_matches);
    attacker->energy += matches_returned * 3; // 每張火柴獲得3點能量
    if (attacker->energy > 25) attacker->energy = 25;
    
    attacker->life += matches_returned * 2; // 每張火柴恢復2點生命
    if (attacker->life > attacker->maxlife) attacker->life = attacker->maxlife;
    
    return damage;
}

/**
 * 處理地獄烈焰必殺技能
 * 射程1 傷害X，X為你當前擁有的能量數的一半（向上取整）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int matchGirl_hell_flame(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害等於當前能量的一半（向上取整）
    int damage = (attacker->energy + 1) / 2;
    
    // 造成傷害
    matchGirl_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理厄運降臨必殺技能
 * 射程3，棄掉對手牌庫頂部6張牌，每有一張火柴造成一點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int matchGirl_doom_descent(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    int damage = 0;
    int cards_to_discard = 6;
    
    // 棄掉對手牌庫頂部6張牌
    for (int i = 0; i < cards_to_discard && target->deck.SIZE > 0; i++) {
        int card = popup_vector(&target->deck);
        if (card == 134) { // 火柴牌
            damage++;
        }
        pushbackVector(&target->graveyard, card);
    }
    
    // 造成傷害
    matchGirl_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理貪婪詛咒必殺技能
 * 將火柴牌庫至多三張火柴放至對手牌庫頂
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 放置的火柴數量
 */
int matchGirl_greed_curse(game* g, int player_id, int target_id) {
    return matchGirl_place_matches_to_target_deck(g, player_id, target_id, 3);
}

// 蛻變效果處理

/**
 * 處理痛苦的儀式蛻變效果
 * 當你使用攻擊行動或是攻擊技能時，可以從對手棄牌堆將至多一張火柴放回火柴牌庫，該次傷害+2
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 增加的傷害值
 */
int matchGirl_painful_ritual_metamorphosis(game* g, int player_id, int target_id) {
    int matches_returned = matchGirl_return_matches_from_graveyard(g, player_id, target_id, 1);
    
    if (matches_returned > 0) {
        return 2; // 該次傷害+2
    }
    
    return 0;
}

/**
 * 處理放縱的渴望蛻變效果
 * 當你使用一個防禦技能時，可以從對手棄牌堆將至多1張火柴放回火柴牌庫來額外抽一張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 是否成功執行
 */
int matchGirl_indulgent_desire_metamorphosis(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    
    int matches_returned = matchGirl_return_matches_from_graveyard(g, player_id, target_id, 1);
    
    if (matches_returned > 0) {
        matchGirl_draw_cards(p, 1);
        return 1;
    }
    
    return 0;
}

/**
 * 處理魔鬼的凝視蛻變效果
 * 在你的生命因承受傷害而減少後（非失去生命），可以從對手棄牌堆將至多1張火柴放回火柴牌庫，向任意方向移動一格（並非移動行動）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param direction 移動方向 (0:左, 1:右)
 * @return 是否成功執行
 */
int matchGirl_devil_gaze_metamorphosis(game* g, int player_id, int target_id, int direction) {
    player* p = &g->players[player_id];
    
    int matches_returned = matchGirl_return_matches_from_graveyard(g, player_id, target_id, 1);
    
    if (matches_returned > 0) {
        // 向指定方向移動一格
        int new_x = p->locate[0];
        if (direction == 0) { // 左
            new_x = p->locate[0] - 1;
            if (new_x >= 1) p->locate[0] = new_x;
        } else { // 右
            new_x = p->locate[0] + 1;
            if (new_x <= 9) p->locate[0] = new_x;
        }
        return 1;
    }
    
    return 0;
}

/**
 * 處理火焰的捉弄蛻變效果
 * 當對手使用一張火柴牌時額外獲得一點能量（可與其他蛻變牌累積），火柴牌不能作為攻擊牌使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_flame_trickery_metamorphosis(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    p->energy += 1;
    if (p->energy > 25) p->energy = 25;
    
    return 1;
}

/**
 * 處理欲望的捉弄蛻變效果
 * 當對手使用一張火柴牌時額外獲得一點能量（可與其他蛻變牌累積），火柴牌不能作為防禦牌使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_desire_trickery_metamorphosis(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    p->energy += 1;
    if (p->energy > 25) p->energy = 25;
    
    return 1;
}

/**
 * 處理命運的捉弄蛻變效果
 * 當對手使用一張火柴牌時額外獲得一點能量（可與其他蛻變牌累積），火柴牌不能作為移動牌使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_fate_trickery_metamorphosis(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    p->energy += 1;
    if (p->energy > 25) p->energy = 25;
    
    return 1;
}

// 特殊規則處理

/**
 * 處理火柴女孩的特殊放置火柴規則
 * 每次自己行動回合限一次，如果對手位於相鄰的格子，可以將火柴牌從火柴牌庫放置到對手牌庫頂
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 是否成功放置火柴
 */
int matchGirl_special_place_match_rule(game* g, int player_id, int target_id) {
    // 檢查對手是否相鄰
    if (!matchGirl_is_target_adjacent(g, player_id, target_id)) {
        return 0;
    }
    
    // 放置一張火柴到對手牌庫頂
    return matchGirl_place_matches_to_target_deck(g, player_id, target_id, 1);
}

/**
 * 處理對手使用火柴牌的效果
 * 當對手使用一張火柴牌（包含捨棄）你獲得一點能量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_opponent_uses_match(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    p->energy += 1;
    if (p->energy > 25) p->energy = 25;
    
    return 1;
}

// 輔助函數實作

/**
 * 檢查對手是否在相鄰位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 相鄰返回1，否則返回0
 */
int matchGirl_is_target_adjacent(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int distance = abs(p->locate[0] - target->locate[0]);
    return (distance == 1);
}

/**
 * 計算火柴系統中的火柴數量
 * @param p 玩家指標
 * @return 火柴系統中的火柴數量
 */
int matchGirl_get_match_deck_count(player* p) {
    return p->matchGirl.remindMatch;
}

/**
 * 計算對手棄牌堆中的火柴數量
 * @param target 目標玩家指標
 * @return 棄牌堆中的火柴數量
 */
int matchGirl_count_matches_in_graveyard(player* target) {
    int match_count = 0;
    
    for (int i = 0; i < target->graveyard.SIZE; i++) {
        if (target->graveyard.array[i] == 134) { // 火柴牌ID
            match_count++;
        }
    }
    
    return match_count;
}

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int matchGirl_draw_cards(player* p, int count) {
    int actual_drawn = 0;
    
    for (int i = 0; i < count && p->deck.SIZE > 0; i++) {
        int card = popup_vector(&p->deck);
        if (card != -1) {
            pushbackVector(&p->hand, card);
            actual_drawn++;
        }
    }
    
    return actual_drawn;
}

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int matchGirl_apply_damage(player* target, int damage) {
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
 * 檢查火柴女孩是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int matchGirl_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 能量強化
            return p->energy >= 3; // 至少需要3點能量才能強化
            
        case 5: // 放置火柴
            return p->matchGirl.remindMatch > 0;
            
        default:
            return 0;
    }
}

/**
 * 處理火柴女孩的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void matchGirl_end_turn_effect(game* g, int player_id) {
    // 火柴女孩沒有特殊的回合結束效果
    // 但需要重置每回合限一次的標記
}

/**
 * 處理火柴女孩的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int matchGirl_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 痛苦的儀式：攻擊時可回收火柴增加傷害
            return 1; // 被動效果，在攻擊時觸發
            
        case 1: // 放縱的渴望：防禦時可回收火柴額外抽牌
            return 1; // 被動效果，在防禦時觸發
            
        case 2: // 魔鬼的凝視：受傷後可回收火柴並移動
            return 1; // 被動效果，在受傷後觸發
            
        case 3: // 火焰的捉弄：對手使用火柴時獲得能量，火柴不能當攻擊牌
            return 1; // 被動效果
            
        case 4: // 欲望的捉弄：對手使用火柴時獲得能量，火柴不能當防禦牌
            return 1; // 被動效果
            
        case 5: // 命運的捉弄：對手使用火柴時獲得能量，火柴不能當移動牌
            return 1; // 被動效果
            
        default:
            return 0;
    }
}

/**
 * 執行火柴女孩的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_match_girl_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters";
        return false;
    }
    
    player* p = &g->players[player_id];
    player* target = (target_id < 4) ? &g->players[target_id] : NULL;
    UNUSED(p);
    UNUSED(target);
    
    // Initialize result
    result->success = false;
    result->damage_dealt = 0;
    result->healing_done = 0;
    result->energy_consumed = 0;
    result->error_message = NULL;
    
    // Route based on card ID - 這裡需要根據實際的火柴女孩卡牌ID範圍來實現
    // 暫時返回未實現狀態
    result->error_message = "Match Girl card effects not fully implemented yet";
    return false;
}

// ===== Phase 3: 被動效果系統實作 =====

/**
 * 檢查蛻變卡被動效果是否應該觸發
 * @param p 玩家指標
 * @param metamorphosis_id 蛻變卡ID (163-168)
 * @param trigger 觸發類型
 * @return 是否應該觸發
 */
bool matchGirl_check_metamorphosis_passive(player* p, int metamorphosis_id, trigger_type trigger) {
    // 檢查玩家是否擁有該蛻變卡
    if (!matchGirl_has_metamorphosis_card(p, metamorphosis_id)) {
        return false;
    }
    
    // 根據蛻變卡ID和觸發類型判斷
    switch (metamorphosis_id) {
        case 163: // 痛苦的儀式
            return (trigger == TRIGGER_ON_ATTACK);
            
        case 164: // 放縱的渴望
            return (trigger == TRIGGER_ON_DEFENSE);
            
        case 165: // 魔鬼的凝視
            return (trigger == TRIGGER_ON_DAMAGE);
            
        case 166: // 火焰的捉弄
        case 167: // 欲望的捉弄
        case 168: // 命運的捉弄
            return (trigger == TRIGGER_ON_OPPONENT_MATCH_USE);
            
        default:
            return false;
    }
}

/**
 * 應用蛻變卡被動效果
 * @param p 玩家指標
 * @param metamorphosis_id 蛻變卡ID
 * @param g 遊戲狀態指標
 */
void matchGirl_apply_metamorphosis_effect(player* p, int metamorphosis_id, game* g) {
    // 這個函數負責實際觸發效果，設置遊戲狀態為 RECYCLE_MATCH
    // 具體的效果實作在對應的蛻變函數中
    
    int player_id = -1;
    // 找到玩家ID
    for (int i = 0; i < 4; i++) {
        if (&g->players[i] == p) {
            player_id = i;
            break;
        }
    }
    
    if (player_id == -1) return;
    
    switch (metamorphosis_id) {
        case 163: // 痛苦的儀式
        case 164: // 放縱的渴望
        case 165: // 魔鬼的凝視
            // 這些效果需要進入 RECYCLE_MATCH 狀態讓玩家選擇是否回收火柴
            g->status = RECYCLE_MATCH;
            g->now_turn_player_id = player_id;
            break;
            
        case 166: // 火焰的捉弄
        case 167: // 欲望的捉弄
        case 168: // 命運的捉弄
            // 這些是即時觸發的能量獲得效果
            matchGirl_gain_energy_from_opponent_match(p, g);
            break;
    }
}

/**
 * 檢查火柴牌是否可以作為指定類型使用
 * @param p 玩家指標
 * @param type 使用類型
 * @return 是否可以使用
 */
bool matchGirl_can_use_match_as_type(player* p, match_use_type type) {
    // 檢查是否有對應的限制蛻變卡
    switch (type) {
        case MATCH_AS_ATTACK:
            // 火焰的捉弄 (166) - 火柴不能作為攻擊牌使用
            return !matchGirl_has_metamorphosis_card(p, 166);
            
        case MATCH_AS_DEFENSE:
            // 欲望的捉弄 (167) - 火柴不能作為防禦牌使用
            return !matchGirl_has_metamorphosis_card(p, 167);
            
        case MATCH_AS_MOVE:
            // 命運的捉弄 (168) - 火柴不能作為移動牌使用
            return !matchGirl_has_metamorphosis_card(p, 168);
            
        default:
            return true;
    }
}

/**
 * 從對手使用火柴獲得能量
 * @param p 玩家指標
 * @param g 遊戲狀態指標
 */
void matchGirl_gain_energy_from_opponent_match(player* p, game* g) {
    // 檢查擁有哪些捉弄系列蛻變卡，每張都會觸發額外能量
    int energy_gain = 0;
    
    if (matchGirl_has_metamorphosis_card(p, 166)) { // 火焰的捉弄
        energy_gain += matchGirl_flame_trickery_metamorphosis(g,
            (p - g->players)); // 計算玩家ID
    }
    
    if (matchGirl_has_metamorphosis_card(p, 167)) { // 欲望的捉弄
        energy_gain += matchGirl_desire_trickery_metamorphosis(g,
            (p - g->players));
    }
    
    if (matchGirl_has_metamorphosis_card(p, 168)) { // 命運的捉弄
        energy_gain += matchGirl_fate_trickery_metamorphosis(g,
            (p - g->players));
    }
}

/**
 * 攻擊被動效果觸發
 * @param g 遊戲狀態指標
 * @param player_id 攻击者ID
 * @param target_id 目標ID
 */
void matchGirl_trigger_attack_passive(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    
    // 檢查是否有痛苦的儀式 (163)
    if (matchGirl_check_metamorphosis_passive(p, 163, TRIGGER_ON_ATTACK)) {
        matchGirl_apply_metamorphosis_effect(p, 163, g);
    }
}

/**
 * 防禦被動效果觸發
 * @param g 遊戲狀態指標
 * @param player_id 防禦者ID
 * @param target_id 目標ID
 */
void matchGirl_trigger_defense_passive(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    
    // 檢查是否有放縱的渴望 (164)
    if (matchGirl_check_metamorphosis_passive(p, 164, TRIGGER_ON_DEFENSE)) {
        matchGirl_apply_metamorphosis_effect(p, 164, g);
    }
}

/**
 * 受傷被動效果觸發
 * @param g 遊戲狀態指標
 * @param player_id 受傷者ID
 * @param target_id 攻击者ID
 */
void matchGirl_trigger_damage_passive(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    
    // 檢查是否有魔鬼的凝視 (165)
    if (matchGirl_check_metamorphosis_passive(p, 165, TRIGGER_ON_DAMAGE)) {
        matchGirl_apply_metamorphosis_effect(p, 165, g);
    }
}

/**
 * 對手使用火柴被動效果觸發
 * @param g 遊戲狀態指標
 * @param opponent_id 火柴女孩玩家ID
 * @param match_user_id 使用火柴的玩家ID
 */
void matchGirl_trigger_opponent_match_passive(game* g, int opponent_id, int match_user_id) {
    player* match_girl = &g->players[opponent_id];
    
    // 檢查捉弄系列蛻變卡並觸發能量獲得
    if (matchGirl_check_metamorphosis_passive(match_girl, 166, TRIGGER_ON_OPPONENT_MATCH_USE) ||
        matchGirl_check_metamorphosis_passive(match_girl, 167, TRIGGER_ON_OPPONENT_MATCH_USE) ||
        matchGirl_check_metamorphosis_passive(match_girl, 168, TRIGGER_ON_OPPONENT_MATCH_USE)) {
        
        matchGirl_gain_energy_from_opponent_match(match_girl, g);
    }
}

/**
 * 初始化火柴牌庫系統
 * @param player_id 玩家ID
 */
void init_match_deck(int player_id) {
    if (player_id < 0 || player_id >= 4) return;
    
    player_extensions* ext = &g_player_extensions[player_id];
    ext->match_deck_system.match_count = 12;
    
    for (int i = 0; i < 12; i++) {
        ext->match_deck_system.match_deck[i] = 134; // 火柴牌ID
    }
    
    ext->match_deck_system.match_deck_visible = true;
    ext->match_deck_system.matches_placed_this_turn = 0;
    
    log_engine("Initialized match deck for player %d with 12 matches", player_id);
}

/**
 * 增強版痛苦的儀式蛻變效果（整合事件系統）
 * @param g 遊戲狀態
 * @param player_id 玩家ID
 * @param target_id 目標ID
 * @return 增加的傷害值
 */
int matchGirl_painful_ritual_metamorphosis_enhanced(game* g, int player_id, int target_id) {
    if (!g || player_id >= 4 || player_id < 0) return 0;
    
    player* p = &g->players[player_id];
    
    // 檢查是否有痛苦的儀式蛻變卡
    if (!matchGirl_has_metamorphosis_card(p, 163)) {
        return 0;
    }
    
    // 執行原有的痛苦的儀式效果
    int base_damage = matchGirl_painful_ritual_metamorphosis(g, player_id, target_id);
    
    log_engine("Enhanced Painful Ritual triggered: +%d damage", base_damage);
    return base_damage;
}

/**
 * 增強版放縱的渴望蛻變效果（整合事件系統）
 * @param g 遊戲狀態
 * @param player_id 玩家ID
 * @param target_id 目標ID
 * @return 是否成功執行
 */
int matchGirl_indulgent_desire_metamorphosis_enhanced(game* g, int player_id, int target_id) {
    if (!g || player_id >= 4 || player_id < 0) return 0;
    
    player* p = &g->players[player_id];
    
    // 檢查是否有放縱的渴望蛻變卡
    if (!matchGirl_has_metamorphosis_card(p, 164)) {
        return 0;
    }
    
    // 執行原有的放縱的渴望效果
    int result = matchGirl_indulgent_desire_metamorphosis(g, player_id, target_id);
    
    log_engine("Enhanced Indulgent Desire triggered: drew card");
    return result;
}

/**
 * 增強版魔鬼的凝視蛻變效果（整合事件系統）
 * @param g 遊戲狀態
 * @param player_id 玩家ID
 * @param target_id 目標ID
 * @param direction 移動方向
 * @return 是否成功執行
 */
int matchGirl_devil_gaze_metamorphosis_enhanced(game* g, int player_id, int target_id, int direction) {
    if (!g || player_id >= 4 || player_id < 0) return 0;
    
    player* p = &g->players[player_id];
    
    // 檢查是否有魔鬼的凝視蛻變卡
    if (!matchGirl_has_metamorphosis_card(p, 165)) {
        return 0;
    }
    
    // 執行原有的魔鬼的凝視效果
    int result = matchGirl_devil_gaze_metamorphosis(g, player_id, target_id, direction);
    
    log_engine("Enhanced Devil's Gaze triggered: moved 1 space");
    return result;
}

/**
 * 檢查玩家是否擁有指定蛻變卡
 * @param p 玩家指標
 * @param metamorphosis_id 蛻變卡ID (163-168)
 * @return 是否擁有
 */
bool matchGirl_has_metamorphosis_card(player* p, int metamorphosis_id) {
    for (int i = 0; i < p->metamorphosis.SIZE; i++) {
        if (p->metamorphosis.array[i] == metamorphosis_id) {
            return true;
        }
    }
    return false;
}

/**
 * 獲取指定蛻變卡的數量
 * @param p 玩家指標
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變卡數量
 */
int matchGirl_get_metamorphosis_count(player* p, int metamorphosis_id) {
    int count = 0;
    for (int i = 0; i < p->metamorphosis.SIZE; i++) {
        if (p->metamorphosis.array[i] == metamorphosis_id) {
            count++;
        }
    }
    return count;
}
