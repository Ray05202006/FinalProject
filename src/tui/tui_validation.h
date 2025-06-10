#ifndef TUI_VALIDATION_H
#define TUI_VALIDATION_H

#include "../API/architecture.h"

// Input validation result structure
typedef struct {
    bool is_valid;
    char error_message[256];
} validation_result;

// Main validation functions
validation_result validate_choose_move_input(int action, game* g);
validation_result validate_card_index_input(int card_index, game* g, enum state current_state);
validation_result validate_buy_card_input(int card_type, game* g);
validation_result validate_direction_input(int8_t direction, game* g);
validation_result validate_focus_input(int card_index, game* g);

// Helper validation functions
bool is_valid_card_for_state(int32_t card_id, enum state state);
bool has_cards_of_type_in_hand(player* p, enum state state);
bool can_afford_card(player* p, int card_type);
bool is_movement_possible(game* g, int8_t direction);

#endif