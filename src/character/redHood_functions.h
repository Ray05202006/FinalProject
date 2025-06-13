#ifndef REDHOOD_FUNCTIONS_H
#define REDHOOD_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// ========== Universal Card Effect Integration ==========

/**
 * 執行小紅帽的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_red_hood_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

// ========== Red Hood Card Effect Functions ==========
bool redHood_execute_fast_shoot(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_precise_shoot(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_lethal_snipe(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_energy_shield(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_electric_shield(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_ultimate_shield(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_ballistic_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_fire_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_rage_jet(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_wolf_devour(game* g, uint8_t player_id, card_effect_result* result);
bool redHood_execute_system_invasion(game* g, uint8_t player_id, card_effect_result* result);
bool redHood_execute_vengeance_rain(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);
bool redHood_execute_overload_burn(game* g, uint8_t player_id, card_effect_result* result);
bool redHood_execute_hood_system(game* g, uint8_t player_id, card_effect_result* result);
bool redHood_execute_mutation_sensing(game* g, uint8_t player_id, card_effect_result* result);
bool redHood_execute_onboard_cache(game* g, uint8_t player_id, card_effect_result* result);

// ========== Helper Functions ==========
bool redHood_validate_target_in_range(game* g, uint8_t player_id, uint8_t target_id, int range);
int redHood_calculate_o_value(game* g, uint8_t player_id);
void redHood_apply_knockback(game* g, uint8_t attacker_id, uint8_t target_id, int distance);
void redHood_set_shield_persistent_effect(game* g, uint8_t player_id, int range, int damage);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int redHood_apply_damage(player* target, int damage);

#endif // REDHOOD_FUNCTIONS_H