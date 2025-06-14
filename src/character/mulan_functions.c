#include "mulan_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// 花木蘭專屬函數實作
// 花木蘭有氣TOKEN系統和額外抽牌機制

/**
 * 初始化花木蘭的氣TOKEN系統
 * @param p 玩家指標
 */
void mulan_init_ki_system(player* p) {
    // 初始化氣TOKEN為0
    p->mulan.KI_TOKEN = 0;
    // 初始化額外卡牌和抽牌標記
    p->mulan.extraCard = 0;
    p->mulan.extraDraw = 0;
}

/**
 * 添加氣TOKEN
 * @param p 玩家指標
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int mulan_add_ki_tokens(player* p, int count) {
    int old_ki = p->mulan.KI_TOKEN;
    p->mulan.KI_TOKEN += count;
    
    // 氣TOKEN上限為12
    if (p->mulan.KI_TOKEN > 12) {
        p->mulan.KI_TOKEN = 12;
    }
    
    return p->mulan.KI_TOKEN - old_ki;
}

/**
 * 消耗氣TOKEN
 * @param p 玩家指標
 * @param count 要消耗的TOKEN數量
 * @return 實際消耗的TOKEN數量
 */
int mulan_spend_ki_tokens(player* p, int count) {
    int actual_spent = (count <= p->mulan.KI_TOKEN) ? 
                      count : p->mulan.KI_TOKEN;
    
    p->mulan.KI_TOKEN -= actual_spent;
    return actual_spent;
}

/**
 * 獲取當前氣TOKEN數量
 * @param p 玩家指標
 * @return 氣TOKEN數量
 */
int mulan_get_ki_count(player* p) {
    return p->mulan.KI_TOKEN;
}

/**
 * 設置額外抽牌標記
 * @param p 玩家指標
 * @param extra_draw 額外抽牌數量
 */
void mulan_set_extra_draw(player* p, int extra_draw) {
    p->mulan.extraDraw = extra_draw;
}

/**
 * 設置額外卡牌標記
 * @param p 玩家指標
 * @param extra_card 額外卡牌數量
 */
void mulan_set_extra_card(player* p, int extra_card) {
    p->mulan.extraCard = extra_card;
}

/**
 * 處理不容小覷攻擊技能 (等級一)
 * 射程1 傷害1+O，你可以將對手放置到你的另一個相鄰的格子
 * 如果對手位於戰鬥軌道邊緣的格子，你可以從他手牌中隨機棄掉一張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_not_underestimate(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 1 + o_value;
    
    // 造成傷害
    mulan_apply_damage(target, damage);
    
    // 將對手放置到相鄰格子
    mulan_move_target_adjacent(g, player_id, target_id);
    
    // 如果對手在邊緣，棄掉他的一張手牌
    if (mulan_is_at_edge(target)) {
        mulan_discard_random_card_from_hand(target);
    }
    
    return damage;
}

/**
 * 處理勢不可擋攻擊技能 (等級二)
 * 射程1 傷害2+O，功能同不容小覷
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_unstoppable(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 2 + o_value;
    
    // 造成傷害
    mulan_apply_damage(target, damage);
    
    // 將對手放置到相鄰格子
    mulan_move_target_adjacent(g, player_id, target_id);
    
    // 如果對手在邊緣，棄掉他的一張手牌
    if (mulan_is_at_edge(target)) {
        mulan_discard_random_card_from_hand(target);
    }
    
    return damage;
}

/**
 * 處理堅不可摧攻擊技能 (等級三)
 * 射程1 傷害3+O，功能同不容小覷
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_indestructible(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 3 + o_value;
    
    // 造成傷害
    mulan_apply_damage(target, damage);
    
    // 將對手放置到相鄰格子
    mulan_move_target_adjacent(g, player_id, target_id);
    
    // 如果對手在邊緣，棄掉他的一張手牌
    if (mulan_is_at_edge(target)) {
        mulan_discard_random_card_from_hand(target);
    }
    
    return damage;
}

/**
 * 處理以靜制動防禦技能 (等級一)
 * 防禦O，當你在本回合結束階段抽取卡牌時，可以花費X點氣來額外抽取X張牌，X至多為1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int mulan_static_control(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 防禦O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int defense = o_value;
    
    // 獲得防禦值
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 設置額外抽牌能力（最多1張）
    mulan_set_extra_draw(p, 1);
    
    return defense;
}

/**
 * 處理以柔克剛防禦技能 (等級二)
 * 防禦O，當你在本回合結束階段抽取卡牌時，可以花費X點氣來額外抽取X張牌，X至多為2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int mulan_soft_overcome_hard(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 防禦O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int defense = o_value;
    
    // 獲得防禦值
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 設置額外抽牌能力（最多2張）
    mulan_set_extra_draw(p, 2);
    
    return defense;
}

/**
 * 處理以弱勝強防禦技能 (等級三)
 * 防禦O，當你在本回合結束階段抽取卡牌時，可以花費X點氣來額外抽取X張牌，X至多為3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int mulan_weak_defeat_strong(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 防禦O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int defense = o_value;
    
    // 獲得防禦值
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 設置額外抽牌能力（最多3張）
    mulan_set_extra_draw(p, 3);
    
    return defense;
}

/**
 * 處理永不退縮移動技能 (等級一)
 * 射程1 傷害1，將對手擊退O格，之後將你放置到一個與對手相鄰的格子
 * 如果對手位於戰鬥軌道的邊緣，你可以從他的手牌中隨機捨棄一張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_never_retreat(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害1
    int damage = 1;
    mulan_apply_damage(target, damage);
    
    // 將對手擊退O格
    mulan_knockback_target(g, target_id, g->nowMOV);
    
    // 將自己放置到與對手相鄰的格子
    mulan_move_adjacent_to_target(g, player_id, target_id);
    
    // 如果對手在邊緣，棄掉他的一張手牌
    if (mulan_is_at_edge(target)) {
        mulan_discard_random_card_from_hand(target);
    }
    
    return damage;
}

/**
 * 處理毫不留情移動技能 (等級二)
 * 射程1 傷害2，功能同永不退縮
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_no_mercy(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害2
    int damage = 2;
    mulan_apply_damage(target, damage);
    
    // 將對手擊退O格
    mulan_knockback_target(g, target_id, g->nowMOV);
    
    // 將自己放置到與對手相鄰的格子
    mulan_move_adjacent_to_target(g, player_id, target_id);
    
    // 如果對手在邊緣，棄掉他的一張手牌
    if (mulan_is_at_edge(target)) {
        mulan_discard_random_card_from_hand(target);
    }
    
    return damage;
}

/**
 * 處理絕不饒恕移動技能 (等級三)
 * 射程1 傷害3，功能同永不退縮
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_never_forgive(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害3
    int damage = 3;
    mulan_apply_damage(target, damage);
    
    // 將對手擊退O格
    mulan_knockback_target(g, target_id, g->nowMOV);
    
    // 將自己放置到與對手相鄰的格子
    mulan_move_adjacent_to_target(g, player_id, target_id);
    
    // 如果對手在邊緣，棄掉他的一張手牌
    if (mulan_is_at_edge(target)) {
        mulan_discard_random_card_from_hand(target);
    }
    
    return damage;
}

/**
 * 處理氣沖雲霄必殺技能
 * 當你在本回合結束階段抽取卡牌時，額外抽取4張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mulan_ki_to_sky(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 設置額外抽取4張牌
    mulan_set_extra_draw(p, 4);
    
    return 1;
}

/**
 * 處理直面混沌必殺技能
 * 將你放置到一個與對手相鄰的格子並立即獲得3點氣
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 技能效果處理結果
 */
int mulan_face_chaos(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    
    // 移動到與對手相鄰的格子
    mulan_move_adjacent_to_target(g, player_id, target_id);
    
    // 獲得3點氣
    mulan_add_ki_tokens(p, 3);
    
    return 1;
}

/**
 * 處理雷霆一擊必殺技能
 * 射程1，立即花費你所有的氣來獲得傷害X，X等於你花費的氣的量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mulan_thunder_strike(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 花費所有氣TOKEN
    int ki_spent = mulan_spend_ki_tokens(attacker, attacker->mulan.KI_TOKEN);
    
    // 傷害等於花費的氣
    int damage = ki_spent;
    
    // 造成傷害
    mulan_apply_damage(target, damage);
    
    return damage;
}

// 蛻變效果處理

/**
 * 處理氣慣全身蛻變效果
 * 當你使用一個攻擊行動或是攻擊技能時，你可以花費X點氣來獲得傷害+X，X至多為3
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param ki_to_spend 要花費的氣TOKEN數量
 * @return 增加的傷害值
 */
int mulan_ki_throughout_body(game* g, int player_id, int ki_to_spend) {
    player* p = &g->players[player_id];
    
    // 限制最多花費3點氣
    if (ki_to_spend > 3) ki_to_spend = 3;
    
    // 花費氣TOKEN
    int actual_spent = mulan_spend_ki_tokens(p, ki_to_spend);
    
    // 增加等量傷害
    return actual_spent;
}

/**
 * 處理暴風前夕蛻變效果
 * 在你的回合開始階段，獲得1點氣（此蛻變牌的效果可以累積）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的氣TOKEN數量
 */
int mulan_before_storm(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 獲得1點氣
    return mulan_add_ki_tokens(p, 1);
}

/**
 * 處理主宰命運蛻變效果
 * 在你回合結束階段抽取卡牌之後，你可以棄掉1張手牌，之後再抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要棄掉的卡牌索引
 * @return 是否成功執行
 */
int mulan_master_destiny(game* g, int player_id, int card_index) {
    player* p = &g->players[player_id];
    
    // 檢查卡牌索引有效性
    if (card_index < 0 || card_index >= p->hand.SIZE) {
        return 0;
    }
    
    // 棄掉指定手牌
    int card = p->hand.array[card_index];
    eraseVector(&p->hand, card_index);
    pushbackVector(&p->graveyard, card);
    
    // 抽取1張牌
    mulan_draw_cards(p, 1);
    
    return 1;
}

/**
 * 處理長驅直入蛻變效果
 * 當你使用一個移動行動時，你可以花費X點氣向相同方向額外移動X格，X至多為3
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param ki_to_spend 要花費的氣TOKEN數量
 * @param direction 移動方向
 * @return 額外移動的格數
 */
int mulan_drive_straight_in(game* g, int player_id, int ki_to_spend, int direction) {
    player* p = &g->players[player_id];
    
    // 限制最多花費3點氣
    if (ki_to_spend > 3) ki_to_spend = 3;
    
    // 花費氣TOKEN
    int actual_spent = mulan_spend_ki_tokens(p, ki_to_spend);
    
    // 向相同方向額外移動
    int current_x = p->locate[0];
    int new_x = current_x;
    
    if (direction == 0) { // 左
        new_x = current_x - actual_spent;
        if (new_x < 1) new_x = 1;
    } else { // 右
        new_x = current_x + actual_spent;
        if (new_x > 9) new_x = 9;
    }
    
    p->locate[0] = new_x;
    
    return actual_spent;
}

// 特殊規則處理

/**
 * 處理花木蘭的防禦反擊特殊規則
 * 在你對手的回合每當他對你造成傷害時（包含0點傷害），你可以從手牌中捨棄至多一張防禦牌（或通用牌）
 * 來將傷害減少X並獲得X點氣，X等於這張棄掉的牌的等級
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要棄掉的卡牌索引
 * @param incoming_damage 即將受到的傷害
 * @return 減少的傷害值
 */
int mulan_defensive_counter(game* g, int player_id, int card_index, int incoming_damage) {
    player* p = &g->players[player_id];
    
    // 檢查卡牌索引有效性
    if (card_index < 0 || card_index >= p->hand.SIZE) {
        return 0;
    }
    
    int card_id = p->hand.array[card_index];
    
    // 檢查是否為防禦牌或通用牌
    if (!mulan_is_defense_or_general_card(card_id)) {
        return 0;
    }
    
    // 獲取卡牌等級（簡化：假設卡牌ID對應等級）
    int card_level = mulan_get_card_level(card_id);
    
    // 棄掉卡牌
    eraseVector(&p->hand, card_index);
    pushbackVector(&p->graveyard, card_id);
    
    // 獲得等於卡牌等級的氣TOKEN
    mulan_add_ki_tokens(p, card_level);
    
    // 減少等量傷害
    return card_level;
}

// 輔助函數實作

/**
 * 將對手移動到相鄰位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 */
void mulan_move_target_adjacent(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int player_x = p->locate[0];
    int target_x = target->locate[0];
    
    // 將目標移動到玩家的另一側
    if (target_x < player_x) {
        // 目標在左邊，移動到右邊
        int new_x = player_x + 1;
        if (new_x <= 9) target->locate[0] = new_x;
    } else {
        // 目標在右邊或同位置，移動到左邊
        int new_x = player_x - 1;
        if (new_x >= 1) target->locate[0] = new_x;
    }
}

/**
 * 將對手擊退指定距離
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param distance 擊退距離
 */
void mulan_knockback_target(game* g, int target_id, int distance) {
    player* target = &g->players[target_id];
    
    // 簡化實作：向右擊退
    int new_x = target->locate[0] + distance;
    if (new_x > 9) new_x = 9;
    
    target->locate[0] = new_x;
}

/**
 * 移動到與目標相鄰的位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 */
void mulan_move_adjacent_to_target(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int target_x = target->locate[0];
    
    // 移動到目標左邊或右邊
    if (target_x > 1) {
        p->locate[0] = target_x - 1;
    } else {
        p->locate[0] = target_x + 1;
    }
    p->locate[1] = target->locate[1];
}

/**
 * 檢查玩家是否在戰鬥軌道邊緣
 * @param p 玩家指標
 * @return 在邊緣返回1，否則返回0
 */
int mulan_is_at_edge(player* p) {
    return (p->locate[0] == 1 || p->locate[0] == 9);
}

/**
 * 從手牌中隨機棄掉一張牌
 * @param p 玩家指標
 */
void mulan_discard_random_card_from_hand(player* p) {
    if (p->hand.SIZE > 0) {
        int random_index = rand() % p->hand.SIZE;
        int card = p->hand.array[random_index];
        eraseVector(&p->hand, random_index);
        pushbackVector(&p->graveyard, card);
    }
}

/**
 * 檢查卡牌是否為防禦牌或通用牌
 * @param card_id 卡牌ID
 * @return 是防禦或通用牌返回1，否則返回0
 */
int mulan_is_defense_or_general_card(int card_id) {
    card_type type = get_card_type(card_id);
    return (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL);
}

/**
 * 獲取卡牌等級
 * @param card_id 卡牌ID
 * @return 卡牌等級
 */
int mulan_get_card_level(int card_id) {
    // 簡化實作：根據ID範圍判斷等級
    if (card_id >= 1 && card_id <= 3) return 1; // LV1攻擊牌
    if (card_id >= 4 && card_id <= 6) return (card_id - 3); // 防禦牌等級
    if (card_id >= 7 && card_id <= 9) return (card_id - 6); // 移動牌等級
    if (card_id >= 10 && card_id <= 12) return (card_id - 9); // 通用牌等級
    return 1; // 預設等級1
}

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int mulan_draw_cards(player* p, int count) {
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
int mulan_apply_damage(player* target, int damage) {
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
 * 處理花木蘭的額外抽牌效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 實際抽到的牌數
 */
int mulan_process_extra_draw(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    if (p->mulan.extraDraw <= 0) {
        return 0;
    }
    
    // 可以花費氣TOKEN來額外抽牌
    int max_ki_to_spend = (p->mulan.extraDraw <= p->mulan.KI_TOKEN) ? 
                         p->mulan.extraDraw : p->mulan.KI_TOKEN;
    
    if (max_ki_to_spend > 0) {
        // 花費氣TOKEN
        int ki_spent = mulan_spend_ki_tokens(p, max_ki_to_spend);
        
        // 額外抽牌
        int cards_drawn = mulan_draw_cards(p, ki_spent);
        
        // 重置額外抽牌標記
        p->mulan.extraDraw = 0;
        
        return cards_drawn;
    }
    
    return 0;
}

/**
 * 檢查花木蘭是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int mulan_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 使用氣TOKEN增強
            return p->mulan.KI_TOKEN > 0;
            
        default:
            return 0;
    }
}

/**
 * 處理花木蘭的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void mulan_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 處理額外抽牌效果
    mulan_process_extra_draw(g, player_id);
    
    // 重置額外抽牌標記
    p->mulan.extraDraw = 0;
    p->mulan.extraCard = 0;
}

/**
 * 處理花木蘭的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int mulan_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 氣慣全身：使用攻擊時可花費氣增加傷害
            return 1; // 被動效果，在攻擊時觸發
            
        case 1: // 暴風前夕：回合開始時獲得1點氣
            return mulan_before_storm(g, player_id);
            
        case 2: // 主宰命運：回合結束時可棄一抽一
            return 1; // 被動效果，在回合結束時可選擇觸發
            
        case 3: // 長驅直入：移動時可花費氣額外移動
            return 1; // 被動效果，在移動時觸發
            
        default:
            return 0;
    }
}

/**
 * 執行花木蘭的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mulan_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // Route based on card ID - 這裡需要根據實際的花木蘭卡牌ID範圍來實現
    // 暫時返回未實現狀態
    result->error_message = "Mulan card effects not fully implemented yet";
    return false;
    
    switch (card_id) {
        // ========== Attack Skills ==========
        case 11: // 不容小覷 (Not Underestimate)
            result->damage_dealt = mulan_not_underestimate(g, player_id, target_id);
            result->success = true;
            return true;
            
        case 12: // 勢不可擋 (Unstoppable)
            result->damage_dealt = mulan_unstoppable(g, player_id, target_id);
            result->success = true;
            return true;
            
        case 13: // 堅不可摧 (Indestructible)
            result->damage_dealt = mulan_indestructible(g, player_id, target_id);
            result->success = true;
            return true;
            
        // ========== Defense Skills ==========
        case 14: // 以靜制動 (Static Control)
            result->healing_done = mulan_static_control(g, player_id);
            result->success = true;
            return true;
            
        case 15: // 以柔克剛 (Soft Overcome Hard)
            result->healing_done = mulan_soft_overcome_hard(g, player_id);
            result->success = true;
            return true;
            
        case 16: // 以弱勝強 (Weak Defeat Strong)
            result->healing_done = mulan_weak_defeat_strong(g, player_id);
            result->success = true;
            return true;
            
        // ========== Move Skills ==========
        case 17: // 永不退縮 (Never Retreat)
            result->damage_dealt = mulan_never_retreat(g, player_id, target_id);
            result->success = true;
            return true;
            
        case 18: // 毫不留情 (No Mercy)
            result->damage_dealt = mulan_no_mercy(g, player_id, target_id);
            result->success = true;
            return true;
            
        case 19: // 絕不饒恕 (Never Forgive)
            result->damage_dealt = mulan_never_forgive(g, player_id, target_id);
            result->success = true;
            return true;
            
        // ========== Special Skills ==========
        case 20: // 氣沖雲霄 (Ki to Sky)
            result->success = (mulan_ki_to_sky(g, player_id) == 1);
            return result->success;
            
        case 21: // 直面混沌 (Face Chaos)
            result->success = (mulan_face_chaos(g, player_id, target_id) == 1);
            return result->success;
            
        case 22: // 雷霆一擊 (Thunder Strike)
            result->damage_dealt = mulan_thunder_strike(g, player_id, target_id);
            result->energy_consumed = mulan_get_ki_count(&g->players[player_id]); // All ki was spent
            result->success = true;
            return true;
            
        // ========== Transformation Cards ==========
        case 135: // 氣慣全身 (Ki Throughout Body)
            result->success = (mulan_metamorphosis_effect(g, player_id, 0) == 1);
            return result->success;
            
        case 136: // 暴風前夕 (Before Storm)
            result->success = (mulan_metamorphosis_effect(g, player_id, 1) == 1);
            return result->success;
            
        case 137: // 主宰命運 (Master Destiny)
            result->success = (mulan_metamorphosis_effect(g, player_id, 2) == 1);
            return result->success;
            
        case 138: // 長驅直入 (Drive Straight In)
            result->success = (mulan_metamorphosis_effect(g, player_id, 3) == 1);
            return result->success;
            
        default:
            result->error_message = "Unknown Mulan card";
            return false;
    }
}

/**
 * 檢查花木蘭是否可以進行防禦反擊（受到傷害時棄置防禦/一般牌來減傷和獲得氣TOKEN）
 * @param p 花木蘭玩家指標
 * @return 可以進行防禦反擊返回1，否則返回0
 */
int mulan_can_defensive_counter(player* p) {
    if (!p || p->character != 4) return 0; // 必須是花木蘭
    
    // 檢查手牌中是否有防禦牌或一般牌可以棄置 (note: vector uses 1-based indexing)
    for (int i = 1; i <= p->hand.SIZE; i++) {
        int32_t card_id = p->hand.array[i];
        if (mulan_is_defense_or_general_card(card_id)) {
            return 1; // 找到可以棄置的卡牌
        }
    }
    
    return 0; // 沒有可以棄置的卡牌
}

/**
 * 處理花木蘭的防禦反擊傷害處理邏輯
 * @param g 遊戲狀態指標
 * @param target_player_id 受到傷害的花木蘭玩家ID
 * @param damage 原始傷害值
 * @return -1表示需要玩家選擇，>=0表示處理後的傷害值
 */
int mulan_apply_damage_with_defensive_counter_check(game* g, uint8_t target_player_id, int damage) {
    if (!g || target_player_id >= 4) return damage;
    
    player* target = &g->players[target_player_id];
    
    // 檢查是否為花木蘭且可以進行防禦反擊
    if (target->character != 4 || !mulan_can_defensive_counter(target)) {
        return damage; // 不是花木蘭或無法防禦反擊，直接返回原始傷害
    }
    
    // 暫時儲存傷害值在totalDamage中（類似其他角色的做法）
    g->totalDamage = damage;
    
    // 返回-1表示需要玩家選擇是否使用防禦反擊
    return -1;
}