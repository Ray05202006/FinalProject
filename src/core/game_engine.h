#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "../../API/architecture.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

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
void check_game_end_condition();

// ========== State Machine ==========
typedef struct {
    enum state current_state;
    bool (*validate_input)(game* g, void* input_data);
    void (*process_action)(game* g, void* input_data);
    enum state (*get_next_state)(game* g, void* input_data);
} state_handler;

void init_state_machine();
void process_state_input(void* input_data);
enum state get_current_state();
void set_game_state(enum state new_state);

// ========== Turn Phases ==========
void process_turn_start_phase(game* g);
void process_cleanup_phase(game* g);
void process_action_phase(game* g);
void process_end_phase(game* g);

// ========== Action Processing ==========
void process_choose_move(int32_t move);
void process_use_attack_card(int32_t card_index);
void process_use_defense_card(int32_t card_index);
void process_use_move_card(int32_t card_index);
void process_buy_card(int32_t card_type);
void process_choose_identity(int8_t identity);

// ========== Card Effects ==========
void use_skill_card(player* p, int32_t card_id);
void use_basic_card(player* p, int32_t card_id);
void shuffle_poison_cards(player* p);

// ========== Card Value Helpers ==========
int get_card_attack_value(int32_t card_id);
int get_card_defense_value(int32_t card_id);
int get_card_move_value(int32_t card_id);

// ========== Validation ==========
bool player_has_basic_cards(player* p, int card_type);
bool player_has_skill_cards(player* p);
bool validate_character_special_move(player* p);
bool validate_action_legality_detailed(game* state, void* action_data, size_t size);
bool validate_action_legality(game* state, void* action_data, size_t size);
bool validate_card_usage(game* state, int player_id, int32_t card_index);

#endif // GAME_ENGINE_H