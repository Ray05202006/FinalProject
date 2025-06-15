#ifndef SNOWWHITE_FUNCTIONS_H
#define SNOWWHITE_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// ========== Universal Card Effect Integration ==========

/**
 * 執行白雪公主的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_snow_white_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

// ========== Snow White Card Effect Functions ==========
bool snowWhite_execute_crystal_fragments(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_crystal_whirlpool(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_crystal_storm(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_tainted_grace(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_tainted_feast(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_tainted_revelry(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_shattered_fantasy(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_shattered_reality(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_shattered_destiny(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_seven_serpents_fury(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_magic_mirror_rain(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_brewing_disaster(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool snowWhite_execute_crystal_coffin(game* g, uint8_t player_id, card_effect_result* result);
bool snowWhite_execute_fallen_calamity(game* g, uint8_t player_id, card_effect_result* result);
bool snowWhite_execute_toxic_erosion(game* g, uint8_t player_id, card_effect_result* result);
bool snowWhite_execute_pure_poison(game* g, uint8_t player_id, card_effect_result* result);

// ========== Helper Functions ==========
void snowWhite_init_poison_system(player* p);
bool snowWhite_validate_target_in_range(game* g, uint8_t player_id, uint8_t target_id, int range);
int snowWhite_calculate_o_value(game* g, uint8_t player_id);
void snowWhite_place_adjacent_to_target(game* g, uint8_t player_id, uint8_t target_id);
int snowWhite_discard_cards_from_deck(game* g, uint8_t target_id, int count);
int snowWhite_place_poison_in_discard(game* g, uint8_t player_id, uint8_t target_id, int max_count);
int snowWhite_count_poison_in_discard(game* g, uint8_t player_id);
void snowWhite_discard_all_hand_and_draw(game* g, uint8_t player_id, int draw_count);
int snowWhite_shuffle_graveyard_to_deck(game* g, uint8_t target_id, int max_count);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int snowWhite_apply_damage(player* target, int damage);

/**
 * 抽牌
 * @param target 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int snowWhite_draw_cards(player* target, int count);

#endif // SNOWWHITE_FUNCTIONS_H