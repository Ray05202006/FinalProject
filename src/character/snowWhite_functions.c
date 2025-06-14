#include "snowWhite_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// ========== Universal Card Effect Implementation ==========

// 白雪公主專屬函數實作
// 使用 API/architecture.h 中定義的 snowWhite.remindPosion 向量

/**
 * 初始化白雪公主的中毒牌系統
 * @param p 玩家指標
 */
void snowWhite_init_poison_system(player* p) {
    // 初始化中毒牌提醒向量：等級1 2 3中毒各6張
    // 使用 remindPosion 向量來記錄可用的中毒牌
    clearVector(&p->snowWhite.remindPosion);
    
    // 添加18張中毒牌的記錄：LV1中毒牌6張(ID 131)，LV2中毒牌6張(ID 132)，LV3中毒牌6張(ID 133)
    for (int i = 0; i < 6; i++) {
        pushbackVector(&p->snowWhite.remindPosion, 131); // LV1中毒牌
    }
    for (int i = 0; i < 6; i++) {
        pushbackVector(&p->snowWhite.remindPosion, 132); // LV2中毒牌
    }
    for (int i = 0; i < 6; i++) {
        pushbackVector(&p->snowWhite.remindPosion, 133); // LV3中毒牌
    }
}

/**
 * 從中毒牌系統取得中毒牌
 * @param p 玩家指標
 * @return 中毒牌ID，如果沒有則返回-1
 */
int snowWhite_get_poison_card_from_system(player* p) {
    if (p->snowWhite.remindPosion.SIZE > 0) {
        // 從中毒牌系統取得第一張可用的中毒牌
        return popup_vector(&p->snowWhite.remindPosion);
    }
    return -1; // 沒有中毒牌了
}

/**
 * 將中毒牌放入對手棄牌堆
 * @param p 白雪公主玩家指標
 * @param target 目標玩家指標
 * @param count 要放入的中毒牌數量
 * @return 實際放入的中毒牌數量
 */
int snowWhite_place_poison_to_graveyard(player* p, player* target, int count) {
    int actual_placed = 0;
    
    for (int i = 0; i < count; i++) {
        int poison_card = snowWhite_get_poison_card_from_system(p);
        if (poison_card != -1) {
            pushbackVector(&target->graveyard, poison_card);
            actual_placed++;
        }
    }
    
    return actual_placed;
}

/**
 * 將中毒牌洗入對手牌庫
 * @param p 白雪公主玩家指標
 * @param target 目標玩家指標
 * @param count 要洗入的中毒牌數量
 * @return 實際洗入的中毒牌數量
 */
int snowWhite_shuffle_poison_to_deck(player* p, player* target, int count) {
    int actual_shuffled = 0;
    
    for (int i = 0; i < count; i++) {
        int poison_card = snowWhite_get_poison_card_from_system(p);
        if (poison_card != -1) {
            // 簡化實作：直接放入牌庫（實際應該要洗牌）
            pushbackVector(&target->deck, poison_card);
            actual_shuffled++;
        }
    }
    
    return actual_shuffled;
}

/**
 * 計算對手棄牌堆中的中毒牌數量
 * @param target 目標玩家指標
 * @return 中毒牌數量
 */
int snowWhite_count_poison_in_graveyard(player* target) {
    int poison_count = 0;
    
    for (int i = 0; i < target->graveyard.SIZE; i++) {
        int card_id = target->graveyard.array[i];
        // 檢查是否為中毒牌 (ID 131-133)
        if (card_id >= 131 && card_id <= 133) {
            poison_count++;
        }
    }
    
    return poison_count;
}

/**
 * 處理水晶碎片攻擊技能 (等級一)
 * 射程1 傷害1+O，將對手牌庫頂1張牌棄入棄牌堆
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_crystal_fragment(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害1+O
    int damage = 1 + calculate_o_value(g->nowUsingCardID);
    
    // 將對手牌庫頂1張牌棄入棄牌堆
    if (target->deck.SIZE > 0) {
        int discarded_card = popup_vector(&target->deck);
        pushbackVector(&target->graveyard, discarded_card);
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理水晶漩渦攻擊技能 (等級二)
 * 射程1 傷害2+O，將對手牌庫頂2張牌棄入棄牌堆
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_crystal_vortex(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害2+O
    int damage = 2 + calculate_o_value(g->nowUsingCardID);
    
    // 將對手牌庫頂2張牌棄入棄牌堆
    for (int i = 0; i < 2 && target->deck.SIZE > 0; i++) {
        int discarded_card = popup_vector(&target->deck);
        pushbackVector(&target->graveyard, discarded_card);
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理水晶風暴攻擊技能 (等級三)
 * 射程1 傷害3+O，將對手牌庫頂3張牌棄入棄牌堆
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_crystal_storm(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3+O
    int damage = 3 + calculate_o_value(g->nowUsingCardID);
    
    // 將對手牌庫頂3張牌棄入棄牌堆
    for (int i = 0; i < 3 && target->deck.SIZE > 0; i++) {
        int discarded_card = popup_vector(&target->deck);
        pushbackVector(&target->graveyard, discarded_card);
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理玷污的恩惠防禦技能 (等級一)
 * 射程1 傷害1，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param poison_count 要放入的中毒牌數量
 * @return 造成的傷害值
 */
int snowWhite_tainted_grace(game* g, int player_id, int target_id, int poison_count) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1
    int damage = 1;
    
    // 限制至多O張中毒牌
    int o_value = calculate_o_value(g->nowUsingCardID);
    if (poison_count > o_value) poison_count = o_value;
    
    // 將中毒牌放入對手棄牌堆
    snowWhite_place_poison_to_graveyard(p, target, poison_count);
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理玷污的盛筵防禦技能 (等級二)
 * 射程1 傷害2，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param poison_count 要放入的中毒牌數量
 * @return 造成的傷害值
 */
int snowWhite_tainted_feast(game* g, int player_id, int target_id, int poison_count) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2
    int damage = 2;
    
    // 限制至多O張中毒牌
    int o_value = calculate_o_value(g->nowUsingCardID);
    if (poison_count > o_value) poison_count = o_value;
    
    // 將中毒牌放入對手棄牌堆
    snowWhite_place_poison_to_graveyard(p, target, poison_count);
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理玷污的狂歡防禦技能 (等級三)
 * 射程1 傷害3，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param poison_count 要放入的中毒牌數量
 * @return 造成的傷害值
 */
int snowWhite_tainted_carnival(game* g, int player_id, int target_id, int poison_count) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 限制至多O張中毒牌
    int o_value = calculate_o_value(g->nowUsingCardID);
    if (poison_count > o_value) poison_count = o_value;
    
    // 將中毒牌放入對手棄牌堆
    snowWhite_place_poison_to_graveyard(p, target, poison_count);
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理破碎的幻想移動技能 (等級一)
 * 射程O 傷害1，將你放置到與對手相鄰的格子
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_broken_fantasy(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害1
    int damage = 1;
    
    // 將自己放置到與對手相鄰的格子
    int target_x = target->locate[0];
    int new_x = (target_x > 1) ? target_x - 1 : target_x + 1;
    
    // 確保新位置在有效範圍內且不與對手重疊
    if (new_x >= 1 && new_x <= 9 && new_x != target_x) {
        p->locate[0] = new_x;
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理破碎的現實移動技能 (等級二)
 * 射程1+O 傷害2，將你放置到與對手相鄰的格子
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_broken_reality(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害2
    int damage = 2;
    
    // 將自己放置到與對手相鄰的格子
    int target_x = target->locate[0];
    int new_x = (target_x > 1) ? target_x - 1 : target_x + 1;
    
    if (new_x >= 1 && new_x <= 9 && new_x != target_x) {
        p->locate[0] = new_x;
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理破碎的命運移動技能 (等級三)
 * 射程2+O 傷害3，將你放置到與對手相鄰的格子
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_broken_fate(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 將自己放置到與對手相鄰的格子
    int target_x = target->locate[0];
    int new_x = (target_x > 1) ? target_x - 1 : target_x + 1;
    
    if (new_x >= 1 && new_x <= 9 && new_x != target_x) {
        p->locate[0] = new_x;
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理七蛇之怒必殺技能
 * 射程1 對手失去X點生命，X等於他棄牌堆中中毒牌的數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的生命流失
 */
int snowWhite_seven_snakes_fury(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 計算對手棄牌堆中的中毒牌數量
    int poison_count = snowWhite_count_poison_in_graveyard(target);
    
    // 對手失去等量生命（失去生命不經過防禦）
    target->life -= poison_count;
    if (target->life < 0) target->life = 0;
    
    return poison_count;
}

/**
 * 處理魔鏡之雨必殺技能
 * 射程1 傷害3，對手必須棄掉他的全部手牌之後抽取4張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int snowWhite_magic_mirror_rain(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 對手棄掉全部手牌
    while (target->hand.SIZE > 0) {
        int card = popup_vector(&target->hand);
        pushbackVector(&target->graveyard, card);
    }
    
    // 之後抽取4張牌
    snowWhite_draw_cards(target, 4);
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理醞釀之災必殺技能
 * 射程3 傷害3，你可以選擇將對手棄牌堆中至多3張牌洗入他的牌庫
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_shuffle 要洗入牌庫的牌數
 * @return 造成的傷害值
 */
int snowWhite_brewing_disaster(game* g, int player_id, int target_id, int cards_to_shuffle) {
    player* target = &g->players[target_id];
    
    // 基礎傷害3
    int damage = 3;
    
    // 限制最多3張牌
    if (cards_to_shuffle > 3) cards_to_shuffle = 3;
    
    // 將指定數量的牌從棄牌堆洗入牌庫
    for (int i = 0; i < cards_to_shuffle && target->graveyard.SIZE > 0; i++) {
        int card = popup_vector(&target->graveyard);
        pushbackVector(&target->deck, card);
    }
    
    // 造成傷害
    snowWhite_apply_damage(target, damage);
    
    return damage;
}

// 蛻變效果處理

/**
 * 處理水晶之棺蛻變效果
 * 當你透過一個攻擊行動或是一個攻擊技能對對手造成至少兩點傷害時，
 * 將中毒牌庫頂部1張牌放入他的棄牌堆
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param damage_dealt 造成的傷害
 * @return 放入的中毒牌數量
 */
int snowWhite_crystal_coffin_metamorphosis(game* g, int player_id, int target_id, int damage_dealt) {
    if (damage_dealt >= 2) {
        player* p = &g->players[player_id];
        player* target = &g->players[target_id];
        return snowWhite_place_poison_to_graveyard(p, target, 1);
    }
    return 0;
}

/**
 * 處理至純之毒蛻變效果
 * 當一張中毒牌進入對手的棄牌堆時他額外失去1點生命，此蛻變牌可以累積
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param pure_poison_count 至純之毒蛻變牌的數量
 * @return 對手失去的生命值
 */
int snowWhite_pure_poison_metamorphosis(game* g, int player_id, int target_id, int pure_poison_count) {
    player* target = &g->players[target_id];
    
    // 每張至純之毒蛻變牌讓對手額外失去1點生命
    int life_loss = pure_poison_count;
    target->life -= life_loss;
    if (target->life < 0) target->life = 0;
    
    return life_loss;
}

/**
 * 處理墮落之劫蛻變效果
 * 當你要透過一個防禦技能將中毒牌放入對手的棄牌堆時，
 * 可以選擇將其中1張中毒牌洗入他的牌庫來代替放入棄牌堆
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param use_effect 是否使用此效果
 * @return 洗入牌庫的中毒牌數量
 */
int snowWhite_fallen_calamity_metamorphosis(game* g, int player_id, int target_id, int use_effect) {
    if (use_effect) {
        player* p = &g->players[player_id];
        player* target = &g->players[target_id];
        return snowWhite_shuffle_poison_to_deck(p, target, 1);
    }
    return 0;
}

/**
 * 處理劇毒之蝕蛻變效果
 * 當你透過一個移動行動（並非移動技能）穿過對手時，
 * 或是對手透過一個移動行動穿過你時，可以將中毒牌庫頂部一張牌放入他的棄牌堆
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 放入的中毒牌數量
 */
int snowWhite_toxic_erosion_metamorphosis(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    return snowWhite_place_poison_to_graveyard(p, target, 1);
}

/**
 * 處理白雪公主的特殊規則（2v2時）
 * 當一個對手被擊敗，他的所有中毒牌將移出遊戲
 * @param target 被擊敗的玩家指標
 * @return 移出的中毒牌數量
 */
int snowWhite_remove_poison_on_defeat(player* target) {
    int removed_count = 0;
    
    // 從手牌中移除中毒牌
    for (int i = target->hand.SIZE - 1; i >= 0; i--) {
        int card_id = target->hand.array[i];
        if (card_id >= 131 && card_id <= 133) {
            eraseVector(&target->hand, i);
            removed_count++;
        }
    }
    
    // 從牌庫中移除中毒牌
    for (int i = target->deck.SIZE - 1; i >= 0; i--) {
        int card_id = target->deck.array[i];
        if (card_id >= 131 && card_id <= 133) {
            eraseVector(&target->deck, i);
            removed_count++;
        }
    }
    
    // 從棄牌堆中移除中毒牌
    for (int i = target->graveyard.SIZE - 1; i >= 0; i--) {
        int card_id = target->graveyard.array[i];
        if (card_id >= 131 && card_id <= 133) {
            eraseVector(&target->graveyard, i);
            removed_count++;
        }
    }
    
    return removed_count;
}

// 輔助函數實作

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int snowWhite_draw_cards(player* p, int count) {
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
int snowWhite_apply_damage(player* target, int damage) {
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
 * 檢查白雪公主是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int snowWhite_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 中毒牌相關
            // 檢查中毒牌系統是否還有牌
            return (p->snowWhite.remindPosion.SIZE > 0);
            
        default:
            return 0;
    }
}

/**
 * 處理白雪公主的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void snowWhite_end_turn_effect(game* g, int player_id) {
    // 白雪公主沒有特殊的回合結束效果
}

/**
 * 處理白雪公主的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int snowWhite_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 水晶之棺：攻擊造成2+傷害時放入中毒牌
            return 1; // 被動效果，在攻擊時觸發
            
        case 1: // 至純之毒：中毒牌進入棄牌堆時額外失去生命
            return 1; // 被動效果，可累積
            
        case 2: // 墮落之劫：防禦技能時可將中毒牌洗入對手牌庫
            return 1; // 被動效果，在使用防禦技能時觸發
            
        case 3: // 劇毒之蝕：移動穿過時放入中毒牌
            return 1; // 被動效果，在移動時觸發
            
        default:
            return 0;
    }
}

/**
 * 執行白雪公主的卡牌效果（統一介面）
 * 根據cardData.json實現所有白雪公主的卡牌效果
 */
bool execute_snow_white_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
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
    
    // Route based on card ID
    switch (card_id) {
        // ========== Attack Skills ==========
        case 23: // 水晶碎片 (Crystal Fragments)
            return snowWhite_execute_crystal_fragments(g, player_id, target_id, result);
            
        case 24: // 水晶漩渦 (Crystal Whirlpool)
            return snowWhite_execute_crystal_whirlpool(g, player_id, target_id, result);
            
        case 25: // 水晶風暴 (Crystal Storm)
            return snowWhite_execute_crystal_storm(g, player_id, target_id, result);
            
        // ========== Defense Skills ==========
        case 26: // 玷污的恩惠 (Tainted Grace)
            return snowWhite_execute_tainted_grace(g, player_id, target_id, result);
            
        case 27: // 玷污的盛筵 (Tainted Feast)
            return snowWhite_execute_tainted_feast(g, player_id, target_id, result);
            
        case 28: // 玷污的狂歡 (Tainted Revelry)
            return snowWhite_execute_tainted_revelry(g, player_id, target_id, result);
            
        // ========== Move Skills ==========
        case 29: // 破碎的幻想 (Shattered Fantasy)
            return snowWhite_execute_shattered_fantasy(g, player_id, target_id, result);
            
        case 30: // 破碎的現實 (Shattered Reality)
            return snowWhite_execute_shattered_reality(g, player_id, target_id, result);
            
        case 31: // 破碎的命運 (Shattered Destiny)
            return snowWhite_execute_shattered_destiny(g, player_id, target_id, result);
            
        // ========== Special Skills ==========
        case 32: // 七蛇之怒 (Seven Serpents Fury)
            return snowWhite_execute_seven_serpents_fury(g, player_id, target_id, result);
            
        case 33: // 魔鏡之雨 (Magic Mirror Rain)
            return snowWhite_execute_magic_mirror_rain(g, player_id, target_id, result);
            
        case 34: // 醞釀之災 (Brewing Disaster)
            return snowWhite_execute_brewing_disaster(g, player_id, target_id, result);
            
        // ========== Transformation Cards ==========
        case 139: // 水晶之棺 (Crystal Coffin)
            return snowWhite_execute_crystal_coffin(g, player_id, result);
            
        case 140: // 墮落之劫 (Fallen Calamity)
            return snowWhite_execute_fallen_calamity(g, player_id, result);
            
        case 141: // 劇毒之蝕 (Toxic Erosion)
            return snowWhite_execute_toxic_erosion(g, player_id, result);
            
        case 142: // 至純之毒 (Pure Poison)
            return snowWhite_execute_pure_poison(g, player_id, result);
            
        default:
            result->error_message = "Unknown Snow White card";
            return false;
    }
}

// ========== Attack Skills Implementation ==========

bool snowWhite_execute_crystal_fragments(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害1+O，將對手牌庫頂部1張牌棄入棄牌堆
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 1;
    int o_value = snowWhite_calculate_o_value(g, player_id);
    int total_damage = base_damage + o_value;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], total_damage);
    
    // Discard 1 card from opponent's deck top
    int discarded = snowWhite_discard_cards_from_deck(g, target_id, 1);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Crystal Fragments: P%d → P%d, Damage: %d, Discarded: %d", 
               player_id, target_id, result->damage_dealt, discarded);
    return true;
}

bool snowWhite_execute_crystal_whirlpool(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害2+O，將對手牌庫頂部2張牌棄入棄牌堆
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 2;
    int o_value = snowWhite_calculate_o_value(g, player_id);
    int total_damage = base_damage + o_value;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], total_damage);
    
    // Discard 2 cards from opponent's deck top
    int discarded = snowWhite_discard_cards_from_deck(g, target_id, 2);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Crystal Whirlpool: P%d → P%d, Damage: %d, Discarded: %d", 
               player_id, target_id, result->damage_dealt, discarded);
    return true;
}

bool snowWhite_execute_crystal_storm(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害3+O，將對手牌庫頂部3張牌棄入棄牌堆
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = 3;
    int o_value = snowWhite_calculate_o_value(g, player_id);
    int total_damage = base_damage + o_value;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], total_damage);
    
    // Discard 3 cards from opponent's deck top
    int discarded = snowWhite_discard_cards_from_deck(g, target_id, 3);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Crystal Storm: P%d → P%d, Damage: %d, Discarded: %d", 
               player_id, target_id, result->damage_dealt, discarded);
    return true;
}

// ========== Defense Skills Implementation ==========

bool snowWhite_execute_tainted_grace(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害1，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 1;
    int o_value = snowWhite_calculate_o_value(g, player_id);
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Place up to O poison cards in opponent's discard pile
    int poison_placed = snowWhite_place_poison_in_discard(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Tainted Grace: P%d → P%d, Damage: %d, Poison placed: %d", 
               player_id, target_id, result->damage_dealt, poison_placed);
    return true;
}

bool snowWhite_execute_tainted_feast(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害2，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 2;
    int o_value = snowWhite_calculate_o_value(g, player_id);
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Place up to O poison cards in opponent's discard pile
    int poison_placed = snowWhite_place_poison_in_discard(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Tainted Feast: P%d → P%d, Damage: %d, Poison placed: %d", 
               player_id, target_id, result->damage_dealt, poison_placed);
    return true;
}

bool snowWhite_execute_tainted_revelry(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害3，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 3;
    int o_value = snowWhite_calculate_o_value(g, player_id);
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Place up to O poison cards in opponent's discard pile
    int poison_placed = snowWhite_place_poison_in_discard(g, player_id, target_id, o_value);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Tainted Revelry: P%d → P%d, Damage: %d, Poison placed: %d", 
               player_id, target_id, result->damage_dealt, poison_placed);
    return true;
}

// ========== Move Skills Implementation ==========

bool snowWhite_execute_shattered_fantasy(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程O 傷害1，將你放置到與對手相鄰的格子
    int o_value = snowWhite_calculate_o_value(g, player_id);
    
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, o_value)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 1;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Move skill requires state transition to CHOOSE_MOVE_NEARBY
    // Set state will be handled by the state machine transition logic
    result->requires_state_transition = true;
    
    result->success = true;
    log_engine("[SNOW_WHITE] Shattered Fantasy: P%d → P%d, Damage: %d, will move adjacent", 
               player_id, target_id, result->damage_dealt);
    return true;
}

bool snowWhite_execute_shattered_reality(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1+O 傷害2，將你放置到與對手相鄰的格子
    int o_value = snowWhite_calculate_o_value(g, player_id);
    int range = 1 + o_value;
    
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 2;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Move skill requires state transition to CHOOSE_MOVE_NEARBY
    // Set state will be handled by the state machine transition logic
    result->requires_state_transition = true;
    
    result->success = true;
    log_engine("[SNOW_WHITE] Shattered Reality: P%d → P%d, Damage: %d, will move adjacent", 
               player_id, target_id, result->damage_dealt);
    return true;
}

bool snowWhite_execute_shattered_destiny(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程2+O 傷害3，將你放置到與對手相鄰的格子
    int o_value = snowWhite_calculate_o_value(g, player_id);
    int range = 2 + o_value;
    
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, range)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 3;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Move skill requires state transition to CHOOSE_MOVE_NEARBY
    // Set state will be handled by the state machine transition logic
    result->requires_state_transition = true;
    
    result->success = true;
    log_engine("[SNOW_WHITE] Shattered Destiny: P%d → P%d, Damage: %d, will move adjacent", 
               player_id, target_id, result->damage_dealt);
    return true;
}

// ========== Special Skills Implementation ==========

bool snowWhite_execute_seven_serpents_fury(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 對手失去X點生命，X等於他棄牌堆中中毒牌的數量
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    player* target = &g->players[target_id];
    int poison_count = snowWhite_count_poison_in_discard(g, target_id);
    
    // Opponent loses life equal to poison cards in discard (bypasses defense)
    target->life = (target->life >= poison_count) ? (target->life - poison_count) : 0;
    
    result->damage_dealt = poison_count; // Track life loss as damage
    result->success = true;
    log_engine("[SNOW_WHITE] Seven Serpents Fury: P%d → P%d, Life lost: %d", 
               player_id, target_id, poison_count);
    return true;
}

bool snowWhite_execute_magic_mirror_rain(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程1 傷害3，對手必須棄掉他的全部手牌之後抽取4張牌
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 1)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 3;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Opponent discards all hand cards then draws 4
    snowWhite_discard_all_hand_and_draw(g, target_id, 4);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Magic Mirror Rain: P%d → P%d, Damage: %d, Hand reset", 
               player_id, target_id, result->damage_dealt);
    return true;
}

bool snowWhite_execute_brewing_disaster(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 射程3 傷害3，你可以選擇將對手棄牌堆中至多3張牌洗入他的牌庫
    if (!snowWhite_validate_target_in_range(g, player_id, target_id, 3)) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int damage = 3;
    
    // Deal damage
    result->damage_dealt = snowWhite_apply_damage(&g->players[target_id], damage);
    
    // Shuffle up to 3 cards from opponent's graveyard to deck
    int shuffled = snowWhite_shuffle_graveyard_to_deck(g, target_id, 3);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Brewing Disaster: P%d → P%d, Damage: %d, Shuffled: %d", 
               player_id, target_id, result->damage_dealt, shuffled);
    return true;
}

// ========== Transformation Cards Implementation ==========

bool snowWhite_execute_crystal_coffin(game* g, uint8_t player_id, card_effect_result* result) {
    // 當你透過一個攻擊行動或是一個攻擊技能對對手造成至少兩點傷害時，將中毒牌庫頂部1張牌放入他的棄牌堆
    // This is a passive transformation that triggers on attack damage >= 2
    
    log_engine("[SNOW_WHITE] Crystal Coffin transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

bool snowWhite_execute_fallen_calamity(game* g, uint8_t player_id, card_effect_result* result) {
    // 當你要透過一個防禦技能將中毒牌放入對手的棄牌堆時，可以選擇將其中1張中毒牌洗入他的牌庫來代替放入棄牌堆
    // This is a passive transformation that modifies defense skills
    
    log_engine("[SNOW_WHITE] Fallen Calamity transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

bool snowWhite_execute_toxic_erosion(game* g, uint8_t player_id, card_effect_result* result) {
    // 當你透過一個移動行動（並非移動技能）穿過對手時，或是對手透過一個移動行動穿過你時，可以將中毒牌庫頂部一張牌放入他的棄牌堆
    // This is a passive transformation that triggers on movement
    
    log_engine("[SNOW_WHITE] Toxic Erosion transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

bool snowWhite_execute_pure_poison(game* g, uint8_t player_id, card_effect_result* result) {
    // 當一張中毒牌進入對手的棄牌堆時他額外失去1點生命，此蛻變牌可以累積
    // This is a passive transformation that triggers when poison enters discard
    
    log_engine("[SNOW_WHITE] Pure Poison transformation activated for P%d", player_id);
    result->success = true;
    return true;
}

// ========== Helper Functions ==========

bool snowWhite_validate_target_in_range(game* g, uint8_t player_id, uint8_t target_id, int range) {
    if (!g || player_id >= 4 || target_id >= 4) return false;
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int distance = calculate_distance(p->locate[0], p->locate[1], target->locate[0], target->locate[1]);
    return distance <= range;
}

int snowWhite_calculate_o_value(game* g, uint8_t player_id) {
    // The O value represents the level of the basic card being used
    if (!g || player_id >= 4) return 0;
    
    // Use the unified O value calculation function
    return calculate_o_value(g->nowUsingCardID); // Use player 0 as default since this is a helper
}

void snowWhite_place_adjacent_to_target(game* g, uint8_t player_id, uint8_t target_id) {
    if (!g || player_id >= 4 || target_id >= 4) return;
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    int target_x = target->locate[0];
    int new_x = (target_x > 1) ? target_x - 1 : target_x + 1;
    
    // Ensure new position is valid and doesn't overlap with target
    if (new_x >= 1 && new_x <= 9 && new_x != target_x) {
        p->locate[0] = new_x;
        log_engine("[SNOW_WHITE] P%d moved adjacent to P%d at position %d", player_id, target_id, new_x);
    }
}

int snowWhite_discard_cards_from_deck(game* g, uint8_t target_id, int count) {
    if (!g || target_id >= 4 || count <= 0) return 0;
    
    player* target = &g->players[target_id];
    int discarded = 0;
    
    for (int i = 0; i < count && target->deck.SIZE > 0; i++) {
        int32_t card = popup_vector(&target->deck);
        pushbackVector(&target->graveyard, card);
        discarded++;
    }
    
    return discarded;
}

int snowWhite_place_poison_in_discard(game* g, uint8_t player_id, uint8_t target_id, int max_count) {
    if (!g || player_id >= 4 || target_id >= 4 || max_count <= 0) return 0;
    
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    return snowWhite_place_poison_to_graveyard(p, target, max_count);
}

int snowWhite_count_poison_in_discard(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    return snowWhite_count_poison_in_graveyard(p);
}

void snowWhite_discard_all_hand_and_draw(game* g, uint8_t player_id, int draw_count) {
    if (!g || player_id >= 4) return;
    
    player* p = &g->players[player_id];
    
    // Discard all hand cards
    while (p->hand.SIZE > 0) {
        int32_t card = popup_vector(&p->hand);
        pushbackVector(&p->graveyard, card);
    }
    
    // Draw specified number of cards
    snowWhite_draw_cards(p, draw_count);
}

int snowWhite_shuffle_graveyard_to_deck(game* g, uint8_t target_id, int max_count) {
    if (!g || target_id >= 4 || max_count <= 0) return 0;
    
    player* target = &g->players[target_id];
    int shuffled = 0;
    
    for (int i = 0; i < max_count && target->graveyard.SIZE > 0; i++) {
        int32_t card = popup_vector(&target->graveyard);
        pushbackVector(&target->deck, card);
        shuffled++;
    }
    
    return shuffled;
}