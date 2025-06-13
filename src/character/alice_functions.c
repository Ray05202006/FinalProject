#include "alice_functions.h"
#include "../../API/architecture.h"
#include "../../API/vector.h"
#include "../util/card.h"
#include "../util/card_data.h"

// 愛麗絲專屬函數實作
// 使用 API/architecture.h 中定義的 alice.identity, riseBasic, restartTurn, havedrestart

/**
 * 初始化愛麗絲的身份系統
 * @param p 玩家指標
 */
void alice_init_identity_system(player* p) {
    // 初始化身份為無（第一回合時會選擇身份）
    p->alice.identity = 0; // 0:none 1:紅心皇后 2:瘋帽子 3:柴郡貓
    p->alice.riseBasic = 0;
    p->alice.restartTurn = 0;
    p->alice.havedrestart = 0;
}

/**
 * 設置愛麗絲的身份
 * @param p 玩家指標
 * @param identity 身份ID (1:紅心皇后 2:瘋帽子 3:柴郡貓)
 * @return 設置成功返回1，否則返回0
 */
int alice_set_identity(player* p, int identity) {
    if (identity >= 1 && identity <= 3) {
        p->alice.identity = identity;
        return 1;
    }
    return 0;
}

/**
 * 獲取愛麗絲當前身份
 * @param p 玩家指標
 * @return 身份ID
 */
int alice_get_identity(player* p) {
    return p->alice.identity;
}

/**
 * 檢查愛麗絲是否可以重啟回合
 * @param p 玩家指標
 * @return 可以重啟返回1，否則返回0
 */
int alice_can_restart_turn(player* p) {
    return (p->alice.restartTurn < 3); // 連續使用不能超過三次
}

/**
 * 執行回合重啟
 * @param p 玩家指標
 * @return 重啟成功返回1，否則返回0
 */
int alice_restart_turn(player* p) {
    if (alice_can_restart_turn(p)) {
        p->alice.restartTurn++;
        p->alice.havedrestart = 1;
        return 1;
    }
    return 0;
}

/**
 * 重置回合重啟計數器（每回合開始時調用）
 * @param p 玩家指標
 */
void alice_reset_restart_counter(player* p) {
    p->alice.restartTurn = 0;
    p->alice.havedrestart = 0;
}

/**
 * 獲取身份的基本牌數值修正
 * @param p 玩家指標
 * @param card_type 卡牌類型 (1:攻擊 2:防禦 3:移動)
 * @return 數值修正
 */
int alice_get_identity_modifier(player* p, int card_type) {
    switch (p->alice.identity) {
        case 1: // 紅心皇后：攻擊牌的攻擊值+1，移動牌的移動值-1
            if (card_type == 1) return 1;  // 攻擊牌+1
            if (card_type == 3) return -1; // 移動牌-1
            break;
            
        case 2: // 瘋帽子：防禦牌的防禦值+1，攻擊牌的攻擊值-1
            if (card_type == 2) return 1;  // 防禦牌+1
            if (card_type == 1) return -1; // 攻擊牌-1
            break;
            
        case 3: // 柴郡貓：移動牌的移動值+1，防禦牌的防禦值-1
            if (card_type == 3) return 1;  // 移動牌+1
            if (card_type == 2) return -1; // 防禦牌-1
            break;
    }
    return 0;
}

/**
 * 處理開啟牌局攻擊技能 (等級一)
 * 射程1 傷害1，對手展示3張基本牌，每有一張他不能或不願意展示你獲得傷害+O
 * 你可以選擇一張展示的牌從基礎供應牌庫獲得一張相同的牌放入棄牌堆，之後你的身份可以變為紅心皇后
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param revealed_cards 對手展示的牌數
 * @param selected_card 選擇獲得的牌ID
 * @param change_identity 是否變更身份
 * @return 造成的傷害值
 */
int alice_open_game(game* g, int player_id, int target_id, int revealed_cards, int selected_card, int change_identity) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1
    int damage = 1;
    
    // 每有一張對手不能展示的牌獲得傷害+O
    int missing_cards = 3 - revealed_cards;
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    damage += missing_cards * o_value;
    
    // 如果選擇了展示的牌，從基礎供應牌庫獲得相同牌
    if (selected_card > 0) {
        pushbackVector(&p->graveyard, selected_card);
    }
    
    // 身份可以變為紅心皇后
    if (change_identity) {
        alice_set_identity(p, 1);
    }
    
    // 造成傷害
    alice_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理扭轉牌局攻擊技能 (等級二)
 * 射程2 傷害2，對手展示4張基本牌，每有一張他不能或不願意展示你獲得傷害+O
 * 你可以選擇一張展示的牌從基礎供應牌庫獲得一張相同的牌放入棄牌堆，之後你的身份可以變為紅心皇后
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param revealed_cards 對手展示的牌數
 * @param selected_card 選擇獲得的牌ID
 * @param change_identity 是否變更身份
 * @return 造成的傷害值
 */
int alice_twist_game(game* g, int player_id, int target_id, int revealed_cards, int selected_card, int change_identity) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2
    int damage = 2;
    
    // 每有一張對手不能展示的牌獲得傷害+O
    int missing_cards = 4 - revealed_cards;
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    damage += missing_cards * o_value;
    
    // 如果選擇了展示的牌，從基礎供應牌庫獲得相同牌
    if (selected_card > 0) {
        pushbackVector(&p->graveyard, selected_card);
    }
    
    // 身份可以變為紅心皇后
    if (change_identity) {
        alice_set_identity(p, 1);
    }
    
    // 造成傷害
    alice_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理操控牌局攻擊技能 (等級三)
 * 射程3 傷害3，對手展示5張基本牌，每有一張他不能或不願意展示你獲得傷害+O
 * 你可以選擇一張展示的牌從基礎供應牌庫獲得一張相同的牌放入棄牌堆，之後你的身份可以變為紅心皇后
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param revealed_cards 對手展示的牌數
 * @param selected_card 選擇獲得的牌ID
 * @param change_identity 是否變更身份
 * @return 造成的傷害值
 */
int alice_control_game(game* g, int player_id, int target_id, int revealed_cards, int selected_card, int change_identity) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 每有一張對手不能展示的牌獲得傷害+O
    int missing_cards = 5 - revealed_cards;
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    damage += missing_cards * o_value;
    
    // 如果選擇了展示的牌，從基礎供應牌庫獲得相同牌
    if (selected_card > 0) {
        pushbackVector(&p->graveyard, selected_card);
    }
    
    // 身份可以變為紅心皇后
    if (change_identity) {
        alice_set_identity(p, 1);
    }
    
    // 造成傷害
    alice_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理魔力技巧防禦技能 (等級一)
 * 防禦1，可以從手牌、棄牌堆移除1張基本牌，每移除一張牌，將一張等級不高於O的基本牌從基本牌庫放入棄牌堆
 * 之後可以將身份變成瘋帽子
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param remove_card_location 移除牌的位置 (1:手牌 2:棄牌堆)
 * @param remove_card_index 移除牌的索引
 * @param acquired_card 獲得的基本牌ID
 * @param change_identity 是否變更身份
 * @return 獲得的防禦值
 */
int alice_magic_trick(game* g, int player_id, int remove_card_location, int remove_card_index, int acquired_card, int change_identity) {
    player* p = &g->players[player_id];
    
    // 防禦1
    int defense = 1;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 移除基本牌
    int removed = 0;
    if (remove_card_location == 1 && remove_card_index >= 0 && remove_card_index < p->hand.SIZE) {
        eraseVector(&p->hand, remove_card_index);
        removed = 1;
    } else if (remove_card_location == 2 && remove_card_index >= 0 && remove_card_index < p->graveyard.SIZE) {
        eraseVector(&p->graveyard, remove_card_index);
        removed = 1;
    }
    
    // 如果移除了牌，獲得等級不高於O的基本牌
    if (removed && acquired_card > 0) {
        pushbackVector(&p->graveyard, acquired_card);
    }
    
    // 身份可以變成瘋帽子
    if (change_identity) {
        alice_set_identity(p, 2);
    }
    
    return defense;
}

/**
 * 處理精神幻術防禦技能 (等級二)
 * 防禦2，可以從手牌、棄牌堆移除1張基本牌，每移除一張牌，將一張等級不高於O的基本牌從基本牌庫放入棄牌堆
 * 之後可以將身份變成瘋帽子
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param remove_card_location 移除牌的位置 (1:手牌 2:棄牌堆)
 * @param remove_card_index 移除牌的索引
 * @param acquired_card 獲得的基本牌ID
 * @param change_identity 是否變更身份
 * @return 獲得的防禦值
 */
int alice_mental_illusion(game* g, int player_id, int remove_card_location, int remove_card_index, int acquired_card, int change_identity) {
    player* p = &g->players[player_id];
    
    // 防禦2
    int defense = 2;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 移除基本牌
    int removed = 0;
    if (remove_card_location == 1 && remove_card_index >= 0 && remove_card_index < p->hand.SIZE) {
        eraseVector(&p->hand, remove_card_index);
        removed = 1;
    } else if (remove_card_location == 2 && remove_card_index >= 0 && remove_card_index < p->graveyard.SIZE) {
        eraseVector(&p->graveyard, remove_card_index);
        removed = 1;
    }
    
    // 如果移除了牌，獲得等級不高於O的基本牌
    if (removed && acquired_card > 0) {
        pushbackVector(&p->graveyard, acquired_card);
    }
    
    // 身份可以變成瘋帽子
    if (change_identity) {
        alice_set_identity(p, 2);
    }
    
    return defense;
}

/**
 * 處理帽子戲法防禦技能 (等級三)
 * 防禦3，可以從手牌、棄牌堆移除1張基本牌，每移除一張牌，將一張等級不高於O的基本牌從基本牌庫放入棄牌堆
 * 之後可以將身份變成瘋帽子
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param remove_card_location 移除牌的位置 (1:手牌 2:棄牌堆)
 * @param remove_card_index 移除牌的索引
 * @param acquired_card 獲得的基本牌ID
 * @param change_identity 是否變更身份
 * @return 獲得的防禦值
 */
int alice_hat_trick(game* g, int player_id, int remove_card_location, int remove_card_index, int acquired_card, int change_identity) {
    player* p = &g->players[player_id];
    
    // 防禦3
    int defense = 3;
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 移除基本牌
    int removed = 0;
    if (remove_card_location == 1 && remove_card_index >= 0 && remove_card_index < p->hand.SIZE) {
        eraseVector(&p->hand, remove_card_index);
        removed = 1;
    } else if (remove_card_location == 2 && remove_card_index >= 0 && remove_card_index < p->graveyard.SIZE) {
        eraseVector(&p->graveyard, remove_card_index);
        removed = 1;
    }
    
    // 如果移除了牌，獲得等級不高於O的基本牌
    if (removed && acquired_card > 0) {
        pushbackVector(&p->graveyard, acquired_card);
    }
    
    // 身份可以變成瘋帽子
    if (change_identity) {
        alice_set_identity(p, 2);
    }
    
    return defense;
}

/**
 * 處理詭異的敏捷移動技能 (等級一)
 * 向一個方向移動至多1+O格，在此過程中穿過對手，抽1張牌，之後可以將身份變成柴郡貓
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_distance 移動距離
 * @param direction 移動方向
 * @param change_identity 是否變更身份
 * @return 是否穿過對手
 */
int alice_strange_agility(game* g, int player_id, int target_id, int move_distance, int direction, int change_identity) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制移動距離
    int max_distance = 1 + g->nowMOV;
    if (move_distance > max_distance) move_distance = max_distance;
    
    // 移動並檢查是否穿過對手
    int passed_through = alice_move_and_check_pass(g, player_id, target_id, move_distance, direction);
    
    // 如果穿過對手，抽1張牌
    if (passed_through) {
        alice_draw_cards(p, 1);
    }
    
    // 身份可以變成柴郡貓
    if (change_identity) {
        alice_set_identity(p, 3);
    }
    
    return passed_through;
}

/**
 * 處理詭異的隱蔽移動技能 (等級二)
 * 向一個方向移動至多2+O格，在此過程中穿過對手，抽2張牌，之後可以將身份變成柴郡貓
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_distance 移動距離
 * @param direction 移動方向
 * @param change_identity 是否變更身份
 * @return 是否穿過對手
 */
int alice_strange_stealth(game* g, int player_id, int target_id, int move_distance, int direction, int change_identity) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制移動距離
    int max_distance = 2 + g->nowMOV;
    if (move_distance > max_distance) move_distance = max_distance;
    
    // 移動並檢查是否穿過對手
    int passed_through = alice_move_and_check_pass(g, player_id, target_id, move_distance, direction);
    
    // 如果穿過對手，抽2張牌
    if (passed_through) {
        alice_draw_cards(p, 2);
    }
    
    // 身份可以變成柴郡貓
    if (change_identity) {
        alice_set_identity(p, 3);
    }
    
    return passed_through;
}

/**
 * 處理詭異的詭異移動技能 (等級三)
 * 向一個方向移動至多3+O格，在此過程中穿過對手，抽3張牌，之後可以將身份變成柴郡貓
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_distance 移動距離
 * @param direction 移動方向
 * @param change_identity 是否變更身份
 * @return 是否穿過對手
 */
int alice_strange_strange(game* g, int player_id, int target_id, int move_distance, int direction, int change_identity) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 限制移動距離
    int max_distance = 3 + g->nowMOV;
    if (move_distance > max_distance) move_distance = max_distance;
    
    // 移動並檢查是否穿過對手
    int passed_through = alice_move_and_check_pass(g, player_id, target_id, move_distance, direction);
    
    // 如果穿過對手，抽3張牌
    if (passed_through) {
        alice_draw_cards(p, 3);
    }
    
    // 身份可以變成柴郡貓
    if (change_identity) {
        alice_set_identity(p, 3);
    }
    
    return passed_through;
}

/**
 * 處理無休止的派對必殺技能
 * 在你本回合結束階段抽取卡牌之後，將你的手牌棄至四張立即開始一個你的新回合（連續使用不能超過三次）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 是否成功重啟回合
 */
int alice_endless_party(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    if (!alice_can_restart_turn(p)) {
        return 0;
    }
    
    // 將手牌棄至四張
    while (p->hand.SIZE > 4) {
        int card = popup_vector(&p->hand);
        pushbackVector(&p->graveyard, card);
    }
    
    // 重啟回合
    return alice_restart_turn(p);
}

/**
 * 處理精彩的奇妙日必殺技能
 * 直到本回合結束前，你的攻擊牌、防禦牌、移動牌的值+1(會與遊戲中其他效果累積)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 是否成功啟動效果
 */
int alice_wonderful_day(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 設置基本牌提升標記
    p->alice.riseBasic = 1;
    
    return 1;
}

/**
 * 處理遊戲盡在掌控必殺技能
 * 射程3 傷害3，將你的手牌和/或棄牌堆中的至多5張基本牌洗入對手的牌庫
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_send 要發送的基本牌數量
 * @param card_sources 卡牌來源陣列 (1:手牌 2:棄牌堆)
 * @param card_indices 卡牌索引陣列
 * @return 造成的傷害值
 */
int alice_game_control(game* g, int player_id, int target_id, int cards_to_send, int* card_sources, int* card_indices) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 限制最多5張基本牌
    if (cards_to_send > 5) cards_to_send = 5;
    
    // 將指定的基本牌洗入對手牌庫
    for (int i = 0; i < cards_to_send; i++) {
        int card_id = -1;
        
        if (card_sources[i] == 1) { // 手牌
            if (card_indices[i] >= 0 && card_indices[i] < p->hand.SIZE) {
                card_id = p->hand.array[card_indices[i]];
                eraseVector(&p->hand, card_indices[i]);
            }
        } else if (card_sources[i] == 2) { // 棄牌堆
            if (card_indices[i] >= 0 && card_indices[i] < p->graveyard.SIZE) {
                card_id = p->graveyard.array[card_indices[i]];
                eraseVector(&p->graveyard, card_indices[i]);
            }
        }
        
        if (card_id > 0 && alice_is_basic_card(card_id)) {
            pushbackVector(&target->deck, card_id);
        }
    }
    
    // 造成傷害
    alice_apply_damage(target, damage);
    
    return damage;
}

// 蛻變效果處理

/**
 * 處理砍掉她的頭蛻變效果
 * 當你的身份為紅心皇后時，每當你要通過攻擊技能將一張牌放入你的棄牌堆時，你可以將他加入手牌來代替
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 要處理的牌ID
 * @return 是否將牌加入手牌
 */
int alice_off_with_her_head_metamorphosis(game* g, int player_id, int card_id) {
    player* p = &g->players[player_id];
    
    if (p->alice.identity == 1) { // 紅心皇后
        pushbackVector(&p->hand, card_id);
        return 1;
    }
    
    // 否則正常放入棄牌堆
    pushbackVector(&p->graveyard, card_id);
    return 0;
}

/**
 * 處理仙境降臨蛻變效果
 * 當你的身份為瘋帽子時，當你將要通過一個防禦技能將牌放入你的棄牌堆時，你可以選擇將其中一張牌加入你的手牌來代替
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 要處理的牌ID
 * @param add_to_hand 是否加入手牌
 * @return 是否將牌加入手牌
 */
int alice_wonderland_arrival_metamorphosis(game* g, int player_id, int card_id, int add_to_hand) {
    player* p = &g->players[player_id];
    
    if (p->alice.identity == 2 && add_to_hand) { // 瘋帽子且選擇加入手牌
        pushbackVector(&p->hand, card_id);
        return 1;
    }
    
    // 否則正常放入棄牌堆
    pushbackVector(&p->graveyard, card_id);
    return 0;
}

/**
 * 處理我們全是瘋子蛻變效果
 * 當你的身份為柴郡貓時，通過一個行動穿過對手或是對手穿過你時，可以抽1張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 是否抽牌
 */
int alice_we_are_all_mad_metamorphosis(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    if (p->alice.identity == 3) { // 柴郡貓
        alice_draw_cards(p, 1);
        return 1;
    }
    
    return 0;
}

/**
 * 處理開始我的表演蛻變效果
 * 當你在回合結束階段抽取卡牌時，額外抽取一張牌，這張蛻變牌可以疊加
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_count 此蛻變牌的數量
 * @return 額外抽取的牌數
 */
int alice_start_my_show_metamorphosis(game* g, int player_id, int metamorphosis_count) {
    player* p = &g->players[player_id];
    
    // 每張蛻變牌額外抽1張牌
    alice_draw_cards(p, metamorphosis_count);
    
    return metamorphosis_count;
}

// 特殊規則處理

/**
 * 處理愛麗絲的強制身份變更規則
 * 每一回合開始時，必須變為當前不同的身份
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param new_identity 新身份ID
 * @return 是否成功變更身份
 */
int alice_mandatory_identity_change(game* g, int player_id, int new_identity) {
    player* p = &g->players[player_id];
    
    // 檢查新身份是否與當前身份不同
    if (new_identity != p->alice.identity && new_identity >= 1 && new_identity <= 3) {
        return alice_set_identity(p, new_identity);
    }
    
    return 0;
}

// 輔助函數實作

/**
 * 移動並檢查是否穿過對手
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param distance 移動距離
 * @param direction 移動方向 (0:左 1:右)
 * @return 是否穿過對手
 */
int alice_move_and_check_pass(game* g, int player_id, int target_id, int distance, int direction) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int old_x = p->locate[0];
    int target_x = target->locate[0];
    int new_x = old_x;
    
    if (direction == 0) { // 左
        new_x = old_x - distance;
        if (new_x < 1) new_x = 1;
    } else { // 右
        new_x = old_x + distance;
        if (new_x > 9) new_x = 9;
    }
    
    // 檢查是否穿過對手
    int passed_through = 0;
    if (direction == 0) { // 向左移動
        if (old_x > target_x && new_x <= target_x) {
            passed_through = 1;
        }
    } else { // 向右移動
        if (old_x < target_x && new_x >= target_x) {
            passed_through = 1;
        }
    }
    
    p->locate[0] = new_x;
    return passed_through;
}

/**
 * 檢查卡牌是否為基本牌
 * @param card_id 卡牌ID
 * @return 是基本牌返回1，否則返回0
 */
int alice_is_basic_card(int card_id) {
    // ID 1-10為基本牌
    return (card_id >= 1 && card_id <= 10);
}

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int alice_draw_cards(player* p, int count) {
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
int alice_apply_damage(player* target, int damage) {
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
 * 檢查愛麗絲是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int alice_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 重啟回合
            return alice_can_restart_turn(p);
            
        case 5: // 身份變更
            return 1; // 總是可以變更身份
            
        default:
            return 0;
    }
}

/**
 * 處理愛麗絲的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void alice_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 重置基本牌提升效果
    p->alice.riseBasic = 0;
    
    // 如果沒有重啟回合，重置重啟計數器
    if (!p->alice.havedrestart) {
        alice_reset_restart_counter(p);
    }
}

/**
 * 處理愛麗絲的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int alice_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 砍掉她的頭：紅心皇后時攻擊技能獲得的牌加入手牌
            return 1; // 被動效果，在使用攻擊技能時觸發
            
        case 1: // 仙境降臨：瘋帽子時防禦技能獲得的牌可加入手牌
            return 1; // 被動效果，在使用防禦技能時觸發
            
        case 2: // 我們全是瘋子：柴郡貓時穿過對手可抽牌
            return 1; // 被動效果，在移動時觸發
            
        case 3: // 開始我的表演：回合結束額外抽牌，可疊加
            return 1; // 被動效果，在回合結束時觸發
            
        default:
            return 0;
    }
}

/**
 * 執行愛麗絲的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_alice_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // Route based on card ID - 這裡需要根據實際的愛麗絲卡牌ID範圍來實現
    // 暫時返回未實現狀態
    result->error_message = "Alice card effects not fully implemented yet";
    return false;
    
    // TODO: 實現具體的愛麗絲卡牌效果路由
    // switch (card_id) {
    //     // ========== 攻擊技能 ==========
    //     case ALICE_ATTACK_1:
    //         return alice_execute_attack_1(g, player_id, target_id, result);
    //     // ... 其他技能
    //     default:
    //         result->error_message = "Unknown alice card";
    //         return false;
    // }
}