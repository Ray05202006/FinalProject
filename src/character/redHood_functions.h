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

// ========== Cache Mapping Structure ==========
typedef struct {
    int metamorphosis_index;  // 在metamorphosis vector中的索引
    int save_slot;           // 對應的saveCard槽位 (0-2)
    bool is_active;          // 是否為板載緩存
} cache_mapping;

// ========== Cache Management Functions ==========
int redHood_find_cache_slot_for_metamorphosis(uint8_t player_id, int metamorphosis_index);
int redHood_allocate_new_cache_slot(uint8_t player_id, int metamorphosis_index);
void redHood_clear_cache_slot(uint8_t player_id, int metamorphosis_index);
void redHood_init_cache_mapping(uint8_t player_id);
int redHood_get_pending_cache_slot(uint8_t player_id);
void redHood_set_pending_cache_slot(uint8_t player_id, int slot);
bool redHood_store_card_to_cache(game* g, uint8_t player_id, int32_t card_index);

// ========== System Invasion Functions ==========
typedef struct {
    int32_t card_id;          // 最後使用的卡片ID
    uint8_t target_id;        // 目標玩家ID  
    int damage;               // 造成的傷害
    int shield_gained;        // 獲得的盾值
    int energy_cost;          // 能量消耗
    bool has_knockback;       // 是否有擊退
    int knockback_distance;   // 擊退距離
    bool is_valid;            // 是否有效
} last_action_record;

void redHood_init_action_tracking(uint8_t player_id);
void redHood_record_action(uint8_t player_id, int32_t card_id, uint8_t target_id, 
                          int damage, int shield_gained, int energy_cost, 
                          bool has_knockback, int knockback_distance);
bool redHood_copy_last_action(game* g, uint8_t player_id, card_effect_result* result);
int get_card_range_from_id(int32_t card_id);
bool is_basic_card(int32_t card_id);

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