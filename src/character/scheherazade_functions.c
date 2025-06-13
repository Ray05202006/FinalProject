#include "scheherazade_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// 山魯佐德專屬函數實作
// 使用 API/architecture.h 中定義的 scheherazade.destiny_TOKEN_locate 和 destiny_TOKEN_type

/**
 * 初始化山魯佐德的命運TOKEN系統
 * @param p 玩家指標
 */
void scheherazade_init_fate_system(player* p) {
    // 清空命運TOKEN向量
    clearVector(&p->scheherazade.destiny_TOKEN_locate);
    clearVector(&p->scheherazade.destiny_TOKEN_type);
    p->scheherazade.selectToken = -1;
}

/**
 * 添加藍色命運TOKEN到供應牌庫
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int scheherazade_add_blue_fate_tokens(game* g, int player_id, int supply_deck_id, int count) {
    player* p = &g->players[player_id];
    
    for (int i = 0; i < count; i++) {
        pushbackVector(&p->scheherazade.destiny_TOKEN_locate, supply_deck_id);
        pushbackVector(&p->scheherazade.destiny_TOKEN_type, 1); // 1:藍色
    }
    
    return count;
}

/**
 * 將藍色命運TOKEN翻轉為紅色
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @param count 要翻轉的TOKEN數量
 * @return 實際翻轉的TOKEN數量
 */
int scheherazade_flip_blue_to_red(game* g, int player_id, int supply_deck_id, int count) {
    player* p = &g->players[player_id];
    int flipped = 0;
    
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_locate.SIZE && flipped < count; i++) {
        if (p->scheherazade.destiny_TOKEN_locate.array[i] == supply_deck_id &&
            p->scheherazade.destiny_TOKEN_type.array[i] == 1) { // 藍色
            p->scheherazade.destiny_TOKEN_type.array[i] = 2; // 翻轉為紅色
            flipped++;
        }
    }
    
    return flipped;
}

/**
 * 翻轉任意藍色TOKEN為紅色（不指定供應牌庫）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param count 要翻轉的TOKEN數量
 * @return 實際翻轉的TOKEN數量
 */
int scheherazade_flip_any_blue_to_red(game* g, int player_id, int count) {
    player* p = &g->players[player_id];
    int flipped = 0;
    
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_locate.SIZE && flipped < count; i++) {
        if (p->scheherazade.destiny_TOKEN_type.array[i] == 1) { // 藍色
            p->scheherazade.destiny_TOKEN_type.array[i] = 2; // 翻轉為紅色
            flipped++;
        }
    }
    
    return flipped;
}

/**
 * 移動命運TOKEN到其他供應牌庫
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_deck 目標牌庫ID
 * @param count 要移動的TOKEN數量
 * @return 實際移動的TOKEN數量
 */
int scheherazade_move_fate_tokens(game* g, int player_id, int from_deck, int to_deck, int count) {
    player* p = &g->players[player_id];
    int moved = 0;
    
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_locate.SIZE && moved < count; i++) {
        if (p->scheherazade.destiny_TOKEN_locate.array[i] == from_deck) {
            p->scheherazade.destiny_TOKEN_locate.array[i] = to_deck;
            moved++;
        }
    }
    
    return moved;
}

/**
 * 獲取供應牌庫上的命運TOKEN數量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @param token_color 1:藍色, 2:紅色
 * @return TOKEN數量
 */
int scheherazade_get_fate_token_count(game* g, int player_id, int supply_deck_id, int token_color) {
    player* p = &g->players[player_id];
    int count = 0;
    
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_locate.SIZE; i++) {
        if (p->scheherazade.destiny_TOKEN_locate.array[i] == supply_deck_id &&
            p->scheherazade.destiny_TOKEN_type.array[i] == token_color) {
            count++;
        }
    }
    
    return count;
}

/**
 * 計算所有紅色命運TOKEN的數量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 紅色TOKEN總數
 */
int scheherazade_get_total_red_tokens(game* g, int player_id) {
    player* p = &g->players[player_id];
    int count = 0;
    
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_type.SIZE; i++) {
        if (p->scheherazade.destiny_TOKEN_type.array[i] == 2) { // 紅色
            count++;
        }
    }
    
    return count;
}

/**
 * 處理消除夢境攻擊技能 (等級一)
 * 射程1 傷害1+O，你可以將至多1枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_flip 要翻轉的TOKEN數量
 * @return 造成的傷害值
 */
int scheherazade_eliminate_dream(game* g, int player_id, int target_id, int tokens_to_flip) {
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 1 + o_value;
    
    // 翻轉至多1枚藍色TOKEN
    if (tokens_to_flip > 1) tokens_to_flip = 1;
    
    // 翻轉藍色TOKEN為紅色
    scheherazade_flip_any_blue_to_red(g, player_id, tokens_to_flip);
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理銷毀記憶攻擊技能 (等級二)
 * 射程2 傷害2+O，你可以將至多2枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_flip 要翻轉的TOKEN數量
 * @return 造成的傷害值
 */
int scheherazade_destroy_memory(game* g, int player_id, int target_id, int tokens_to_flip) {
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 2 + o_value;
    
    // 翻轉至多2枚藍色TOKEN
    if (tokens_to_flip > 2) tokens_to_flip = 2;
    
    // 翻轉藍色TOKEN為紅色
    scheherazade_flip_any_blue_to_red(g, player_id, tokens_to_flip);
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理扼殺存在攻擊技能 (等級三)
 * 射程3 傷害3+O，你可以將至多3枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_flip 要翻轉的TOKEN數量
 * @return 造成的傷害值
 */
int scheherazade_strangle_existence(game* g, int player_id, int target_id, int tokens_to_flip) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 3 + o_value;
    
    // 翻轉至多3枚藍色TOKEN
    if (tokens_to_flip > 3) tokens_to_flip = 3;
    
    // 翻轉藍色TOKEN為紅色
    scheherazade_flip_any_blue_to_red(g, player_id, tokens_to_flip);
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理浸沒之網防禦技能 (等級一)
 * 防禦O，將至多1枚命運TOKEN移動到另一個任意一個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_deck 目標牌庫ID
 * @param tokens_to_move 要移動的TOKEN數量
 * @return 獲得的防禦值
 */
int scheherazade_immersion_web(game* g, int player_id, int from_deck, int to_deck, int tokens_to_move) {
    player* p = &g->players[player_id];
    
    // 獲得防禦O
    int defense = g->nowDEF;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 移動至多1枚TOKEN
    if (tokens_to_move > 1) tokens_to_move = 1;
    scheherazade_move_fate_tokens(g, player_id, from_deck, to_deck, tokens_to_move);
    
    return defense;
}

/**
 * 處理沈迷之網防禦技能 (等級二)
 * 防禦O，將至多2枚命運TOKEN移動到另一個任意一個或多個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_decks 目標牌庫ID陣列
 * @param deck_count 目標牌庫數量
 * @param tokens_per_deck 每個牌庫分配的TOKEN數量陣列
 * @return 獲得的防禦值
 */
int scheherazade_addiction_web(game* g, int player_id, int from_deck, int* to_decks, int deck_count, int* tokens_per_deck) {
    player* p = &g->players[player_id];
    
    // 獲得防禦O
    int defense = g->nowDEF;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 移動至多2枚TOKEN
    int total_tokens = 0;
    for (int i = 0; i < deck_count && total_tokens < 2; i++) {
        int tokens_to_move = (tokens_per_deck[i] + total_tokens <= 2) ? 
                            tokens_per_deck[i] : (2 - total_tokens);
        scheherazade_move_fate_tokens(g, player_id, from_deck, to_decks[i], tokens_to_move);
        total_tokens += tokens_to_move;
    }
    
    return defense;
}

/**
 * 處理消融之網防禦技能 (等級三)
 * 防禦O，將至多3枚命運TOKEN移動到另一個任意一個或多個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_decks 目標牌庫ID陣列
 * @param deck_count 目標牌庫數量
 * @param tokens_per_deck 每個牌庫分配的TOKEN數量陣列
 * @return 獲得的防禦值
 */
int scheherazade_dissolution_web(game* g, int player_id, int from_deck, int* to_decks, int deck_count, int* tokens_per_deck) {
    player* p = &g->players[player_id];
    
    // 獲得防禦O
    int defense = g->nowDEF;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 移動至多3枚TOKEN
    int total_tokens = 0;
    for (int i = 0; i < deck_count && total_tokens < 3; i++) {
        int tokens_to_move = (tokens_per_deck[i] + total_tokens <= 3) ? 
                            tokens_per_deck[i] : (3 - total_tokens);
        scheherazade_move_fate_tokens(g, player_id, from_deck, to_decks[i], tokens_to_move);
        total_tokens += tokens_to_move;
    }
    
    return defense;
}

/**
 * 處理監視之眼移動技能 (等級一)
 * 射程1 傷害1，展示對手牌庫頂部的O張牌，每有一張來源於帶有藍色命運TOKEN的牌庫的牌
 * 將該牌庫上的1枚藍色命運TOKEN翻轉至紅色，之後將每張展示的牌棄掉或以原本順序放回
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_reveal 要展示的牌數
 * @param discard_flags 每張牌是否棄掉的標記陣列
 * @return 造成的傷害值
 */
int scheherazade_surveillance_eye(game* g, int player_id, int target_id, int cards_to_reveal, int* discard_flags) {
    player* target = &g->players[target_id];
    
    // 基礎傷害1
    int damage = 1;
    
    // 限制展示牌數為O
    if (cards_to_reveal > g->nowMOV) cards_to_reveal = g->nowMOV;
    
    // 展示牌並處理
    for (int i = 0; i < cards_to_reveal && target->deck.SIZE > 0; i++) {
        int card = target->deck.array[target->deck.SIZE - 1 - i];
        
        // 檢查卡牌來源是否有藍色TOKEN並翻轉
        if (scheherazade_check_card_source_has_token(g, player_id, card, 1)) {
            // 翻轉一個藍色TOKEN為紅色
            scheherazade_flip_any_blue_to_red(g, player_id, 1);
        }
        
        // 根據標記決定是否棄掉該牌
        if (discard_flags[i]) {
            int removed_card = popup_vector(&target->deck);
            pushbackVector(&target->graveyard, removed_card);
        }
    }
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理操縱之手移動技能 (等級二)
 * 射程2 傷害2，展示對手牌庫頂部的O張牌，每有一張來源於帶有藍色命運TOKEN的牌庫的牌
 * 將該牌庫上的1枚藍色命運TOKEN翻轉至紅色，之後將每張展示的牌棄掉或以原本順序放回
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_reveal 要展示的牌數
 * @param discard_flags 每張牌是否棄掉的標記陣列
 * @return 造成的傷害值
 */
int scheherazade_manipulation_hand(game* g, int player_id, int target_id, int cards_to_reveal, int* discard_flags) {
    player* target = &g->players[target_id];
    
    // 基礎傷害2
    int damage = 2;
    
    // 限制展示牌數為O
    if (cards_to_reveal > g->nowMOV) cards_to_reveal = g->nowMOV;
    
    // 展示牌並處理（與監視之眼類似）
    for (int i = 0; i < cards_to_reveal && target->deck.SIZE > 0; i++) {
        int card = target->deck.array[target->deck.SIZE - 1 - i];
        
        if (scheherazade_check_card_source_has_token(g, player_id, card, 1)) {
            scheherazade_flip_any_blue_to_red(g, player_id, 1);
        }
        
        if (discard_flags[i]) {
            int removed_card = popup_vector(&target->deck);
            pushbackVector(&target->graveyard, removed_card);
        }
    }
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理支配之腦移動技能 (等級三)
 * 射程3 傷害3，展示對手牌庫頂部的O張牌，每有一張來源於帶有藍色命運TOKEN的牌庫的牌
 * 將該牌庫上的1枚藍色命運TOKEN翻轉至紅色，之後將每張展示的牌棄掉或以原本順序放回
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_reveal 要展示的牌數
 * @param discard_flags 每張牌是否棄掉的標記陣列
 * @return 造成的傷害值
 */
int scheherazade_domination_brain(game* g, int player_id, int target_id, int cards_to_reveal, int* discard_flags) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 限制展示牌數為O
    if (cards_to_reveal > g->nowMOV) cards_to_reveal = g->nowMOV;
    
    // 展示牌並處理（與前面類似）
    for (int i = 0; i < cards_to_reveal && target->deck.SIZE > 0; i++) {
        int card = target->deck.array[target->deck.SIZE - 1 - i];
        
        if (scheherazade_check_card_source_has_token(g, player_id, card, 1)) {
            scheherazade_flip_any_blue_to_red(g, player_id, 1);
        }
        
        if (discard_flags[i]) {
            int removed_card = popup_vector(&target->deck);
            pushbackVector(&target->graveyard, removed_card);
        }
    }
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理系統刪除必殺技能
 * 射程3 傷害3，選擇一個帶有命運TOKEN的供應牌庫並檢查對手的牌庫
 * 從對手牌庫中棄掉所有來源於該牌庫的牌並獲得傷害X，X等於以此棄掉的卡牌數量，之後重洗他的牌庫
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param supply_deck_id 選擇的供應牌庫ID
 * @return 造成的傷害值
 */
int scheherazade_system_delete(game* g, int player_id, int target_id, int supply_deck_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 從對手牌庫中移除來源於指定供應牌庫的牌
    int removed_cards = scheherazade_remove_cards_from_deck(target, supply_deck_id);
    
    // 額外傷害等於移除的牌數
    damage += removed_cards;
    
    // 重洗對手牌庫（簡化：不實作）
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理無法自拔必殺技能
 * 射程3 傷害3，選擇一個帶有命運TOKEN的供應牌庫
 * 在對手棄牌堆中每有一張來源於該供應牌庫的牌則傷害+1(如果該供應牌庫帶有紅色命運TOKEN則傷害+2)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param supply_deck_id 選擇的供應牌庫ID
 * @return 造成的傷害值
 */
int scheherazade_unable_to_extricate(game* g, int player_id, int target_id, int supply_deck_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 計算對手棄牌堆中來源於指定供應牌庫的牌數
    int cards_from_deck = scheherazade_count_cards_from_deck(target, supply_deck_id);
    
    // 檢查供應牌庫是否有紅色TOKEN
    if (scheherazade_get_fate_token_count(g, player_id, supply_deck_id, 2) > 0) {
        damage += cards_from_deck * 2; // 有紅色TOKEN則每張牌+2傷害
    } else {
        damage += cards_from_deck; // 否則每張牌+1傷害
    }
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理切斷通路必殺技能
 * 射程3 傷害X，將至多3枚藍色命運TOKEN翻轉至紅色，X等於以此翻轉的命運TOKEN的數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int scheherazade_cut_passage(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 翻轉至多3枚藍色TOKEN並計算傷害
    int tokens_flipped = scheherazade_flip_any_blue_to_red(g, player_id, 3);
    
    // 傷害等於翻轉的TOKEN數量
    int damage = tokens_flipped;
    
    // 造成傷害
    scheherazade_apply_damage(target, damage);
    
    return damage;
}

// 蛻變效果處理

/**
 * 處理命運之手蛻變效果
 * 當你透過一個攻擊行動對對手造成至少3點傷害時，你可以將至多1枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage_dealt 造成的傷害
 * @return 翻轉的TOKEN數量
 */
int scheherazade_hand_of_fate_metamorphosis(game* g, int player_id, int damage_dealt) {
    if (damage_dealt >= 3) {
        return scheherazade_flip_any_blue_to_red(g, player_id, 1);
    }
    return 0;
}

/**
 * 處理改寫欲望蛻變效果
 * 當對手購買一張牌時，該牌庫上每有一枚命運TOKEN，對手失去1點生命
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 購買者ID
 * @param supply_deck_id 購買的牌庫ID
 * @return 對手失去的生命值
 */
int scheherazade_rewrite_desire_metamorphosis(game* g, int player_id, int target_id, int supply_deck_id) {
    player* target = &g->players[target_id];
    
    int total_tokens = scheherazade_get_fate_token_count(g, player_id, supply_deck_id, 1) + 
                      scheherazade_get_fate_token_count(g, player_id, supply_deck_id, 2);
    
    if (total_tokens > 0) {
        target->life -= total_tokens;
        if (target->life < 0) target->life = 0;
    }
    
    return total_tokens;
}

/**
 * 處理重組思想蛻變效果
 * 當位於相同軌道的對手在他的回合結束階段抽取卡牌之前，展示他牌庫頂的2張牌
 * 每有一張來源於帶有命運TOKEN的牌庫的牌，則他為該牌庫上的每一枚命運TOKEN失去1點生命並棄掉該牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 對手失去的生命值
 */
int scheherazade_restructure_thought_metamorphosis(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    int life_lost = 0;
    
    // 展示牌庫頂的2張牌
    for (int i = 0; i < 2 && target->deck.SIZE > 0; i++) {
        int card = target->deck.array[target->deck.SIZE - 1];
        
        // 檢查卡牌來源是否有命運TOKEN
        if (scheherazade_check_card_source_has_token(g, player_id, card, 0)) { // 任意顏色
            // 簡化：假設每張牌對應1個TOKEN
            target->life -= 1;
            life_lost += 1;
            
            // 棄掉該牌
            int removed_card = popup_vector(&target->deck);
            pushbackVector(&target->graveyard, removed_card);
        }
    }
    
    if (target->life < 0) target->life = 0;
    
    return life_lost;
}

/**
 * 處理童話編織者蛻變效果
 * 立即獲得一枚新的藍色命運TOKEN並放置到任意一個對手可以購買的供應牌庫上，之後移除此牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 目標供應牌庫ID
 * @return 是否成功執行
 */
int scheherazade_fairy_tale_weaver_metamorphosis(game* g, int player_id, int supply_deck_id) {
    return scheherazade_add_blue_fate_tokens(g, player_id, supply_deck_id, 1);
}

// 特殊規則處理

/**
 * 處理山魯佐德的特殊規則
 * 在你的第一個回合開始時：獲得3枚藍色命運TOKEN，將3枚藍色命運TOKEN放置到3個不同的、對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_ids 三個供應牌庫ID
 * @return 是否成功執行
 */
int scheherazade_first_turn_setup(game* g, int player_id, int* supply_deck_ids) {
    // 在3個不同的供應牌庫上各放置1個藍色TOKEN
    for (int i = 0; i < 3; i++) {
        scheherazade_add_blue_fate_tokens(g, player_id, supply_deck_ids[i], 1);
    }
    
    return 1;
}

/**
 * 處理山魯佐德的回合開始效果
 * 每一個你的回合開始時，位於相同軌道的對手為每一枚紅色命運TOKEN失去1點生命
 * 之後將所有的紅色命運TOKEN翻轉至藍色，將所有的命運TOKEN移動到其他的一個或多個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param new_locations 新的TOKEN位置陣列
 * @param location_count 新位置數量
 * @return 對手失去的總生命值
 */
int scheherazade_turn_start_effect(game* g, int player_id, int* new_locations, int location_count) {
    player* p = &g->players[player_id];
    
    // 計算總紅色TOKEN數量
    int total_red_tokens = scheherazade_get_total_red_tokens(g, player_id);
    
    // 對手失去生命
    int total_life_lost = 0;
    for (int i = 0; i < 4; i++) {
        if (i != player_id) {
            g->players[i].life -= total_red_tokens;
            if (g->players[i].life < 0) g->players[i].life = 0;
            total_life_lost += total_red_tokens;
        }
    }
    
    // 將所有紅色TOKEN翻轉為藍色
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_type.SIZE; i++) {
        if (p->scheherazade.destiny_TOKEN_type.array[i] == 2) { // 紅色
            p->scheherazade.destiny_TOKEN_type.array[i] = 1; // 翻轉為藍色
        }
    }
    
    // 移動所有TOKEN到新位置（簡化實作）
    if (location_count > 0) {
        for (int i = 0; i < p->scheherazade.destiny_TOKEN_locate.SIZE; i++) {
            int new_location_index = i % location_count;
            p->scheherazade.destiny_TOKEN_locate.array[i] = new_locations[new_location_index];
        }
    }
    
    return total_life_lost;
}

/**
 * 處理對手購買後的TOKEN翻轉
 * 在一個對手從一個供應牌庫購買一張牌之後，將該牌庫上的一枚紅色命運標記翻轉至藍色
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @return 翻轉的TOKEN數量
 */
int scheherazade_opponent_purchase_effect(game* g, int player_id, int supply_deck_id) {
    player* p = &g->players[player_id];
    
    // 找到該供應牌庫上的紅色TOKEN並翻轉為藍色
    for (int i = 0; i < p->scheherazade.destiny_TOKEN_locate.SIZE; i++) {
        if (p->scheherazade.destiny_TOKEN_locate.array[i] == supply_deck_id &&
            p->scheherazade.destiny_TOKEN_type.array[i] == 2) { // 紅色
            p->scheherazade.destiny_TOKEN_type.array[i] = 1; // 翻轉為藍色
            return 1;
        }
    }
    
    return 0;
}

// 輔助函數實作

/**
 * 檢查卡牌來源的供應牌庫是否有命運TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param token_color 1:藍色, 2:紅色, 0:任意顏色
 * @return 有TOKEN返回1，否則返回0
 */
int scheherazade_check_card_source_has_token(game* g, int player_id, int card_id, int token_color) {
    player* p = &g->players[player_id];
    
    // 簡化實作：假設所有技能牌都來源於有TOKEN的供應牌庫
    if (card_id >= 11) { // 技能牌
        if (token_color == 1) {
            // 檢查是否有藍色TOKEN
            for (int i = 0; i < p->scheherazade.destiny_TOKEN_type.SIZE; i++) {
                if (p->scheherazade.destiny_TOKEN_type.array[i] == 1) return 1;
            }
        } else if (token_color == 2) {
            // 檢查是否有紅色TOKEN
            for (int i = 0; i < p->scheherazade.destiny_TOKEN_type.SIZE; i++) {
                if (p->scheherazade.destiny_TOKEN_type.array[i] == 2) return 1;
            }
        } else {
            // 檢查是否有任意TOKEN
            return (p->scheherazade.destiny_TOKEN_locate.SIZE > 0);
        }
    }
    
    return 0;
}

/**
 * 計算對手棄牌堆中來源於指定供應牌庫的牌數
 * @param target 目標玩家指標
 * @param supply_deck_id 供應牌庫ID
 * @return 牌數
 */
int scheherazade_count_cards_from_deck(player* target, int supply_deck_id) {
    int count = 0;
    
    // 簡化實作：假設技能牌都來源於對應的供應牌庫
    for (int i = 0; i < target->graveyard.SIZE; i++) {
        int card_id = target->graveyard.array[i];
        if (card_id >= 11) { // 技能牌
            count++;
        }
    }
    
    return count;
}

/**
 * 從對手牌庫中移除來源於指定供應牌庫的所有牌
 * @param target 目標玩家指標
 * @param supply_deck_id 供應牌庫ID
 * @return 移除的牌數
 */
int scheherazade_remove_cards_from_deck(player* target, int supply_deck_id) {
    int removed_count = 0;
    
    // 簡化實作：移除所有技能牌
    for (int i = target->deck.SIZE - 1; i >= 0; i--) {
        int card_id = target->deck.array[i];
        if (card_id >= 11) { // 技能牌
            eraseVector(&target->deck, i);
            pushbackVector(&target->graveyard, card_id);
            removed_count++;
        }
    }
    
    return removed_count;
}

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int scheherazade_apply_damage(player* target, int damage) {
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
 * 檢查山魯佐德是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int scheherazade_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // TOKEN操作
            return (p->scheherazade.destiny_TOKEN_locate.SIZE > 0); // 有TOKEN才能操作
            
        default:
            return 0;
    }
}

/**
 * 處理山魯佐德的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void scheherazade_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 重置TOKEN選擇狀態
    p->scheherazade.selectToken = -1;
}

/**
 * 處理山魯佐德的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int scheherazade_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 命運之手：攻擊造成3+傷害時翻轉TOKEN
            return 1; // 被動效果，在攻擊時觸發
            
        case 1: // 改寫欲望：對手購買時失去生命
            return 1; // 被動效果，在購買時觸發
            
        case 2: // 重組思想：對手回合結束前展示牌並造成傷害
            return 1; // 被動效果，在回合結束時觸發
            
        case 3: // 童話編織者：獲得新TOKEN並移除此牌
            return 1; // 立即效果，使用後移除
            
        default:
            return 0;
    }
}

/**
 * 執行山魯佐德的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_scheherazade_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // Route based on card ID - 這裡需要根據實際的山魯佐德卡牌ID範圍來實現
    // 暫時返回未實現狀態
    result->error_message = "Scheherazade card effects not fully implemented yet";
    return false;
}
