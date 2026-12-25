#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "../../API/architecture.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

// ========== Energy System Integration ==========
#include "energy_system.h"

// ========== Core Engine Functions ==========
void init_client();
void destroy_client();
void setup_game(uint8_t player0_character, uint8_t player1_character);
void setup_basicBuyDeck(game* current_game_state);
game* get_current_game_state();
void process_action(void *action_data, size_t size);
void engine_provide_state_to_client_api(game *target_game_state_buffer);

// ========== Logging System ==========
void init_engine_logging();
void close_engine_logging();
void log_engine(const char* format, ...);
void set_engine_log_enabled(bool enabled);

// ========== Turn Management ==========
void next_turn();
bool check_game_end_condition();

// ========== State Machine ==========
typedef struct {
    enum state current_state;
    bool (*validate_input)(game* g, void* input_data);
    void (*process_action)(game* g, void* input_data);
    enum state (*get_next_state)(game* g, void* input_data);
} state_handler;

bool is_state_input_legal(void* input_data);
void process_state_input(void* input_data);
enum state get_current_state();
void set_game_state(enum state new_state);

// ========== Turn Phases ==========
void process_turn_start_phase(game* g);
void process_cleanup_phase(game* g);
void process_action_phase(game* g);
void process_end_phase(game* g);

// ========== Universal Card Effect Framework ==========
typedef struct {
    bool success;
    int damage_dealt;
    int healing_done;
    int energy_consumed;
    const char* error_message;
} card_effect_result;

card_effect_result execute_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* additional_params);
bool route_card_effect_to_character(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_card_purchase(game* g, uint8_t player_id, int32_t card_id, uint8_t supply_deck_type);
void handle_metamorphosis_unlock(game* g, uint8_t player_id, uint8_t supply_deck_type);

// ========== Character-Specific Card Effect Functions ==========
bool execute_red_hood_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_snow_white_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_sleeping_beauty_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_alice_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_mulan_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_kaguya_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_mermaid_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_match_girl_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_dorothy_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);
bool execute_scheherazade_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

// ========== Energy-Related Card Effects ==========
void handle_basic_card_energy_gain(game* g, uint8_t player_id, int32_t card_id);
void handle_match_card_effect(game* g, uint8_t player_id);
void handle_soul_weightless_effect(game* g, uint8_t player_id, uint8_t matches_recycled);
void handle_energy_enhanced_attack(game* g, uint8_t player_id, uint8_t base_damage);
void handle_destiny_token_energy_cost(game* g, uint8_t player_id, int32_t card_id);
void handle_tentacle_energy_bonus(game* g, uint8_t player_id);
bool validate_skill_card_energy_cost(game* g, uint8_t player_id, int32_t card_id);
bool consume_skill_card_energy_cost(game* g, uint8_t player_id, int32_t card_id);
void use_basic_card_with_energy(game* g, uint8_t player_id, int32_t card_id);

// ========== Card Value Helpers ==========
int get_card_attack_value(int32_t card_id);
int get_card_defense_value(int32_t card_id);
int get_card_move_value(int32_t card_id);

// ========== Card History Helper ==========
int32_t get_previous_card_id(game* g, uint8_t player_id);

// ========== Validation ==========
// (Most validation functions moved to inline state machine validation)

// ========== Combat and Range Functions ==========
bool is_target_in_range(game* g, int target_player_id);
int calculate_distance(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);

/**
 * 計算最終傷害（考慮目標防禦力）
 * @param base_damage 基礎傷害
 * @param target_defense 目標防禦力
 * @return 最終傷害值
 */
int calculate_final_damage(int base_damage, int target_defense);

/**
 * 對玩家造成傷害
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage 傷害值
 */
void apply_damage_to_player(game* g, uint8_t player_id, int damage);

extern bool first_action_of_turn;

#endif // GAME_ENGINE_H