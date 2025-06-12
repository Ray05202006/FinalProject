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
void setup_basicBuyDeck();
game* get_current_game_state();
void process_action(void *action_data, size_t size);
void engine_provide_state_to_client_api(game *target_game_state_buffer);

// ========== Logging System ==========
void init_engine_logging();
void close_engine_logging();
void log_engine(const char* format, ...);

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

void process_state_input(void* input_data);
enum state get_current_state();
void set_game_state(enum state new_state);

// ========== Turn Phases ==========
void process_turn_start_phase(game* g);
void process_cleanup_phase(game* g);
void process_action_phase(game* g);
void process_end_phase(game* g);

// ========== Card Effects ==========
// (Functions implemented but not yet used - kept for future implementation)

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

// ========== Validation ==========
// (Most validation functions moved to inline state machine validation)

// ========== Combat and Range Functions ==========
bool is_target_in_range(game* g, int target_player_id);
int calculate_distance(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);

#endif // GAME_ENGINE_H