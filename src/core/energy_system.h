#ifndef ENERGY_SYSTEM_H
#define ENERGY_SYSTEM_H

#include "../../API/architecture.h"
#include <stdint.h>
#include <stdbool.h>

// ========== 核心常數定義 ==========
#define MAX_ENERGY_LIMIT 25
#define INITIAL_ENERGY 0
#define ENERGY_RESET_VALUE 0
#define MATCH_ENERGY_GAIN 1
#define ENERGY_ATTACK_THRESHOLD 3  // 每3點能量增加1攻擊

// ========== 能量來源類型 ==========
typedef enum {
    ENERGY_SOURCE_ATTACK_CARD,     // 攻擊牌獲得能量
    ENERGY_SOURCE_DEFENSE_CARD,    // 防禦牌獲得能量
    ENERGY_SOURCE_MOVE_CARD,       // 移動牌獲得能量
    ENERGY_SOURCE_MATCH_CARD,      // 火柴牌獲得能量
    ENERGY_SOURCE_SPECIAL_EFFECT,  // 特殊效果獲得能量
    ENERGY_SOURCE_MATCH_RECYCLE,   // 回收火柴獲得能量
    ENERGY_SOURCE_TENTACLE_BONUS   // 觸手位置獎勵能量
} energy_source_type;

// ========== 能量事件結構 ==========
typedef struct {
    energy_source_type source;
    uint8_t amount;
    int32_t related_card_id;
    uint8_t player_id;
    bool apply_modifiers;
} energy_gain_event;

typedef struct {
    bool is_valid;
    uint8_t required_energy;
    uint8_t available_energy;
    uint8_t additional_cost;      // 命運TOKEN額外消耗
    const char* error_reason;
} energy_validation_result;

// ========== 錯誤碼定義 ==========
typedef enum {
    ENERGY_SUCCESS = 0,
    ENERGY_ERROR_INVALID_PLAYER,
    ENERGY_ERROR_INSUFFICIENT_ENERGY,
    ENERGY_ERROR_EXCEED_LIMIT,
    ENERGY_ERROR_INVALID_AMOUNT
} energy_result_code;

// ========== 基礎能量操作 ==========
bool energy_gain(game* g, uint8_t player_id, uint8_t amount, energy_source_type source);
bool energy_spend(game* g, uint8_t player_id, uint8_t amount, const char* reason);
uint8_t energy_get_current(game* g, uint8_t player_id);
bool energy_has_sufficient(game* g, uint8_t player_id, uint8_t required);

// ========== 能量驗證系統 ==========
energy_validation_result energy_validate_cost(game* g, uint8_t player_id, uint8_t base_cost, int32_t card_id);
uint8_t energy_calculate_card_cost(game* g, uint8_t player_id, int32_t card_id);
uint8_t energy_calculate_destiny_token_cost(game* g, uint8_t player_id, int32_t card_id);

// ========== 回合管理 ==========
void energy_turn_start(game* g, uint8_t player_id);
void energy_turn_end(game* g, uint8_t player_id);
void energy_reset_player(game* g, uint8_t player_id);

// ========== 特殊效果處理 ==========
void energy_handle_basic_card_use(game* g, uint8_t player_id, int32_t card_id, uint8_t card_value);
void energy_handle_match_card_use(game* g, uint8_t player_id);
uint8_t energy_handle_match_recycle(game* g, uint8_t player_id, uint8_t matches_recycled);
uint8_t energy_calculate_attack_enhancement(game* g, uint8_t player_id);
bool energy_spend_for_attack_enhancement(game* g, uint8_t player_id, uint8_t enhancement_energy);

// ========== 角色特殊能力 ==========
void energy_handle_tentacle_bonus(game* g, uint8_t player_id, bool on_tentacle);
void energy_handle_character_specific_effects(game* g, uint8_t player_id, uint8_t character_id);

// ========== 系統初始化 ==========
void energy_system_init();
void energy_system_cleanup();

// ========== 卡牌購買能量系統 ==========
energy_validation_result energy_validate_card_purchase_cost(game* g, uint8_t player_id, int32_t card_id);
bool energy_consume_card_purchase_cost(game* g, uint8_t player_id, int32_t card_id);
bool energy_can_afford_card(game* g, uint8_t player_id, int32_t card_id);

#endif // ENERGY_SYSTEM_H