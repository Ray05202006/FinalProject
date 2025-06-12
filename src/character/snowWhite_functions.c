#include "snowWhite_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../core/game_engine.h"

// ========== Universal Card Effect Implementation ==========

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
    
    // Place self adjacent to opponent
    snowWhite_place_adjacent_to_target(g, player_id, target_id);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Shattered Fantasy: P%d → P%d, Damage: %d, Moved adjacent", 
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
    
    // Place self adjacent to opponent
    snowWhite_place_adjacent_to_target(g, player_id, target_id);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Shattered Reality: P%d → P%d, Damage: %d, Moved adjacent", 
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
    
    // Place self adjacent to opponent
    snowWhite_place_adjacent_to_target(g, player_id, target_id);
    
    result->success = true;
    log_engine("[SNOW_WHITE] Shattered Destiny: P%d → P%d, Damage: %d, Moved adjacent", 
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
    // The O value calculation depends on game context
    // For defense skills, use current defense value; for others, use attack
    if (!g || player_id >= 4) return 0;
    
    // This could be context-dependent based on the skill type
    return g->nowDEF > 0 ? g->nowDEF : g->nowATK;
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