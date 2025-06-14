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

// ========== Passive Effect Management System ==========

// 蛻變牌類型
typedef enum {
    METAMORPHOSIS_OVERLOAD_BURN = 135,    // 過載燃燒
    METAMORPHOSIS_HOOD_SYSTEM = 136,      // 兜帽系統
    METAMORPHOSIS_MUTATION_SENSING = 137, // 變異感應
    METAMORPHOSIS_ONBOARD_CACHE = 138     // 板載緩存
} metamorphosis_card_id;

// 被動效果觸發事件類型
typedef enum {
    PASSIVE_EVENT_SKILL_USE,      // 技能使用時
    PASSIVE_EVENT_DAMAGE_TAKEN,   // 受到傷害時
    PASSIVE_EVENT_ATTACK_SKILL,   // 攻擊技能使用時
    PASSIVE_EVENT_MOVE_SKILL      // 移動技能使用時
} passive_event_type;

// 被動效果狀態追蹤
typedef struct {
    bool overload_burn_active;      // 過載燃燒是否啟動
    bool hood_system_active;        // 兜帽系統是否啟動
    bool mutation_sensing_active;   // 變異感應是否啟動
    bool onboard_cache_active;      // 板載緩存是否啟動
    
    // 本回合使用追蹤（防止重複觸發）
    bool overload_burn_used_this_turn;
    bool mutation_sensing_used_this_turn;
    
    // 當前行動的效果加成
    int current_damage_bonus;       // 過載燃燒傷害加成
    int current_range_bonus;        // 變異感應射程加成
} passive_effect_state;

// ========== Hood System Functions ==========
typedef struct {
    int pending_damage;       // 待處理的傷害
    uint8_t target_player_id; // 受傷的玩家ID
    uint8_t attacker_id;      // 攻擊者ID
    bool is_active;           // 是否正在處理防禦
} hood_system_defense;

bool redHood_has_hood_system_active(uint8_t player_id);
void redHood_set_pending_damage_reduction(uint8_t target_id, int damage, uint8_t attacker_id);
bool redHood_is_hood_system_defense_active(uint8_t player_id);
void redHood_apply_pending_damage(game* g, uint8_t player_id, int damage_reduction);
int redHood_get_skill_card_level(int32_t card_id);
int redHood_apply_damage_with_hood_system(game* g, player* target, int damage, uint8_t attacker_id);
void redHood_init_hood_system(uint8_t player_id);
bool redHood_check_and_trigger_hood_system(game* g, uint8_t target_id, int damage, uint8_t attacker_id);

// ========== Passive Effect Management Functions ==========
void redHood_init_passive_effects(uint8_t player_id);
void redHood_update_passive_effect_state(uint8_t player_id);
void redHood_update_passive_effect_state_from_game(game* g, uint8_t player_id);
bool redHood_check_passive_effect_trigger(game* g, uint8_t player_id, passive_event_type event, int32_t card_id);
bool redHood_trigger_overload_burn(game* g, uint8_t player_id, int32_t card_id);
bool redHood_trigger_mutation_sensing(game* g, uint8_t player_id, int32_t card_id);
bool redHood_trigger_hood_system_defense(game* g, uint8_t player_id, int damage, uint8_t attacker_id);
void redHood_reset_turn_passive_effects(uint8_t player_id);
int redHood_get_current_damage_bonus(uint8_t player_id);
int redHood_get_current_range_bonus(uint8_t player_id);
void redHood_apply_overload_burn_effect(game* g, uint8_t player_id, int32_t discarded_card_id);
void redHood_apply_mutation_sensing_effect(game* g, uint8_t player_id, int32_t discarded_card_id);

// ========== Integration Helper Functions ==========
bool redHood_skill_use_with_passive_effects(game* g, uint8_t player_id, int32_t card_id);
int redHood_damage_with_passive_effects(game* g, uint8_t attacker_id, uint8_t target_id, int damage);
void redHood_turn_start_reset(game* g, uint8_t player_id);

// ========== Helper Functions ==========
bool redHood_validate_target_in_range(game* g, uint8_t player_id, uint8_t target_id, int range);
int redHood_calculate_o_value(game* g, uint8_t player_id);
void redHood_apply_knockback(game* g, uint8_t attacker_id, uint8_t target_id, int distance);
void redHood_set_shield_persistent_effect(game* g, uint8_t player_id, int range, int damage);

/**
 * 應用傷害給目標（基礎版本，考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int redHood_apply_damage(player* target, int damage);

/**
 * 智能傷害處理函數（自動檢查兜帽系統等被動效果）
 * @param g 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param damage 傷害值
 * @param attacker_id 攻擊者ID
 * @return 實際造成的傷害，-1表示需要玩家輸入
 */
int redHood_apply_damage_with_passive_check(game* g, uint8_t target_id, int damage, uint8_t attacker_id);

#endif // REDHOOD_FUNCTIONS_H