#include "snowWhite_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"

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
    int damage = 1 + g->nowATK;
    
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
    int damage = 2 + g->nowATK;
    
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
    int damage = 3 + g->nowATK;
    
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
    if (poison_count > g->nowDEF) poison_count = g->nowDEF;
    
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
    if (poison_count > g->nowDEF) poison_count = g->nowDEF;
    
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
    if (poison_count > g->nowDEF) poison_count = g->nowDEF;
    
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