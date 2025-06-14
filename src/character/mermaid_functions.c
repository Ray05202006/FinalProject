#include "mermaid_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// Forward declaration for position conversion functions
extern void position_to_coordinates(int position, uint8_t* x, uint8_t* y);
extern int coordinates_to_position(uint8_t x, uint8_t y);

// 美人魚專屬函數實作
// 美人魚有觸手系統和特殊的位置機制
// 簡化實作：使用遊戲狀態中的額外陣列來追蹤觸手位置

// 全域觸手系統（簡化實作）
static int tentacle_positions[4][4][2]; // [player_id][tentacle_index][x,y]
static int tentacle_counts[4]; // 每個玩家的觸手數量

/**
 * 初始化美人魚的觸手系統
 * @param p 玩家指標
 */
void mermaid_init_tentacle_system(player* p) {
    // 美人魚沒有特殊的結構成員，但需要初始化觸手系統
    // 初始時在玩家位置放置一個觸手
    int player_id = 0; // 需要從遊戲狀態獲取真實的玩家ID
    
    tentacle_counts[player_id] = 1;
    tentacle_positions[player_id][0][0] = p->locate[0];
    tentacle_positions[player_id][0][1] = p->locate[1];
}

/**
 * 在指定位置放置觸手
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param x 位置X坐標
 * @param y 位置Y坐標
 * @return 成功返回1，失敗返回0
 */
int mermaid_place_tentacle(game* g, int player_id, int x, int y) {
    if (tentacle_counts[player_id] >= 4) {
        return 0; // 觸手數量上限
    }
    
    if (x < 1 || x > 9 || y < 1 || y > 2) {
        return 0; // 位置無效
    }
    
    int index = tentacle_counts[player_id];
    tentacle_positions[player_id][index][0] = x;
    tentacle_positions[player_id][index][1] = y;
    tentacle_counts[player_id]++;
    
    return 1;
}

/**
 * 移動觸手到指定位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 成功返回1，失敗返回0
 */
int mermaid_move_tentacle(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y) {
    if (tentacle_index < 0 || tentacle_index >= tentacle_counts[player_id]) {
        return 0;
    }
    
    if (target_x < 1 || target_x > 9 || target_y < 1 || target_y > 2) {
        return 0;
    }
    
    // 檢查移動距離是否合理
    int current_x = tentacle_positions[player_id][tentacle_index][0];
    int current_y = tentacle_positions[player_id][tentacle_index][1];
    int actual_distance = abs(target_x - current_x) + abs(target_y - current_y);
    
    if (actual_distance > distance || actual_distance < 1) {
        return 0;
    }
    
    // 移動觸手
    tentacle_positions[player_id][tentacle_index][0] = target_x;
    tentacle_positions[player_id][tentacle_index][1] = target_y;
    
    return 1;
}

/**
 * 檢查指定位置是否有觸手
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param x 位置X坐標
 * @param y 位置Y坐標
 * @return 有觸手返回觸手數量，沒有返回0
 */
int mermaid_check_tentacle_at_position(game* g, int player_id, int x, int y) {
    int count = 0;
    for (int i = 0; i < tentacle_counts[player_id]; i++) {
        if (tentacle_positions[player_id][i][0] == x && 
            tentacle_positions[player_id][i][1] == y) {
            count++;
        }
    }
    return count;
}

/**
 * 檢查對手是否位於觸手位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 位於觸手位置返回1，否則返回0
 */
int mermaid_is_target_on_tentacle(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    return mermaid_check_tentacle_at_position(g, player_id, target->locate[0], target->locate[1]) > 0;
}

/**
 * 檢查自己是否位於觸手位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 位於觸手位置返回1，否則返回0
 */
int mermaid_is_self_on_tentacle(game* g, int player_id) {
    player* p = &g->players[player_id];
    return mermaid_check_tentacle_at_position(g, player_id, p->locate[0], p->locate[1]) > 0;
}

/**
 * 處理海妖的召喚攻擊技能 (等級一)
 * 射程1 傷害1+O，如果對手位於觸手格子傷害+1，如果你位於觸手格子能量+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mermaid_siren_call(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 1 + o_value;
    
    // 如果對手位於觸手格子，傷害+1
    if (mermaid_is_target_on_tentacle(g, player_id, target_id)) {
        damage += 1;
    }
    
    // 如果你位於觸手格子，能量+1
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        attacker->energy += 1;
        if (attacker->energy > 25) attacker->energy = 25;
    }
    
    // 造成傷害
    mermaid_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理海妖的歌聲攻擊技能 (等級二)
 * 射程2 傷害2+O，如果對手位於觸手格子傷害+2，如果你位於觸手格子能量+2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mermaid_siren_song(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 2 + o_value;
    
    // 如果對手位於觸手格子，傷害+2
    if (mermaid_is_target_on_tentacle(g, player_id, target_id)) {
        damage += 2;
    }
    
    // 如果你位於觸手格子，能量+2
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        attacker->energy += 2;
        if (attacker->energy > 25) attacker->energy = 25;
    }
    
    // 造成傷害
    mermaid_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理海妖的尖嘯攻擊技能 (等級三)
 * 射程3 傷害3+O，如果對手位於觸手格子傷害+3，如果你位於觸手格子能量+3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mermaid_siren_scream(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 3 + o_value;
    
    // 如果對手位於觸手格子，傷害+3
    if (mermaid_is_target_on_tentacle(g, player_id, target_id)) {
        damage += 3;
    }
    
    // 如果你位於觸手格子，能量+3
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        attacker->energy += 3;
        if (attacker->energy > 25) attacker->energy = 25;
    }
    
    // 造成傷害
    mermaid_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理洶湧之怒防禦技能 (等級一)
 * 如果對手位於觸手格子，對他造成O點傷害，你可以將自己放置到一個觸手格子並獲得防禦1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_to_tentacle 是否選擇移動到觸手位置
 * @param tentacle_x 目標觸手X坐標
 * @param tentacle_y 目標觸手Y坐標
 * @return 獲得的防禦值
 */
int mermaid_surging_fury(game* g, int player_id, int target_id, int move_to_tentacle, int tentacle_x, int tentacle_y) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 如果對手位於觸手格子，對他造成O點傷害
    if (mermaid_is_target_on_tentacle(g, player_id, target_id)) {
        int o_value = calculate_o_value(get_previous_card_id(g, player_id));
        mermaid_apply_damage(target, o_value);
    }
    
    // 可以選擇移動到觸手位置並獲得防禦1
    int defense = 0;
    if (move_to_tentacle && mermaid_check_tentacle_at_position(g, player_id, tentacle_x, tentacle_y) > 0) {
        if (mermaid_move_to_tentacle(g, player_id, tentacle_x, tentacle_y)) {
            defense = 1;
            p->defense += defense;
            if (p->defense > p->maxdefense) {
                p->defense = p->maxdefense;
            }
        }
    }
    
    return defense;
}

/**
 * 處理噴薄之怒防禦技能 (等級二)
 * 如果對手位於觸手格子，對他造成O點傷害，你可以將自己放置到一個觸手格子並獲得防禦2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_to_tentacle 是否選擇移動到觸手位置
 * @param tentacle_x 目標觸手X坐標
 * @param tentacle_y 目標觸手Y坐標
 * @return 獲得的防禦值
 */
int mermaid_erupting_fury(game* g, int player_id, int target_id, int move_to_tentacle, int tentacle_x, int tentacle_y) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 如果對手位於觸手格子，對他造成O點傷害
    if (mermaid_is_target_on_tentacle(g, player_id, target_id)) {
        int o_value = calculate_o_value(get_previous_card_id(g, player_id));
        mermaid_apply_damage(target, o_value);
    }
    
    // 可以選擇移動到觸手位置並獲得防禦2
    int defense = 0;
    if (move_to_tentacle && mermaid_check_tentacle_at_position(g, player_id, tentacle_x, tentacle_y) > 0) {
        if (mermaid_move_to_tentacle(g, player_id, tentacle_x, tentacle_y)) {
            defense = 2;
            p->defense += defense;
            if (p->defense > p->maxdefense) {
                p->defense = p->maxdefense;
            }
        }
    }
    
    return defense;
}

/**
 * 處理復仇之怒防禦技能 (等級三)
 * 如果對手位於觸手格子，對他造成O點傷害，你可以將自己放置到一個觸手格子並獲得防禦3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_to_tentacle 是否選擇移動到觸手位置
 * @param tentacle_x 目標觸手X坐標
 * @param tentacle_y 目標觸手Y坐標
 * @return 獲得的防禦值
 */
int mermaid_vengeful_fury(game* g, int player_id, int target_id, int move_to_tentacle, int tentacle_x, int tentacle_y) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 如果對手位於觸手格子，對他造成O點傷害
    if (mermaid_is_target_on_tentacle(g, player_id, target_id)) {
        int o_value = calculate_o_value(get_previous_card_id(g, player_id));
        mermaid_apply_damage(target, o_value);
    }
    
    // 可以選擇移動到觸手位置並獲得防禦3
    int defense = 0;
    if (move_to_tentacle && mermaid_check_tentacle_at_position(g, player_id, tentacle_x, tentacle_y) > 0) {
        if (mermaid_move_to_tentacle(g, player_id, tentacle_x, tentacle_y)) {
            defense = 3;
            p->defense += defense;
            if (p->defense > p->maxdefense) {
                p->defense = p->maxdefense;
            }
        }
    }
    
    return defense;
}

/**
 * 處理深淵的蠶食移動技能 (等級一)
 * 選擇一個觸手並將他移動至多O格，之後如果你位於觸手格子則抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 抽到的牌數
 */
int mermaid_abyss_erosion(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y) {
    player* p = &g->players[player_id];
    
    // 移動觸手
    int max_distance = g->nowMOV;
    if (distance > max_distance) distance = max_distance;
    
    mermaid_move_tentacle(g, player_id, tentacle_index, distance, target_x, target_y);
    
    // 如果你位於觸手格子則抽取1張牌
    int cards_drawn = 0;
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        cards_drawn = mermaid_draw_cards(p, 1);
    }
    
    return cards_drawn;
}

/**
 * 處理深淵的入侵移動技能 (等級二)
 * 選擇一個觸手並將他移動至多O格，之後如果你位於觸手格子則抽取2張牌
 * 如果對手位於觸手格子，則他必須捨棄1張手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 抽到的牌數
 */
int mermaid_abyss_invasion(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y) {
    player* p = &g->players[player_id];
    
    // 移動觸手
    int max_distance = g->nowMOV;
    if (distance > max_distance) distance = max_distance;
    
    mermaid_move_tentacle(g, player_id, tentacle_index, distance, target_x, target_y);
    
    // 如果你位於觸手格子則抽取2張牌
    int cards_drawn = 0;
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        cards_drawn = mermaid_draw_cards(p, 2);
    }
    
    // 如果對手位於觸手格子，則他必須捨棄1張手牌
    for (int i = 0; i < 4; i++) {
        if (i != player_id && mermaid_is_target_on_tentacle(g, player_id, i)) {
            mermaid_force_discard(&g->players[i], 1);
        }
    }
    
    return cards_drawn;
}

/**
 * 處理深淵的征服移動技能 (等級三)
 * 選擇一個觸手並將他移動至多O格，之後如果你位於觸手格子則抽取3張牌
 * 如果對手位於觸手格子，則他必須捨棄2張手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 抽到的牌數
 */
int mermaid_abyss_conquest(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y) {
    player* p = &g->players[player_id];
    
    // 移動觸手
    int max_distance = g->nowMOV;
    if (distance > max_distance) distance = max_distance;
    
    mermaid_move_tentacle(g, player_id, tentacle_index, distance, target_x, target_y);
    
    // 如果你位於觸手格子則抽取3張牌
    int cards_drawn = 0;
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        cards_drawn = mermaid_draw_cards(p, 3);
    }
    
    // 如果對手位於觸手格子，則他必須捨棄2張手牌
    for (int i = 0; i < 4; i++) {
        if (i != player_id && mermaid_is_target_on_tentacle(g, player_id, i)) {
            mermaid_force_discard(&g->players[i], 2);
        }
    }
    
    return cards_drawn;
}

/**
 * 處理人魚復興必殺技能
 * 你的生命值上限減少至18，在你的回合結束時，恢復2點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mermaid_mermaid_revival(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 生命值上限減少至18
    p->maxlife = 18;
    if (p->life > p->maxlife) {
        p->life = p->maxlife;
    }
    
    // 設置回合結束時恢復生命的標記（簡化：使用mermaid結構來記住）
    // 在實際實作中需要額外的標记系統
    
    return 1;
}

/**
 * 處理遠古甦醒必殺技能
 * 將戰鬥軌道上當前所有觸手移到你的位置上
 * 對手每次對你造成的傷害-X，X等於你角色卡上觸手的數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mermaid_ancient_awakening(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 將所有觸手移到玩家位置
    for (int i = 0; i < tentacle_counts[player_id]; i++) {
        tentacle_positions[player_id][i][0] = p->locate[0];
        tentacle_positions[player_id][i][1] = p->locate[1];
    }
    
    // 設置傷害減免效果（需要遊戲引擎支援）
    
    return tentacle_counts[player_id];
}

/**
 * 處理淨化之潮必殺技能
 * 當一個觸手因任何原因進入到對手的格子時，對手失去1點生命
 * 當對手因任何原因進入到一個觸手所在的格子時，他失去X點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mermaid_purifying_tide(game* g, int player_id) {
    // 設置觸手傷害效果標记（需要遊戲引擎支援）
    return 1;
}

// 蛻變效果處理

/**
 * 處理暴風之蝕蛻變效果
 * 對手位於一個觸手所在的格子時，你可以忽略射程1的限制對他使用攻擊行動
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 是否可以忽略射程限制
 */
int mermaid_storm_erosion_metamorphosis(game* g, int player_id, int target_id) {
    return mermaid_is_target_on_tentacle(g, player_id, target_id);
}

/**
 * 處理暗潮湧動蛻變效果
 * 立即獲得一個新的觸手並將他放置到你所在的戰鬥軌道的任意格子
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param x 放置位置X坐標
 * @param y 放置位置Y坐標
 * @return 蛻變效果處理結果
 */
int mermaid_dark_tide_metamorphosis(game* g, int player_id, int x, int y) {
    return mermaid_place_tentacle(g, player_id, x, y);
}

/**
 * 處理神秘共鳴蛻變效果
 * 當你位於一個觸手所在的格子時，對手每次對你造成的傷害-1
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param incoming_damage 即將受到的傷害
 * @return 減少的傷害值
 */
int mermaid_mysterious_resonance_metamorphosis(game* g, int player_id, int incoming_damage) {
    if (mermaid_is_self_on_tentacle(g, player_id)) {
        return 1; // 減少1點傷害
    }
    return 0;
}

/**
 * 處理海的女兒蛻變效果
 * 在使用一個移動行動之後，你可以選擇一個觸手將他移動至多X格
 * X為該次移動行動的O的一半（向下取整）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param move_value 移動行動的O值
 * @param tentacle_index 觸手索引
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 蛻變效果處理結果
 */
int mermaid_daughter_of_sea_metamorphosis(game* g, int player_id, int move_value, int tentacle_index, int target_x, int target_y) {
    int max_distance = move_value / 2; // 向下取整
    return mermaid_move_tentacle(g, player_id, tentacle_index, max_distance, target_x, target_y);
}

// 特殊規則處理

/**
 * 通過棄置移動牌移動觸手（特殊規則）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要棄置的卡牌索引
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 是否成功移動
 */
int mermaid_discard_move_tentacle(game* g, int player_id, int card_index, int tentacle_index, int distance, int target_x, int target_y) {
    player* p = &g->players[player_id];
    
    // 檢查卡牌索引有效性
    if (card_index < 0 || card_index >= p->hand.SIZE) {
        return 0;
    }
    
    int card_id = p->hand.array[card_index];
    
    // 檢查是否為移動牌或通用牌
    if (!mermaid_is_move_or_general_card(card_id)) {
        return 0;
    }
    
    // 棄掉卡牌
    eraseVector(&p->hand, card_index);
    pushbackVector(&p->graveyard, card_id);
    
    // 移動觸手
    return mermaid_move_tentacle(g, player_id, tentacle_index, distance, target_x, target_y);
}

// 輔助函數實作

/**
 * 檢查卡牌是否為移動牌或通用牌
 * @param card_id 卡牌ID
 * @return 是移動牌或通用牌返回1，否則返回0
 */
int mermaid_is_move_or_general_card(int card_id) {
    // 假設ID 7-9為移動牌，10-12為通用牌
    return ((card_id >= 7 && card_id <= 9) || (card_id >= 10 && card_id <= 12));
}

/**
 * 獲取玩家的觸手數量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 觸手數量
 */
int mermaid_get_tentacle_count(game* g, int player_id) {
    return tentacle_counts[player_id];
}

/**
 * 移動到觸手位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param tentacle_x 觸手X坐標
 * @param tentacle_y 觸手Y坐標
 * @return 是否成功移動
 */
int mermaid_move_to_tentacle(game* g, int player_id, int tentacle_x, int tentacle_y) {
    player* p = &g->players[player_id];
    
    // 檢查目標位置是否與對手重疊
    for (int i = 0; i < 4; i++) {
        if (i != player_id && g->players[i].life > 0) {
            if (g->players[i].locate[0] == tentacle_x && 
                g->players[i].locate[1] == tentacle_y) {
                return 0; // 不能與對手在同一個格子
            }
        }
    }
    
    // 移動玩家
    p->locate[0] = tentacle_x;
    p->locate[1] = tentacle_y;
    
    return 1;
}

/**
 * 強制對手棄牌
 * @param target 目標玩家指標
 * @param card_count 棄牌數量
 */
void mermaid_force_discard(player* target, int card_count) {
    for (int i = 0; i < card_count && target->hand.SIZE > 0; i++) {
        int card = popup_vector(&target->hand);
        if (card != -1) {
            pushbackVector(&target->graveyard, card);
        }
    }
}

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int mermaid_draw_cards(player* p, int count) {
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
int mermaid_apply_damage(player* target, int damage) {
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
 * 檢查美人魚是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int mermaid_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 觸手移動
            return 1; // 總是可以使用
            
        default:
            return 0;
    }
}

/**
 * 處理美人魚的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void mermaid_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 如果使用了人魚復興，回合結束時恢復2點生命
    if (p->maxlife == 18) {
        p->life += 2;
        if (p->life > p->maxlife) {
            p->life = p->maxlife;
        }
    }
    
    // 如果使用了遠古甦醒，必須失去1點生命
    // 這需要額外的標記系統來判斷
}

/**
 * 處理美人魚的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int mermaid_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 暴風之蝕：對手在觸手位置時可忽略射程1限制
            return 1; // 被動效果
            
        case 1: // 暗潮湧動：獲得新觸手
            return mermaid_dark_tide_metamorphosis(g, player_id, g->players[player_id].locate[0], g->players[player_id].locate[1]);
            
        case 2: // 神秘共鳴：在觸手位置時減少受到的傷害
            return 1; // 被動效果
            
        case 3: // 海的女兒：移動後可以移動觸手
            return 1; // 被動效果
            
        default:
            return 0;
    }
}

/**
 * 執行美人魚的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // Verify this is a Mermaid player
    if (p->character != 8) {
        result->error_message = "Only Mermaid can use Mermaid card effects";
        return false;
    }
    
    // Route based on card ID ranges
    if (card_id >= 55 && card_id <= 57) {
        // Attack skills: 海妖的召喚(55), 海妖的歌聲(56), 海妖的尖嘯(57)
        return execute_mermaid_attack_skill(g, player_id, card_id, target_id, result);
    }
    else if (card_id >= 58 && card_id <= 60) {
        // Defense skills: 海潮屏障(58), 深海庇護(59), 潮汐護盾(60)
        return execute_mermaid_defense_skill(g, player_id, card_id, target_id, result);
    }
    else if (card_id >= 61 && card_id <= 63) {
        // Move skills: 潮流控制(61), 海流操縱(62), 深淵召喚(63)
        return execute_mermaid_move_skill(g, player_id, card_id, target_id, result);
    }
    else if (card_id >= 64 && card_id <= 66) {
        // Special skills: 深海感知(64), 海洋治癒(65), 觸手風暴(66)
        return execute_mermaid_special_skill(g, player_id, card_id, target_id, result);
    }
    else if (card_id >= 154 && card_id <= 156) {
        // Metamorphosis skills: 深海呼喚(154), 潮汐掌控(155), 深淵領域(156)
        return execute_mermaid_metamorphosis(g, player_id, card_id, target_id, result);
    }
    else {
        result->error_message = "Unknown Mermaid card ID";
        return false;
    }
}

/**
 * 執行美人魚攻擊技能 (放置觸手)
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID (55-57)
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_attack_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // Calculate O value from previously used basic cards
    int o_value = 0; // TODO: Implement O value calculation
    
    int base_damage = 0;
    int range = 0;
    
    switch (card_id) {
        case 55: // 海妖的召喚 (Level 1)
            base_damage = 1;
            range = 1;
            break;
        case 56: // 海妖的歌聲 (Level 2)
            base_damage = 2;
            range = 2;
            break;
        case 57: // 海妖的尖嘯 (Level 3)
            base_damage = 3;
            range = 3;
            break;
        default:
            result->error_message = "Invalid Mermaid attack skill ID";
            return false;
    }
    
    int total_damage = base_damage + o_value;
    
    // Check if target is on tentacle position for bonus damage
    bool target_on_tentacle = false;
    for (int i = 0; i < g->tentacle_TOKEN_locate.SIZE; i++) {
        uint8_t tent_x, tent_y;
        position_to_coordinates(g->tentacle_TOKEN_locate.array[i], &tent_x, &tent_y);
        if (target->locate[0] == tent_x && target->locate[1] == tent_y) {
            target_on_tentacle = true;
            break;
        }
    }
    
    if (target_on_tentacle) {
        total_damage += base_damage; // Bonus damage equal to base damage
    }
    
    // Check if attacker is on tentacle position for energy bonus
    bool attacker_on_tentacle = false;
    for (int i = 0; i < g->tentacle_TOKEN_locate.SIZE; i++) {
        uint8_t tent_x, tent_y;
        position_to_coordinates(g->tentacle_TOKEN_locate.array[i], &tent_x, &tent_y);
        if (attacker->locate[0] == tent_x && attacker->locate[1] == tent_y) {
            attacker_on_tentacle = true;
            break;
        }
    }
    
    if (attacker_on_tentacle) {
        attacker->energy += base_damage; // Energy bonus equal to base damage
        if (attacker->energy > 25) attacker->energy = 25;
    }
    
    // Apply damage
    target->life -= total_damage;
    if (target->life < 0) target->life = 0;
    
    result->damage_dealt = total_damage;
    result->success = true;
    
    log_engine("Mermaid P%d used attack skill %d, dealt %d damage to P%d", 
               player_id, card_id, total_damage, target_id);
    
    return true;
}

/**
 * 執行美人魚防禦技能 (移動到觸手位置)
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID (58-60)
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_defense_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    player* defender = &g->players[player_id];
    
    // Calculate O value from previously used basic cards
    int o_value = 0; // TODO: Implement O value calculation
    
    int base_defense = 0;
    int range = 0;
    
    switch (card_id) {
        case 58: // 海潮屏障 (Level 1)
            base_defense = 1;
            range = 1;
            break;
        case 59: // 深海庇護 (Level 2)
            base_defense = 2;
            range = 2;
            break;
        case 60: // 潮汐護盾 (Level 3)
            base_defense = 3;
            range = 3;
            break;
        default:
            result->error_message = "Invalid Mermaid defense skill ID";
            return false;
    }
    
    int total_defense = base_defense + o_value;
    
    // Add defense points
    defender->defense += total_defense;
    
    result->success = true;
    
    log_engine("Mermaid P%d used defense skill %d, gained %d defense", 
               player_id, card_id, total_defense);
    
    return true;
}

/**
 * 執行美人魚移動技能 (操控觸手移動)
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID (61-63)
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_move_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    player* mover = &g->players[player_id];
    
    // Calculate O value from previously used basic cards
    int o_value = 0; // TODO: Implement O value calculation
    
    int base_effect = 0;
    int range = 0;
    
    switch (card_id) {
        case 61: // 潮流控制 (Level 1)
            base_effect = 1;
            range = 1;
            break;
        case 62: // 海流操縱 (Level 2)
            base_effect = 2;
            range = 2;
            break;
        case 63: // 深淵召喚 (Level 3)
            base_effect = 3;
            range = 3;
            break;
        default:
            result->error_message = "Invalid Mermaid move skill ID";
            return false;
    }
    
    int total_effect = base_effect + o_value;
    
    result->success = true;
    
    log_engine("Mermaid P%d used move skill %d, effect value %d", 
               player_id, card_id, total_effect);
    
    return true;
}

/**
 * 執行美人魚特殊技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID (64-66)
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_special_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    player* caster = &g->players[player_id];
    
    switch (card_id) {
        case 64: // 深海感知
            // Special ability implementation
            result->success = true;
            log_engine("Mermaid P%d used Deep Sea Perception", player_id);
            break;
            
        case 65: // 海洋治癒
            // Healing ability implementation
            caster->life += 3; // Example healing
            if (caster->life > 20) caster->life = 20;
            result->healing_done = 3;
            result->success = true;
            log_engine("Mermaid P%d used Ocean Healing, healed for 3", player_id);
            break;
            
        case 66: // 觸手風暴
            // Area effect ability implementation
            result->success = true;
            log_engine("Mermaid P%d used Tentacle Storm", player_id);
            break;
            
        default:
            result->error_message = "Invalid Mermaid special skill ID";
            return false;
    }
    
    return true;
}

/**
 * 執行美人魚蛻變技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 蛻變卡ID (154-156)
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_metamorphosis(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) return false;
    
    player* mermaid = &g->players[player_id];
    
    switch (card_id) {
        case 154: // 深海呼喚: 棄一張牌移動觸手
            // This is handled by state transition to DROPCARD_MOVE_TANTACLE
            result->success = true;
            log_engine("Mermaid P%d activated Deep Sea Calling metamorphosis", player_id);
            break;
            
        case 155: // 潮汐掌控: 可以在觸手間瞬移
            // This is handled by state transition to MOVE_TO_TANTACLE
            result->success = true;
            log_engine("Mermaid P%d activated Tidal Control metamorphosis", player_id);
            break;
            
        case 156: // 深淵領域: 所有觸手位置視為相鄰 (passive effect)
            // Set passive effect flag
            // TODO: Implement passive effect system for Mermaid
            result->success = true;
            log_engine("Mermaid P%d activated Abyssal Domain metamorphosis (passive effect)", player_id);
            break;
            
        default:
            result->error_message = "Invalid Mermaid metamorphosis ID";
            return false;
    }
    
    return true;
}
