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
/**
 * 處理愛麗絲的攻擊技能（基於身份）
 */
int alice_identity_attack(game* g, int player_id, int target_id, int skill_level) {
    if (!g || player_id < 0 || player_id >= 4 || target_id < 0 || target_id >= 4) return 0;
    
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    printf("[Alice攻擊技能] 玩家%d對玩家%d使用等級%d攻擊技能\n", player_id, target_id, skill_level);
    
    // 基礎攻擊力基於技能等級
    int base_damage = skill_level * 2;
    
    // 根據身份調整攻擊效果
    switch (attacker->alice.identity) {
        case 1: // 紅心皇后：增加傷害
            base_damage += skill_level;
            printf("[Alice攻擊技能] 紅心皇后身份加成：額外%d傷害\n", skill_level);
            break;
        case 2: // 瘋帽子：有機會造成混亂效果
            if (skill_level >= 2) {
                printf("[Alice攻擊技能] 瘋帽子身份效果：造成混亂\n");
                // 可以在這裡添加混亂效果邏輯
            }
            break;
        case 3: // 柴郡貓：穿透防禦
            printf("[Alice攻擊技能] 柴郡貓身份效果：穿透防禦\n");
            target->defense = 0; // 清空目標防禦
            break;
    }
    
    // 應用傷害
    int actual_damage = alice_apply_damage(target, base_damage);
    printf("[Alice攻擊技能] 造成%d點傷害\n", actual_damage);
    
    return actual_damage;
}

/**
 * 處理愛麗絲的防禦技能（基於身份）
 */
int alice_identity_defense(game* g, int player_id, int skill_level) {
    if (!g || player_id < 0 || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    printf("[Alice防禦技能] 玩家%d使用等級%d防禦技能\n", player_id, skill_level);
    
    // 基礎防禦力基於技能等級
    int base_defense = skill_level * 3;
    
    // 根據身份調整防禦效果
    switch (p->alice.identity) {
        case 1: // 紅心皇后：額外防禦
            base_defense += skill_level;
            printf("[Alice防禦技能] 紅心皇后身份加成：額外%d防禦\n", skill_level);
            break;
        case 2: // 瘋帽子：防禦時抽牌
            if (skill_level >= 2) {
                int drawn = alice_draw_cards(p, 1);
                printf("[Alice防禦技能] 瘋帽子身份效果：抽取%d張牌\n", drawn);
            }
            break;
        case 3: // 柴郡貓：防禦時獲得隱身效果
            printf("[Alice防禦技能] 柴郡貓身份效果：獲得隱身\n");
            // 可以在這裡添加隱身效果邏輯
            break;
    }
    
    // 應用防禦
    p->defense += base_defense;
    g->nowDEF += base_defense;
    
    printf("[Alice防禦技能] 獲得%d點防禦\n", base_defense);
    return base_defense;
}

/**
 * 處理愛麗絲的移動技能（基於身份）
 */
int alice_identity_move(game* g, int player_id, int target_id, int skill_level) {
    if (!g || player_id < 0 || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    printf("[Alice移動技能] 玩家%d使用等級%d移動技能\n", player_id, skill_level);
    
    // 基礎移動距離基於技能等級
    int move_distance = skill_level;
    
    // 根據身份調整移動效果
    switch (p->alice.identity) {
        case 1: // 紅心皇后：移動時推開敵人
            printf("[Alice移動技能] 紅心皇后身份效果：推開敵人\n");
            if (target_id >= 0 && target_id < 4) {
                // 推開目標邏輯
                player* target = &g->players[target_id];
                printf("[Alice移動技能] 推開玩家%d\n", target_id);
            }
            break;
        case 2: // 瘋帽子：移動時留下陷阱
            printf("[Alice移動技能] 瘋帽子身份效果：留下陷阱\n");
            // 可以在這裡添加陷阱效果邏輯
            break;
        case 3: // 柴郡貓：瞬移
            move_distance *= 2;
            printf("[Alice移動技能] 柴郡貓身份效果：瞬移距離翻倍\n");
            break;
    }
    
    // 應用移動
    g->nowMOV += move_distance;
    
    printf("[Alice移動技能] 獲得%d點移動力\n", move_distance);
    return move_distance;
}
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
    int o_value = calculate_o_value(g->nowUsingCardID);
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
    int o_value = calculate_o_value(g->nowUsingCardID);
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
    int o_value = calculate_o_value(g->nowUsingCardID);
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
    
    // Route based on card ID - Alice技能卡牌ID範圍：47-55
    switch (card_id) {
        // ========== 攻擊技能 ==========
        case 47: // 開啟牌局
            return alice_identity_attack(g, player_id, target_id, 1);
        case 48: // 扭轉牌局
            return alice_identity_attack(g, player_id, target_id, 2);
        case 49: // 操控牌局
            return alice_identity_attack(g, player_id, target_id, 3);
            
        // ========== 防禦技能 ==========
        case 50: // 魔力技巧
            return alice_identity_defense(g, player_id, 1);
        case 51: // 精神幻術
            return alice_identity_defense(g, player_id, 2);
        case 52: // 帽子戲法
            return alice_identity_defense(g, player_id, 3);
            
        // ========== 移動技能 ==========
        case 53: // 詭異的敏捷
            return alice_identity_move(g, player_id, target_id, 1);
        case 54: // 詭異的隱蔽
            return alice_identity_move(g, player_id, target_id, 2);
        case 55: // 詭異的瞬移（推測）
            return alice_identity_move(g, player_id, target_id, 3);
            
        default:
            // 不是Alice的技能卡
            result->error_message = "Not an Alice skill card";
            return false;
    }
}
// ========== Alice被動效果系統實作 ==========

/**
 * 初始化Alice被動效果狀態
 * 使用現有的Alice結構體欄位來追蹤被動狀態
 */
void alice_init_passive_system(player* p) {
    if (!p) return;
    
    // 重用現有欄位來追蹤被動狀態
    // havedrestart 的低位元用來追蹤被動觸發狀態
    // bit 0: 本回合是否已觸發"開始我的表演"
    // bit 1-7: 保留
    p->alice.havedrestart = 0;
}

/**
 * 計算Alice的蛻變牌數量
 */
int alice_count_metamorphosis_cards(player* p) {
    if (!p) return 0;
    
    int count = 0;
    for (int i = 1; i <= p->metamorphosis.SIZE; i++) {
        // 檢查蛻變牌中的"開始我的表演"卡牌 (ID 3)
        // vector使用1-based indexing，直接訪問array
        int32_t card_id = p->metamorphosis.array[i];
        if (card_id == 3) {
            count++;
        }
    }
    
    return count;
}

/**
 * "開始我的表演"被動效果觸發檢查
 */
bool alice_should_trigger_start_my_show(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    
    // 只有Alice角色可以觸發
    if (p->character != 3) return false;
    
    // 檢查是否有"開始我的表演"蛻變牌
    int metamorphosis_count = alice_count_metamorphosis_cards(p);
    if (metamorphosis_count == 0) return false;
    
    // 檢查本回合是否已經觸發過（使用havedrestart的bit 0）
    if (p->alice.havedrestart & 0x01) return false;
    
    return true;
}

/**
 * 執行"開始我的表演"被動效果
 */
int alice_execute_start_my_show_passive(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    // 計算蛻變牌數量
    int metamorphosis_count = alice_count_metamorphosis_cards(p);
    if (metamorphosis_count == 0) return 0;
    
    // 每張"開始我的表演"蛻變牌提供1張額外抽牌
    int extra_draw = metamorphosis_count;
    
    // 執行抽牌
    int actual_drawn = alice_draw_cards(p, extra_draw);
    
    // 標記本回合已觸發（設置havedrestart的bit 0）
    p->alice.havedrestart |= 0x01;
    
    printf("[Alice被動] 開始我的表演觸發：蛻變牌數量 %d，額外抽牌 %d 張\n", 
           metamorphosis_count, actual_drawn);
    
    return actual_drawn;
}

/**
 * 檢查並執行Alice被動效果（在回合結束抽牌時調用）
 */
int alice_check_and_execute_passives(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    // 只有Alice角色才執行被動效果
    if (p->character != 3) return 0;
    
    int total_effects = 0;
    
    // 檢查並執行"開始我的表演"被動效果
    if (alice_should_trigger_start_my_show(g, player_id)) {
        int drawn = alice_execute_start_my_show_passive(g, player_id);
        total_effects += drawn;
    }
    
    return total_effects;
}

/**
 * 重置Alice被動效果狀態（回合開始時調用）
 */
void alice_reset_passive_states(player* p) {
    if (!p) return;
    
    // 重置被動觸發狀態（清除havedrestart的bit 0）
    p->alice.havedrestart &= ~0x01;
}

/**
 * 獲取Alice被動抽牌加成數量
 */
int alice_get_passive_draw_bonus(player* p) {
    if (!p || p->character != 3) return 0;
    
    // 計算"開始我的表演"蛻變牌帶來的抽牌加成
    int metamorphosis_count = alice_count_metamorphosis_cards(p);
    
    // 每張蛻變牌提供1張額外抽牌機會
    return metamorphosis_count;
}
// ========== Alice防禦技能基本牌庫操作系統實作 ==========

/**
 * 計算Alice防禦技能的O值
 */
int alice_calculate_o_value(int32_t skill_card_id) {
    switch (skill_card_id) {
        case 50: return 1; // Alice防禦技能1，O值為1
        case 51: return 2; // Alice防禦技能2，O值為2  
        case 52: return 3; // Alice防禦技能3（仙境降臨），O值為3
        default: return 0; // 非Alice防禦技能
    }
}

/**
 * 檢查基本牌是否符合等級限制
 */
int alice_is_basic_card_within_level(int32_t card_id, int max_level) {
    if (!alice_is_basic_card(card_id)) return 0;
    
    // 根據基本牌ID計算等級
    // 假設基本牌ID映射：1-3攻擊LV1-3, 4-6防禦LV1-3, 7-9移動LV1-3, 10通用LV1
    int level = 0;
    if (card_id >= 1 && card_id <= 3) level = card_id; // 攻擊牌LV1-3
    else if (card_id >= 4 && card_id <= 6) level = card_id - 3; // 防禦牌LV1-3
    else if (card_id >= 7 && card_id <= 9) level = card_id - 6; // 移動牌LV1-3
    else if (card_id == 10) level = 1; // 通用牌LV1
    
    return (level <= max_level);
}

/**
 * 獲取基本牌庫中指定類型和等級的牌數量
 */
int alice_get_basic_deck_count(game* g, int card_type, int level) {
    if (!g || card_type < 0 || card_type > 3 || level < 1 || level > 3) return 0;
    
    // basicBuyDeck[4][3]: attack(0) LV1~3 defense(1) LV1~3 move(2) LV1~3 generic(3)
    if (card_type <= 2) {
        return g->basicBuyDeck[card_type][level - 1].SIZE;
    } else {
        // 通用牌只有LV1
        return (level == 1) ? g->basicBuyDeck[3][0].SIZE : 0;
    }
}

/**
 * 從基本牌庫中移除指定的牌
 */
int32_t alice_remove_from_basic_deck(game* g, int card_type, int level) {
    if (!g || card_type < 0 || card_type > 3 || level < 1 || level > 3) return -1;
    
    vector* deck = NULL;
    if (card_type <= 2 && level <= 3) {
        deck = &g->basicBuyDeck[card_type][level - 1];
    } else if (card_type == 3 && level == 1) {
        deck = &g->basicBuyDeck[3][0];
    }
    
    if (!deck || deck->SIZE == 0) return -1;
    
    // 從牌庫頂部取牌
    int32_t card_id = deck->array[deck->SIZE];
    deck->SIZE--;
    
    printf("[Alice防禦技能] 從基本牌庫移除：類型%d 等級%d 牌ID%d\n", card_type, level, card_id);
    return card_id;
}

/**
 * 將基本牌從基本牌庫移動到棄牌堆
 */
int alice_move_basic_card_to_graveyard(game* g, int player_id, int32_t card_id) {
    if (!g || player_id < 0 || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    // 將牌添加到玩家的棄牌堆
    pushbackVector(&p->graveyard, card_id);
    
    printf("[Alice防禦技能] 基本牌ID%d已移動到玩家%d的棄牌堆\n", card_id, player_id);
    return 1;
}

/**
 * 從基本牌庫中找到符合條件的基本牌
 */
int alice_find_basic_cards_in_deck(game* g, int max_level, int32_t* found_cards, int max_count) {
    if (!g || !found_cards || max_count <= 0) return 0;
    
    int found_count = 0;
    
    // 遍歷所有基本牌庫類型和等級
    for (int card_type = 0; card_type <= 3 && found_count < max_count; card_type++) {
        int max_card_level = (card_type == 3) ? 1 : 3; // 通用牌只有LV1
        
        for (int level = 1; level <= max_card_level && found_count < max_count; level++) {
            if (level <= max_level) {
                int deck_count = alice_get_basic_deck_count(g, card_type, level);
                if (deck_count > 0) {
                    // 計算基本牌ID
                    int32_t card_id = 0;
                    if (card_type == 0) card_id = level; // 攻擊牌1-3
                    else if (card_type == 1) card_id = 3 + level; // 防禦牌4-6
                    else if (card_type == 2) card_id = 6 + level; // 移動牌7-9
                    else if (card_type == 3) card_id = 10; // 通用牌10
                    
                    found_cards[found_count] = card_id;
                    found_count++;
                    
                    printf("[Alice防禦技能] 找到符合條件的基本牌：類型%d 等級%d 牌ID%d\n", 
                           card_type, level, card_id);
                }
            }
        }
    }
    
    printf("[Alice防禦技能] 共找到%d張符合O值≤%d的基本牌\n", found_count, max_level);
    return found_count;
}

/**
 * Alice防禦技能的基本牌庫操作主函數
 */
void alice_defense_skill_basic_deck_operation(game* g, int player_id, int32_t skill_card_id) {
    if (!g || player_id < 0 || player_id >= 4) return;
    
    printf("[Alice防禦技能] 開始執行基本牌庫操作：玩家%d 技能牌%d\n", player_id, skill_card_id);
    
    // 計算O值
    int o_value = alice_calculate_o_value(skill_card_id);
    if (o_value == 0) {
        printf("[Alice防禦技能] 錯誤：技能牌%d不是有效的Alice防禦技能\n", skill_card_id);
        return;
    }
    
    printf("[Alice防禦技能] 計算得出O值：%d\n", o_value);
    
    // 找到符合條件的基本牌
    int32_t found_cards[12]; // 最多12張基本牌
    int found_count = alice_find_basic_cards_in_deck(g, o_value, found_cards, 12);
    
    if (found_count == 0) {
        printf("[Alice防禦技能] 基本牌庫中沒有等級≤%d的基本牌\n", o_value);
        return;
    }
    
    // 對每張找到的牌，嘗試從基本牌庫移除並放入棄牌堆
    int moved_count = 0;
    for (int i = 0; i < found_count; i++) {
        int32_t card_id = found_cards[i];
        
        // 確定牌的類型和等級
        int card_type = -1, level = -1;
        if (card_id >= 1 && card_id <= 3) {
            card_type = 0; level = card_id;
        } else if (card_id >= 4 && card_id <= 6) {
            card_type = 1; level = card_id - 3;
        } else if (card_id >= 7 && card_id <= 9) {
            card_type = 2; level = card_id - 6;
        } else if (card_id == 10) {
            card_type = 3; level = 1;
        }
        
        if (card_type >= 0 && level > 0) {
            // 檢查該類型牌庫是否還有牌
            if (alice_get_basic_deck_count(g, card_type, level) > 0) {
                int32_t removed_card = alice_remove_from_basic_deck(g, card_type, level);
                if (removed_card > 0) {
                    alice_move_basic_card_to_graveyard(g, player_id, removed_card);
                    moved_count++;
                }
            }
        }
    }
    
    printf("[Alice防禦技能] 基本牌庫操作完成：共移動%d張基本牌到棄牌堆\n", moved_count);
}