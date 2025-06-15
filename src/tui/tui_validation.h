#ifndef TUI_VALIDATION_H
#define TUI_VALIDATION_H

#include "tui.h"

// Input validation result structure
typedef struct {
    bool is_valid;
    char error_message[256];
    char suggestion[128];  // Optional suggestion for valid input
} validation_result;

// ========== MAIN VALIDATION INTERFACE ==========
// Universal validation function for all states
validation_result validate_state_input(enum state current_state, void* input_data, game* g);

// ========== EXISTING VALIDATION FUNCTIONS ==========
validation_result validate_choose_move_input(int action, game* g);
validation_result validate_card_index_input(int card_index, game* g);
validation_result validate_buy_card_input(int card_type, game* g);
validation_result validate_direction_input(int8_t direction, game* g);
validation_result validate_focus_input(int card_index, game* g);

// ========== ALL 56 STATE VALIDATION FUNCTIONS ==========
validation_result validate_choose_identity_input(int8_t identity, game* g);
validation_result validate_choose_tentacle_location_input(int32_t location, game* g);
validation_result validate_choose_special_card_input(int32_t card_id, game* g);
validation_result validate_append_destiny_token_input(int32_t token_type, game* g);
validation_result validate_set_target_locate_to_nearby_input(int32_t location, game* g);
validation_result validate_remove_hg_input(int32_t card_index, game* g);
validation_result validate_drop_h_input(int32_t card_index, game* g);
validation_result validate_use_atk_input(int32_t card_index, game* g);
validation_result validate_use_def_input(int32_t card_index, game* g);
validation_result validate_use_mov_input(int32_t card_index, game* g);
validation_result validate_use_posion_input(int32_t card_index, game* g);
validation_result validate_use_skill_input(int32_t card_index, game* g);
validation_result validate_trigger_combo_input(int8_t trigger, game* g);
validation_result validate_usebasic_input(int32_t card_index, game* g);
validation_result validate_knockback_input(int32_t distance, game* g);
validation_result validate_move_target_input(int32_t new_location, game* g);
validation_result validate_put_target_position_input(int32_t poison_count, game* g);
validation_result validate_shuffle_posion_to_deck_input(int8_t shuffle, game* g);
validation_result validate_choose_card_back_input(int32_t card_index, game* g);
validation_result validate_sleep_atk_herself_input(int32_t damage, game* g);
validation_result validate_use_awaken_token_input(int8_t token_count, game* g);
validation_result validate_lost_life_for_useskill_input(int8_t life_cost, game* g);
validation_result validate_recycle_card_input(int32_t card_index, game* g);
validation_result validate_choosecards_input(int32_t card_id, game* g);
validation_result validate_take_to_hand_input(int8_t take, game* g);
validation_result validate_change_identity_input(int8_t change, game* g);
validation_result validate_choose_move_dis_input(int8_t distance, game* g);
validation_result validate_send_card_input(int32_t card_index, game* g);
validation_result validate_get_ki_input(int32_t card_index, game* g);
validation_result validate_spend_ki_for_atk_input(int32_t ki_amount, game* g);
validation_result validate_spend_ki_for_draw_input(int32_t ki_amount, game* g);
validation_result validate_spend_ki_for_mov_input(int32_t ki_amount, game* g);
validation_result validate_drop_one_draw_one_input(int32_t card_index, game* g);
validation_result validate_put_to_another_side_input(int8_t move, game* g);
validation_result validate_choose_move_nearby_input(int8_t direction, game* g);
validation_result validate_keep_or_back_input(int8_t keep, game* g);
validation_result validate_lost_life_for_removecard_input(int8_t lose_life, game* g);
validation_result validate_kaguya_move_target_input(int8_t move_direction, game* g);
validation_result validate_move_to_tantacle_input(int32_t location, game* g);
validation_result validate_choose_tantacle_input(int32_t tentacle_index, game* g);
validation_result validate_move_tantacle_input(int32_t new_location, game* g);
validation_result validate_dropcard_move_tantacle_input(int32_t card_index, game* g);
validation_result validate_spend_energy_input(int32_t energy_amount, game* g);
validation_result validate_spend_life_input(int32_t life_amount, game* g);
validation_result validate_recycle_match_input(int32_t match_count, game* g);
validation_result validate_drop_card_input(int32_t card_index, game* g);
validation_result validate_spend_combo_input(int32_t combo_count, game* g);
validation_result validate_flip_token_to_red_input(int8_t token_type, game* g);
validation_result validate_choose_token_input(int8_t token_index, game* g);
validation_result validate_token_goal_input(int8_t goal_location, game* g);
validation_result validate_get_ultra_input(int8_t card_choice, game* g);
validation_result validate_use_metamorphosis_input(int32_t metamorphosis_index, game* g);

// ========== HELPER VALIDATION FUNCTIONS ==========
bool is_valid_card_for_state(int32_t card_id, enum state state);
bool has_cards_of_type_in_hand(player* p, enum state state);
bool can_afford_card(player* p, int card_type);
bool is_movement_possible(game* g, int8_t direction);
bool is_target_in_range(game* g, int target_player_id);

// ========== CHARACTER-SPECIFIC VALIDATORS ==========
bool validate_character_specific_action(game* g, uint8_t character, enum state state, void* input_data);
bool has_required_tokens(player* p, uint8_t character, enum state state, int32_t required_amount);
bool is_identity_change_valid(player* p, int8_t new_identity);
bool can_use_tentacle_action(game* g, uint8_t player_id);

// ========== UTILITY FUNCTIONS ==========
validation_result create_valid_result();
validation_result create_invalid_result(const char* error_msg);
validation_result create_invalid_result_with_suggestion(const char* error_msg, const char* suggestion);

#endif