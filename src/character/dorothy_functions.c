#include "dorothy_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// 桃樂絲專屬函數實作
// 使用 API/architecture.h 中定義的 dorothy.COMBO_TOKEN 和 canCombo

/**
 * 初始化桃樂絲的連擊TOKEN系統
 * @param p 玩家指標
 */
void dorothy_init_combo_system(player* p) {
    // 初始化連擊TOKEN為0
    p->dorothy.COMBO_TOKEN = 0;
    p->dorothy.canCombo = 0;
}

/**
 * 添加連擊TOKEN
 * @param p 玩家指標
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int dorothy_add_combo_tokens(player* p, int count) {
    int old_tokens = p->dorothy.COMBO_TOKEN;
    p->dorothy.COMBO_TOKEN += count;
    
    // 連擊TOKEN上限為12
    if (p->dorothy.COMBO_TOKEN > 12) {
        p->dorothy.COMBO_TOKEN = 12;
    }
    
    return p->dorothy.COMBO_TOKEN - old_tokens;
}

/**
 * 花費連擊TOKEN
 * @param p 玩家指標
 * @param count 要花費的TOKEN數量
 * @return 實際花費的TOKEN數量
 */
int dorothy_spend_combo_tokens(player* p, int count) {
    int actual_spent = (count <= p->dorothy.COMBO_TOKEN) ? 
                      count : p->dorothy.COMBO_TOKEN;
    
    p->dorothy.COMBO_TOKEN -= actual_spent;
    return actual_spent;
}

/**
 * 獲取當前連擊TOKEN數量
 * @param p 玩家指標
 * @return 連擊TOKEN數量
 */
int dorothy_get_combo_count(player* p) {
    return p->dorothy.COMBO_TOKEN;
}

/**
 * 檢查是否可以完成連擊
 * @param previous_damage 前一個攻擊的傷害
 * @param current_damage 當前攻擊的傷害
 * @return 可以連擊返回1，否則返回0
 */
int dorothy_can_combo(int previous_damage, int current_damage) {
    return (current_damage > previous_damage);
}

/**
 * 設置連擊狀態
 * @param p 玩家指標
 * @param can_combo 是否可以連擊
 */
void dorothy_set_combo_state(player* p, int can_combo) {
    p->dorothy.canCombo = can_combo;
}

/**
 * 處理目標確認攻擊技能 (等級一)
 * 射程1 傷害1+O，將對手擊退O格，如果對手位於戰鬥軌道邊緣而無法後退獲得傷害+X，X為無法後退的格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_target_confirm(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 1 + o_value;
    
    // 擊退O格
    int knockback_distance = o_value;
    int blocked_distance = dorothy_calculate_blocked_knockback(g, target_id, knockback_distance);
    
    // 額外傷害等於無法後退的格子數
    damage += blocked_distance;
    
    // 實際擊退
    dorothy_knockback_target(g, target_id, knockback_distance);
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理目標鎖定攻擊技能 (等級二)
 * 射程1 傷害2+O，將對手擊退O格，如果對手位於戰鬥軌道邊緣而無法後退獲得傷害+X，X為無法後退的格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_target_lock(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 2 + o_value;
    
    // 擊退O格
    int knockback_distance = o_value;
    int blocked_distance = dorothy_calculate_blocked_knockback(g, target_id, knockback_distance);
    
    // 額外傷害等於無法後退的格子數
    damage += blocked_distance;
    
    // 實際擊退
    dorothy_knockback_target(g, target_id, knockback_distance);
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理目標清除攻擊技能 (等級三)
 * 射程1 傷害3+O，將對手擊退O格，如果對手位於戰鬥軌道邊緣而無法後退獲得傷害+X，X為無法後退的格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_target_eliminate(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 3 + o_value;
    
    // 擊退O格
    int knockback_distance = o_value;
    int blocked_distance = dorothy_calculate_blocked_knockback(g, target_id, knockback_distance);
    
    // 額外傷害等於無法後退的格子數
    damage += blocked_distance;
    
    // 實際擊退
    dorothy_knockback_target(g, target_id, knockback_distance);
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理思想刺探防禦技能 (等級一)
 * 射程6 傷害O，你可以從手牌中棄掉至多1張基本牌，抽取X+1張牌，X為你棄掉的卡牌數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_discard 要棄掉的基本牌數量
 * @return 抽到的牌數
 */
int dorothy_mind_probe(game* g, int player_id, int target_id, int cards_to_discard) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 造成O點傷害
    dorothy_apply_damage(target, g->nowDEF);
    
    // 限制最多棄掉1張基本牌
    if (cards_to_discard > 1) cards_to_discard = 1;
    
    // 棄掉基本牌
    int actual_discarded = 0;
    for (int i = p->hand.SIZE - 1; i >= 0 && actual_discarded < cards_to_discard; i--) {
        if (dorothy_is_basic_card(p->hand.array[i])) {
            int card = p->hand.array[i];
            eraseVector(&p->hand, i);
            pushbackVector(&p->graveyard, card);
            actual_discarded++;
        }
    }
    
    // 抽取X+1張牌
    int cards_to_draw = actual_discarded + 1;
    return dorothy_draw_cards(p, cards_to_draw);
}

/**
 * 處理深度搜索防禦技能 (等級二)
 * 射程7 傷害O，你可以從手牌中棄掉至多2張基本牌，抽取X+1張牌，X為你棄掉的卡牌數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_discard 要棄掉的基本牌數量
 * @return 抽到的牌數
 */
int dorothy_deep_search(game* g, int player_id, int target_id, int cards_to_discard) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 造成O點傷害
    dorothy_apply_damage(target, g->nowDEF);
    
    // 限制最多棄掉2張基本牌
    if (cards_to_discard > 2) cards_to_discard = 2;
    
    // 棄掉基本牌
    int actual_discarded = 0;
    for (int i = p->hand.SIZE - 1; i >= 0 && actual_discarded < cards_to_discard; i--) {
        if (dorothy_is_basic_card(p->hand.array[i])) {
            int card = p->hand.array[i];
            eraseVector(&p->hand, i);
            pushbackVector(&p->graveyard, card);
            actual_discarded++;
        }
    }
    
    // 抽取X+1張牌
    int cards_to_draw = actual_discarded + 1;
    return dorothy_draw_cards(p, cards_to_draw);
}

/**
 * 處理讀取完畢防禦技能 (等級三)
 * 射程8 傷害O，你可以從手牌中棄掉至多3張基本牌，抽取X+1張牌，X為你棄掉的卡牌數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_discard 要棄掉的基本牌數量
 * @return 抽到的牌數
 */
int dorothy_read_complete(game* g, int player_id, int target_id, int cards_to_discard) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 造成O點傷害
    dorothy_apply_damage(target, g->nowDEF);
    
    // 限制最多棄掉3張基本牌
    if (cards_to_discard > 3) cards_to_discard = 3;
    
    // 棄掉基本牌
    int actual_discarded = 0;
    for (int i = p->hand.SIZE - 1; i >= 0 && actual_discarded < cards_to_discard; i--) {
        if (dorothy_is_basic_card(p->hand.array[i])) {
            int card = p->hand.array[i];
            eraseVector(&p->hand, i);
            pushbackVector(&p->graveyard, card);
            actual_discarded++;
        }
    }
    
    // 抽取X+1張牌
    int cards_to_draw = actual_discarded + 1;
    return dorothy_draw_cards(p, cards_to_draw);
}

/**
 * 處理發現敵蹤移動技能 (等級一)
 * 射程1+O 傷害X+1，X等於你與對手之間格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_discover_enemy(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 計算距離
    int distance = dorothy_calculate_distance(g, player_id, target_id);
    
    // 傷害 = 距離 + 1
    int damage = distance + 1;
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理進入視野移動技能 (等級二)
 * 射程2+O 傷害X+1，X等於你與對手之間格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_enter_sight(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 計算距離
    int distance = dorothy_calculate_distance(g, player_id, target_id);
    
    // 傷害 = 距離 + 1
    int damage = distance + 1;
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理使命終結移動技能 (等級三)
 * 射程3+O 傷害X+1，X等於你與對手之間格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_mission_end(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 計算距離
    int distance = dorothy_calculate_distance(g, player_id, target_id);
    
    // 傷害 = 距離 + 1
    int damage = distance + 1;
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理獅子必殺技能
 * 射程1，花費X個連擊TOKEN，獲得傷害X並獲得X點能量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_spend 要花費的連擊TOKEN數量
 * @return 造成的傷害值
 */
int dorothy_lion(game* g, int player_id, int target_id, int tokens_to_spend) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 花費連擊TOKEN
    int actual_spent = dorothy_spend_combo_tokens(attacker, tokens_to_spend);
    
    // 傷害等於花費的TOKEN數量
    int damage = actual_spent;
    
    // 造成傷害
    dorothy_apply_damage(target, damage);
    
    // 獲得等量能量
    attacker->energy += actual_spent;
    if (attacker->energy > 25) attacker->energy = 25;
    
    return damage;
}

/**
 * 處理鐵皮人必殺技能
 * 花費X個連擊TOKEN，恢復X點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tokens_to_spend 要花費的連擊TOKEN數量
 * @return 恢復的生命值
 */
int dorothy_tin_man(game* g, int player_id, int tokens_to_spend) {
    player* p = &g->players[player_id];
    
    // 花費連擊TOKEN
    int actual_spent = dorothy_spend_combo_tokens(p, tokens_to_spend);
    
    // 恢復等量生命
    p->life += actual_spent;
    if (p->life > p->maxlife) p->life = p->maxlife;
    
    return actual_spent;
}

/**
 * 處理稻草人必殺技能
 * 花費X個連擊TOKEN，抽取X/2張牌（向上取整）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tokens_to_spend 要花費的連擊TOKEN數量
 * @return 抽到的牌數
 */
int dorothy_scarecrow(game* g, int player_id, int tokens_to_spend) {
    player* p = &g->players[player_id];
    
    // 花費連擊TOKEN
    int actual_spent = dorothy_spend_combo_tokens(p, tokens_to_spend);
    
    // 抽牌數量為TOKEN數的一半（向上取整）
    int cards_to_draw = (actual_spent + 1) / 2;
    
    return dorothy_draw_cards(p, cards_to_draw);
}

// 蛻變效果處理

/**
 * 處理殺戮指令蛻變效果
 * 在你使用一個攻擊行動後如果你立即使用另一個攻擊行動並造成傷害大於前一個，完成一次連擊並獲得一個連擊TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param previous_damage 前一個攻擊的傷害
 * @param current_damage 當前攻擊的傷害
 * @return 是否成功連擊
 */
int dorothy_kill_command_metamorphosis(game* g, int player_id, int previous_damage, int current_damage) {
    player* p = &g->players[player_id];
    
    if (dorothy_can_combo(previous_damage, current_damage)) {
        dorothy_add_combo_tokens(p, 1);
        return 1;
    }
    
    return 0;
}

/**
 * 處理超越機器蛻變效果
 * 每當你完成一次連擊，如果後一個技能的等級高於前一個，額外獲得1個連擊TOKEN（可以與其他蛻變牌效果累積）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param previous_level 前一個技能等級
 * @param current_level 當前技能等級
 * @return 額外獲得的連擊TOKEN數量
 */
int dorothy_beyond_machine_metamorphosis(game* g, int player_id, int previous_level, int current_level) {
    player* p = &g->players[player_id];
    
    if (current_level > previous_level) {
        dorothy_add_combo_tokens(p, 1);
        return 1;
    }
    
    return 0;
}

/**
 * 處理獲准極刑蛻變效果
 * 在你使用任意一個技能之後，你可以從手牌棄掉任意數量的移動牌（或通用牌），將對手移動至多X格，X為你棄掉的所有卡牌O之和（不會打破連擊狀態）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param card_indices 要棄掉的卡牌索引陣列
 * @param card_count 要棄掉的卡牌數量
 * @param direction 移動方向
 * @return 移動的總距離
 */
int dorothy_authorized_execution_metamorphosis(game* g, int player_id, int target_id, int* card_indices, int card_count, int direction) {
    player* p = &g->players[player_id];
    
    int total_move_value = 0;
    
    // 從後往前棄掉卡牌以避免索引問題
    for (int i = card_count - 1; i >= 0; i--) {
        int index = card_indices[i];
        if (index >= 0 && index < p->hand.SIZE) {
            int card_id = p->hand.array[index];
            if (dorothy_is_move_or_general_card(card_id)) {
                total_move_value += dorothy_get_card_o_value(card_id);
                eraseVector(&p->hand, index);
                pushbackVector(&p->graveyard, card_id);
            }
        }
    }
    
    // 移動對手
    return dorothy_move_target(g, target_id, total_move_value, direction);
}

/**
 * 處理無所遁形蛻變效果
 * 每當你完成一次連擊，額外獲得1個連擊TOKEN（可以與其他蛻變牌效果累積）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 額外獲得的連擊TOKEN數量
 */
int dorothy_nowhere_to_hide_metamorphosis(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    dorothy_add_combo_tokens(p, 1);
    return 1;
}

// 特殊規則處理

/**
 * 處理桃樂絲的特殊連擊規則
 * 在你使用一個技能後可以立即使用另一個技能並且只打出技能牌而不為他打出基本牌（視為打出一張Lv0的基本牌）完成一次連擊並獲得一個連擊TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 是否成功連擊
 */
int dorothy_special_combo_rule(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 獲得一個連擊TOKEN
    dorothy_add_combo_tokens(p, 1);
    
    // 設置可以連擊狀態
    dorothy_set_combo_state(p, 1);
    
    return 1;
}

// 輔助函數實作

/**
 * 計算兩個位置之間的距離
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 距離
 */
int dorothy_calculate_distance(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    return abs(p->locate[0] - target->locate[0]);
}

/**
 * 計算擊退時無法後退的格子數
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param knockback_distance 擊退距離
 * @return 無法後退的格子數
 */
int dorothy_calculate_blocked_knockback(game* g, int target_id, int knockback_distance) {
    player* target = &g->players[target_id];
    
    int current_x = target->locate[0];
    int intended_x = current_x + knockback_distance;
    
    // 檢查是否會超出邊界（假設戰鬥軌道為1-9）
    if (intended_x > 9) {
        return intended_x - 9;
    }
    
    return 0;
}

/**
 * 擊退目標
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param distance 擊退距離
 * @return 實際擊退的距離
 */
int dorothy_knockback_target(game* g, int target_id, int distance) {
    player* target = &g->players[target_id];
    
    int old_x = target->locate[0];
    int new_x = old_x + distance;
    
    if (new_x > 9) new_x = 9;
    if (new_x < 1) new_x = 1;
    
    target->locate[0] = new_x;
    
    return new_x - old_x;
}

/**
 * 移動目標
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param distance 移動距離
 * @param direction 移動方向
 * @return 實際移動的距離
 */
int dorothy_move_target(game* g, int target_id, int distance, int direction) {
    player* target = &g->players[target_id];
    
    int old_x = target->locate[0];
    int new_x = old_x;
    
    if (direction == 0) { // 左
        new_x = old_x - distance;
        if (new_x < 1) new_x = 1;
    } else { // 右
        new_x = old_x + distance;
        if (new_x > 9) new_x = 9;
    }
    
    target->locate[0] = new_x;
    
    return abs(new_x - old_x);
}

/**
 * 檢查卡牌是否為基本牌
 * @param card_id 卡牌ID
 * @return 是基本牌返回1，否則返回0
 */
int dorothy_is_basic_card(int card_id) {
    // ID 1-10為基本牌
    return (card_id >= 1 && card_id <= 10);
}

/**
 * 檢查卡牌是否為移動牌或通用牌
 * @param card_id 卡牌ID
 * @return 是移動牌或通用牌返回1，否則返回0
 */
int dorothy_is_move_or_general_card(int card_id) {
    // ID 7-9為移動牌，10為通用牌
    return ((card_id >= 7 && card_id <= 9) || card_id == 10);
}

/**
 * 獲取卡牌的O值
 * @param card_id 卡牌ID
 * @return 卡牌的O值
 */
int dorothy_get_card_o_value(int card_id) {
    // 簡化實作：假設移動牌的O值對應其等級
    if (card_id >= 7 && card_id <= 9) {
        return card_id - 6; // LV1-3移動牌
    }
    if (card_id == 10) {
        return 1; // 通用牌為LV1
    }
    return 0;
}

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int dorothy_draw_cards(player* p, int count) {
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
int dorothy_apply_damage(player* target, int damage) {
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
 * 檢查桃樂絲是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int dorothy_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 連擊
            return p->dorothy.canCombo; // 檢查連擊狀態
            
        case 5: // 花費連擊TOKEN
            return p->dorothy.COMBO_TOKEN > 0;
            
        default:
            return 0;
    }
}

/**
 * 處理桃樂絲的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void dorothy_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 重置連擊狀態
    dorothy_set_combo_state(p, 0);
}

/**
 * 處理桃樂絲的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int dorothy_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 殺戮指令：連擊時獲得TOKEN
            return 1; // 被動效果，在連擊時觸發
            
        case 1: // 超越機器：技能等級提升時額外獲得TOKEN
            return 1; // 被動效果，在連擊時觸發
            
        case 2: // 獲准極刑：技能後可棄牌移動對手
            return 1; // 被動效果，在使用技能後觸發
            
        case 3: // 無所遁形：每次連擊額外獲得TOKEN
            return 1; // 被動效果，在連擊時觸發
            
        default:
            return 0;
    }
}

/**
 * 執行桃樂絲的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_dorothy_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // Route based on card ID - 這裡需要根據實際的桃樂絲卡牌ID範圍來實現
    // 暫時返回未實現狀態
    result->error_message = "Dorothy card effects not fully implemented yet";
    return false;
}
