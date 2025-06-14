#include "kaguya_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../core/persistent_effects.h"

// 輝夜姬專屬函數實作
// 輝夜姬有防禦轉攻擊和專屬移動能力

/**
 * 初始化輝夜姬的防禦系統
 * @param p 玩家指標
 */
void kaguya_init_defense_system(player* p) {
    // 初始化防禦轉攻擊標記
    p->kaguya.useDefenseAsATK = 0;
    // 初始化移動目標標記
    p->kaguya.useMoveTarget = 0;
}

/**
 * 設置防禦轉攻擊狀態
 * @param p 玩家指標
 * @param use_defense_as_attack 是否使用防禦作為攻擊
 */
void kaguya_set_defense_as_attack(player* p, int use_defense_as_attack) {
    p->kaguya.useDefenseAsATK = use_defense_as_attack ? 1 : 0;
}

/**
 * 設置移動目標狀態
 * @param p 玩家指標
 * @param use_move_target 是否使用移動目標能力
 */
void kaguya_set_move_target(player* p, int use_move_target) {
    p->kaguya.useMoveTarget = use_move_target ? 1 : 0;
}

/**
 * 處理領悟的光芒攻擊技能 (等級一)
 * 射程1 傷害1+O，當前擁有3點防禦即獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_enlightened_light(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 1 + o_value;
    
    // 當前擁有3點防禦即獲得傷害+1
    if (attacker->defense >= 3) {
        damage += 1;
    }
    
    // 造成傷害
    kaguya_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理領悟的榮耀攻擊技能 (等級二)
 * 射程1 傷害2+O，當前擁有3點防禦即獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_enlightened_glory(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 2 + o_value;
    
    // 當前擁有3點防禦即獲得傷害+1
    if (attacker->defense >= 3) {
        damage += 1;
    }
    
    // 造成傷害
    kaguya_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理領悟的化身攻擊技能 (等級三)
 * 射程1 傷害3+O，當前擁有3點防禦即獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_enlightened_avatar(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int damage = 3 + o_value;
    
    // 當前擁有3點防禦即獲得傷害+1
    if (attacker->defense >= 3) {
        damage += 1;
    }
    
    // 造成傷害
    kaguya_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理困惑的回聲防禦技能 (等級一)
 * 防禦1+O，展示你牌庫頂部的1張牌，如果是防禦牌則加入手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int kaguya_confused_echo(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 防禦1+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int defense = 1 + o_value;
    
    // 獲得防禦值
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 展示牌庫頂部的1張牌
    kaguya_reveal_and_process_top_cards(g, player_id, 1);
    
    return defense;
}

/**
 * 處理久遠的回響防禦技能 (等級二)
 * 防禦2+O，展示你牌庫頂部的2張牌，如果是防禦牌則加入手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int kaguya_ancient_echo(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 防禦2+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int defense = 2 + o_value;
    
    // 獲得防禦值
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 展示牌庫頂部的2張牌
    kaguya_reveal_and_process_top_cards(g, player_id, 2);
    
    return defense;
}

/**
 * 處理神性的召換防禦技能 (等級三)
 * 防禦3+O，展示你牌庫頂部的3張牌，如果是防禦牌則加入手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int kaguya_divine_summon(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 防禦3+O
    int o_value = calculate_o_value(get_previous_card_id(g, player_id));
    int defense = 3 + o_value;
    
    // 獲得防禦值
    p->defense += defense;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 展示牌庫頂部的3張牌
    kaguya_reveal_and_process_top_cards(g, player_id, 3);
    
    return defense;
}

/**
 * 處理專注的自省移動技能 (等級一)
 * 射程O 傷害1，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param remove_card 是否選擇移除卡牌
 * @param card_location 卡牌位置 (0:手牌, 1:棄牌堆)
 * @param card_index 卡牌索引
 * @return 造成的傷害值
 */
int kaguya_focused_introspection(game* g, int player_id, int target_id, int remove_card, int card_location, int card_index) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害1
    int damage = 1;
    
    // 造成傷害
    kaguya_apply_damage(target, damage);
    
    // 可以選擇失去1點生命來移除卡牌
    if (remove_card && attacker->life > 1) {
        attacker->life -= 1;
        kaguya_remove_card(attacker, card_location, card_index);
    }
    
    return damage;
}

/**
 * 處理頓悟的決心移動技能 (等級二)
 * 射程O 傷害2，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌
 * 持續：在你下個回合開始階段，如果對手超出射程4-O，對他造成4點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param remove_card 是否選擇移除卡牌
 * @param card_location 卡牌位置
 * @param card_index 卡牌索引
 * @return 造成的傷害值
 */
int kaguya_enlightened_resolve(game* g, int player_id, int target_id, int remove_card, int card_location, int card_index) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害2
    int damage = 2;
    
    // 造成傷害
    kaguya_apply_damage(target, damage);
    
    // 可以選擇失去1點生命來移除卡牌
    if (remove_card && attacker->life > 1) {
        attacker->life -= 1;
        kaguya_remove_card(attacker, card_location, card_index);
    }
    
    // 設置持續效果標記（下個回合開始時檢查射程並造成4點傷害）
    kaguya_set_move_target(attacker, 4); // 存儲持續傷害值
    
    return damage;
}

/**
 * 處理痛徹的淨化移動技能 (等級三)
 * 射程O 傷害3，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌
 * 持續：在你下個回合開始階段，如果對手超出射程4-O，對他造成6點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param remove_card 是否選擇移除卡牌
 * @param card_location 卡牌位置
 * @param card_index 卡牌索引
 * @return 造成的傷害值
 */
int kaguya_painful_purification(game* g, int player_id, int target_id, int remove_card, int card_location, int card_index) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 傷害3
    int damage = 3;
    
    // 造成傷害
    kaguya_apply_damage(target, damage);
    
    // 可以選擇失去1點生命來移除卡牌
    if (remove_card && attacker->life > 1) {
        attacker->life -= 1;
        kaguya_remove_card(attacker, card_location, card_index);
    }
    
    // 設置持續效果標記（下個回合開始時檢查射程並造成6點傷害）
    kaguya_set_move_target(attacker, 6); // 存儲持續傷害值
    
    return damage;
}

/**
 * 處理炙熱的竹刀必殺技能
 * 持續：直到你下個回合開始時，你不會承受傷害也不會失去生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int kaguya_blazing_bamboo_sword(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 設置無敵狀態標記（簡化：使用防禦轉攻擊標記來表示）
    kaguya_set_defense_as_attack(p, 1);
    
    return 1;
}

/**
 * 處理注定的審判必殺技能
 * 防禦6，持續：在你下個回合的開始階段，如果對手的防禦低於你的防禦
 * 他失去X點生命，X等於你的防禦與他的防禦之間的差值
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int kaguya_destined_judgment(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 獲得防禦6
    p->defense += 6;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    // 設置持續效果標記
    kaguya_set_move_target(p, 1); // 標記有審判效果
    
    return 6;
}

/**
 * 處理躁動的血性必殺技能
 * 將對手放置到一個與你相鄰的格子並造成3點傷害
 * 持續：在你下個回合的開始階段，你可以將對手放置到一個與你相鄰的格子並對他造成3點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_restless_bloodlust(game* g, int player_id, int target_id) {
    player* attacker = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 將對手放置到相鄰格子
    kaguya_move_target_adjacent(g, player_id, target_id);
    
    // 造成3點傷害
    int damage = 3;
    kaguya_apply_damage(target, damage);
    
    // 設置持續效果標記
    kaguya_set_move_target(attacker, 3); // 存儲持續傷害值
    
    return damage;
}

// 蛻變效果處理

/**
 * 處理懲戒時刻蛻變效果
 * 防禦值上限+1，每回合限一次，在你的回合內，你可以將一張防禦牌當作一張相同等級的攻擊牌來使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param defense_card_index 防禦牌索引
 * @return 蛻變效果處理結果
 */
int kaguya_punishment_time_metamorphosis(game* g, int player_id, int defense_card_index) {
    player* p = &g->players[player_id];
    
    // 檢查是否已經使用過（每回合限一次）
    if (p->kaguya.useDefenseAsATK) {
        return 0;
    }
    
    // 檢查卡牌索引有效性
    if (defense_card_index < 0 || defense_card_index >= p->hand.SIZE) {
        return 0;
    }
    
    int card_id = p->hand.array[defense_card_index];
    
    // 檢查是否為防禦牌
    if (!kaguya_is_defense_card(card_id)) {
        return 0;
    }
    
    // 標記已使用
    kaguya_set_defense_as_attack(p, 1);
    
    // 將防禦牌當作攻擊牌使用（實際效果由遊戲引擎處理）
    return 1;
}

/**
 * 處理月下沉思蛻變效果
 * 在你回合結束時獲得防禦2
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的防禦值
 */
int kaguya_moonlight_meditation_metamorphosis(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 獲得防禦2
    p->defense += 2;
    if (p->defense > p->maxdefense) {
        p->defense = p->maxdefense;
    }
    
    return 2;
}

/**
 * 處理血色月光蛻變效果
 * 防禦值上限+1，在你的回合的清理階段，每重置3點防禦即抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param defense_reset 重置的防禦值
 * @return 抽取的牌數
 */
int kaguya_blood_moonlight_metamorphosis(game* g, int player_id, int defense_reset) {
    player* p = &g->players[player_id];
    
    // 計算可以抽取的牌數
    int cards_to_draw = defense_reset / 3;
    
    // 抽牌
    return kaguya_draw_cards(p, cards_to_draw);
}

/**
 * 處理靈性本能蛻變效果
 * 防禦值上限+1，每個自己的行動回合限一次：如果對手防禦低於你的防禦，你可以將他向任意方向移動一格
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param direction 移動方向
 * @return 是否成功移動目標
 */
int kaguya_spiritual_instinct_metamorphosis(game* g, int player_id, int target_id, int direction) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 檢查是否已經使用過（每回合限一次）
    if (p->kaguya.useMoveTarget) {
        return 0;
    }
    
    // 檢查對手防禦是否低於自己
    if (target->defense >= p->defense) {
        return 0;
    }
    
    // 移動對手
    kaguya_move_target_direction(g, target_id, direction);
    
    // 標記已使用
    kaguya_set_move_target(p, 1);
    
    return 1;
}

// 特殊規則處理

/**
 * 處理輝夜姬的特殊反擊規則
 * 在你的生命因承受來自對手的傷害（不是失去生命）而減少時
 * 你可以從手牌捨棄至多1張攻擊牌（或是通用牌）來對對手造成X點傷害之後抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param attacker_id 攻擊者ID
 * @param card_index 要捨棄的卡牌索引
 * @return 反擊造成的傷害
 */
int kaguya_counter_attack_rule(game* g, int player_id, int attacker_id, int card_index) {
    player* p = &g->players[player_id];
    player* attacker = &g->players[attacker_id];
    
    // 檢查卡牌索引有效性
    if (card_index < 0 || card_index >= p->hand.SIZE) {
        return 0;
    }
    
    int card_id = p->hand.array[card_index];
    
    // 檢查是否為攻擊牌或通用牌
    if (!kaguya_is_attack_or_general_card(card_id)) {
        return 0;
    }
    
    // 獲取卡牌等級
    int card_level = kaguya_get_card_level(card_id);
    
    // 棄掉卡牌
    eraseVector(&p->hand, card_index);
    pushbackVector(&p->graveyard, card_id);
    
    // 對攻擊者造成等於卡牌等級的傷害
    kaguya_apply_damage(attacker, card_level);
    
    // 抽取1張牌
    kaguya_draw_cards(p, 1);
    
    return card_level;
}

// 輔助函數實作

/**
 * 檢查卡牌是否為防禦牌（不包括通用牌）
 * @param card_id 卡牌ID
 * @return 是防禦牌返回1，否則返回0
 */
int kaguya_is_defense_card(int card_id) {
    // 假設ID 4-6為防禦牌
    return (card_id >= 4 && card_id <= 6);
}

/**
 * 檢查卡牌是否為攻擊牌或通用牌
 * @param card_id 卡牌ID
 * @return 是攻擊牌或通用牌返回1，否則返回0
 */
int kaguya_is_attack_or_general_card(int card_id) {
    // 假設ID 1-3為攻擊牌，10-12為通用牌
    return ((card_id >= 1 && card_id <= 3) || (card_id >= 10 && card_id <= 12));
}

/**
 * 檢查卡牌是否為攻擊牌
 * @param card_id 卡牌ID
 * @return 是攻擊牌返回1，否則返回0
 */
int kaguya_is_attack_card(int card_id) {
    // 使用卡牌系統函數檢查是否為攻擊牌
    return (get_card_type(card_id) == CARD_TYPE_ATTACK);
}

/**
 * 獲取卡牌等級
 * @param card_id 卡牌ID
 * @return 卡牌等級
 */
int kaguya_get_card_level(int card_id) {
    // 簡化實作：根據ID範圍判斷等級
    if (card_id >= 1 && card_id <= 3) return card_id; // LV1-3攻擊牌
    if (card_id >= 4 && card_id <= 6) return (card_id - 3); // LV1-3防禦牌
    if (card_id >= 7 && card_id <= 9) return (card_id - 6); // LV1-3移動牌
    if (card_id >= 10 && card_id <= 12) return (card_id - 9); // LV1-3通用牌
    return 1; // 預設等級1
}

/**
 * 展示牌庫頂部的牌並處理
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param count 展示的牌數
 * @return 加入手牌的防禦牌數量
 */
int kaguya_reveal_and_process_top_cards(game* g, int player_id, int count) {
    player* p = &g->players[player_id];
    int defense_cards_added = 0;
    
    for (int i = 0; i < count && p->deck.SIZE > 0; i++) {
        int card = p->deck.array[p->deck.SIZE - 1];
        p->deck.SIZE--; // 移除牌庫頂部的牌
        
        // 檢查是否為防禦牌（不包括通用牌）
        if (kaguya_is_defense_card(card)) {
            // 加入手牌
            pushbackVector(&p->hand, card);
            defense_cards_added++;
        } else {
            // 棄掉或放回牌庫頂（簡化：直接棄掉）
            pushbackVector(&p->graveyard, card);
        }
    }
    
    return defense_cards_added;
}

/**
 * 移除手牌或棄牌堆中的指定卡牌
 * @param p 玩家指標
 * @param card_location 卡牌位置 (0:手牌, 1:棄牌堆)
 * @param card_index 卡牌索引
 * @return 是否成功移除
 */
int kaguya_remove_card(player* p, int card_location, int card_index) {
    if (card_location == 0) { // 手牌
        if (card_index < 0 || card_index >= p->hand.SIZE) {
            return 0;
        }
        eraseVector(&p->hand, card_index);
    } else if (card_location == 1) { // 棄牌堆
        if (card_index < 0 || card_index >= p->graveyard.SIZE) {
            return 0;
        }
        eraseVector(&p->graveyard, card_index);
    } else {
        return 0;
    }
    
    return 1;
}

/**
 * 檢查對手是否超出指定射程
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param range 射程
 * @return 超出射程返回1，否則返回0
 */
int kaguya_is_target_out_of_range(game* g, int player_id, int target_id, int range) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int distance = abs(p->locate[0] - target->locate[0]);
    return (distance > range);
}

/**
 * 將目標移動到與自己相鄰的位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 */
void kaguya_move_target_adjacent(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int player_x = p->locate[0];
    
    // 移動到玩家左邊或右邊
    if (player_x > 1) {
        target->locate[0] = player_x - 1;
    } else {
        target->locate[0] = player_x + 1;
    }
    target->locate[1] = p->locate[1];
}

/**
 * 將目標向指定方向移動一格
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param direction 移動方向 (0:左, 1:右)
 */
void kaguya_move_target_direction(game* g, int target_id, int direction) {
    player* target = &g->players[target_id];
    
    int new_x = target->locate[0];
    if (direction == 0) { // 左
        new_x = target->locate[0] - 1;
        if (new_x >= 1) target->locate[0] = new_x;
    } else { // 右
        new_x = target->locate[0] + 1;
        if (new_x <= 9) target->locate[0] = new_x;
    }
}

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int kaguya_draw_cards(player* p, int count) {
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
int kaguya_apply_damage(player* target, int damage) {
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
 * 檢查輝夜姬是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int kaguya_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 防禦轉攻擊（每回合限一次）
            return !p->kaguya.useDefenseAsATK;
            
        case 5: // 移動目標（每回合限一次）
            return !p->kaguya.useMoveTarget;
            
        default:
            return 0;
    }
}

/**
 * 處理輝夜姬的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void kaguya_end_turn_effect(game* g, int player_id) {
    player* p = &g->players[player_id];
    
    // 重置每回合限一次的標記
    kaguya_set_defense_as_attack(p, 0);
    kaguya_set_move_target(p, 0);
    
    // 處理月下沉思蛻變效果
    kaguya_moonlight_meditation_metamorphosis(g, player_id);
}

/**
 * 處理輝夜姬的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int kaguya_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    player* p = &g->players[player_id];
    
    switch (metamorphosis_id) {
        case 0: // 懲戒時刻：防禦值上限+1，可以將防禦牌當作攻擊牌使用
            p->maxdefense += 1;
            return 1;
            
        case 1: // 月下沉思：回合結束時獲得防禦2
            return kaguya_moonlight_meditation_metamorphosis(g, player_id);
            
        case 2: // 血色月光：防禦值上限+1，清理階段每重置3點防禦抽1張牌
            p->maxdefense += 1;
            return 1;
            
        case 3: // 靈性本能：防禦值上限+1，可以移動防禦較低的對手
            p->maxdefense += 1;
            return 1;
            
        default:
            return 0;
    }
}

/**
 * 執行輝夜姬的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_kaguya_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // 檢查是否為輝夜姬
    if (p->character != 5) {
        result->error_message = "Player is not Kaguya";
        return false;
    }
    
    // Route based on card ID
    switch (card_id) {
        // ========== 攻擊技能卡片 ==========
        case 108: // 領悟的光芒 - 攻擊技能等級1
            if (target) {
                result->damage_dealt = kaguya_enlightened_light(g, player_id, target_id);
                result->success = true;
                log_engine("Kaguya used Enlightened Light, dealt %d damage", result->damage_dealt);
            } else {
                result->error_message = "No valid target for attack skill";
            }
            break;
            
        case 109: // 領悟的榮耀 - 攻擊技能等級2
            if (target) {
                result->damage_dealt = kaguya_enlightened_glory(g, player_id, target_id);
                result->success = true;
                log_engine("Kaguya used Enlightened Glory, dealt %d damage", result->damage_dealt);
            } else {
                result->error_message = "No valid target for attack skill";
            }
            break;
            
        case 110: // 領悟的化身 - 攻擊技能等級3
            if (target) {
                result->damage_dealt = kaguya_enlightened_avatar(g, player_id, target_id);
                result->success = true;
                log_engine("Kaguya used Enlightened Avatar, dealt %d damage", result->damage_dealt);
            } else {
                result->error_message = "No valid target for attack skill";
            }
            break;
            
        // ========== 防禦技能卡片 ==========
        case 111: // 靈性本能 - 防禦技能等級1
            result->success = kaguya_execute_spiritual_instinct(g, player_id, target_id, result);
            break;
            
        case 112: // 躁動血性 - 防禦技能等級2
            result->success = kaguya_execute_restless_bloodlust(g, player_id, target_id, result);
            break;
            
        case 113: // 注定審判 - 防禦技能等級3
            result->success = kaguya_execute_destined_judgment(g, player_id, target_id, result);
            break;
            
        // ========== 移動技能卡片 ==========
        case 114: // 移動技能等級1
            result->success = kaguya_execute_move_skill_1(g, player_id, result);
            break;
            
        case 115: // 移動技能等級2
            result->success = kaguya_execute_move_skill_2(g, player_id, result);
            break;
            
        case 116: // 移動技能等級3
            result->success = kaguya_execute_move_skill_3(g, player_id, result);
            break;
            
        // ========== 蛻變技能 ==========
        case 117: // 輝夜姬蛻變技能
            result->success = kaguya_execute_metamorphosis(g, player_id, result);
            break;
            
        default:
            // 檢查是否為基本卡片的特殊效果
            if (card_id >= 1 && card_id <= 30) {
                // 基本卡片可能有輝夜姬的特殊互動
                result->success = kaguya_execute_basic_card_effect(g, player_id, card_id, target_id, result);
            } else {
                result->error_message = "Unknown kaguya card ID";
                return false;
            }
            break;
    }
    
    return result->success;
}

// 輝夜姬狀態轉換系統實作

/**
 * 檢查靈性本能條件（防禦比較）
 */
bool kaguya_check_spiritual_instinct_condition(game* g, int player_id, int target_id) {
    if (!g || player_id < 0 || player_id >= 4 || target_id < 0 || target_id >= 4) {
        return false;
    }
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 檢查是否為輝夜姬
    if (p->character != 5) {
        return false;
    }
    
    // 檢查本回合是否已使用
    player_extensions* ext = &g_player_extensions[player_id];
    if (ext->kaguya_effects.spiritual_instinct_used) {
        return false;
    }
    
    // 檢查防禦條件：對手防禦 < 自己防禦
    return target->defense < p->defense;
}

/**
 * 移動對手到自己旁邊（躁動血性用）
 */
bool kaguya_move_opponent_nearby(game* g, int player_id, int target_id, int8_t direction) {
    if (!g || player_id < 0 || player_id >= 4 || target_id < 0 || target_id >= 4) {
        return false;
    }
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    uint8_t player_x = p->locate[0];
    uint8_t player_y = p->locate[1];
    uint8_t new_x, new_y;
    
    // 計算對手新位置（相鄰於玩家）
    if (direction == -1) {
        // 左邊
        new_x = (player_x > 0) ? player_x - 1 : player_x + 1;
        new_y = player_y;
    } else if (direction == 1) {
        // 右邊
        new_x = (player_x < 8) ? player_x + 1 : player_x - 1;
        new_y = player_y;
    } else {
        return false;
    }
    
    // 檢查新位置是否有效
    if (new_x >= 9 || new_y >= 3) {
        return false;
    }
    
    // 檢查是否與玩家位置重疊
    if (new_x == player_x && new_y == player_y) {
        return false;
    }
    
    // 移動對手
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    return true;
}

/**
 * 觸發躁動血性持續效果
 */
void kaguya_trigger_restless_bloodlust_effect(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 5) return;
    
    // 造成3點傷害
    int target_id = 1 - player_id; // 假設1v1模式
    if (target_id >= 0 && target_id < 4) {
        player* target = &g->players[target_id];
        kaguya_apply_damage(target, 3);
        
        // 設置上下文為躁動血性，進入移動對手狀態
        SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_RESTLESS_BLOODLUST);
        g->status = CHOOSE_MOVE_NEARBY;
    }
}

/**
 * 觸發注定審判持續效果
 */
void kaguya_trigger_destined_judgment_effect(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 5) return;
    
    int target_id = 1 - player_id; // 假設1v1模式
    if (target_id >= 0 && target_id < 4) {
        player* target = &g->players[target_id];
        
        // 檢查防禦比較條件
        if (target->defense < p->defense) {
            int damage = p->defense - target->defense;
            // 造成生命失去（不是傷害）
            if (target->life > damage) {
                target->life -= damage;
            } else {
                target->life = 1; // 確保不會死亡
            }
        }
    }
    
    // 清除注定審判效果
    player_extensions* ext = &g_player_extensions[player_id];
    ext->kaguya_effects.destined_judgment_active = 0;
}

/**
 * 檢查注定審判反擊條件
 */
bool kaguya_check_counter_attack_condition(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    if (p->character != 5) return false;
    
    // 檢查手牌中是否有攻擊牌或通用牌
    for (int i = 0; i < p->hand.SIZE; i++) {
        int card_id = p->hand.array[i];
        if (kaguya_is_attack_or_general_card(card_id)) {
            return true;
        }
    }
    
    return false;
}

/**
 * 處理注定審判反擊
 */
int kaguya_process_counter_attack(game* g, int player_id, int card_index) {
    if (!g || player_id < 0 || player_id >= 4 || card_index <= 0) return 0;
    
    player* p = &g->players[player_id];
    if (p->character != 5 || card_index > p->hand.SIZE) return 0;
    
    int card_id = p->hand.array[card_index - 1];
    
    // 檢查是否為攻擊牌或通用牌
    if (!kaguya_is_attack_or_general_card(card_id)) return 0;
    
    // 獲取卡牌等級作為傷害值
    int damage = kaguya_get_card_level(card_id);
    
    // 棄掉卡牌
    eraseVector(&p->hand, card_index - 1);
    pushbackVector(&p->graveyard, card_id);
    
    // 對攻擊者造成反擊傷害
    int attacker_id = 1 - player_id; // 假設1v1模式
    if (attacker_id >= 0 && attacker_id < 4) {
        player* attacker = &g->players[attacker_id];
        kaguya_apply_damage(attacker, damage);
    }
    
    // 抽1張牌
    kaguya_draw_cards(p, 1);
    
    return damage;
}

/**
 * 輝夜姬回合開始檢查
 */
void kaguya_turn_start_check(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 5) return;
    
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 檢查躁動血性持續效果
    if (ext->kaguya_effects.restless_bloodlust_turns > 0) {
        kaguya_trigger_restless_bloodlust_effect(g, player_id);
        ext->kaguya_effects.restless_bloodlust_turns--;
    }
    
    // 檢查注定審判持續效果
    if (ext->kaguya_effects.destined_judgment_active) {
        kaguya_trigger_destined_judgment_effect(g, player_id);
    }
    
    // 檢查頓悟的決心持續效果
    if (ext->kaguya_effects.enlightened_resolve_damage > 0) {
        int target_id = 1 - player_id;
        if (target_id >= 0 && target_id < 4) {
            // 檢查對手是否超出射程4-O
            if (kaguya_is_target_out_of_range(g, player_id, target_id, 4)) {
                player* target = &g->players[target_id];
                kaguya_apply_damage(target, ext->kaguya_effects.enlightened_resolve_damage);
            }
        }
        ext->kaguya_effects.enlightened_resolve_damage = 0;
    }
    
    // 檢查痛徹的淨化持續效果
    if (ext->kaguya_effects.painful_purification_damage > 0) {
        int target_id = 1 - player_id;
        if (target_id >= 0 && target_id < 4) {
            // 檢查對手是否超出射程4-O
            if (kaguya_is_target_out_of_range(g, player_id, target_id, 4)) {
                player* target = &g->players[target_id];
                kaguya_apply_damage(target, ext->kaguya_effects.painful_purification_damage);
            }
        }
        ext->kaguya_effects.painful_purification_damage = 0;
    }
    
    // 重置回合使用標記
    ext->kaguya_effects.spiritual_instinct_used = 0;
    ext->kaguya_effects.defense_as_attack_used = 0;
}

/**
 * 輝夜姬回合結束檢查
 */
void kaguya_turn_end_check(game* g, int player_id) {
    if (!g || player_id < 0 || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    if (p->character != 5) return;
    
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 減少炙熱竹刀持續時間
    if (ext->kaguya_effects.blazing_bamboo_turns > 0) {
        ext->kaguya_effects.blazing_bamboo_turns--;
    }
}

/**
 * 驗證靈性本能使用條件
 */
bool validate_spiritual_instinct_conditions(game* g) {
    if (!g) return false;
    
    int player_id = g->now_turn_player_id;
    int target_id = 1 - player_id; // 假設1v1模式
    
    return kaguya_check_spiritual_instinct_condition(g, player_id, target_id);
}

/**
 * 驗證反擊卡片選擇
 */
bool validate_kaguya_counter_attack_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    int player_id = g->now_turn_player_id;
    player* p = &g->players[player_id];
    
    if (*card_index <= 0 || *card_index > p->hand.SIZE) return false;
    
    int card_id = p->hand.array[*card_index - 1];
    return kaguya_is_attack_or_general_card(card_id);
}

// ========== 輝夜姬核心技能執行函數 ==========

/**
 * 執行靈性本能技能
 */
bool kaguya_execute_spiritual_instinct(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4 || target_id >= 4) {
        if (result) result->error_message = "Invalid parameters for spiritual instinct";
        return false;
    }
    
    // 檢查條件
    if (!kaguya_check_spiritual_instinct_condition(g, player_id, target_id)) {
        result->error_message = "Spiritual instinct conditions not met";
        return false;
    }
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 造成防禦差值的傷害
    int damage = p->defense - target->defense;
    if (damage > 0) {
        kaguya_apply_damage(target, damage);
        result->damage_dealt = damage;
    }
    
    // 標記已使用
    ext->kaguya_effects.spiritual_instinct_used = 1;
    
    log_engine("Kaguya used Spiritual Instinct, dealt %d damage", damage);
    result->success = true;
    return true;
}

/**
 * 執行躁動血性技能
 */
bool kaguya_execute_restless_bloodlust(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for restless bloodlust";
        return false;
    }
    
    player* p = &g->players[player_id];
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 設置2回合的躁動血性效果
    ext->kaguya_effects.restless_bloodlust_turns = 2;
    
    log_engine("Kaguya activated Restless Bloodlust for 2 turns");
    result->success = true;
    return true;
}

/**
 * 執行注定審判技能
 */
bool kaguya_execute_destined_judgment(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for destined judgment";
        return false;
    }
    
    player* p = &g->players[player_id];
    player_extensions* ext = &g_player_extensions[player_id];
    
    // 激活注定審判持續效果
    ext->kaguya_effects.destined_judgment_active = 1;
    
    log_engine("Kaguya activated Destined Judgment");
    result->success = true;
    return true;
}

/**
 * 執行移動技能等級1
 */
bool kaguya_execute_move_skill_1(game* g, uint8_t player_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for move skill 1";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // 移動技能的基本效果：提供移動值
    g->nowMOV += 1;
    
    // 檢查是否需要進入 LOST_LIFE_FOR_REMOVECARD 狀態
    // 這是輝夜姬移動技能的特殊機制
    SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_MOVE_SKILL);
    
    log_engine("Kaguya used move skill level 1, gained +1 MOV");
    result->success = true;
    return true;
}

/**
 * 執行移動技能等級2
 */
bool kaguya_execute_move_skill_2(game* g, uint8_t player_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for move skill 2";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // 移動技能等級2：提供更多移動值
    g->nowMOV += 2;
    
    SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_MOVE_SKILL);
    
    log_engine("Kaguya used move skill level 2, gained +2 MOV");
    result->success = true;
    return true;
}

/**
 * 執行移動技能等級3
 */
bool kaguya_execute_move_skill_3(game* g, uint8_t player_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for move skill 3";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // 移動技能等級3：提供最多移動值
    g->nowMOV += 3;
    
    SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_MOVE_SKILL);
    
    log_engine("Kaguya used move skill level 3, gained +3 MOV");
    result->success = true;
    return true;
}

/**
 * 執行蛻變技能
 */
bool kaguya_execute_metamorphosis(game* g, uint8_t player_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for metamorphosis";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // 輝夜姬的蛻變效果：防禦轉攻擊機制
    p->kaguya.useDefenseAsATK = 1;
    
    // 額外效果：提升防禦值
    p->defense += 2;
    
    log_engine("Kaguya used metamorphosis: defense as attack activated, +2 defense");
    result->success = true;
    return true;
}

/**
 * 執行基本卡片的輝夜姬特殊效果
 */
bool kaguya_execute_basic_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters for basic card effect";
        return false;
    }
    
    player* p = &g->players[player_id];
    
    // 檢查是否有防禦轉攻擊機制啟用
    if (p->kaguya.useDefenseAsATK && kaguya_is_attack_card(card_id)) {
        // 將防禦值加到攻擊力
        g->nowATK += p->defense;
        
        // 重置防禦轉攻擊狀態（一次性效果）
        p->kaguya.useDefenseAsATK = 0;
        
        log_engine("Kaguya used defense as attack: +%d ATK from defense", p->defense);
    }
    
    result->success = true;
    return true;
}
