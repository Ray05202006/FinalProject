#include "../../API/architecture.h"
#include "game_engine.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../character/redHood_functions.h"
#include "../character/sleepingBeauty_functions.h"
#include "../character/kaguya_functions.h"
#include "../character/matchGirl_functions.h"
#include "persistent_effects.h"
#include "../util/card_data.h"

// Position conversion helper functions
void position_to_coordinates(int position, uint8_t* x, uint8_t* y) {
    // Reverse mapping: 0=(0,0), 1=(1,0), 2=(2,0), 3=(0,1), etc.
    *x = position % 3;
    *y = position / 3;
}

// ========== State Machine Implementation ==========

// Forward declarations for state handlers
bool validate_choose_move(game* g, void* input_data);
void process_choose_move_action(game* g, void* input_data);
enum state get_next_state_choose_move(game* g, void* input_data);

bool validate_use_atk(game* g, void* input_data);
void process_use_atk_action(game* g, void* input_data);
enum state get_next_state_use_atk(game* g, void* input_data);

bool validate_use_def(game* g, void* input_data);
void process_use_def_action(game* g, void* input_data);
enum state get_next_state_use_def(game* g, void* input_data);

bool validate_use_mov(game* g, void* input_data);
void process_use_mov_action(game* g, void* input_data);
enum state get_next_state_use_mov(game* g, void* input_data);

bool validate_use_skill(game* g, void* input_data);
void process_use_skill_action(game* g, void* input_data);
enum state get_next_state_use_skill(game* g, void* input_data);

bool validate_buy_card_type(game* g, void* input_data);
void process_buy_card_type_action(game* g, void* input_data);
enum state get_next_state_buy_card_type(game* g, void* input_data);

bool validate_remove_hg(game* g, void* input_data);
void process_remove_hg_action(game* g, void* input_data);
enum state get_next_state_remove_hg(game* g, void* input_data);

bool validate_choose_moving_dir(game* g, void* input_data);
void process_choose_moving_dir_action(game* g, void* input_data);
enum state get_next_state_choose_moving_dir(game* g, void* input_data);

bool validate_usebasic(game* g, void* input_data);
void process_usebasic_action(game* g, void* input_data);
enum state get_next_state_usebasic(game* g, void* input_data);

bool validate_use_metamorphosis(game* g, void* input_data);
void process_use_metamorphosis_action(game* g, void* input_data);
enum state get_next_state_use_metamorphosis(game* g, void* input_data);

bool validate_use_posion(game* g, void* input_data);
void process_use_posion_action(game* g, void* input_data);
enum state get_next_state_use_posion(game* g, void* input_data);

bool validate_choose_special_card(game* g, void* input_data);
void process_choose_special_card_action(game* g, void* input_data);
enum state get_next_state_choose_special_card(game* g, void* input_data);

bool validate_shuffle_posion_to_deck(game* g, void* input_data);
void process_shuffle_posion_to_deck_action(game* g, void* input_data);
enum state get_next_state_shuffle_posion_to_deck(game* g, void* input_data);

bool validate_drop_h(game* g, void* input_data);
void process_drop_h_action(game* g, void* input_data);
enum state get_next_state_drop_h(game* g, void* input_data);

bool validate_knockback(game* g, void* input_data);
void process_knockback_action(game* g, void* input_data);
enum state get_next_state_knockback(game* g, void* input_data);

bool validate_move_target(game* g, void* input_data);
void process_move_target_action(game* g, void* input_data);
enum state get_next_state_move_target(game* g, void* input_data);

bool validate_put_target_position(game* g, void* input_data);
void process_put_target_position_action(game* g, void* input_data);
enum state get_next_state_put_target_position(game* g, void* input_data);

bool validate_sleep_atk_herself(game* g, void* input_data);
void process_sleep_atk_herself_action(game* g, void* input_data);
enum state get_next_state_sleep_atk_herself(game* g, void* input_data);

bool validate_use_awaken_token(game* g, void* input_data);
void process_use_awaken_token_action(game* g, void* input_data);
enum state get_next_state_use_awaken_token(game* g, void* input_data);

bool validate_lost_life_for_useskill(game* g, void* input_data);
void process_lost_life_for_useskill_action(game* g, void* input_data);
enum state get_next_state_lost_life_for_useskill(game* g, void* input_data);

bool validate_recycle_card(game* g, void* input_data);
void process_recycle_card_action(game* g, void* input_data);
enum state get_next_state_recycle_card(game* g, void* input_data);

bool validate_choose_identity(game* g, void* input_data);
void process_choose_identity_action(game* g, void* input_data);
enum state get_next_state_choose_identity(game* g, void* input_data);

bool validate_change_identity(game* g, void* input_data);
void process_change_identity_action(game* g, void* input_data);
enum state get_next_state_change_identity(game* g, void* input_data);

bool validate_choosecards(game* g, void* input_data);
void process_choosecards_action(game* g, void* input_data);
enum state get_next_state_choosecards(game* g, void* input_data);

bool validate_take_to_hand(game* g, void* input_data);
void process_take_to_hand_action(game* g, void* input_data);
enum state get_next_state_take_to_hand(game* g, void* input_data);

bool validate_keep_or_back(game* g, void* input_data);
void process_keep_or_back_action(game* g, void* input_data);
enum state get_next_state_keep_or_back(game* g, void* input_data);

bool validate_lost_life_for_removecard(game* g, void* input_data);
void process_lost_life_for_removecard_action(game* g, void* input_data);
enum state get_next_state_lost_life_for_removecard(game* g, void* input_data);

bool validate_kaguya_move_target(game* g, void* input_data);
void process_kaguya_move_target_action(game* g, void* input_data);
enum state get_next_state_kaguya_move_target(game* g, void* input_data);

bool validate_choose_card_back(game* g, void* input_data);
void process_choose_card_back_action(game* g, void* input_data);
enum state get_next_state_choose_card_back(game* g, void* input_data);

bool validate_get_ki(game* g, void* input_data);
void process_get_ki_action(game* g, void* input_data);
enum state get_next_state_get_ki(game* g, void* input_data);

bool validate_spend_ki_for_atk(game* g, void* input_data);
void process_spend_ki_for_atk_action(game* g, void* input_data);
enum state get_next_state_spend_ki_for_atk(game* g, void* input_data);

bool validate_spend_ki_for_draw(game* g, void* input_data);
void process_spend_ki_for_draw_action(game* g, void* input_data);
enum state get_next_state_spend_ki_for_draw(game* g, void* input_data);

bool validate_spend_ki_for_mov(game* g, void* input_data);
void process_spend_ki_for_mov_action(game* g, void* input_data);
enum state get_next_state_spend_ki_for_mov(game* g, void* input_data);

bool validate_drop_one_draw_one(game* g, void* input_data);
void process_drop_one_draw_one_action(game* g, void* input_data);
enum state get_next_state_drop_one_draw_one(game* g, void* input_data);

bool validate_put_to_another_side(game* g, void* input_data);
void process_put_to_another_side_action(game* g, void* input_data);
enum state get_next_state_put_to_another_side(game* g, void* input_data);

bool validate_choose_move_nearby(game* g, void* input_data);
void process_choose_move_nearby_action(game* g, void* input_data);
enum state get_next_state_choose_move_nearby(game* g, void* input_data);

bool validate_spend_energy(game* g, void* input_data);
void process_spend_energy_action(game* g, void* input_data);
enum state get_next_state_spend_energy(game* g, void* input_data);

bool validate_spend_life(game* g, void* input_data);
void process_spend_life_action(game* g, void* input_data);
enum state get_next_state_spend_life(game* g, void* input_data);

bool validate_recycle_match(game* g, void* input_data);
void process_recycle_match_action(game* g, void* input_data);
enum state get_next_state_recycle_match(game* g, void* input_data);

bool validate_drop_card(game* g, void* input_data);
void process_drop_card_action(game* g, void* input_data);
enum state get_next_state_drop_card(game* g, void* input_data);

bool validate_trigger_combo(game* g, void* input_data);
void process_trigger_combo_action(game* g, void* input_data);
enum state get_next_state_trigger_combo(game* g, void* input_data);

bool validate_spend_combo(game* g, void* input_data);
void process_spend_combo_action(game* g, void* input_data);
enum state get_next_state_spend_combo(game* g, void* input_data);

bool validate_get_ultra(game* g, void* input_data);
void process_get_ultra_action(game* g, void* input_data);
enum state get_next_state_get_ultra(game* g, void* input_data);

bool validate_choose_tentacle_location(game* g, void* input_data);
void process_choose_tentacle_location_action(game* g, void* input_data);
enum state get_next_state_choose_tentacle_location(game* g, void* input_data);

bool validate_move_to_tantacle(game* g, void* input_data);
void process_move_to_tantacle_action(game* g, void* input_data);
enum state get_next_state_move_to_tantacle(game* g, void* input_data);

bool validate_choose_tantacle(game* g, void* input_data);
void process_choose_tantacle_action(game* g, void* input_data);
enum state get_next_state_choose_tantacle(game* g, void* input_data);

bool validate_move_tantacle(game* g, void* input_data);
void process_move_tantacle_action(game* g, void* input_data);
enum state get_next_state_move_tantacle(game* g, void* input_data);

bool validate_dropcard_move_tantacle(game* g, void* input_data);
void process_dropcard_move_tantacle_action(game* g, void* input_data);
enum state get_next_state_dropcard_move_tantacle(game* g, void* input_data);

bool validate_append_destiny_token(game* g, void* input_data);
void process_append_destiny_token_action(game* g, void* input_data);
enum state get_next_state_append_destiny_token(game* g, void* input_data);

bool validate_flip_token_to_red(game* g, void* input_data);
void process_flip_token_to_red_action(game* g, void* input_data);
enum state get_next_state_flip_token_to_red(game* g, void* input_data);

bool validate_choose_token(game* g, void* input_data);
void process_choose_token_action(game* g, void* input_data);
enum state get_next_state_choose_token(game* g, void* input_data);

bool validate_token_goal(game* g, void* input_data);
void process_token_goal_action(game* g, void* input_data);
enum state get_next_state_token_goal(game* g, void* input_data);

bool validate_set_target_locate_to_nearby(game* g, void* input_data);
void process_set_target_locate_to_nearby_action(game* g, void* input_data);
enum state get_next_state_set_target_locate_to_nearby(game* g, void* input_data);

bool validate_send_card(game* g, void* input_data);
void process_send_card_action(game* g, void* input_data);
enum state get_next_state_send_card(game* g, void* input_data);

bool validate_choose_move_dis(game* g, void* input_data);
void process_choose_move_dis_action(game* g, void* input_data);
enum state get_next_state_choose_move_dis(game* g, void* input_data);

// Initialize state machine with handlers
void init_state_machine(state_handler* state_handlers) {
    // Initialize all handlers to NULL first
    memset(state_handlers, 0, sizeof(state_handler) * (USE_METAMORPHOSIS + 1));
    
    // Setup CHOOSE_MOVE state handler
    state_handlers[CHOOSE_MOVE].current_state = CHOOSE_MOVE;
    state_handlers[CHOOSE_MOVE].validate_input = validate_choose_move;
    state_handlers[CHOOSE_MOVE].process_action = process_choose_move_action;
    state_handlers[CHOOSE_MOVE].get_next_state = get_next_state_choose_move;
    
    // Setup USE_ATK state handler
    state_handlers[USE_ATK].current_state = USE_ATK;
    state_handlers[USE_ATK].validate_input = validate_use_atk;
    state_handlers[USE_ATK].process_action = process_use_atk_action;
    state_handlers[USE_ATK].get_next_state = get_next_state_use_atk;
    
    // Setup USE_DEF state handler
    state_handlers[USE_DEF].current_state = USE_DEF;
    state_handlers[USE_DEF].validate_input = validate_use_def;
    state_handlers[USE_DEF].process_action = process_use_def_action;
    state_handlers[USE_DEF].get_next_state = get_next_state_use_def;
    
    // Setup USE_MOV state handler
    state_handlers[USE_MOV].current_state = USE_MOV;
    state_handlers[USE_MOV].validate_input = validate_use_mov;
    state_handlers[USE_MOV].process_action = process_use_mov_action;
    state_handlers[USE_MOV].get_next_state = get_next_state_use_mov;
    
    // Setup USE_SKILL state handler
    state_handlers[USE_SKILL].current_state = USE_SKILL;
    state_handlers[USE_SKILL].validate_input = validate_use_skill;
    state_handlers[USE_SKILL].process_action = process_use_skill_action;
    state_handlers[USE_SKILL].get_next_state = get_next_state_use_skill;
    
    // Setup BUY_CARD_TYPE state handler
    state_handlers[BUY_CARD_TYPE].current_state = BUY_CARD_TYPE;
    state_handlers[BUY_CARD_TYPE].validate_input = validate_buy_card_type;
    state_handlers[BUY_CARD_TYPE].process_action = process_buy_card_type_action;
    state_handlers[BUY_CARD_TYPE].get_next_state = get_next_state_buy_card_type;
    
    // Setup REMOVE_HG state handler (Focus function)
    state_handlers[REMOVE_HG].current_state = REMOVE_HG;
    state_handlers[REMOVE_HG].validate_input = validate_remove_hg;
    state_handlers[REMOVE_HG].process_action = process_remove_hg_action;
    state_handlers[REMOVE_HG].get_next_state = get_next_state_remove_hg;
    
    // Setup CHOOSE_MOVING_DIR state handler
    state_handlers[CHOOSE_MOVING_DIR].current_state = CHOOSE_MOVING_DIR;
    state_handlers[CHOOSE_MOVING_DIR].validate_input = validate_choose_moving_dir;
    state_handlers[CHOOSE_MOVING_DIR].process_action = process_choose_moving_dir_action;
    state_handlers[CHOOSE_MOVING_DIR].get_next_state = get_next_state_choose_moving_dir;

    // Setup USEBASIC state handler
    state_handlers[USEBASIC].current_state = USEBASIC;
    state_handlers[USEBASIC].validate_input = validate_usebasic;
    state_handlers[USEBASIC].process_action = process_usebasic_action;
    state_handlers[USEBASIC].get_next_state = get_next_state_usebasic;
    
    // Setup USE_METAMORPHOSIS state handler
    state_handlers[USE_METAMORPHOSIS].current_state = USE_METAMORPHOSIS;
    state_handlers[USE_METAMORPHOSIS].validate_input = validate_use_metamorphosis;
    state_handlers[USE_METAMORPHOSIS].process_action = process_use_metamorphosis_action;
    state_handlers[USE_METAMORPHOSIS].get_next_state = get_next_state_use_metamorphosis;

    // Setup USE_POSION state handler
    state_handlers[USE_POSION].current_state = USE_POSION;
    state_handlers[USE_POSION].validate_input = validate_use_posion;
    state_handlers[USE_POSION].process_action = process_use_posion_action;
    state_handlers[USE_POSION].get_next_state = get_next_state_use_posion;
    
    // Setup CHOOSE_SPECIAL_CARD state handler
    state_handlers[CHOOSE_SPECIAL_CARD].current_state = CHOOSE_SPECIAL_CARD;
    state_handlers[CHOOSE_SPECIAL_CARD].validate_input = validate_choose_special_card;
    state_handlers[CHOOSE_SPECIAL_CARD].process_action = process_choose_special_card_action;
    state_handlers[CHOOSE_SPECIAL_CARD].get_next_state = get_next_state_choose_special_card;
    
    // Setup SHUFFLE_POSION_TO_DECK state handler
    state_handlers[SHUFFLE_POSION_TO_DECK].current_state = SHUFFLE_POSION_TO_DECK;
    state_handlers[SHUFFLE_POSION_TO_DECK].validate_input = validate_shuffle_posion_to_deck;
    state_handlers[SHUFFLE_POSION_TO_DECK].process_action = process_shuffle_posion_to_deck_action;
    state_handlers[SHUFFLE_POSION_TO_DECK].get_next_state = get_next_state_shuffle_posion_to_deck;
    
    // Setup DROP_H state handler
    state_handlers[DROP_H].current_state = DROP_H;
    state_handlers[DROP_H].validate_input = validate_drop_h;
    state_handlers[DROP_H].process_action = process_drop_h_action;
    state_handlers[DROP_H].get_next_state = get_next_state_drop_h;
    
    // Setup KNOCKBACK state handler
    state_handlers[KNOCKBACK].current_state = KNOCKBACK;
    state_handlers[KNOCKBACK].validate_input = validate_knockback;
    state_handlers[KNOCKBACK].process_action = process_knockback_action;
    state_handlers[KNOCKBACK].get_next_state = get_next_state_knockback;
    
    // Setup MOVE_TARGET state handler
    state_handlers[MOVE_TARGET].current_state = MOVE_TARGET;
    state_handlers[MOVE_TARGET].validate_input = validate_move_target;
    state_handlers[MOVE_TARGET].process_action = process_move_target_action;
    state_handlers[MOVE_TARGET].get_next_state = get_next_state_move_target;
    
    // Setup PUT_TARGET_POSITION state handler
    state_handlers[PUT_TARGET_POSITION].current_state = PUT_TARGET_POSITION;
    state_handlers[PUT_TARGET_POSITION].validate_input = validate_put_target_position;
    state_handlers[PUT_TARGET_POSITION].process_action = process_put_target_position_action;
    state_handlers[PUT_TARGET_POSITION].get_next_state = get_next_state_put_target_position;
    
    // Setup SLEEP_ATK_HERTSELF state handler (Sleeping Beauty)
    state_handlers[SLEEP_ATK_HERTSELF].current_state = SLEEP_ATK_HERTSELF;
    state_handlers[SLEEP_ATK_HERTSELF].validate_input = validate_sleep_atk_herself;
    state_handlers[SLEEP_ATK_HERTSELF].process_action = process_sleep_atk_herself_action;
    state_handlers[SLEEP_ATK_HERTSELF].get_next_state = get_next_state_sleep_atk_herself;
    
    // Setup USE_AWAKEN_TOKEN state handler (Sleeping Beauty)
    state_handlers[USE_AWAKEN_TOKEN].current_state = USE_AWAKEN_TOKEN;
    state_handlers[USE_AWAKEN_TOKEN].validate_input = validate_use_awaken_token;
    state_handlers[USE_AWAKEN_TOKEN].process_action = process_use_awaken_token_action;
    state_handlers[USE_AWAKEN_TOKEN].get_next_state = get_next_state_use_awaken_token;
    
    // Setup LOST_LIFE_FOR_USESKILL state handler (Sleeping Beauty)
    state_handlers[LOST_LIFE_FOR_USESKILL].current_state = LOST_LIFE_FOR_USESKILL;
    state_handlers[LOST_LIFE_FOR_USESKILL].validate_input = validate_lost_life_for_useskill;
    state_handlers[LOST_LIFE_FOR_USESKILL].process_action = process_lost_life_for_useskill_action;
    state_handlers[LOST_LIFE_FOR_USESKILL].get_next_state = get_next_state_lost_life_for_useskill;
    
    // Setup RECYCLE_CARD state handler (Sleeping Beauty)
    state_handlers[RECYCLE_CARD].current_state = RECYCLE_CARD;
    state_handlers[RECYCLE_CARD].validate_input = validate_recycle_card;
    state_handlers[RECYCLE_CARD].process_action = process_recycle_card_action;
    state_handlers[RECYCLE_CARD].get_next_state = get_next_state_recycle_card;
    
    // Setup CHOOSE_IDENTITY state handler (Alice)
    state_handlers[CHOOSE_IDENTITY].current_state = CHOOSE_IDENTITY;
    state_handlers[CHOOSE_IDENTITY].validate_input = validate_choose_identity;
    state_handlers[CHOOSE_IDENTITY].process_action = process_choose_identity_action;
    state_handlers[CHOOSE_IDENTITY].get_next_state = get_next_state_choose_identity;
    
    // Setup CHANGE_IDENTITY state handler (Alice)
    state_handlers[CHANGE_IDENTITY].current_state = CHANGE_IDENTITY;
    state_handlers[CHANGE_IDENTITY].validate_input = validate_change_identity;
    state_handlers[CHANGE_IDENTITY].process_action = process_change_identity_action;
    state_handlers[CHANGE_IDENTITY].get_next_state = get_next_state_change_identity;
    
    // Setup CHOOSECARDS state handler (Alice)
    state_handlers[CHOOSECARDS].current_state = CHOOSECARDS;
    state_handlers[CHOOSECARDS].validate_input = validate_choosecards;
    state_handlers[CHOOSECARDS].process_action = process_choosecards_action;
    state_handlers[CHOOSECARDS].get_next_state = get_next_state_choosecards;
    
    // Setup TAKE_TO_HAND state handler (Alice)
    state_handlers[TAKE_TO_HAND].current_state = TAKE_TO_HAND;
    state_handlers[TAKE_TO_HAND].validate_input = validate_take_to_hand;
    state_handlers[TAKE_TO_HAND].process_action = process_take_to_hand_action;
    state_handlers[TAKE_TO_HAND].get_next_state = get_next_state_take_to_hand;
    
    // Setup KEEP_OR_BACK state handler (Kaguya)
    state_handlers[KEEP_OR_BACK].current_state = KEEP_OR_BACK;
    state_handlers[KEEP_OR_BACK].validate_input = validate_keep_or_back;
    state_handlers[KEEP_OR_BACK].process_action = process_keep_or_back_action;
    state_handlers[KEEP_OR_BACK].get_next_state = get_next_state_keep_or_back;
    
    // Setup LOST_LIFE_FOR_REMOVECARD state handler (Kaguya)
    state_handlers[LOST_LIFE_FOR_REMOVECARD].current_state = LOST_LIFE_FOR_REMOVECARD;
    state_handlers[LOST_LIFE_FOR_REMOVECARD].validate_input = validate_lost_life_for_removecard;
    state_handlers[LOST_LIFE_FOR_REMOVECARD].process_action = process_lost_life_for_removecard_action;
    state_handlers[LOST_LIFE_FOR_REMOVECARD].get_next_state = get_next_state_lost_life_for_removecard;
    
    // Setup KAGUYA_MOVE_TARGET state handler (Kaguya)
    state_handlers[KAGUYA_MOVE_TARGET].current_state = KAGUYA_MOVE_TARGET;
    state_handlers[KAGUYA_MOVE_TARGET].validate_input = validate_kaguya_move_target;
    state_handlers[KAGUYA_MOVE_TARGET].process_action = process_kaguya_move_target_action;
    state_handlers[KAGUYA_MOVE_TARGET].get_next_state = get_next_state_kaguya_move_target;
    
    // Setup CHOOSE_CARD_BACK state handler (Kaguya)
    state_handlers[CHOOSE_CARD_BACK].current_state = CHOOSE_CARD_BACK;
    state_handlers[CHOOSE_CARD_BACK].validate_input = validate_choose_card_back;
    state_handlers[CHOOSE_CARD_BACK].process_action = process_choose_card_back_action;
    state_handlers[CHOOSE_CARD_BACK].get_next_state = get_next_state_choose_card_back;
    
    // Setup GET_KI state handler (Mulan)
    state_handlers[GET_KI].current_state = GET_KI;
    state_handlers[GET_KI].validate_input = validate_get_ki;
    state_handlers[GET_KI].process_action = process_get_ki_action;
    state_handlers[GET_KI].get_next_state = get_next_state_get_ki;
    
    // Setup SPEND_KI_FOR_ATK state handler (Mulan)
    state_handlers[SPEND_KI_FOR_ATK].current_state = SPEND_KI_FOR_ATK;
    state_handlers[SPEND_KI_FOR_ATK].validate_input = validate_spend_ki_for_atk;
    state_handlers[SPEND_KI_FOR_ATK].process_action = process_spend_ki_for_atk_action;
    state_handlers[SPEND_KI_FOR_ATK].get_next_state = get_next_state_spend_ki_for_atk;
    
    // Setup SPEND_KI_FOR_DRAW state handler (Mulan)
    state_handlers[SPEND_KI_FOR_DRAW].current_state = SPEND_KI_FOR_DRAW;
    state_handlers[SPEND_KI_FOR_DRAW].validate_input = validate_spend_ki_for_draw;
    state_handlers[SPEND_KI_FOR_DRAW].process_action = process_spend_ki_for_draw_action;
    state_handlers[SPEND_KI_FOR_DRAW].get_next_state = get_next_state_spend_ki_for_draw;
    
    // Setup SPEND_KI_FOR_MOV state handler (Mulan)
    state_handlers[SPEND_KI_FOR_MOV].current_state = SPEND_KI_FOR_MOV;
    state_handlers[SPEND_KI_FOR_MOV].validate_input = validate_spend_ki_for_mov;
    state_handlers[SPEND_KI_FOR_MOV].process_action = process_spend_ki_for_mov_action;
    state_handlers[SPEND_KI_FOR_MOV].get_next_state = get_next_state_spend_ki_for_mov;
    
    // Setup DROP_ONE_DRAW_ONE state handler (Mulan)
    state_handlers[DROP_ONE_DRAW_ONE].current_state = DROP_ONE_DRAW_ONE;
    state_handlers[DROP_ONE_DRAW_ONE].validate_input = validate_drop_one_draw_one;
    state_handlers[DROP_ONE_DRAW_ONE].process_action = process_drop_one_draw_one_action;
    state_handlers[DROP_ONE_DRAW_ONE].get_next_state = get_next_state_drop_one_draw_one;
    
    // Setup PUT_TO_ANOTHER_SIDE state handler (Mulan)
    state_handlers[PUT_TO_ANOTHER_SIDE].current_state = PUT_TO_ANOTHER_SIDE;
    state_handlers[PUT_TO_ANOTHER_SIDE].validate_input = validate_put_to_another_side;
    state_handlers[PUT_TO_ANOTHER_SIDE].process_action = process_put_to_another_side_action;
    state_handlers[PUT_TO_ANOTHER_SIDE].get_next_state = get_next_state_put_to_another_side;
    
    // Setup CHOOSE_MOVE_NEARBY state handler (Mulan)
    state_handlers[CHOOSE_MOVE_NEARBY].current_state = CHOOSE_MOVE_NEARBY;
    state_handlers[CHOOSE_MOVE_NEARBY].validate_input = validate_choose_move_nearby;
    state_handlers[CHOOSE_MOVE_NEARBY].process_action = process_choose_move_nearby_action;
    state_handlers[CHOOSE_MOVE_NEARBY].get_next_state = get_next_state_choose_move_nearby;
    
    // Setup SPEND_ENERGY state handler (Match Girl)
    state_handlers[SPEND_ENERGY].current_state = SPEND_ENERGY;
    state_handlers[SPEND_ENERGY].validate_input = validate_spend_energy;
    state_handlers[SPEND_ENERGY].process_action = process_spend_energy_action;
    state_handlers[SPEND_ENERGY].get_next_state = get_next_state_spend_energy;
    
    // Setup SPEND_LIFE state handler (Match Girl)
    state_handlers[SPEND_LIFE].current_state = SPEND_LIFE;
    state_handlers[SPEND_LIFE].validate_input = validate_spend_life;
    state_handlers[SPEND_LIFE].process_action = process_spend_life_action;
    state_handlers[SPEND_LIFE].get_next_state = get_next_state_spend_life;
    
    // Setup RECYCLE_MATCH state handler (Match Girl)
    state_handlers[RECYCLE_MATCH].current_state = RECYCLE_MATCH;
    state_handlers[RECYCLE_MATCH].validate_input = validate_recycle_match;
    state_handlers[RECYCLE_MATCH].process_action = process_recycle_match_action;
    state_handlers[RECYCLE_MATCH].get_next_state = get_next_state_recycle_match;
    
    // Setup DROP_CARD state handler (Match Girl)
    state_handlers[DROP_CARD].current_state = DROP_CARD;
    state_handlers[DROP_CARD].validate_input = validate_drop_card;
    state_handlers[DROP_CARD].process_action = process_drop_card_action;
    state_handlers[DROP_CARD].get_next_state = get_next_state_drop_card;
    
    // Setup TRIGGER_COMBO state handler (Dorothy)
    state_handlers[TRIGGER_COMBO].current_state = TRIGGER_COMBO;
    state_handlers[TRIGGER_COMBO].validate_input = validate_trigger_combo;
    state_handlers[TRIGGER_COMBO].process_action = process_trigger_combo_action;
    state_handlers[TRIGGER_COMBO].get_next_state = get_next_state_trigger_combo;
    
    // Setup SPEND_COMBO state handler (Dorothy)
    state_handlers[SPEND_COMBO].current_state = SPEND_COMBO;
    state_handlers[SPEND_COMBO].validate_input = validate_spend_combo;
    state_handlers[SPEND_COMBO].process_action = process_spend_combo_action;
    state_handlers[SPEND_COMBO].get_next_state = get_next_state_spend_combo;
    
    // Setup GET_ULTRA state handler (Dorothy)
    state_handlers[GET_ULTRA].current_state = GET_ULTRA;
    state_handlers[GET_ULTRA].validate_input = validate_get_ultra;
    state_handlers[GET_ULTRA].process_action = process_get_ultra_action;
    state_handlers[GET_ULTRA].get_next_state = get_next_state_get_ultra;
    
    // Setup CHOOSE_TENTACLE_LOCATION state handler (Mermaid)
    state_handlers[CHOOSE_TENTACLE_LOCATION].current_state = CHOOSE_TENTACLE_LOCATION;
    state_handlers[CHOOSE_TENTACLE_LOCATION].validate_input = validate_choose_tentacle_location;
    state_handlers[CHOOSE_TENTACLE_LOCATION].process_action = process_choose_tentacle_location_action;
    state_handlers[CHOOSE_TENTACLE_LOCATION].get_next_state = get_next_state_choose_tentacle_location;
    
    // Setup MOVE_TO_TANTACLE state handler (Mermaid)
    state_handlers[MOVE_TO_TANTACLE].current_state = MOVE_TO_TANTACLE;
    state_handlers[MOVE_TO_TANTACLE].validate_input = validate_move_to_tantacle;
    state_handlers[MOVE_TO_TANTACLE].process_action = process_move_to_tantacle_action;
    state_handlers[MOVE_TO_TANTACLE].get_next_state = get_next_state_move_to_tantacle;
    
    // Setup CHOOSE_TANTACLE state handler (Mermaid)
    state_handlers[CHOOSE_TANTACLE].current_state = CHOOSE_TANTACLE;
    state_handlers[CHOOSE_TANTACLE].validate_input = validate_choose_tantacle;
    state_handlers[CHOOSE_TANTACLE].process_action = process_choose_tantacle_action;
    state_handlers[CHOOSE_TANTACLE].get_next_state = get_next_state_choose_tantacle;
    
    // Setup MOVE_TANTACLE state handler (Mermaid)
    state_handlers[MOVE_TANTACLE].current_state = MOVE_TANTACLE;
    state_handlers[MOVE_TANTACLE].validate_input = validate_move_tantacle;
    state_handlers[MOVE_TANTACLE].process_action = process_move_tantacle_action;
    state_handlers[MOVE_TANTACLE].get_next_state = get_next_state_move_tantacle;
    
    // Setup DROPCARD_MOVE_TANTACLE state handler (Mermaid)
    state_handlers[DROPCARD_MOVE_TANTACLE].current_state = DROPCARD_MOVE_TANTACLE;
    state_handlers[DROPCARD_MOVE_TANTACLE].validate_input = validate_dropcard_move_tantacle;
    state_handlers[DROPCARD_MOVE_TANTACLE].process_action = process_dropcard_move_tantacle_action;
    state_handlers[DROPCARD_MOVE_TANTACLE].get_next_state = get_next_state_dropcard_move_tantacle;
    
    // Setup APPEND_DESTINY_TOKEN state handler (Scheherazade)
    state_handlers[APPEND_DESTINY_TOKEN].current_state = APPEND_DESTINY_TOKEN;
    state_handlers[APPEND_DESTINY_TOKEN].validate_input = validate_append_destiny_token;
    state_handlers[APPEND_DESTINY_TOKEN].process_action = process_append_destiny_token_action;
    state_handlers[APPEND_DESTINY_TOKEN].get_next_state = get_next_state_append_destiny_token;
    
    // Setup FLIP_TOKEN_TO_RED state handler (Scheherazade)
    state_handlers[FLIP_TOKEN_TO_RED].current_state = FLIP_TOKEN_TO_RED;
    state_handlers[FLIP_TOKEN_TO_RED].validate_input = validate_flip_token_to_red;
    state_handlers[FLIP_TOKEN_TO_RED].process_action = process_flip_token_to_red_action;
    state_handlers[FLIP_TOKEN_TO_RED].get_next_state = get_next_state_flip_token_to_red;
    
    // Setup CHOOSE_TOKEN state handler (Scheherazade)
    state_handlers[CHOOSE_TOKEN].current_state = CHOOSE_TOKEN;
    state_handlers[CHOOSE_TOKEN].validate_input = validate_choose_token;
    state_handlers[CHOOSE_TOKEN].process_action = process_choose_token_action;
    state_handlers[CHOOSE_TOKEN].get_next_state = get_next_state_choose_token;
    
    // Setup TOKEN_GOAL state handler (Scheherazade)
    state_handlers[TOKEN_GOAL].current_state = TOKEN_GOAL;
    state_handlers[TOKEN_GOAL].validate_input = validate_token_goal;
    state_handlers[TOKEN_GOAL].process_action = process_token_goal_action;
    state_handlers[TOKEN_GOAL].get_next_state = get_next_state_token_goal;
    
    // Setup SET_TARGET_LOCATE_TO_NEARBY state handler (Scheherazade)
    state_handlers[SET_TARGET_LOCATE_TO_NEARBY].current_state = SET_TARGET_LOCATE_TO_NEARBY;
    state_handlers[SET_TARGET_LOCATE_TO_NEARBY].validate_input = validate_set_target_locate_to_nearby;
    state_handlers[SET_TARGET_LOCATE_TO_NEARBY].process_action = process_set_target_locate_to_nearby_action;
    state_handlers[SET_TARGET_LOCATE_TO_NEARBY].get_next_state = get_next_state_set_target_locate_to_nearby;
    
    // Setup SEND_CARD state handler (Scheherazade)
    state_handlers[SEND_CARD].current_state = SEND_CARD;
    state_handlers[SEND_CARD].validate_input = validate_send_card;
    state_handlers[SEND_CARD].process_action = process_send_card_action;
    state_handlers[SEND_CARD].get_next_state = get_next_state_send_card;
    
    // Setup CHOOSE_MOVE_DIS state handler (General)
    state_handlers[CHOOSE_MOVE_DIS].current_state = CHOOSE_MOVE_DIS;
    state_handlers[CHOOSE_MOVE_DIS].validate_input = validate_choose_move_dis;
    state_handlers[CHOOSE_MOVE_DIS].process_action = process_choose_move_dis_action;
    state_handlers[CHOOSE_MOVE_DIS].get_next_state = get_next_state_choose_move_dis;
    
    log_engine("State machine initialized with ALL 56 states: Sleeping Beauty, Alice, Kaguya, Mulan, Match Girl, Dorothy, Mermaid, Scheherazade, and General states");
}

// ========== CHOOSE_MOVE State Implementation ==========

bool validate_choose_move(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* move = (int32_t*)input_data;
    return (*move >= 0 && *move <= 10);
}

void process_choose_move_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* move = (int32_t*)input_data;
    log_engine("DEBUG: Received input_data at address %p", input_data);
    log_engine("DEBUG: Raw bytes: %02x %02x %02x %02x",
               ((unsigned char*)input_data)[0], ((unsigned char*)input_data)[1],
               ((unsigned char*)input_data)[2], ((unsigned char*)input_data)[3]);
    log_engine("DEBUG: Interpreted as int32_t: %d", *move);
    log_engine("Processing CHOOSE_MOVE action: %d", *move);
    
    // Store the move choice for next state determination
    // The actual processing happens in get_next_state
}

enum state get_next_state_choose_move(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVE;
    
    int32_t* move = (int32_t*)input_data;
    log_engine("DEBUG: get_next_state_choose_move received value: %d", *move);
    
    switch(*move) {
        case 0: return REMOVE_HG;      // Focus
        case 1: return USE_ATK;        // Use attack card
        case 2: return USE_DEF;        // Use defense card
        case 3: return USE_MOV;        // Use move card
        case 4: return USE_SKILL;      // Use skill card
        case 5: return CHOOSE_SPECIAL_CARD; // Use special card
        case 6: return BUY_CARD_TYPE;  // Buy card
        case 7: return USE_METAMORPHOSIS; // Metamorphosis
        case 8: // Character special move - depends on character
            // TODO: Implement character-specific states
            return CHOOSE_MOVE;
        case 9: return USE_POSION;     // Use poison (Snow White)
        case 10: // End turn
            next_turn();
            return CHOOSE_MOVE;
        default:
            return CHOOSE_MOVE;
    }
}

// ========== USE_ATK State Implementation ==========

bool validate_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_ATK (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's an attack card (1-based array access)
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_ATTACK && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not an attack or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_atk_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping attack card usage");
        
        // Check if we accumulated attack and if there's an enemy in range
        if (g->nowATK > 0) {
            int target_player_id = 1 - g->now_turn_player_id; // Always target opponent
            
            // Check if target is in range
            if (is_target_in_range(g, target_player_id)) {
                // Execute attack directly
                player* target = &g->players[target_player_id];
                log_engine("Enemy in range - applying damage: ATK %d vs DEF %d", g->nowATK, target->defense);
                
                // Calculate and apply damage
                int final_damage = calculate_final_damage(g->nowATK, target->defense);
                g->totalDamage = final_damage;
                
                if (final_damage > 0) {
                    apply_damage_to_player(g, target_player_id, final_damage);
                } else {
                    log_engine("Attack blocked by defense, no damage dealt");
                }
                
                // Reset attack and defense values after combat
                g->nowATK = 0;
                target->defense = 0; // Defense is consumed after being used
                
                log_engine("Combat resolved - damage: %d, target life: %d", final_damage, target->life);
                
                // Check for game end condition
                check_game_end_condition();
            } else {
                log_engine("No enemy in attack range - attack cancelled");
                g->nowATK = 0; // Reset attack since no valid target
            }
        }
        return;
    }
    
    // Get card from hand (1-based array access)
    int32_t card_id = current_player->hand.array[*card_index];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using attack card %d: %d", card_id, current_player->energy);
    
    // Add to attack value
    g->nowATK += get_card_attack_value_real(card_id);
    
    // Move card from hand to usecards
    pushbackVector(&current_player->usecards, card_id);
    
    // Remove from hand (1-based: shift elements from card_index position)
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Energy system integration for attack cards
    uint8_t card_value = get_card_level(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration added for attack card - energy gained from card value: %d", card_value);
    
    log_engine("Used attack card %d, total ATK: %d", card_id, g->nowATK);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using attack card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return USE_ATK;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // If player explicitly stops using attack cards
    if (*card_index == 0) {
        // Player chose to stop using attack cards
        // Combat is already resolved in process_use_atk_action, so return to main menu
        return CHOOSE_MOVE;
    }
    
// Removed commented-out auto-exit logic for clarity and maintainability.
    
    // Continue using attack cards
    return USE_ATK;
}

// ========== USE_DEF State Implementation ==========

bool validate_use_def(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_DEF (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a defense card
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_DEFENSE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a defense or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_def_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping defense card usage");
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using defense card %d: %d", card_id, current_player->energy);
    
    // 檢查是否為Alice防禦技能 (ID: 50, 51, 52)
    if (current_player->character == 0 && (card_id == 50 || card_id == 51 || card_id == 52)) {
        log_engine("Detected Alice defense skill card %d, routing to REMOVE_HG state", card_id);
        
        // 設置nowUsingCardID以供REMOVE_HG狀態使用
        g->nowUsingCardID = card_id;
        
        // 從手牌移除防禦技能牌
        pushbackVector(&current_player->usecards, card_id);
        for (int i = *card_index; i < current_player->hand.SIZE; i++) {
            current_player->hand.array[i] = current_player->hand.array[i + 1];
        }
        current_player->hand.SIZE--;
        
        // 轉換到REMOVE_HG狀態
        g->status = REMOVE_HG;
        log_engine("State changed to REMOVE_HG for Alice defense skill processing");
        return;
    }
    
    // 原有的一般防禦技能處理邏輯
    g->nowDEF += get_card_defense_value_real(card_id);
    current_player->defense += get_card_defense_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // DEBUG: Log if energy functions are being called
    log_engine("DEBUG: About to call energy functions for defense card");
    
    // Energy system integration for defense cards - BUG FIX
    uint8_t card_value = get_card_level(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration FIXED - energy gained from card value: %d", card_value);
    
    log_engine("Used defense card %d, total DEF: %d, total energy: %d", card_id, g->nowDEF, current_player->energy);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using defense card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_def(game* g, void* input_data) {
    if (!g || !input_data) return USE_DEF;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // If player explicitly stops using defense cards
    if (*card_index == 0) {
        return CHOOSE_MOVE;
    }
    
    // // Auto-exit if no defense cards available in hand
    // bool has_defense_cards = false;
    // for (int i = 1; i <= current_player->hand.SIZE; i++) {
    //     int32_t card_id = current_player->hand.array[i];
    //     card_type type = get_card_type(card_id);
    //     if (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL) {
    //         has_defense_cards = true;
    //         break;
    //     }
    // }
    
    // if (!has_defense_cards) {
    //     log_engine("Auto-exiting USE_DEF: no defense cards available in hand (size: %d)", current_player->hand.SIZE);
    //     return CHOOSE_MOVE;
    // }
    
    return USE_DEF;
}

// ========== USE_MOV State Implementation ==========

bool validate_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_MOV (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a move card
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_MOVE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a move or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_mov_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping move card usage");
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using move card %d: %d", card_id, current_player->energy);
    
    g->nowMOV += get_card_move_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Energy system integration for move cards
    uint8_t card_value = get_card_level(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration added for move card - energy gained from card value: %d", card_value);
    
    log_engine("Used move card %d, total MOV: %d", card_id, g->nowMOV);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using move card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return USE_MOV;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // If player explicitly stops using move cards
    if (*card_index == 0) {
        // Check if movement direction selection is needed
        if (g->nowMOV > 0) {
            // Player has movement points, need to choose direction
            return CHOOSE_MOVING_DIR;
        } else {
            // No movement points, return to main menu
            return CHOOSE_MOVE;
        }
    }
    
    // // Auto-exit if no move cards available in hand
    // bool has_move_cards = false;
    // for (int i = 1; i <= current_player->hand.SIZE; i++) {
    //     int32_t card_id = current_player->hand.array[i];
    //     card_type type = get_card_type(card_id);
    //     if (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL) {
    //         has_move_cards = true;
    //         break;
    //     }
    // }
    
    // if (!has_move_cards) {
    //     log_engine("Auto-exiting USE_MOV: no move cards available in hand (size: %d)", current_player->hand.SIZE);
    //     // Still need to check if movement is required
    //     if (g->nowMOV > 0) {
    //         return CHOOSE_MOVING_DIR;
    //     } else {
    //         return CHOOSE_MOVE;
    //     }
    // }
    
    return USE_MOV;
}

// ========== USE_SKILL State Implementation ==========

bool validate_use_skill(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    // Total skill cards = attackSkill + defenseSkill + moveSkill
    int total_skill_cards = current_player->attackSkill.SIZE + 
                           current_player->defenseSkill.SIZE + 
                           current_player->moveSkill.SIZE;
    
    if (*card_index < 1 || *card_index > total_skill_cards) {
        log_engine("Invalid skill card index %d (total skill cards: %d)", *card_index, total_skill_cards);
        return false;
    }
    card_type skillcard=get_card_type(current_player->hand.array[*card_index]);
    if (skillcard != 5 && skillcard != 6 && skillcard != 7) {
        log_engine("Card ID %d is not a skill or general card (type: %d)", current_player->hand.array[*card_index], skillcard);
        return false;
    }
    //check if have needed type of basic card
    if( skillcard == 5 ){
        for(int i = 1; i <= current_player->hand.SIZE; i++) {
            int32_t card_id = current_player->hand.array[i];
            card_type type = get_card_type(card_id);
            if (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL) {
                return true; // Found a valid attack card
            }
        }
    }
    else if( skillcard == 6 ){
        for(int i = 1; i <= current_player->hand.SIZE; i++) {
            int32_t card_id = current_player->hand.array[i];
            card_type type = get_card_type(card_id);
            if (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL) {
                return true; // Found a valid defense card
            }
        }
    }
    else if( skillcard == 7 ){
        for(int i = 1; i <= current_player->hand.SIZE; i++) {
            int32_t card_id = current_player->hand.array[i];
            card_type type = get_card_type(card_id);
            if (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL) {
                return true; // Found a valid move card
            }
        }
    }
    
    log_engine("No valid basic card found for skill usage (skill type: %d)", skillcard);
    return false; // No valid basic card found for skill usage
}

void process_use_skill_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Should not be 0 here, stopping skill card usage");
        return;
    }
    
    // Get card ID from hand
    int32_t card_id = -1;
    if(current_player->hand.SIZE > 0) card_id = current_player->hand.array[*card_index];
    
    if (card_id != -1) {
        // First, add skill card to usecards (this makes it the "previous card" for effects)
        pushbackVector(&current_player->usecards, card_id);
        
        // Remove from hand
        eraseVector(&current_player->hand, *card_index);
        
        // Update nowUsingCardID (store for USEBASIC state)
        g->nowUsingCardID = card_id;
        
        // 輝夜姬特殊處理：檢查是否為防禦技能卡片並直接執行
        if (current_player->character == 5) { // 輝夜姬
            // 檢查是否為防禦技能卡片 (111-113)
            if (card_id >= 111 && card_id <= 113) {
                card_effect_result result;
                int target_id = 1 - g->now_turn_player_id; // 假設1v1模式
                
                result = execute_card_effect(g, g->now_turn_player_id, card_id, target_id, NULL);
                if (result.success) {
                    log_engine("Kaguya defense skill %d executed immediately", card_id);
                    
                    // 特殊狀態轉換處理
                    if (card_id == 112) { // 躁動血性
                        // 躁動血性需要等待回合開始觸發，這裡只是設置標記
                        log_engine("Restless bloodlust activated, will trigger at turn start");
                    }
                } else {
                    log_engine("Failed to execute Kaguya defense skill %d: %s",
                              card_id, result.error_message ? result.error_message : "Unknown error");
                }
            }
        }
        
        // DEBUG: Log skill card selection (effect execution delayed to USEBASIC for most skills)
        log_engine("DEBUG: Skill card %d selected in USE_SKILL state, waiting for basic card requirement", card_id);
        
        log_engine("Skill card ID %d used from hand", card_id);
    }
}

enum state get_next_state_use_skill(game* g, void* input_data) {
    if (!g || !input_data) return USE_SKILL;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        return CHOOSE_MOVE;
    }
    
    // Check if Match Girl used a skill that requires special state transitions
    if (current_player->character == 7) { // Match Girl
        // Get the skill card ID being used
        int32_t skill_card_id = g->nowUsingCardID;
        
        // We need to check what basic card type was selected to determine the next state
        // This will be determined based on the selected basic card in USEBASIC state
        // For now, Match Girl follows normal flow to USEBASIC where the decision is made
        log_engine("Match Girl skill %d selected, proceeding to basic card selection", skill_card_id);
        return USEBASIC;
    }
    
    // 檢查是否為睡美人且可以使用放血療法（需要基本牌時）
    if (current_player->character == 2 && sleepingBeauty_can_use_bloodletting_therapy(g, g->now_turn_player_id)) {
        log_engine("Sleeping Beauty can use bloodletting therapy, transitioning to LOST_LIFE_FOR_USESKILL");
        return LOST_LIFE_FOR_USESKILL;
    }
    
    // DEBUG: Log proper state transition
    log_engine("DEBUG: Transitioning from USE_SKILL to USEBASIC - skill effect will execute after basic card validation");
    log_engine("DEBUG: Current nowUsingCardID: %d", g->nowUsingCardID);
    
    return USEBASIC;
}

// ========== BUY_CARD_TYPE State Implementation ==========

bool validate_buy_card_type(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_type = (int32_t*)input_data;
    
    // Valid card types: -3 to -1 for skill cards, 1-10 for basic cards, 0 for cancel
    return ((*card_type >= -3 && *card_type <= -1) || 
            (*card_type >= 1 && *card_type <= 10) || 
            (*card_type == 0));
}

void process_buy_card_type_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    // Remove first_action_of_turn reference - not in architecture
    
    int32_t* card_type = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_type == 0) {
        log_engine("Canceling card purchase");
        return;
    }
    
    log_engine("Processing BUY_CARD_TYPE action: type %d", *card_type);
    
    // Handle basic card purchase (1-10)
    if (*card_type >= 1 && *card_type <= 10) {
        int type_index, level_index;
        
        // Map card_type to deck indices
        if (*card_type >= 1 && *card_type <= 3) {
            // Attack cards: 1=LV1, 2=LV2, 3=LV3
            type_index = 0; // Attack
            level_index = *card_type - 1;
        } else if (*card_type >= 4 && *card_type <= 6) {
            // Defense cards: 4=LV1, 5=LV2, 6=LV3
            type_index = 1; // Defense
            level_index = *card_type - 4;
        } else if (*card_type >= 7 && *card_type <= 9) {
            // Move cards: 7=LV1, 8=LV2, 9=LV3
            type_index = 2; // Move
            level_index = *card_type - 7;
        } else if (*card_type == 10) {
            // General card
            type_index = 3; // General
            level_index = 0; // Only level 1
        } else {
            log_engine("Invalid basic card type: %d", *card_type);
            return;
        }
        
        if (g->basicBuyDeck[type_index][level_index].SIZE > 0) {
            // Get the card from the buy deck
            int32_t bought_card = g->basicBuyDeck[type_index][level_index].array[g->basicBuyDeck[type_index][level_index].SIZE - 1];
            g->basicBuyDeck[type_index][level_index].SIZE--;
            
            // Add to player's graveyard (common practice in deck builders)
            pushbackVector(&current_player->graveyard, bought_card);
            
            log_engine("Bought card ID %d (input %d), added to graveyard", bought_card, *card_type);
        } else {
            log_engine("No cards available for type %d (basicBuyDeck[%d][%d] is empty)", *card_type, type_index, level_index);
        }
    }
    // Handle skill card purchase (-3 to -1)
    else if (*card_type >= -3 && *card_type <= -1) {
        switch (*card_type)  // Using switch for clarity
        {   
        case -1: // Attack skill
            if(g->players[g->now_turn_player_id].attackSkill.SIZE > 0) {
                int32_t bought_card = popup_vector(&g->players[g->now_turn_player_id].attackSkill);
                pushbackVector(&current_player->graveyard, bought_card);
                log_engine("Bought attack skill card ID %d, added to graveyard", bought_card);
            } else {
                log_engine("No attack skill cards available");
            }
            break;
        case -2: // Defense skill
            if(g->players[g->now_turn_player_id].defenseSkill.SIZE > 0) {
                int32_t bought_card = popup_vector(&g->players[g->now_turn_player_id].defenseSkill);
                pushbackVector(&current_player->graveyard, bought_card);
                log_engine("Bought defense skill card ID %d, added to graveyard", bought_card);
            } else {
                log_engine("No defense skill cards available");
            }
            break;
        case -3: // Move skill
            if(g->players[g->now_turn_player_id].moveSkill.SIZE > 0) {
                int32_t bought_card = popup_vector(&g->players[g->now_turn_player_id].moveSkill);
                pushbackVector(&current_player->graveyard, bought_card);
                log_engine("Bought move skill card ID %d, added to graveyard", bought_card);
            } else {
                log_engine("No move skill cards available");
            }
            break;
        default:
            break;
        }
    }
}

enum state get_next_state_buy_card_type(game* g, void* input_data) {
    if (!g || !input_data) return BUY_CARD_TYPE;
    
    int32_t* card_type = (int32_t*)input_data;
    
    if (*card_type == 0) {
        // Cancel purchase, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After buying a card, return to main menu
    return CHOOSE_MOVE;
}

// ========== REMOVE_HG State Implementation (Focus Function) ==========

bool validate_remove_hg(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means cancel
    
    // 檢查是否為Alice防禦技能的REMOVE_HG操作
    if (current_player->character == 0 && (g->nowUsingCardID == 50 || g->nowUsingCardID == 51 || g->nowUsingCardID == 52)) {
        log_engine("Validating Alice defense skill REMOVE_HG operation");
        
        if (*card_index > 0) {
            // Positive: remove from hand (1-based index)
            if (*card_index > (int32_t)current_player->hand.SIZE) {
                log_engine("Invalid hand index %d, hand size: %d", *card_index, current_player->hand.SIZE);
                return false;
            }
            // 檢查是否為基本牌
            int32_t card_id = current_player->hand.array[*card_index - 1];
            extern int alice_is_basic_card(int card_id);
            if (!alice_is_basic_card(card_id)) {
                log_engine("Card %d is not a basic card, Alice defense skill can only remove basic cards", card_id);
                return false;
            }
            return true;
        } else {
            // Negative: remove from graveyard (1-based index)
            int graveyard_index = -(*card_index);
            if (graveyard_index > (int32_t)current_player->graveyard.SIZE) {
                log_engine("Invalid graveyard index %d, graveyard size: %d", graveyard_index, current_player->graveyard.SIZE);
                return false;
            }
            // 檢查是否為基本牌
            int32_t card_id = current_player->graveyard.array[graveyard_index - 1];
            extern int alice_is_basic_card(int card_id);
            if (!alice_is_basic_card(card_id)) {
                log_engine("Card %d is not a basic card, Alice defense skill can only remove basic cards", card_id);
                return false;
            }
            return true;
        }
    }
    
    // 原有的一般Focus操作驗證邏輯
    // Check if this is the first action of the turn - Focus can only be used as first action
    // Remove first_action_of_turn check - not in architecture
    if (false) { // Always skip this block
        log_engine("Focus operation rejected: not the first action of the turn");
        return false;
    }
    
    if (*card_index > 0) {
        // Positive: remove from hand (1-based index)
        return (*card_index <= (int32_t)current_player->hand.SIZE);
    } else {
        // Negative: remove from graveyard (1-based index)
        int graveyard_index = -(*card_index);
        return (graveyard_index <= (int32_t)current_player->graveyard.SIZE);
    }
}

void process_remove_hg_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        // 檢查是否為Alice防禦技能的取消操作
        if (current_player->character == 0 && (g->nowUsingCardID == 50 || g->nowUsingCardID == 51 || g->nowUsingCardID == 52)) {
            log_engine("Canceling Alice defense skill action");
            // 應用防禦值但不執行基本牌庫操作
            g->nowDEF += get_card_defense_value_real(g->nowUsingCardID);
            current_player->defense += get_card_defense_value_real(g->nowUsingCardID);
            log_engine("Applied defense value %d from Alice defense skill %d", get_card_defense_value_real(g->nowUsingCardID), g->nowUsingCardID);
        } else {
            log_engine("Canceling Focus action");
        }
        return;
    }
    
    // 檢查是否為Alice防禦技能的REMOVE_HG操作
    if (current_player->character == 0 && (g->nowUsingCardID == 50 || g->nowUsingCardID == 51 || g->nowUsingCardID == 52)) {
        log_engine("Processing Alice defense skill REMOVE_HG action: index %d, skill card ID %d", *card_index, g->nowUsingCardID);
        
        int32_t removed_card = 0;
        
        if (*card_index > 0) {
            // Remove from hand (positive index, 1-based)
            int hand_index = *card_index - 1; // Convert to 0-based
            removed_card = current_player->hand.array[hand_index];
            
            // Shift remaining cards down
            for (int i = hand_index; i < (int)current_player->hand.SIZE - 1; i++) {
                current_player->hand.array[i] = current_player->hand.array[i + 1];
            }
            current_player->hand.SIZE--;
            
            log_engine("Alice defense skill removed card ID %d from hand", removed_card);
        } else {
            // Remove from graveyard (negative index, 1-based)
            int graveyard_index = (-(*card_index)) - 1; // Convert to 0-based
            removed_card = current_player->graveyard.array[graveyard_index];
            
            // Shift remaining cards down
            for (int i = graveyard_index; i < (int)current_player->graveyard.SIZE - 1; i++) {
                current_player->graveyard.array[i] = current_player->graveyard.array[i + 1];
            }
            current_player->graveyard.SIZE--;
            
            log_engine("Alice defense skill removed card ID %d from graveyard", removed_card);
        }
        
        // 應用防禦值
        g->nowDEF += get_card_defense_value_real(g->nowUsingCardID);
        current_player->defense += get_card_defense_value_real(g->nowUsingCardID);
        log_engine("Applied defense value %d from Alice defense skill %d", get_card_defense_value_real(g->nowUsingCardID), g->nowUsingCardID);
        
        // 執行Alice防禦技能的基本牌庫操作
        extern void alice_defense_skill_basic_deck_operation(game* g, int player_id, int32_t skill_card_id);
        alice_defense_skill_basic_deck_operation(g, g->now_turn_player_id, g->nowUsingCardID);
        
        // 檢查是否需要轉換到TAKE_TO_HAND狀態（仙境降臨）
        if (g->nowUsingCardID == 52) { // 假設52是仙境降臨的ID
            // 仙境降臨特殊效果：get card instead put it from graveyards
            // 設置nowUsingCardID為剛移除的基本牌（如果有的話）
            if (removed_card > 0 && alice_is_basic_card(removed_card)) {
                g->nowUsingCardID = removed_card;
                log_engine("Alice wonderland arrival: setting nowUsingCardID to removed card %d for TAKE_TO_HAND", removed_card);
                g->status = TAKE_TO_HAND;
                log_engine("Alice wonderland arrival: transitioning to TAKE_TO_HAND state");
                return;
            } else {
                log_engine("Alice wonderland arrival: no basic card removed, skipping TAKE_TO_HAND");
            }
        }
        
        return;
    }
    
    // 原有的一般Focus操作處理邏輯
    log_engine("Processing REMOVE_HG (Focus) action: index %d", *card_index);
    
    if (*card_index > 0) {
        // Remove from hand (positive index, 1-based)
        int hand_index = *card_index - 1; // Convert to 0-based
        int32_t removed_card = current_player->hand.array[hand_index];
        
        // Shift remaining cards down
        for (int i = hand_index; i < (int)current_player->hand.SIZE - 1; i++) {
            current_player->hand.array[i] = current_player->hand.array[i + 1];
        }
        current_player->hand.SIZE--;
        
        log_engine("Focused (removed) card ID %d from hand", removed_card);
    } else {
        // Remove from graveyard (negative index, 1-based)
        int graveyard_index = (-(*card_index)) - 1; // Convert to 0-based
        int32_t removed_card = current_player->graveyard.array[graveyard_index];
        
        // Shift remaining cards down
        for (int i = graveyard_index; i < (int)current_player->graveyard.SIZE - 1; i++) {
            current_player->graveyard.array[i] = current_player->graveyard.array[i + 1];
        }
        current_player->graveyard.SIZE--;
        
        log_engine("Focused (removed) card ID %d from graveyard", removed_card);
    }
}

enum state get_next_state_remove_hg(game* g, void* input_data) {
    if (!g || !input_data) return REMOVE_HG;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Cancel, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After successfully focusing a card, end the turn and switch to next player
    next_turn();
    
    // Return CHOOSE_MOVE state for the next player
    return CHOOSE_MOVE;
}

// ========== Position System Helper Functions ==========

// Convert linear coordinates to 1D grid position (1-9)
int coordinates_to_position(uint8_t x, uint8_t y) {
    return x + 1; // Linear grid: x=0 is position 1, x=1 is position 2, etc.
}

// Note: position_to_coordinates and calculate_distance removed as unused

// Check if a position is valid (within bounds)
bool is_valid_position(uint8_t x, uint8_t y) {
    return (x <= 8 && y == 0); // Linear grid: x=0-8, y always 0 for 1v1 mode
}

// ========== CHOOSE_MOVING_DIR State Implementation ==========

bool validate_choose_moving_dir(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* direction = (int8_t*)input_data;
    // Valid directions: 0 (left) or 1 (right)
    if (*direction != 0 && *direction != 1) return false;
    
    // Check if the move would result in collision with opponent
    player* current_player = &g->players[g->now_turn_player_id];
    player* opponent = &g->players[1 - g->now_turn_player_id];
    
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    
    // Calculate final position after movement
    for (int i = 0; i < g->nowMOV; i++) {
        if (*direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
            } else {
                break; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
            } else {
                break; // Can't move further right
            }
        }
    }
    
    // Check if final position would collide with opponent
    if (opponent->locate[0] == new_x && opponent->locate[1] == new_y) {
        log_engine("Move direction %d blocked: target position (%d,%d) occupied by opponent", 
                   *direction, new_x, new_y);
        return false;
    }
    
    return true;
}

void process_choose_moving_dir_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* direction = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    log_engine("Processing CHOOSE_MOVING_DIR action: direction %d, MOV: %d", *direction, g->nowMOV);
    
    // Calculate new position based on direction and movement points
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    int moves_made = 0;
    
    // Move based on direction and available movement points
    for (int i = 0; i < g->nowMOV; i++) {
        if (*direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
                moves_made++;
            } else {
                log_engine("Can't move further left from position (%d,%d)", new_x, new_y);
                break; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
                moves_made++;
            } else {
                log_engine("Can't move further right from position (%d,%d)", new_x, new_y);
                break; // Can't move further right
            }
        }
    }
    
    // Update position (validation already confirmed this is safe)
    current_player->locate[0] = new_x;
    current_player->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(current_x, current_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    if (moves_made > 0) {
        log_engine("Player %d moved from position %d (%d,%d) to position %d (%d,%d), used %d/%d MOV", 
                  g->now_turn_player_id, old_pos, current_x, current_y, new_pos, new_x, new_y, moves_made, g->nowMOV);
    } else {
        log_engine("Player %d couldn't move from position %d (%d,%d) - blocked by boundary", 
                  g->now_turn_player_id, old_pos, current_x, current_y);
    }
    
    // Reset movement points after using them
    g->nowMOV = 0;
}

enum state get_next_state_choose_moving_dir(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVING_DIR;
    
    // After processing movement, return to main menu
    return CHOOSE_MOVE;
}

// ========== USEBASIC State Implementation ==========

bool validate_usebasic(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Should not be 0 here");
        return false;
    }

    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USEBASIC (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a basic card
    int32_t card_id = current_player->hand.array[*card_index];
    card_type type = get_card_type(card_id);
    card_type type_ref = get_card_type(g->nowUsingCardID);
    
    // DEBUG: Log validation attempt before combo execution
    log_engine("DEBUG: USEBASIC validation - checking basic card requirement before executing combo");
    log_engine("DEBUG: Basic card %d (type %d) vs skill card %d (type %d)",
               card_id, type, g->nowUsingCardID, type_ref);
    
    if (type != type_ref - 4 && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a %d or general card (type: %d)", card_id, type_ref, type);
        return false;
    }
    
    return true;
}
void process_usebasic_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index < 0) {
        log_engine("Invalid card index %d for basic card usage", *card_index);
        return;
    }
    
    int32_t basic_card_id = current_player->hand.array[*card_index];
    int32_t skill_card_id = g->nowUsingCardID;
    g->nowUsingCardID = basic_card_id; 
    
    if (basic_card_id != -1) {
        // DEBUG: Log skill+basic combo execution
        log_engine("DEBUG: Executing skill+basic combo: skill %d + basic %d", skill_card_id, basic_card_id);
        
        // DEBUG: Log basic card details for O value verification
        int basic_o_value = calculate_o_value(basic_card_id);
        log_engine("DEBUG: Basic card %d O value: %d", basic_card_id, basic_o_value);
        
        // Add basic card to usecards
        pushbackVector(&current_player->usecards, basic_card_id);
        
        // Remove basic card from hand
        eraseVector(&current_player->hand, *card_index);
        
        // Execute skill card effect first (the main effect)
        card_effect_result skill_result = execute_card_effect(g, g->now_turn_player_id, skill_card_id,
                                                            1 - g->now_turn_player_id, NULL);
        
        if (skill_result.success) {
            log_engine("Skill card ID %d executed successfully: %d damage, %d healing, %d energy consumed",
                       skill_card_id, skill_result.damage_dealt, skill_result.healing_done, skill_result.energy_consumed);
            
            // Execute basic card effect as requirement fulfillment
            use_basic_card_with_energy(g, g->now_turn_player_id, basic_card_id);
            log_engine("Basic card ID %d used as skill requirement", basic_card_id);
            
        } else {
            log_engine("Skill card execution failed: %s", skill_result.error_message ? skill_result.error_message : "Unknown error");
            // Note: Basic card still consumed even if skill fails (design decision)
        }
        
        // Reset nowUsingCardID after combo execution
        g->nowUsingCardID = -1;
    }
}
enum state get_next_state_usebasic(game* g, void* input_data) {
    if (!g || !input_data) return USEBASIC;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if Snow White used a move skill that requires CHOOSE_MOVE_NEARBY
    if (current_player->character == 1) { // Snow White
        int32_t used_card_id = g->nowUsingCardID;
        
        // Check if this is one of Snow White's move skills (破碎的幻想/現實/命運)
        if (used_card_id == 29 || used_card_id == 30 || used_card_id == 31) {
            log_engine("Snow White move skill %d used, transitioning to CHOOSE_MOVE_NEARBY", used_card_id);
            return CHOOSE_MOVE_NEARBY;
        }
    }
    
    // Check if Mermaid used a skill that requires special state transitions
    if (current_player->character == 6) { // Mermaid
        int32_t used_card_id = g->nowUsingCardID;
        
        // Attack skills: Place tentacle → CHOOSE_TENTACLE_LOCATION
        if (used_card_id >= 55 && used_card_id <= 57) { // Mermaid attack skills (海妖的召喚/歌聲/尖嘯)
            log_engine("Mermaid attack skill %d used, transitioning to CHOOSE_TENTACLE_LOCATION", used_card_id);
            return CHOOSE_TENTACLE_LOCATION;
        }
        // Defense skills: Move to tentacle → MOVE_TO_TANTACLE
        else if (used_card_id >= 58 && used_card_id <= 60) { // Mermaid defense skills (海潮屏障/深海庇護/潮汐護盾)
            log_engine("Mermaid defense skill %d used, transitioning to MOVE_TO_TANTACLE", used_card_id);
            return MOVE_TO_TANTACLE;
        }
        // Move skills: Control tentacle → CHOOSE_TANTACLE
        else if (used_card_id >= 61 && used_card_id <= 63) { // Mermaid move skills (潮流控制/海流操縱/深淵召喚)
            log_engine("Mermaid move skill %d used, transitioning to CHOOSE_TANTACLE", used_card_id);
            return CHOOSE_TANTACLE;
        }
    }
    
    // Check if Match Girl used a skill that requires special state transitions based on basic card type
    if (current_player->character == 7) { // Match Girl
        // Get the basic card that was used to fuel the skill
        int32_t basic_card_index = *card_index;
        if (basic_card_index > 0 && basic_card_index <= current_player->hand.SIZE) {
            int32_t basic_card_id = current_player->hand.array[basic_card_index - 1];
            card_type basic_card_type = get_card_type(basic_card_id);
            
            log_engine("Match Girl using basic card ID %d (type %d) for skill enhancement", basic_card_id, basic_card_type);
            
            // Attack cards → SPEND_ENERGY (energy enhancement)
            if (basic_card_type == CARD_TYPE_ATTACK) {
                log_engine("Match Girl attack card used, transitioning to SPEND_ENERGY");
                return SPEND_ENERGY;
            }
            // Defense cards → SPEND_LIFE (life to draw cards)
            else if (basic_card_type == CARD_TYPE_DEFENSE) {
                log_engine("Match Girl defense card used, transitioning to SPEND_LIFE");
                return SPEND_LIFE;
            }
            // Movement cards → RECYCLE_MATCH (match recycling)
            else if (basic_card_type == CARD_TYPE_MOVE) {
                log_engine("Match Girl movement card used, transitioning to RECYCLE_MATCH");
                return RECYCLE_MATCH;
            }
            // General cards → default behavior
            else {
                log_engine("Match Girl general card used, using default transition");
            }
        }
    }
    
    // Other special cases could be added here
    
    // Default return to main menu
    return CHOOSE_MOVE;
}
// ========== USE_METAMORPHOSIS State Implementation ==========
bool validate_use_metamorphosis(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* metamorphosis_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if metamorphosis index is valid (0-based)
    if (*metamorphosis_index < 0 || *metamorphosis_index >= current_player->metamorphosis.SIZE) {
        log_engine("Invalid metamorphosis index %d for P%d (metamorphosis count: %d)", 
                   *metamorphosis_index, g->now_turn_player_id, current_player->metamorphosis.SIZE);
        return false;
    }
    
    return true;
}
void process_use_metamorphosis_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* metamorphosis_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    uint8_t player_id = g->now_turn_player_id;
    
    // Get the metamorphosis card ID
    int32_t card_id = current_player->metamorphosis.array[*metamorphosis_index];
    
    log_engine("Processing USE_METAMORPHOSIS action for P%d, index %d, card_id %d",
               player_id, *metamorphosis_index, card_id);
    
    // Check if this is a Red Hood player and the card is Onboard Cache (138)
    if (current_player->character == 0 && card_id == 138) {
        // 板載緩存邏輯
        int save_slot = redHood_find_cache_slot_for_metamorphosis(player_id, *metamorphosis_index);
        
        if (save_slot == -1) {
            // 第一次使用，分配新槽位
            save_slot = redHood_allocate_new_cache_slot(player_id, *metamorphosis_index);
            
            if (save_slot == -1) {
                log_engine("[RED_HOOD] No available cache slot for P%d", player_id);
                return;
            }
        }
        
        if (current_player->redHood.saveCard[save_slot] != 0) {
            // 有儲存卡片，取出來
            int32_t saved_card = current_player->redHood.saveCard[save_slot];
            pushbackVector(&current_player->hand, saved_card);
            current_player->redHood.saveCard[save_slot] = 0;
            
            log_engine("[RED_HOOD] Retrieved card %d from cache slot %d for P%d",
                       saved_card, save_slot, player_id);
        } else {
            // 沒有儲存卡片，設置待處理槽位，準備進入DROP_CARD
            redHood_set_pending_cache_slot(player_id, save_slot);
            
            log_engine("[RED_HOOD] Set pending cache slot %d for P%d, will enter DROP_CARD",
                       save_slot, player_id);
        }
    }
    // 輝夜姬蛻變技能處理
    else if (current_player->character == 5 && card_id == 117) {
        card_effect_result result;
        result = execute_card_effect(g, player_id, card_id, player_id, NULL);
        if (result.success) {
            log_engine("Kaguya metamorphosis executed successfully for P%d", player_id);
        } else {
            log_engine("Failed to execute Kaguya metamorphosis for P%d: %s",
                      player_id, result.error_message ? result.error_message : "Unknown error");
        }
    }
    else {
        // 其他蛻變效果的處理
        card_effect_result result;
        if (route_card_effect_to_character(g, player_id, card_id, player_id, NULL, &result)) {
            log_engine("Metamorphosis card %d executed successfully for P%d", card_id, player_id);
        } else {
            log_engine("Failed to execute metamorphosis card %d for P%d", card_id, player_id);
        }
    }
}
enum state get_next_state_use_metamorphosis(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVE;
    
    int32_t* metamorphosis_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    uint8_t player_id = g->now_turn_player_id;
    
    // Get the metamorphosis card ID
    int32_t card_id = current_player->metamorphosis.array[*metamorphosis_index];
    
    // Check if this is Red Hood's Onboard Cache and needs to store a card
    if (current_player->character == 0 && card_id == 138) {
        int save_slot = redHood_find_cache_slot_for_metamorphosis(player_id, *metamorphosis_index);
        
        if (save_slot != -1 && current_player->redHood.saveCard[save_slot] == 0) {
            // Need to store a card, go to DROP_CARD state
            return DROP_CARD;
        }
    }
    
    // Check if this is Mermaid's metamorphosis skills
    if (current_player->character == 8) { // Mermaid
        switch (card_id) {
            case 154: // 深海呼喚: 棄一張牌移動觸手
                log_engine("Mermaid Deep Sea Calling used, transitioning to DROPCARD_MOVE_TANTACLE");
                return DROPCARD_MOVE_TANTACLE;
                
            case 155: // 潮汐掌控: 可以在觸手間瞬移
                log_engine("Mermaid Tidal Control used, transitioning to MOVE_TO_TANTACLE");
                return MOVE_TO_TANTACLE;
                
            case 156: // 深淵領域: 所有觸手位置視為相鄰 (passive effect)
                log_engine("Mermaid Abyssal Domain used, passive effect activated");
                // This is a passive effect, no special state transition needed
                return CHOOSE_MOVE;
                
            default:
                break;
        }
    }
    
    // Check if this is Match Girl's metamorphosis cards with passive effects
    if (current_player->character == 7) { // Match Girl
        switch (card_id) {
            case 163: // 痛苦的儀式 (Painful Ritual): passive effect triggers match recycling
                log_engine("Match Girl Painful Ritual used, transitioning to RECYCLE_MATCH");
                return RECYCLE_MATCH;
                
            case 164: // 放縱的渴望 (Indulgent Desire): passive effect triggers match recycling
                log_engine("Match Girl Indulgent Desire used, transitioning to RECYCLE_MATCH");
                return RECYCLE_MATCH;
                
            case 165: // 魔鬼的凝視 (Devil's Gaze): passive effect triggers match recycling when hurt
                log_engine("Match Girl Devil's Gaze used, transitioning to RECYCLE_MATCH");
                return RECYCLE_MATCH;
                
            default:
                // Other Match Girl metamorphosis cards use default behavior
                break;
        }
    }
    
    // Default: return to main menu
    return CHOOSE_MOVE;
}

// ========== USE_POSION State Implementation ==========

bool validate_use_posion(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_POSION (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a poison card (131-133) or special Snow White cards
    int32_t card_id = current_player->hand.array[*card_index];
    
    // Check if it's a poison card (IDs 131-133) or Snow White special cards
    if ((card_id >= 131 && card_id <= 133) || 
        (card_id >= 84 && card_id <= 99)) { // Snow White skill cards range
        return true;
    }
    
    log_engine("Card ID %d is not a poison or Snow White special card", card_id);
    return false;
}

void process_use_posion_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping poison card usage");
        return;
    }
    
    // Get card from hand (1-based array access)
    int32_t card_id = current_player->hand.array[*card_index];
    
    log_engine("Using poison/special card ID %d", card_id);
    
    // Add to usecards for effect tracking
    pushbackVector(&current_player->usecards, card_id);
    
    // Remove from hand (1-based: shift elements from card_index position)
    for (int i = *card_index; i < current_player->hand.SIZE; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Update nowUsingCardID for effect processing
    g->nowUsingCardID = card_id;
    
    // Execute the card effect using unified system
    int target_player_id = 1 - g->now_turn_player_id; // Target opponent
    card_effect_result result = execute_card_effect(g, g->now_turn_player_id, card_id, 
                                                   target_player_id, NULL);
    
    if (result.success) {
        log_engine("Poison/special card ID %d executed successfully: %d damage, %d healing, %d energy consumed", 
                   card_id, result.damage_dealt, result.healing_done, result.energy_consumed);
    } else {
        log_engine("Card effect execution failed: %s", result.error_message ? result.error_message : "Unknown error");
    }
}

enum state get_next_state_use_posion(game* g, void* input_data) {
    if (!g || !input_data) return USE_POSION;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Player chose to stop using poison cards
        return CHOOSE_MOVE;
    }
    
    // Continue using poison cards or check for special state transitions
    // Some Snow White cards might require additional states like SHUFFLE_POSION_TO_DECK
    int32_t card_id = g->nowUsingCardID;
    
    // Check if this card requires a special follow-up state
    if (card_id == 88 || card_id == 91 || card_id == 94) { // Cards that shuffle poison to deck
        return SHUFFLE_POSION_TO_DECK;
    }
    
    // Continue using poison cards
    return USE_POSION;
}

// ========== CHOOSE_SPECIAL_CARD State Implementation ==========

bool validate_choose_special_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means cancel
    
    // Check if we have special cards available
    if (current_player->specialDeck.SIZE == 0) {
        log_engine("No special cards available");
        return false;
    }
    
    // Check if card index is valid (1-based)
    if (*card_index < 1 || *card_index > current_player->specialDeck.SIZE) {
        log_engine("Invalid special card index %d (special deck size: %d)", *card_index, current_player->specialDeck.SIZE);
        return false;
    }
    
    return true;
}

void process_choose_special_card_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Canceling special card usage");
        return;
    }
    
    // Get card from special deck (1-based access)
    int32_t card_id = current_player->specialDeck.array[*card_index];
    
    log_engine("Using special card ID %d from special deck", card_id);
    
    // Move card from special deck to hand
    pushbackVector(&current_player->hand, card_id);
    
    // Remove from special deck (1-based: shift elements)
    for (int i = *card_index; i < current_player->specialDeck.SIZE; i++) {
        current_player->specialDeck.array[i] = current_player->specialDeck.array[i + 1];
    }
    current_player->specialDeck.SIZE--;
    
    log_engine("Special card ID %d moved to hand", card_id);
}

enum state get_next_state_choose_special_card(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_SPECIAL_CARD;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Cancel, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After choosing a special card, return to main menu to use it
    return CHOOSE_MOVE;
}

// ========== SHUFFLE_POSION_TO_DECK State Implementation ==========

bool validate_shuffle_posion_to_deck(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* target_choice = (int32_t*)input_data;
    
    // 0 = cancel, 1 = confirm shuffling poison to opponent's deck
    return (*target_choice == 0 || *target_choice == 1);
}

void process_shuffle_posion_to_deck_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* target_choice = (int32_t*)input_data;
    
    if (*target_choice == 0) {
        log_engine("Canceling poison shuffle to deck");
        return;
    }
    
    log_engine("Processing SHUFFLE_POSION_TO_DECK action");
    
    // Get current player (Snow White) and target
    player* current_player = &g->players[g->now_turn_player_id];
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    
    // Check if current player is Snow White and has poison system
    if (current_player->character == 1) { // Snow White character ID
        // Use Snow White's poison system to shuffle poison cards to target's deck
        int poison_count = 0;
        
        // Determine number of poison cards to shuffle based on the card effect
        // This should be determined by the specific card that triggered this state
        switch (g->nowUsingCardID) {
            case 88: // Crystal Whirlpool - shuffle 2 poison cards
                poison_count = 2;
                break;
            case 91: // Tainted Feast - shuffle 3 poison cards
                poison_count = 3;
                break;
            case 94: // Shattered Destiny - shuffle 4 poison cards
                poison_count = 4;
                break;
            default:
                poison_count = 1; // Default to 1 poison card
                break;
        }
        
        // Shuffle poison cards to target's deck
        int actual_shuffled = 0;
        for (int i = 0; i < poison_count; i++) {
            if (current_player->snowWhite.remindPosion.SIZE > 0) {
                // Get a poison card from Snow White's poison system
                int32_t poison_card = popup_vector(&current_player->snowWhite.remindPosion);
                
                // Add to target's deck (should be shuffled, but simplified for now)
                pushbackVector(&target->deck, poison_card);
                actual_shuffled++;
                
                log_engine("Shuffled poison card ID %d to opponent's deck", poison_card);
            } else {
                log_engine("No more poison cards available in Snow White's system");
                break;
            }
        }
        
        log_engine("Successfully shuffled %d poison cards to opponent's deck", actual_shuffled);
    } else {
        log_engine("Error: SHUFFLE_POSION_TO_DECK called by non-Snow White character %d", current_player->character);
    }
}

enum state get_next_state_shuffle_posion_to_deck(game* g, void* input_data) {
    if (!g || !input_data) return SHUFFLE_POSION_TO_DECK;
    
    int32_t* target_choice = (int32_t*)input_data;
    
    if (*target_choice == 0) {
        // Cancel, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After shuffling poison cards, return to main menu
    return CHOOSE_MOVE;
}

// ========== DROP_H State Implementation ==========

bool validate_drop_h(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means cancel/finish
    
    // Check if card index is valid (1-based)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for DROP_H (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    return true;
}

void process_drop_h_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    uint8_t player_id = g->now_turn_player_id;
    
    if (*card_index == 0) {
        log_engine("Finishing card drop process");
        return;
    }
    
    // Check if this is for Red Hood's special functions
    if (current_player->character == 0) {
        // Check for Hood System defense first
        if (redHood_is_hood_system_defense_active(player_id)) {
            if (*card_index == 0) {
                // Player chooses not to discard, accept full damage
                redHood_apply_pending_damage(g, player_id, 0);
                log_engine("[RED_HOOD] Hood System: P%d chose not to discard, accepting full damage", player_id);
            } else {
                // Player chooses to discard a skill card
                int32_t card_id = current_player->hand.array[*card_index - 1];
                int skill_level = redHood_get_skill_card_level(card_id);
                
                if (skill_level > 0) {
                    // Valid skill card, apply damage reduction
                    eraseVector(&current_player->hand, *card_index - 1);
                    redHood_apply_pending_damage(g, player_id, skill_level);
                    log_engine("[RED_HOOD] Hood System: P%d discarded skill card %d (level %d), damage reduced", 
                               player_id, card_id, skill_level);
                } else {
                    // Not a skill card, no damage reduction
                    redHood_apply_pending_damage(g, player_id, 0);
                    log_engine("[RED_HOOD] Hood System: P%d tried to discard non-skill card %d, no reduction", 
                               player_id, card_id);
                }
            }
            return;
        }
        
        // Check for onboard cache storage
        int pending_slot = redHood_get_pending_cache_slot(player_id);
        if (pending_slot != -1) {
            // This is for onboard cache storage
            if (redHood_store_card_to_cache(g, player_id, *card_index)) {
                log_engine("[RED_HOOD] Card stored to cache slot %d for P%d", pending_slot, player_id);
                return;
            } else {
                log_engine("[RED_HOOD] Failed to store card to cache for P%d", player_id);
                // Fall through to normal drop behavior
            }
        }
    }
    
    // Normal drop behavior (to graveyard)
    
    // Get card from hand (1-based access, but array is 0-based)
    int32_t card_id = current_player->hand.array[*card_index - 1];
    
    log_engine("Dropping card ID %d from hand to graveyard", card_id);
    
    // Move card from hand to graveyard
    pushbackVector(&current_player->graveyard, card_id);
    
    // Remove from hand using eraseVector (0-based)
    eraseVector(&current_player->hand, *card_index - 1);
    
    log_engine("Card ID %d dropped to graveyard. Hand size now: %d", card_id, current_player->hand.SIZE);
}

enum state get_next_state_drop_h(game* g, void* input_data) {
    if (!g || !input_data) return DROP_H;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Finished dropping cards, return to main menu
        return CHOOSE_MOVE;
    }
    
    // Continue dropping cards
    return DROP_H;
}

// ========== KNOCKBACK State Implementation ==========

bool validate_knockback(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* direction = (int8_t*)input_data;
    
    // Valid directions: 0 (left) or 1 (right), or -1 for cancel
    return (*direction == -1 || *direction == 0 || *direction == 1);
}

void process_knockback_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* direction = (int8_t*)input_data;
    
    if (*direction == -1) {
        log_engine("Canceling knockback action");
        return;
    }
    
    // Get target player (usually the opponent)
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    
    uint8_t current_x = target->locate[0];
    uint8_t current_y = target->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    
    log_engine("Knockback target at position (%d,%d) in direction %s", 
               current_x, current_y, (*direction == 0) ? "left" : "right");
    
    // Calculate new position after knockback
    if (*direction == 0) { // Left
        if (new_x > 0) {
            new_x--;
        } else {
            log_engine("Cannot knockback further left from position %d", new_x);
            return;
        }
    } else { // Right
        if (new_x < 8) { // Linear grid: x can be 0-8
            new_x++;
        } else {
            log_engine("Cannot knockback further right from position %d", new_x);
            return;
        }
    }
    
    // Update target position
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(current_x, current_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    log_engine("Target knocked back from position %d (%d,%d) to position %d (%d,%d)", 
               old_pos, current_x, current_y, new_pos, new_x, new_y);
}

enum state get_next_state_knockback(game* g, void* input_data) {
    if (!g || !input_data) return KNOCKBACK;
    
    // After knockback, return to main menu
    return CHOOSE_MOVE;
}

// ========== MOVE_TARGET State Implementation ==========

bool validate_move_target(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* direction = (int8_t*)input_data;
    
    // Valid directions: 0 (left), 1 (right), or -1 for cancel
    return (*direction == -1 || *direction == 0 || *direction == 1);
}

void process_move_target_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* direction = (int8_t*)input_data;
    
    if (*direction == -1) {
        log_engine("Canceling move target action");
        return;
    }
    
    // Get target player (usually the opponent)
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    player* current_player = &g->players[g->now_turn_player_id];
    
    uint8_t current_x = target->locate[0];
    uint8_t current_y = target->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    
    log_engine("Moving target from position (%d,%d) in direction %s", 
               current_x, current_y, (*direction == 0) ? "left" : "right");
    
    // Calculate new position
    if (*direction == 0) { // Left
        if (new_x > 0) {
            new_x--;
        } else {
            log_engine("Cannot move target further left from position %d", new_x);
            return;
        }
    } else { // Right
        if (new_x < 8) { // Linear grid: x can be 0-8
            new_x++;
        } else {
            log_engine("Cannot move target further right from position %d", new_x);
            return;
        }
    }
    
    // Check for collision with current player
    if (current_player->locate[0] == new_x && current_player->locate[1] == new_y) {
        log_engine("Cannot move target to position (%d,%d) - occupied by current player", new_x, new_y);
        return;
    }
    
    // Update target position
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(current_x, current_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    log_engine("Target moved from position %d (%d,%d) to position %d (%d,%d)", 
               old_pos, current_x, current_y, new_pos, new_x, new_y);
}

enum state get_next_state_move_target(game* g, void* input_data) {
    if (!g || !input_data) return MOVE_TARGET;
    
    // After moving target, return to main menu
    return CHOOSE_MOVE;
}

// ========== PUT_TARGET_POSITION State Implementation ==========

bool validate_put_target_position(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* position = (int32_t*)input_data;
    
    if (*position == 0) return true; // 0 means cancel
    
    // Valid positions: 1-9 for linear grid
    return (*position >= 1 && *position <= 9);
}

void process_put_target_position_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* position = (int32_t*)input_data;
    
    if (*position == 0) {
        log_engine("Canceling put target position action");
        return;
    }
    
    // Get target player (usually the opponent)
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Convert position (1-9) to coordinates
    uint8_t new_x = (*position) - 1; // Position 1 = x:0, Position 2 = x:1, etc.
    uint8_t new_y = 0; // Linear grid always has y = 0
    
    uint8_t old_x = target->locate[0];
    uint8_t old_y = target->locate[1];
    
    log_engine("Attempting to put target at position %d (%d,%d)", *position, new_x, new_y);
    
    // Check for collision with current player
    if (current_player->locate[0] == new_x && current_player->locate[1] == new_y) {
        log_engine("Cannot put target at position %d (%d,%d) - occupied by current player", 
                   *position, new_x, new_y);
        return;
    }
    
    // Update target position
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(old_x, old_y);
    
    log_engine("Target moved from position %d (%d,%d) to position %d (%d,%d)", 
               old_pos, old_x, old_y, *position, new_x, new_y);
}

enum state get_next_state_put_target_position(game* g, void* input_data) {
    if (!g || !input_data) return PUT_TARGET_POSITION;
    
    // After putting target at position, return to main menu
    return CHOOSE_MOVE;
}

// ========== SLEEPING BEAUTY States Implementation ==========

// Forward declarations for Sleeping Beauty states
bool validate_sleep_atk_herself(game* g, void* input_data);
void process_sleep_atk_herself_action(game* g, void* input_data);
enum state get_next_state_sleep_atk_herself(game* g, void* input_data);

bool validate_use_awaken_token(game* g, void* input_data);
void process_use_awaken_token_action(game* g, void* input_data);
enum state get_next_state_use_awaken_token(game* g, void* input_data);

bool validate_lost_life_for_useskill(game* g, void* input_data);
void process_lost_life_for_useskill_action(game* g, void* input_data);
enum state get_next_state_lost_life_for_useskill(game* g, void* input_data);

bool validate_recycle_card(game* g, void* input_data);
void process_recycle_card_action(game* g, void* input_data);
enum state get_next_state_recycle_card(game* g, void* input_data);

// ========== SLEEP_ATK_HERTSELF State Implementation ==========

bool validate_sleep_atk_herself(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* damage_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Sleeping Beauty
    if (current_player->character != 2) {
        log_engine("SLEEP_ATK_HERTSELF can only be used by Sleeping Beauty (character 2)");
        return false;
    }
    
    // Valid damage amounts: 0 (cancel), or positive values up to current life
    if (*damage_amount < 0 || *damage_amount > current_player->life) {
        log_engine("Invalid damage amount %d (current life: %d)", *damage_amount, current_player->life);
        return false;
    }
    
    return true;
}

void process_sleep_atk_herself_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* damage_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*damage_amount == 0) {
        log_engine("Canceling sleep attack on herself");
        return;
    }
    
    log_engine("Sleeping Beauty attacking herself for %d damage", *damage_amount);
    
    // Apply damage to herself
    if (current_player->life >= *damage_amount) {
        current_player->life -= *damage_amount;
        log_engine("Sleeping Beauty lost %d life, remaining life: %d", *damage_amount, current_player->life);
    } else {
        log_engine("Not enough life to deal %d damage", *damage_amount);
        return;
    }
    
    // Check if this triggers any special Sleeping Beauty effects
    // Based on the attack on herself, she might gain awaken tokens or other benefits
    if (*damage_amount >= 2) {
        current_player->sleepingBeauty.AWAKEN_TOKEN += (*damage_amount / 2);
        log_engine("Gained %d AWAKEN_TOKEN(s) from self-damage", *damage_amount / 2);
    }
    
    // Check for game end condition after self-damage
    check_game_end_condition();
}

enum state get_next_state_sleep_atk_herself(game* g, void* input_data) {
    if (!g || !input_data) return SLEEP_ATK_HERTSELF;
    
    // After processing self-attack, return to main menu
    return CHOOSE_MOVE;
}

// ========== USE_AWAKEN_TOKEN State Implementation ==========

bool validate_use_awaken_token(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* token_count = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Sleeping Beauty
    if (current_player->character != 2) {
        log_engine("USE_AWAKEN_TOKEN can only be used by Sleeping Beauty (character 2)");
        return false;
    }
    
    // Valid token counts: 0-3 (at most 3 tokens can be used)
    if (*token_count < 0 || *token_count > 3) {
        log_engine("Invalid token count %d (must be 0-3)", *token_count);
        return false;
    }
    
    // Check if player has enough awaken tokens
    if (*token_count > current_player->sleepingBeauty.AWAKEN_TOKEN) {
        log_engine("Not enough AWAKEN_TOKENs: requested %d, available %d", 
                   *token_count, current_player->sleepingBeauty.AWAKEN_TOKEN);
        return false;
    }
    
    return true;
}

void process_use_awaken_token_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* token_count = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*token_count == 0) {
        log_engine("Not using any AWAKEN_TOKENs");
        return;
    }
    
    log_engine("Using %d AWAKEN_TOKEN(s)", *token_count);
    
    // Consume the tokens
    current_player->sleepingBeauty.AWAKEN_TOKEN -= *token_count;
    
    // Apply the effect based on token count
    // Typically awaken tokens enhance skill effects or provide bonuses
    int bonus_effect = *token_count * 2; // Each token provides +2 to some effect
    
    // For skill enhancement, we might modify the current attack/defense/move values
    if (g->nowUsingCardID != -1) {
        // Enhance the current skill card effect
        g->nowATK += bonus_effect;
        log_engine("Enhanced current skill with +%d ATK from %d AWAKEN_TOKENs", 
                   bonus_effect, *token_count);
    } else {
        // Alternative effect: gain energy or other benefits
        current_player->energy += *token_count;
        log_engine("Gained %d energy from %d AWAKEN_TOKENs", *token_count, *token_count);
    }
    
    log_engine("Remaining AWAKEN_TOKENs: %d", current_player->sleepingBeauty.AWAKEN_TOKEN);
}

enum state get_next_state_use_awaken_token(game* g, void* input_data) {
    if (!g || !input_data) return USE_AWAKEN_TOKEN;
    
    // After using awaken tokens, return to main menu
    return CHOOSE_MOVE;
}

// ========== LOST_LIFE_FOR_USESKILL State Implementation ==========

bool validate_lost_life_for_useskill(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* life_to_lose = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Sleeping Beauty
    if (current_player->character != 2) {
        log_engine("LOST_LIFE_FOR_USESKILL can only be used by Sleeping Beauty (character 2)");
        return false;
    }
    
    // Valid life amounts: 0, 2, 4, 6 (even numbers as specified in architecture)
    if (*life_to_lose != 0 && *life_to_lose != 2 && *life_to_lose != 4 && *life_to_lose != 6) {
        log_engine("Invalid life amount %d (must be 0, 2, 4, or 6)", *life_to_lose);
        return false;
    }
    
    // Check if player has enough life
    if (*life_to_lose > current_player->life) {
        log_engine("Not enough life: requested %d, available %d", *life_to_lose, current_player->life);
        return false;
    }
    
    return true;
}

void process_lost_life_for_useskill_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* life_to_lose = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*life_to_lose == 0) {
        log_engine("Sleeping Beauty chose not to use bloodletting therapy");
        return;
    }
    
    log_engine("Sleeping Beauty using bloodletting therapy - losing %d life", *life_to_lose);
    
    // 失去生命
    current_player->life -= *life_to_lose;
    
    // 設置放血療法已使用標記（每回合限一次）
    current_player->sleepingBeauty.usedmeta1 = 1;
    
    // 根據失去的生命值設置對應的O值（模擬打出基本牌的效果）
    int basic_level = 0;
    switch (*life_to_lose) {
        case 2:
            basic_level = 1;
            break;
        case 4:
            basic_level = 2;
            break;
        case 6:
            basic_level = 3;
            break;
    }
    
    log_engine("Bloodletting therapy: Lost %d life, treated as playing Lv%d basic card", *life_to_lose, basic_level);
    
    // 如果選擇失去生命，直接執行技能效果（視為已打出基本牌）
    if (basic_level > 0) {
        int32_t skill_card_id = g->nowUsingCardID;
        
        // 模擬基本牌效果（設置能量值等）
        // 注意：這裡不能真正獲得能量，因為放血療法說明「不能因此獲得能量」
        
        // 執行技能卡效果
        card_effect_result skill_result = execute_card_effect(g, g->now_turn_player_id, skill_card_id,
                                                            1 - g->now_turn_player_id, NULL);
        
        if (skill_result.success) {
            log_engine("Skill card ID %d executed with bloodletting therapy", skill_card_id);
        } else {
            log_engine("Failed to execute skill card %d with bloodletting therapy: %s", 
                       skill_card_id, skill_result.error_message ? skill_result.error_message : "Unknown error");
        }
        
        // Reset nowUsingCardID after execution
        g->nowUsingCardID = -1;
    }
    
    log_engine("Remaining life: %d", current_player->life);
    
    // Check for game end condition after life loss
    check_game_end_condition();
}

enum state get_next_state_lost_life_for_useskill(game* g, void* input_data) {
    if (!g || !input_data) return LOST_LIFE_FOR_USESKILL;
    
    int8_t* life_to_lose = (int8_t*)input_data;
    
    if (*life_to_lose == 0) {
        // 選擇不使用放血療法，需要正常打基本牌
        log_engine("Sleeping Beauty chose not to use bloodletting therapy, proceeding to USEBASIC");
        return USEBASIC;
    } else {
        // 選擇使用放血療法(2/4/6生命)，視為已打出對應等級基本牌，跳過USEBASIC
        log_engine("Sleeping Beauty used bloodletting therapy (%d life), skipping USEBASIC", *life_to_lose);
        // 直接執行技能效果，返回主選單
        return CHOOSE_MOVE;
    }
}

// ========== RECYCLE_CARD State Implementation ==========

bool validate_recycle_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Sleeping Beauty
    if (current_player->character != 2) {
        log_engine("RECYCLE_CARD can only be used by Sleeping Beauty (character 2)");
        return false;
    }
    
    if (*card_index == 0) return true; // 0 means don't recycle
    
    // Check if card index is valid (1-based indexing for graveyard)
    if (*card_index < 1 || *card_index > current_player->graveyard.SIZE) {
        log_engine("Invalid card index %d for recycling (graveyard size: %d)", 
                   *card_index, current_player->graveyard.SIZE);
        return false;
    }
    
    // 血祭之禮專用驗證：檢查是否為攻擊牌且等級符合要求
    int32_t card_id = current_player->graveyard.array[*card_index - 1];
    card_type type = get_card_type(card_id);
    
    // 必須是攻擊牌（不能是通用牌）
    if (type != CARD_TYPE_ATTACK) {
        log_engine("Blood sacrifice can only recycle attack cards, card %d is not an attack card", card_id);
        return false;
    }
    
    // 檢查等級限制（根據總傷害值決定）
    int card_level = get_card_level(card_id);
    int max_level = 1; // 預設Lv1
    
    if (g->totalDamage >= 6) {
        max_level = 3;
    } else if (g->totalDamage >= 4) {
        max_level = 2;
    } else if (g->totalDamage >= 2) {
        max_level = 1;
    }
    
    if (card_level > max_level) {
        log_engine("Blood sacrifice level %d: cannot recycle Lv%d attack card (max Lv%d)", 
                   (g->totalDamage >= 6) ? 3 : (g->totalDamage >= 4) ? 2 : 1, card_level, max_level);
        return false;
    }
    
    return true;
}

void process_recycle_card_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Sleeping Beauty chose not to use blood sacrifice");
        return;
    }
    
    // Get card from graveyard (1-based access)
    int32_t recycled_card = current_player->graveyard.array[*card_index - 1];
    
    log_engine("Blood sacrifice: Recycling attack card ID %d from graveyard to hand", recycled_card);
    
    // Move card from graveyard to hand
    pushbackVector(&current_player->hand, recycled_card);
    
    // Remove from graveyard (1-based: shift elements)
    for (int i = *card_index - 1; i < current_player->graveyard.SIZE - 1; i++) {
        current_player->graveyard.array[i] = current_player->graveyard.array[i + 1];
    }
    current_player->graveyard.SIZE--;
    
    log_engine("Blood sacrifice complete: Card ID %d recycled to hand. Graveyard size now: %d, Hand size now: %d", 
               recycled_card, current_player->graveyard.SIZE, current_player->hand.SIZE);
}

enum state get_next_state_recycle_card(game* g, void* input_data) {
    if (!g || !input_data) return RECYCLE_CARD;
    
    // After recycling (or choosing not to), return to main menu
    return CHOOSE_MOVE;
}

// ========== ALICE States Implementation ==========

// Forward declarations for Alice states
bool validate_choose_identity(game* g, void* input_data);
void process_choose_identity_action(game* g, void* input_data);
enum state get_next_state_choose_identity(game* g, void* input_data);

bool validate_change_identity(game* g, void* input_data);
void process_change_identity_action(game* g, void* input_data);
enum state get_next_state_change_identity(game* g, void* input_data);

bool validate_choosecards(game* g, void* input_data);
void process_choosecards_action(game* g, void* input_data);
enum state get_next_state_choosecards(game* g, void* input_data);

bool validate_take_to_hand(game* g, void* input_data);
void process_take_to_hand_action(game* g, void* input_data);
enum state get_next_state_take_to_hand(game* g, void* input_data);

// ========== CHOOSE_IDENTITY State Implementation ==========

bool validate_choose_identity(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* identity = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Alice
    if (current_player->character != 3) {
        log_engine("CHOOSE_IDENTITY can only be used by Alice (character 3)");
        return false;
    }
    
    // Valid identities: 0 (none), 1 (紅心皇后), 2 (瘋帽子), 3 (柴郡貓)
    if (*identity < 0 || *identity > 3) {
        log_engine("Invalid identity %d (must be 0-3)", *identity);
        return false;
    }
    
    return true;
}

void process_choose_identity_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* identity = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    log_engine("Alice choosing identity: %d", *identity);
    
    // Store the chosen identity
    uint8_t old_identity = current_player->alice.identity;
    current_player->alice.identity = *identity;
    
    // Apply identity-specific effects
    switch (*identity) {
        case 0: // None
            log_engine("Alice returned to normal form");
            current_player->alice.riseBasic = 0;
            break;
        case 1: // 紅心皇后 (Red Queen)
            log_engine("Alice transformed into Red Queen");
            current_player->alice.riseBasic = 2; // Boost basic card values
            g->nowATK += 1; // Immediate attack bonus
            break;
        case 2: // 瘋帽子 (Mad Hatter)
            log_engine("Alice transformed into Mad Hatter");
            current_player->alice.riseBasic = 1;
            current_player->energy += 2; // Energy bonus
            break;
        case 3: // 柴郡貓 (Cheshire Cat)
            log_engine("Alice transformed into Cheshire Cat");
            current_player->alice.riseBasic = 1;
            // Draw extra cards
            if (current_player->deck.SIZE > 0) {
                int32_t drawn_card = popup_vector(&current_player->deck);
                pushbackVector(&current_player->hand, drawn_card);
                log_engine("Drew card ID %d as Cheshire Cat bonus", drawn_card);
            }
            break;
        default:
            break;
    }
    
    // Check if this is a restart turn ability (specific Alice mechanic)
    if (old_identity != *identity && current_player->alice.havedrestart == 0) {
        current_player->alice.restartTurn = 1;
        log_engine("Alice can restart turn due to identity change");
    }
    
    log_engine("Alice identity changed from %d to %d", old_identity, *identity);
}

enum state get_next_state_choose_identity(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_IDENTITY;
    
    // After choosing identity, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHANGE_IDENTITY State Implementation ==========

bool validate_change_identity(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* change_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Alice
    if (current_player->character != 3) {
        log_engine("CHANGE_IDENTITY can only be used by Alice (character 3)");
        return false;
    }
    
    // Valid choices: 0 (no change), 1 (yes, change)
    if (*change_choice != 0 && *change_choice != 1) {
        log_engine("Invalid change choice %d (must be 0 or 1)", *change_choice);
        return false;
    }
    
    return true;
}

void process_change_identity_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* change_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*change_choice == 0) {
        log_engine("Alice chose not to change identity");
        return;
    }
    
    log_engine("Alice triggered identity change");
    
    // Cycle through identities or choose a specific one based on last used card
    uint8_t current_identity = current_player->alice.identity;
    uint8_t new_identity;
    
    // Determine new identity based on the card that triggered this change
    // This logic can be enhanced based on specific card effects
    if (g->nowUsingCardID != -1) {
        // Base identity change on card type or specific card ID
        int card_value = g->nowUsingCardID % 3; // Simple cycling logic
        new_identity = (card_value == 0) ? 1 : (card_value == 1) ? 2 : 3;
    } else {
        // Default cycling through identities
        new_identity = (current_identity % 3) + 1;
    }
    
    // Apply the identity change
    current_player->alice.identity = new_identity;
    
    // Apply identity-specific effects
    switch (new_identity) {
        case 1: // 紅心皇后
            current_player->alice.riseBasic = 2;
            g->nowATK += 2;
            log_engine("Alice changed to Red Queen - gained +2 ATK");
            break;
        case 2: // 瘋帽子
            current_player->alice.riseBasic = 1;
            current_player->energy += 1;
            log_engine("Alice changed to Mad Hatter - gained +1 energy");
            break;
        case 3: // 柴郡貓
            current_player->alice.riseBasic = 1;
            g->nowMOV += 1;
            log_engine("Alice changed to Cheshire Cat - gained +1 MOV");
            break;
        default:
            break;
    }
    
    log_engine("Alice identity changed from %d to %d", current_identity, new_identity);
}

enum state get_next_state_change_identity(game* g, void* input_data) {
    if (!g || !input_data) return CHANGE_IDENTITY;
    
    // After changing identity, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSECARDS State Implementation ==========

bool validate_choosecards(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_id = (int32_t*)input_data;
    
    if (*card_id == 0) return true; // 0 means cancel
    
    // Check if the card ID is in the nowShowingCards
    bool card_found = false;
    for (int i = 0; i < g->nowShowingCards.SIZE; i++) {
        if (g->nowShowingCards.array[i] == *card_id) {
            card_found = true;
            break;
        }
    }
    
    if (!card_found) {
        log_engine("Card ID %d not found in showing cards", *card_id);
        return false;
    }
    
    return true;
}

void process_choosecards_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_id = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_id == 0) {
        log_engine("No card chosen from showing cards");
        return;
    }
    
    log_engine("Choosing card ID %d from showing cards", *card_id);
    
    // Remove the chosen card from nowShowingCards
    int card_index = -1;
    for (int i = 0; i < g->nowShowingCards.SIZE; i++) {
        if (g->nowShowingCards.array[i] == *card_id) {
            card_index = i;
            break;
        }
    }
    
    if (card_index != -1) {
        // Remove from showing cards
        for (int i = card_index; i < g->nowShowingCards.SIZE - 1; i++) {
            g->nowShowingCards.array[i] = g->nowShowingCards.array[i + 1];
        }
        g->nowShowingCards.SIZE--;
        
        // Store the chosen card for next state
        g->nowUsingCardID = *card_id;
        
        log_engine("Card ID %d chosen and removed from showing cards", *card_id);
    }
}

enum state get_next_state_choosecards(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSECARDS;
    
    int32_t* card_id = (int32_t*)input_data;
    
    if (*card_id == 0) {
        // No card chosen, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After choosing a card, ask if player wants to take it to hand
    return TAKE_TO_HAND;
}

// ========== TAKE_TO_HAND State Implementation ==========

bool validate_take_to_hand(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* take_choice = (int8_t*)input_data;
    
    // Valid choices: 0 (don't take), 1 (take to hand)
    if (*take_choice != 0 && *take_choice != 1) {
        log_engine("Invalid take choice %d (must be 0 or 1)", *take_choice);
        return false;
    }
    
    return true;
}

void process_take_to_hand_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* take_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*take_choice == 0) {
        log_engine("Card not taken to hand - putting in graveyard");
        
        // Put the card in graveyard instead
        if (g->nowUsingCardID != -1) {
            pushbackVector(&current_player->graveyard, g->nowUsingCardID);
            log_engine("Card ID %d put in graveyard", g->nowUsingCardID);
        }
    } else {
        log_engine("Taking card to hand");
        
        // Add the card to hand
        if (g->nowUsingCardID != -1) {
            pushbackVector(&current_player->hand, g->nowUsingCardID);
            log_engine("Card ID %d added to hand", g->nowUsingCardID);
        }
    }
    
    // Clear the nowUsingCardID
    g->nowUsingCardID = -1;
}

enum state get_next_state_take_to_hand(game* g, void* input_data) {
    if (!g || !input_data) return TAKE_TO_HAND;
    
    // After taking (or not taking) the card, return to main menu
    return CHOOSE_MOVE;
}

// ========== KAGUYA States Implementation ==========

// Forward declarations for Kaguya states
bool validate_keep_or_back(game* g, void* input_data);
void process_keep_or_back_action(game* g, void* input_data);
enum state get_next_state_keep_or_back(game* g, void* input_data);

bool validate_lost_life_for_removecard(game* g, void* input_data);
void process_lost_life_for_removecard_action(game* g, void* input_data);
enum state get_next_state_lost_life_for_removecard(game* g, void* input_data);

bool validate_kaguya_move_target(game* g, void* input_data);
void process_kaguya_move_target_action(game* g, void* input_data);
enum state get_next_state_kaguya_move_target(game* g, void* input_data);

bool validate_choose_card_back(game* g, void* input_data);
void process_choose_card_back_action(game* g, void* input_data);
enum state get_next_state_choose_card_back(game* g, void* input_data);

// ========== KEEP_OR_BACK State Implementation ==========

bool validate_keep_or_back(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Kaguya
    if (current_player->character != 5) {
        log_engine("KEEP_OR_BACK can only be used by Kaguya (character 5)");
        return false;
    }
    
    // Valid choices: 0 (drop/back), 1 (keep)
    if (*choice != 0 && *choice != 1) {
        log_engine("Invalid choice %d (must be 0 or 1)", *choice);
        return false;
    }
    
    // Check if there's a card to decide on (stored in nowUsingCardID)
    if (g->nowUsingCardID == -1) {
        log_engine("No card to make keep/back decision for");
        return false;
    }
    
    return true;
}

void process_keep_or_back_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (g->nowUsingCardID == -1) {
        log_engine("No card to process keep/back decision for");
        return;
    }
    
    int32_t card_id = g->nowUsingCardID;
    
    if (*choice == 1) {
        // Keep the card - add to hand
        pushbackVector(&current_player->hand, card_id);
        log_engine("Kaguya kept card ID %d in hand", card_id);
    } else {
        // Drop/back the card - put in graveyard or back to original location
        pushbackVector(&current_player->graveyard, card_id);
        log_engine("Kaguya dropped card ID %d to graveyard", card_id);
    }
    
    // Clear the nowUsingCardID
    g->nowUsingCardID = -1;
}

enum state get_next_state_keep_or_back(game* g, void* input_data) {
    if (!g || !input_data) return KEEP_OR_BACK;
    
    // After making decision, return to main menu
    return CHOOSE_MOVE;
}

// ========== LOST_LIFE_FOR_REMOVECARD State Implementation ==========

bool validate_lost_life_for_removecard(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* lost_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Kaguya
    if (current_player->character != 5) {
        log_engine("LOST_LIFE_FOR_REMOVECARD can only be used by Kaguya (character 5)");
        return false;
    }
    
    // Valid choices: 0 (don't lose life), 1 (lose life)
    if (*lost_choice != 0 && *lost_choice != 1) {
        log_engine("Invalid lost choice %d (must be 0 or 1)", *lost_choice);
        return false;
    }
    
    // If choosing to lose life, check if player has enough life
    if (*lost_choice == 1 && current_player->life <= 1) {
        log_engine("Not enough life to lose (current life: %d)", current_player->life);
        return false;
    }
    
    return true;
}

void process_lost_life_for_removecard_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* lost_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*lost_choice == 0) {
        log_engine("Kaguya chose not to lose life for card removal");
        // 清除移動技能上下文
        kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
        if (context == KAGUYA_CONTEXT_MOVE_SKILL) {
            SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_NORMAL);
        }
        return;
    }
    
    log_engine("Kaguya loses 1 life for card removal effect");
    
    // Lose 1 life
    current_player->life -= 1;
    
    // 檢查輝夜姬上下文
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_MOVE_SKILL) {
        // 移動技能的失血效果：移除對手手牌
        int target_player_id = 1 - g->now_turn_player_id;
        player* target = &g->players[target_player_id];
        
        if (target->hand.SIZE > 0) {
            // 移除對手手牌中的一張牌（簡化實作：移除第一張）
            int32_t removed_card = target->hand.array[0];
            eraseVector(&target->hand, 0);
            
            // 移除的牌進入棄牌堆
            pushbackVector(&target->graveyard, removed_card);
            
            log_engine("Kaguya's move skill life sacrifice removed card ID %d from opponent's hand", removed_card);
        }
        
        // 清除移動技能上下文
        SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_NORMAL);
    } else {
        // 原有邏輯：通用的失血移除效果
        // Apply Kaguya's special effect for losing life
        // Typically this allows her to remove a card from opponent's hand or deck
        // For now, give her an energy bonus as compensation
        current_player->energy += 2;
        
        // Trigger special ability: look at opponent's hand and choose to remove a card
        int target_player_id = 1 - g->now_turn_player_id;
        player* target = &g->players[target_player_id];
        
        if (target->hand.SIZE > 0) {
            // Remove a random card from opponent's hand (simple implementation)
            int random_index = target->hand.SIZE / 2; // Take middle card
            int32_t removed_card = target->hand.array[random_index];
            
            // Shift remaining cards
            for (int i = random_index; i < target->hand.SIZE - 1; i++) {
                target->hand.array[i] = target->hand.array[i + 1];
            }
            target->hand.SIZE--;
            
            log_engine("Kaguya's life sacrifice removed card ID %d from opponent's hand", removed_card);
        }
    }
    
    log_engine("Kaguya remaining life: %d", current_player->life);
    
    // Check for game end condition
    check_game_end_condition();
}

enum state get_next_state_lost_life_for_removecard(game* g, void* input_data) {
    if (!g || !input_data) return LOST_LIFE_FOR_REMOVECARD;
    
    // After processing life loss, return to main menu
    return CHOOSE_MOVE;
}

// ========== KAGUYA_MOVE_TARGET State Implementation ==========

bool validate_kaguya_move_target(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* distance = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Kaguya
    if (current_player->character != 5) {
        log_engine("KAGUYA_MOVE_TARGET can only be used by Kaguya (character 5)");
        return false;
    }
    
    // 檢查靈性本能上下文
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_SPIRITUAL_INSTINCT) {
        // 靈性本能模式：檢查防禦條件
        if (!validate_spiritual_instinct_conditions(g)) {
            log_engine("Spiritual instinct conditions not met");
            return false;
        }
        // 靈性本能只需要確認，不需要距離參數
        return true;
    }
    
    // 原有邏輯：Valid distances: negative for left, positive for right, 0 for no move
    // Range should be reasonable (-3 to 3)
    if (*distance < -3 || *distance > 3) {
        log_engine("Invalid move distance %d (must be -3 to 3)", *distance);
        return false;
    }
    
    return true;
}

void process_kaguya_move_target_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* distance = (int8_t*)input_data;
    
    if (*distance == 0) {
        log_engine("Kaguya chose not to move target");
        return;
    }
    
    // Get target player (usually opponent)
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    player* current_player = &g->players[g->now_turn_player_id];
    
    uint8_t old_x = target->locate[0];
    uint8_t old_y = target->locate[1];
    uint8_t new_x = old_x;
    uint8_t new_y = old_y;
    
    log_engine("Kaguya moving target with distance %d", *distance);
    
    // Apply movement
    if (*distance < 0) {
        // Move left
        int left_moves = -(*distance);
        for (int i = 0; i < left_moves && new_x > 0; i++) {
            new_x--;
        }
    } else {
        // Move right
        int right_moves = *distance;
        for (int i = 0; i < right_moves && new_x < 8; i++) {
            new_x++;
        }
    }
    
    // Check for collision with current player
    if (current_player->locate[0] == new_x && current_player->locate[1] == new_y) {
        log_engine("Cannot move target to position (%d,%d) - occupied by Kaguya", new_x, new_y);
        return;
    }
    
    // Update target position
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(old_x, old_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    log_engine("Kaguya moved target from position %d (%d,%d) to position %d (%d,%d)", 
               old_pos, old_x, old_y, new_pos, new_x, new_y);
}

enum state get_next_state_kaguya_move_target(game* g, void* input_data) {
    if (!g || !input_data) return KAGUYA_MOVE_TARGET;
    
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_SPIRITUAL_INSTINCT) {
        // 靈性本能：設置下一步為移動對手選擇
        SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_RESTLESS_BLOODLUST);
        return CHOOSE_MOVE_NEARBY;
    }
    
    // 原有邏輯：After moving target, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSE_CARD_BACK State Implementation ==========

bool validate_choose_card_back(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Kaguya
    if (current_player->character != 5) {
        log_engine("CHOOSE_CARD_BACK can only be used by Kaguya (character 5)");
        return false;
    }
    
    if (*card_index == 0) return true; // 0 means cancel
    
    // Check if card index is valid (1-based indexing for graveyard)
    if (*card_index < 1 || *card_index > current_player->graveyard.SIZE) {
        log_engine("Invalid card index %d for choose back (graveyard size: %d)", 
                   *card_index, current_player->graveyard.SIZE);
        return false;
    }
    
    return true;
}

void process_choose_card_back_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Kaguya chose not to put any card back to deck");
        return;
    }
    
    // Get card from graveyard (1-based access)
    int32_t card_to_back = current_player->graveyard.array[*card_index - 1];
    
    log_engine("Kaguya putting card ID %d back to deck from graveyard", card_to_back);
    
    // Move card from graveyard to deck
    pushbackVector(&current_player->deck, card_to_back);
    
    // Remove from graveyard (1-based: shift elements)
    for (int i = *card_index - 1; i < current_player->graveyard.SIZE - 1; i++) {
        current_player->graveyard.array[i] = current_player->graveyard.array[i + 1];
    }
    current_player->graveyard.SIZE--;
    
    // Shuffle the deck (simple implementation - just add to random position)
    if (current_player->deck.SIZE > 1) {
        // Simple shuffle: move the added card to a random position
        int random_pos = current_player->deck.SIZE / 2;
        int32_t temp = current_player->deck.array[current_player->deck.SIZE - 1];
        
        // Shift cards to make room
        for (int i = current_player->deck.SIZE - 1; i > random_pos; i--) {
            current_player->deck.array[i] = current_player->deck.array[i - 1];
        }
        current_player->deck.array[random_pos] = temp;
        
        log_engine("Card shuffled into deck at position %d", random_pos);
    }
    
    log_engine("Card ID %d put back to deck. Graveyard size now: %d, Deck size now: %d", 
               card_to_back, current_player->graveyard.SIZE, current_player->deck.SIZE);
}

enum state get_next_state_choose_card_back(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_CARD_BACK;
    
    // After putting card back (or choosing not to), return to main menu
    return CHOOSE_MOVE;
}

// ========== MULAN States Implementation ==========

// Forward declarations for Mulan states
bool validate_get_ki(game* g, void* input_data);
void process_get_ki_action(game* g, void* input_data);
enum state get_next_state_get_ki(game* g, void* input_data);

bool validate_spend_ki_for_atk(game* g, void* input_data);
void process_spend_ki_for_atk_action(game* g, void* input_data);
enum state get_next_state_spend_ki_for_atk(game* g, void* input_data);

bool validate_spend_ki_for_draw(game* g, void* input_data);
void process_spend_ki_for_draw_action(game* g, void* input_data);
enum state get_next_state_spend_ki_for_draw(game* g, void* input_data);

bool validate_spend_ki_for_mov(game* g, void* input_data);
void process_spend_ki_for_mov_action(game* g, void* input_data);
enum state get_next_state_spend_ki_for_mov(game* g, void* input_data);

bool validate_drop_one_draw_one(game* g, void* input_data);
void process_drop_one_draw_one_action(game* g, void* input_data);
enum state get_next_state_drop_one_draw_one(game* g, void* input_data);

bool validate_put_to_another_side(game* g, void* input_data);
void process_put_to_another_side_action(game* g, void* input_data);
enum state get_next_state_put_to_another_side(game* g, void* input_data);

bool validate_choose_move_nearby(game* g, void* input_data);
void process_choose_move_nearby_action(game* g, void* input_data);
enum state get_next_state_choose_move_nearby(game* g, void* input_data);

// ========== GET_KI State Implementation ==========

bool validate_get_ki(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mulan
    if (current_player->character != 4) {
        log_engine("GET_KI can only be used by Mulan (character 4)");
        return false;
    }
    
    if (*card_index == 0) return true; // 0 means not use
    
    // Check if card index is valid (1-based indexing for hand)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for GET_KI (hand size: %d)", 
                   *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a defense or general card (can be dropped for KI)
    int32_t card_id = current_player->hand.array[*card_index - 1];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_DEFENSE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a defense or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_get_ki_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // 檢查是否處於防禦反擊模式（totalDamage > 0表示有待處理的傷害）
    bool is_defensive_counter = (g->totalDamage > 0);
    int original_damage = g->totalDamage;
    
    if (*card_index == 0) {
        log_engine("Mulan chose not to get KI");
        
        // 如果是防禦反擊模式且選擇不使用，直接應用原始傷害
        if (is_defensive_counter) {
            current_player->life -= original_damage;
            if (current_player->life < 0) current_player->life = 0;
            log_engine("Mulan takes full damage: %d, remaining life: %d", original_damage, current_player->life);
            g->totalDamage = 0; // 清除待處理傷害
        }
        return;
    }
    
    // Get card from hand (note: vector uses 1-based indexing, card_index is also 1-based)
    int32_t card_id = current_player->hand.array[*card_index];
    
    log_engine("Mulan dropping card ID %d to get KI", card_id);
    
    // Move card from hand to graveyard
    pushbackVector(&current_player->graveyard, card_id);
    
    // Remove from hand using eraseVector (which handles 1-based indexing correctly)
    eraseVector(&current_player->hand, *card_index);
    
    // Get KI based on card type and level
    card_type type = get_card_type(card_id);
    int ki_gained = 0;
    int damage_reduced = 0;
    
    if (type == CARD_TYPE_DEFENSE) {
        ki_gained = get_card_level(card_id); // Defense cards give KI equal to level
        damage_reduced = get_card_level(card_id); // 防禦牌減少等同等級的傷害
    } else if (type == CARD_TYPE_GENERAL) {
        ki_gained = 2; // General cards give 2 KI
        damage_reduced = 1; // 一般牌減少1點傷害
    }
    
    current_player->mulan.KI_TOKEN += ki_gained;
    
    // 如果是防禦反擊模式，處理傷害減免
    if (is_defensive_counter) {
        int final_damage = original_damage - damage_reduced;
        if (final_damage < 0) final_damage = 0;
        
        current_player->life -= final_damage;
        if (current_player->life < 0) current_player->life = 0;
        
        log_engine("Mulan defensive counter: reduced %d damage, took %d damage, remaining life: %d", 
                   damage_reduced, final_damage, current_player->life);
        g->totalDamage = 0; // 清除待處理傷害
    }
    
    log_engine("Mulan gained %d KI TOKEN(s), total: %d", ki_gained, current_player->mulan.KI_TOKEN);
}

enum state get_next_state_get_ki(game* g, void* input_data) {
    if (!g || !input_data) return GET_KI;
    
    // 檢查是否是防禦反擊模式結束
    // 如果totalDamage已經被清除（設為0），表示防禦反擊已處理完成
    // 在這種情況下，需要將控制權還給原來的攻擊方
    if (g->totalDamage == 0) {
        // 將回合玩家切換回攻擊方（花木蘭的對手）
        g->now_turn_player_id = 1 - g->now_turn_player_id;
        log_engine("Mulan defensive counter completed, switching back to attacker P%d", g->now_turn_player_id);
    }
    
    // After getting (or not getting) KI, return to main menu
    return CHOOSE_MOVE;
}

// ========== SPEND_KI_FOR_ATK State Implementation ==========

bool validate_spend_ki_for_atk(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* ki_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mulan
    if (current_player->character != 4) {
        log_engine("SPEND_KI_FOR_ATK can only be used by Mulan (character 4)");
        return false;
    }
    
    // Valid KI amounts: 0 (not use) or positive values up to available KI
    if (*ki_amount < 0 || *ki_amount > current_player->mulan.KI_TOKEN) {
        log_engine("Invalid KI amount %d (available: %d)", *ki_amount, current_player->mulan.KI_TOKEN);
        return false;
    }
    
    return true;
}

void process_spend_ki_for_atk_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* ki_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*ki_amount == 0) {
        log_engine("Mulan chose not to spend KI for attack");
        return;
    }
    
    log_engine("Mulan spending %d KI for attack metamorphosis", *ki_amount);
    
    // Consume KI tokens
    current_player->mulan.KI_TOKEN -= *ki_amount;
    
    // Apply attack boost based on KI spent
    int attack_boost = *ki_amount * 2; // Each KI gives +2 attack
    g->nowATK += attack_boost;
    
    log_engine("Mulan gained +%d ATK from %d KI, total ATK: %d", 
               attack_boost, *ki_amount, g->nowATK);
    
    log_engine("Remaining KI: %d", current_player->mulan.KI_TOKEN);
}

enum state get_next_state_spend_ki_for_atk(game* g, void* input_data) {
    if (!g || !input_data) return SPEND_KI_FOR_ATK;
    
    // After spending KI for attack, return to main menu
    return CHOOSE_MOVE;
}

// ========== SPEND_KI_FOR_DRAW State Implementation ==========

bool validate_spend_ki_for_draw(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* ki_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mulan
    if (current_player->character != 4) {
        log_engine("SPEND_KI_FOR_DRAW can only be used by Mulan (character 4)");
        return false;
    }
    
    // Valid KI amounts: 0 (not use) or positive values up to available KI
    if (*ki_amount < 0 || *ki_amount > current_player->mulan.KI_TOKEN) {
        log_engine("Invalid KI amount %d (available: %d)", *ki_amount, current_player->mulan.KI_TOKEN);
        return false;
    }
    
    return true;
}

void process_spend_ki_for_draw_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* ki_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*ki_amount == 0) {
        log_engine("Mulan chose not to spend KI for drawing");
        return;
    }
    
    log_engine("Mulan spending %d KI for defense skill (drawing cards)", *ki_amount);
    
    // Consume KI tokens
    current_player->mulan.KI_TOKEN -= *ki_amount;
    
    // Draw cards based on KI spent
    int cards_to_draw = *ki_amount; // Each KI allows drawing 1 card
    int cards_drawn = 0;
    
    for (int i = 0; i < cards_to_draw && current_player->deck.SIZE > 0; i++) {
        int32_t drawn_card = popup_vector(&current_player->deck);
        pushbackVector(&current_player->hand, drawn_card);
        cards_drawn++;
        log_engine("Drew card ID %d", drawn_card);
    }
    
    log_engine("Mulan drew %d cards using %d KI", cards_drawn, *ki_amount);
    log_engine("Remaining KI: %d", current_player->mulan.KI_TOKEN);
}

enum state get_next_state_spend_ki_for_draw(game* g, void* input_data) {
    if (!g || !input_data) return SPEND_KI_FOR_DRAW;
    
    // After spending KI for drawing, return to main menu
    return CHOOSE_MOVE;
}

// ========== SPEND_KI_FOR_MOV State Implementation ==========

bool validate_spend_ki_for_mov(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* ki_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mulan
    if (current_player->character != 4) {
        log_engine("SPEND_KI_FOR_MOV can only be used by Mulan (character 4)");
        return false;
    }
    
    // Valid KI amounts: 0 (not use) or positive values up to available KI
    if (*ki_amount < 0 || *ki_amount > current_player->mulan.KI_TOKEN) {
        log_engine("Invalid KI amount %d (available: %d)", *ki_amount, current_player->mulan.KI_TOKEN);
        return false;
    }
    
    return true;
}

void process_spend_ki_for_mov_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* ki_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*ki_amount == 0) {
        log_engine("Mulan chose not to spend KI for movement");
        return;
    }
    
    log_engine("Mulan spending %d KI for move metamorphosis", *ki_amount);
    
    // Consume KI tokens
    current_player->mulan.KI_TOKEN -= *ki_amount;
    
    // Apply movement boost based on KI spent
    int movement_boost = *ki_amount; // Each KI gives +1 movement
    g->nowMOV += movement_boost;
    
    log_engine("Mulan gained +%d MOV from %d KI, total MOV: %d", 
               movement_boost, *ki_amount, g->nowMOV);
    
    log_engine("Remaining KI: %d", current_player->mulan.KI_TOKEN);
}

enum state get_next_state_spend_ki_for_mov(game* g, void* input_data) {
    if (!g || !input_data) return SPEND_KI_FOR_MOV;
    
    // After spending KI for movement, return to main menu
    return CHOOSE_MOVE;
}

// ========== DROP_ONE_DRAW_ONE State Implementation ==========

bool validate_drop_one_draw_one(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mulan
    if (current_player->character != 4) {
        log_engine("DROP_ONE_DRAW_ONE can only be used by Mulan (character 4)");
        return false;
    }
    
    if (*card_index == 0) return true; // 0 means not do it
    
    // Check if card index is valid (1-based indexing for hand)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for DROP_ONE_DRAW_ONE (hand size: %d)", 
                   *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Check if there are cards in deck to draw
    if (current_player->deck.SIZE == 0) {
        log_engine("No cards in deck to draw");
        return false;
    }
    
    return true;
}

void process_drop_one_draw_one_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Mulan chose not to drop and draw");
        return;
    }
    
    // Get card from hand (1-based access)
    int32_t dropped_card = current_player->hand.array[*card_index - 1];
    
    log_engine("Mulan dropping card ID %d and drawing one", dropped_card);
    
    // Move card from hand to graveyard
    pushbackVector(&current_player->graveyard, dropped_card);
    
    // Remove from hand (1-based: shift elements)
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Draw one card
    if (current_player->deck.SIZE > 0) {
        int32_t drawn_card = popup_vector(&current_player->deck);
        pushbackVector(&current_player->hand, drawn_card);
        log_engine("Drew card ID %d", drawn_card);
    }
    
    log_engine("Drop-draw completed. Hand size: %d", current_player->hand.SIZE);
}

enum state get_next_state_drop_one_draw_one(game* g, void* input_data) {
    if (!g || !input_data) return DROP_ONE_DRAW_ONE;
    
    // After drop-draw (or choosing not to), return to main menu
    return CHOOSE_MOVE;
}

// ========== PUT_TO_ANOTHER_SIDE State Implementation ==========

bool validate_put_to_another_side(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mulan
    if (current_player->character != 4) {
        log_engine("PUT_TO_ANOTHER_SIDE can only be used by Mulan (character 4)");
        return false;
    }
    
    // Valid choices: 0 (no), 1 (yes)
    if (*choice != 0 && *choice != 1) {
        log_engine("Invalid choice %d (must be 0 or 1)", *choice);
        return false;
    }
    
    return true;
}

void process_put_to_another_side_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* choice = (int8_t*)input_data;
    
    if (*choice == 0) {
        log_engine("Mulan chose not to move target to another side");
        return;
    }
    
    // Get target player (usually opponent)
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    player* current_player = &g->players[g->now_turn_player_id];
    
    uint8_t current_x = target->locate[0];
    uint8_t current_y = target->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    
    log_engine("Mulan moving target to another side");
    
    // Move to the opposite side of the grid
    // If target is on left half (x < 4.5), move to right; otherwise move to left
    if (current_x < 4) {
        // Move to right side
        new_x = 8 - current_x; // Mirror position
    } else {
        // Move to left side
        new_x = 8 - current_x; // Mirror position
    }
    
    // Ensure new position is valid and not occupied
    if (current_player->locate[0] == new_x && current_player->locate[1] == new_y) {
        // If target position is occupied, find nearest available position
        for (int offset = 1; offset <= 4; offset++) {
            // Try right first
            if (new_x + offset <= 8 && 
                !(current_player->locate[0] == new_x + offset && current_player->locate[1] == new_y)) {
                new_x = new_x + offset;
                break;
            }
            // Try left
            if (new_x - offset >= 0 && 
                !(current_player->locate[0] == new_x - offset && current_player->locate[1] == new_y)) {
                new_x = new_x - offset;
                break;
            }
        }
    }
    
    // Update target position
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(current_x, current_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    log_engine("Target moved to another side from position %d (%d,%d) to position %d (%d,%d)", 
               old_pos, current_x, current_y, new_pos, new_x, new_y);
}

enum state get_next_state_put_to_another_side(game* g, void* input_data) {
    if (!g || !input_data) return PUT_TO_ANOTHER_SIDE;
    
    // After moving (or not moving) target, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSE_MOVE_NEARBY State Implementation ==========

bool validate_choose_move_nearby(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* direction = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is a character that supports nearby movement
    // 1=Snow White, 4=Mulan, 5=Kaguya
    if (current_player->character != 1 &&
        current_player->character != 4 &&
        current_player->character != 5) {
        log_engine("CHOOSE_MOVE_NEARBY can only be used by Snow White, Mulan, or Kaguya (characters 1, 4, 5)");
        return false;
    }
    
    // 檢查輝夜姬上下文
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_RESTLESS_BLOODLUST) {
        // 躁動血性模式：必須移動，不允許 0
        if (*direction != -1 && *direction != 1) {
            log_engine("Kaguya restless bloodlust requires movement direction (-1 or 1)");
            return false;
        }
        return true;
    }
    
    // 原有邏輯：Valid directions: -1 (left), 0 (no move), 1 (right)
    if (*direction < -1 || *direction > 1) {
        log_engine("Invalid direction %d (must be -1, 0, or 1)", *direction);
        return false;
    }
    
    // Snow White must move (cannot choose 0)
    if (current_player->character == 1 && *direction == 0) {
        log_engine("Snow White must choose a direction to move nearby (0 not allowed)");
        return false;
    }
    
    return true;
}

void process_choose_move_nearby_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* direction = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // 檢查輝夜姬上下文
    kaguya_context_t context = GET_KAGUYA_CONTEXT(g);
    
    if (context == KAGUYA_CONTEXT_RESTLESS_BLOODLUST) {
        // 輝夜姬躁動血性：移動對手到自己旁邊
        int target_player_id = 1 - g->now_turn_player_id;
        bool success = kaguya_move_opponent_nearby(g, g->now_turn_player_id, target_player_id, *direction);
        
        if (success) {
            log_engine("Kaguya moved opponent nearby using restless bloodlust, direction: %d", *direction);
        } else {
            log_engine("Failed to move opponent nearby for Kaguya restless bloodlust");
        }
        
        // 清除上下文
        SET_KAGUYA_CONTEXT(g, KAGUYA_CONTEXT_NORMAL);
        return;
    }
    
    // 原有邏輯：移動自己到對手旁邊
    if (*direction == 0) {
        log_engine("Player %d chose not to move nearby", g->now_turn_player_id);
        return;
    }
    
    // Get target player to move nearby to
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    
    uint8_t target_x = target->locate[0];
    uint8_t target_y = target->locate[1];
    uint8_t new_x = current_player->locate[0];
    uint8_t new_y = current_player->locate[1];
    
    log_engine("Player %d (character %d) moving nearby to target at (%d,%d), direction: %d",
               g->now_turn_player_id, current_player->character, target_x, target_y, *direction);
    
    // Calculate new position next to target
    if (*direction == -1) {
        // Move to left of target
        new_x = (target_x > 0) ? target_x - 1 : target_x + 1; // If can't go left, go right
    } else if (*direction == 1) {
        // Move to right of target
        new_x = (target_x < 8) ? target_x + 1 : target_x - 1; // If can't go right, go left
    }
    new_y = target_y; // Same y coordinate
    
    // Check if new position is valid and not occupied by target
    if (new_x == target_x && new_y == target_y) {
        log_engine("Cannot move to target's exact position");
        return;
    }
    
    // Update current player position
    uint8_t old_x = current_player->locate[0];
    uint8_t old_y = current_player->locate[1];
    current_player->locate[0] = new_x;
    current_player->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(old_x, old_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    log_engine("Player %d moved from position %d (%d,%d) to nearby position %d (%d,%d)",
               g->now_turn_player_id, old_pos, old_x, old_y, new_pos, new_x, new_y);
}

enum state get_next_state_choose_move_nearby(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVE_NEARBY;
    
    // After moving (or not moving) nearby, return to main menu
    return CHOOSE_MOVE;
}

// ========== SPEND_ENERGY State Implementation ==========

bool validate_spend_energy(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* energy_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Match Girl (character 7)
    if (current_player->character != 7) {
        log_engine("SPEND_ENERGY can only be used by Match Girl (character 7)");
        return false;
    }
    
    // Check if player has enough energy
    if (*energy_amount <= 0) {
        log_engine("Cannot spend non-positive energy amount: %d", *energy_amount);
        return false;
    }
    
    if (current_player->energy < *energy_amount) {
        log_engine("Insufficient energy: has %d, needs %d", current_player->energy, *energy_amount);
        return false;
    }
    
    return true;
}

void process_spend_energy_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* energy_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Spend energy
    current_player->energy -= *energy_amount;
    
    // Match Girl gets bonus based on energy spent
    // For every 3 energy spent, gain +1 ATK or DEF (3:1 ratio)
    int energy_bonus = *energy_amount / 3;
    if (g->nowATK > 0) {
        g->nowATK += energy_bonus;
        log_engine("Match Girl spent %d energy, gained %d ATK (total ATK: %d)",
                   *energy_amount, energy_bonus, g->nowATK);
    } else if (g->nowDEF > 0) {
        g->nowDEF += energy_bonus;
        log_engine("Match Girl spent %d energy, gained %d DEF (total DEF: %d)",
                   *energy_amount, energy_bonus, g->nowDEF);
    } else {
        // Default to ATK bonus
        g->nowATK += energy_bonus;
        log_engine("Match Girl spent %d energy, gained %d ATK", *energy_amount, energy_bonus);
    }
    
    log_engine("Match Girl energy remaining: %d", current_player->energy);
}

enum state get_next_state_spend_energy(game* g, void* input_data) {
    if (!g || !input_data) return SPEND_ENERGY;
    
    // After spending energy for bonus, return to main menu
    return CHOOSE_MOVE;
}

// ========== SPEND_LIFE State Implementation ==========

bool validate_spend_life(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* life_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Match Girl (character 7)
    if (current_player->character != 7) {
        log_engine("SPEND_LIFE can only be used by Match Girl (character 7)");
        return false;
    }
    
    // Check if player has enough life
    if (*life_amount <= 0) {
        log_engine("Cannot spend non-positive life amount: %d", *life_amount);
        return false;
    }
    
    if (current_player->life <= *life_amount) {
        log_engine("Cannot spend life: would result in death (life: %d, spending: %d)", 
                   current_player->life, *life_amount);
        return false;
    }
    
    return true;
}

void process_spend_life_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* life_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Spend life
    current_player->life -= *life_amount;
    
    // Match Girl draws cards in return for life spent
    // Exchange rate: 1 life = 1 card draw
    int cards_drawn = matchGirl_draw_cards(current_player, *life_amount);
    
    log_engine("Match Girl spent %d life to draw %d cards (life: %d, hand size: %d)",
               *life_amount, cards_drawn, current_player->life, current_player->hand.SIZE);
}

enum state get_next_state_spend_life(game* g, void* input_data) {
    if (!g || !input_data) return SPEND_LIFE;
    
    // After converting life to energy, return to main menu
    return CHOOSE_MOVE;
}

// ========== RECYCLE_MATCH State Implementation ==========

bool validate_recycle_match(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Match Girl (character 7)
    if (current_player->character != 7) {
        log_engine("RECYCLE_MATCH can only be used by Match Girl (character 7)");
        return false;
    }
    
    // Check if card index is valid (0 means skip)
    if (*card_index == 0) return true;
    
    // Get opponent player
    int opponent_id = get_opponent_player_id(g, g->now_turn_player_id);
    if (opponent_id < 0) {
        log_engine("Cannot find opponent for Match Girl");
        return false;
    }
    
    player* opponent = &g->players[opponent_id];
    
    // Check if there are any match cards (ID 134) in opponent's graveyard
    int match_count = 0;
    for (int i = 0; i < opponent->graveyard.SIZE; i++) {
        if (opponent->graveyard.array[i] == 134) { // Fire match card ID
            match_count++;
        }
    }
    
    if (match_count == 0) {
        log_engine("No match cards available in opponent's graveyard");
        return false;
    }
    
    // Check if requested number of matches doesn't exceed available
    if (*card_index > match_count) {
        log_engine("Requested %d matches but only %d available in opponent's graveyard",
                   *card_index, match_count);
        return false;
    }
    
    return true;
}

void process_recycle_match_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Match Girl chose not to recycle any match card");
        return;
    }
    
    // Get opponent player
    int opponent_id = get_opponent_player_id(g, g->now_turn_player_id);
    if (opponent_id < 0) {
        log_engine("Cannot find opponent for Match Girl");
        return;
    }
    
    // Use Match Girl's function to recycle matches from opponent's graveyard
    int matches_recycled = matchGirl_return_matches_from_graveyard(g, g->now_turn_player_id, opponent_id, *card_index);
    
    // Match Girl gains energy for recycling matches
    current_player->energy += matches_recycled;
    if (current_player->energy > 25) current_player->energy = 25;
    
    log_engine("Match Girl recycled %d match cards from opponent's graveyard, gained %d energy (total: %d)",
               matches_recycled, matches_recycled, current_player->energy);
}

enum state get_next_state_recycle_match(game* g, void* input_data) {
    if (!g || !input_data) return RECYCLE_MATCH;
    
    // After recycling match, return to main menu
    return CHOOSE_MOVE;
}

// ========== DROP_CARD State Implementation ==========

bool validate_drop_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Support both Match Girl (character 7) and Little Red Hood (character 0)
    if (current_player->character != 7 && current_player->character != 0) {
        log_engine("DROP_CARD can only be used by Match Girl (character 7) or Little Red Hood (character 0)");
        return false;
    }
    
    // Additional validation for Little Red Hood
    if (current_player->character == 0) {
        // Check if there's a pending cache slot for board cache metamorphosis
        int pending_slot = redHood_get_pending_cache_slot(g->now_turn_player_id);
        if (pending_slot == -1) {
            log_engine("No pending cache slot for Little Red Hood");
            return false;
        }
    }
    
    // Check if card index is valid (0 means skip)
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for hand (size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    return true;
}

void process_drop_card_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        if (current_player->character == 7) {
            log_engine("Match Girl chose not to drop any card");
        } else if (current_player->character == 0) {
            log_engine("Little Red Hood chose not to use passive effect");
        }
        return;
    }
    
    // Get the card from hand
    int32_t card_id = current_player->hand.array[*card_index - 1];
    
    // Character-specific drop card processing
    if (current_player->character == 7) { // Match Girl
        // Remove from hand and add to graveyard
        eraseVector(&current_player->hand, *card_index - 1);
        pushbackVector(&current_player->graveyard, card_id);
        
        // Match Girl gains energy for dropping cards
        current_player->energy += 1;
        
        // Draw a new card from deck if available
        if (current_player->deck.SIZE > 0) {
            int32_t new_card_id = current_player->deck.array[0];
            eraseVector(&current_player->deck, 0);
            pushbackVector(&current_player->hand, new_card_id);
            
            log_engine("Match Girl dropped card ID %d, gained 1 energy, drew card ID %d (energy: %d)", 
                       card_id, new_card_id, current_player->energy);
        } else {
            log_engine("Match Girl dropped card ID %d, gained 1 energy, no cards to draw (energy: %d)", 
                       card_id, current_player->energy);
        }
        
    } else if (current_player->character == 0) { // Little Red Hood
        // Check if this is for passive effects (overload burn, mutation sensing, or board cache)
        int pending_slot = redHood_get_pending_cache_slot(g->now_turn_player_id);
        
        if (pending_slot >= 0) {
            // Board cache: store card to cache slot
            if (redHood_store_card_to_cache(g, g->now_turn_player_id, *card_index)) {
                log_engine("Little Red Hood stored card ID %d to cache slot %d", card_id, pending_slot);
            } else {
                log_engine("Failed to store card to cache for Little Red Hood");
            }
        } else {
            // Passive effects: discard card and apply effect
            int skill_level = redHood_get_skill_card_level(card_id);
            if (skill_level > 0) {
                // Remove from hand and add to graveyard
                eraseVector(&current_player->hand, *card_index - 1);
                pushbackVector(&current_player->graveyard, card_id);
                
                // Apply passive effect based on current context
                // TODO: This needs to be enhanced to determine which passive effect is being applied
                log_engine("Little Red Hood discarded skill card ID %d (level %d) for passive effect", 
                           card_id, skill_level);
            } else {
                log_engine("Little Red Hood tried to discard non-skill card ID %d", card_id);
            }
        }
    }
}

enum state get_next_state_drop_card(game* g, void* input_data) {
    if (!g || !input_data) return DROP_CARD;
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Character-specific next state handling
    if (current_player->character == 7) { // Match Girl
        // After dropping card, return to main menu
        return CHOOSE_MOVE;
        
    } else if (current_player->character == 0) { // Little Red Hood
        int pending_slot = redHood_get_pending_cache_slot(g->now_turn_player_id);
        
        if (pending_slot >= 0) {
            // Board cache completed, check if more metamorphosis can be triggered
            // TODO: In full implementation, check if there are more metamorphosis cards to process
            return CHOOSE_MOVE;
        } else {
            // Passive effect completed, return to original action
            // TODO: This should return to the state that triggered the passive effect
            return CHOOSE_MOVE;
        }
    }
    
    // Default fallback
    return CHOOSE_MOVE;
}

// ========== TRIGGER_COMBO State Implementation ==========

bool validate_trigger_combo(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* trigger_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Dorothy (character 7)
    if (current_player->character != 7) {
        log_engine("TRIGGER_COMBO can only be used by Dorothy (character 7)");
        return false;
    }
    
    // Choice validation: 0 = don't trigger, 1 = trigger combo
    if (*trigger_choice < 0 || *trigger_choice > 1) {
        log_engine("Invalid trigger choice %d (must be 0 or 1)", *trigger_choice);
        return false;
    }
    
    // If triggering combo, need at least 1 combo token
    if (*trigger_choice == 1 && current_player->dorothy.COMBO_TOKEN < 1) {
        log_engine("Cannot trigger combo: insufficient combo tokens (has %d)", current_player->dorothy.COMBO_TOKEN);
        return false;
    }
    
    return true;
}

void process_trigger_combo_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* trigger_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*trigger_choice == 0) {
        log_engine("Dorothy chose not to trigger combo");
        return;
    }
    
    // Trigger combo: spend 1 combo token for effect
    current_player->dorothy.COMBO_TOKEN -= 1;
    
    // Dorothy's combo effect: next card gets doubled effect
    // This could be implemented by setting a flag or modifier
    // For now, give immediate bonus to current action
    if (g->nowATK > 0) {
        g->nowATK *= 2;
        log_engine("Dorothy triggered combo: doubled ATK to %d (combo tokens remaining: %d)", 
                   g->nowATK, current_player->dorothy.COMBO_TOKEN);
    } else if (g->nowDEF > 0) {
        g->nowDEF *= 2;
        log_engine("Dorothy triggered combo: doubled DEF to %d (combo tokens remaining: %d)", 
                   g->nowDEF, current_player->dorothy.COMBO_TOKEN);
    } else if (g->nowMOV > 0) {
        g->nowMOV *= 2;
        log_engine("Dorothy triggered combo: doubled MOV to %d (combo tokens remaining: %d)", 
                   g->nowMOV, current_player->dorothy.COMBO_TOKEN);
    } else {
        // No current action, give energy instead
        current_player->energy += 2;
        log_engine("Dorothy triggered combo: gained 2 energy (total: %d, combo tokens: %d)", 
                   current_player->energy, current_player->dorothy.COMBO_TOKEN);
    }
}

enum state get_next_state_trigger_combo(game* g, void* input_data) {
    if (!g || !input_data) return TRIGGER_COMBO;
    
    // After triggering combo (or not), return to main menu
    return CHOOSE_MOVE;
}

// ========== SPEND_COMBO State Implementation ==========

bool validate_spend_combo(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* combo_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Dorothy (character 7)
    if (current_player->character != 7) {
        log_engine("SPEND_COMBO can only be used by Dorothy (character 7)");
        return false;
    }
    
    // Check if player has enough combo tokens
    if (*combo_amount <= 0) {
        log_engine("Cannot spend non-positive combo tokens: %d", *combo_amount);
        return false;
    }
    
    if (current_player->dorothy.COMBO_TOKEN < *combo_amount) {
        log_engine("Insufficient combo tokens: has %d, needs %d", current_player->dorothy.COMBO_TOKEN, *combo_amount);
        return false;
    }
    
    return true;
}

void process_spend_combo_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* combo_amount = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Spend combo tokens
    current_player->dorothy.COMBO_TOKEN -= *combo_amount;
    
    // Dorothy's special combo spending effects
    // Each combo token spent gives multiple benefits
    for (int i = 0; i < *combo_amount; i++) {
        // Each token gives: +1 energy, +1 card draw (if deck available)
        current_player->energy += 1;
        
        if (current_player->deck.SIZE > 0) {
            int32_t new_card_id = current_player->deck.array[0];
            eraseVector(&current_player->deck, 0);
            pushbackVector(&current_player->hand, new_card_id);
            
            log_engine("Dorothy spent combo token %d: gained 1 energy, drew card ID %d", 
                       i + 1, new_card_id);
        } else {
            log_engine("Dorothy spent combo token %d: gained 1 energy, no cards to draw", i + 1);
        }
    }
    
    log_engine("Dorothy spent %d combo tokens total (remaining: %d, energy: %d)", 
               *combo_amount, current_player->dorothy.COMBO_TOKEN, current_player->energy);
}

enum state get_next_state_spend_combo(game* g, void* input_data) {
    if (!g || !input_data) return SPEND_COMBO;
    
    // After spending combo tokens, return to main menu
    return CHOOSE_MOVE;
}

// ========== GET_ULTRA State Implementation ==========

bool validate_get_ultra(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* ultra_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Dorothy (character 7)
    if (current_player->character != 7) {
        log_engine("GET_ULTRA can only be used by Dorothy (character 7)");
        return false;
    }
    
    // Choice validation: 0 = don't get ultra, 1 = get ultra
    if (*ultra_choice < 0 || *ultra_choice > 1) {
        log_engine("Invalid ultra choice %d (must be 0 or 1)", *ultra_choice);
        return false;
    }
    
    // To get ultra, Dorothy needs at least 3 combo tokens as cost
    if (*ultra_choice == 1 && current_player->dorothy.COMBO_TOKEN < 3) {
        log_engine("Cannot get ultra: needs 3 combo tokens, has %d", current_player->dorothy.COMBO_TOKEN);
        return false;
    }
    
    return true;
}

void process_get_ultra_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* ultra_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*ultra_choice == 0) {
        log_engine("Dorothy chose not to get ultra");
        return;
    }
    
    // Spend 3 combo tokens to get ultra effect
    current_player->dorothy.COMBO_TOKEN -= 3;
    
    // Dorothy's ultra effect: massive temporary power boost
    // This is her ultimate ability
    g->nowATK += 5;  // Huge attack boost
    g->nowDEF += 3;  // Solid defense boost
    g->nowMOV += 2;  // Movement boost
    current_player->energy += 3;  // Energy boost
    
    // Draw 2 cards if available
    int cards_drawn = 0;
    for (int i = 0; i < 2 && current_player->deck.SIZE > 0; i++) {
        int32_t new_card_id = current_player->deck.array[0];
        eraseVector(&current_player->deck, 0);
        pushbackVector(&current_player->hand, new_card_id);
        cards_drawn++;
    }
    
    log_engine("Dorothy activated ULTRA: +5 ATK, +3 DEF, +2 MOV, +3 energy, drew %d cards (combo tokens: %d)", 
               cards_drawn, current_player->dorothy.COMBO_TOKEN);
    log_engine("Dorothy's current power: ATK %d, DEF %d, MOV %d, energy %d", 
               g->nowATK, g->nowDEF, g->nowMOV, current_player->energy);
}

enum state get_next_state_get_ultra(game* g, void* input_data) {
    if (!g || !input_data) return GET_ULTRA;
    
    // After getting ultra (or not), return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSE_TENTACLE_LOCATION State Implementation ==========

bool validate_choose_tentacle_location(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mermaid (character 6)
    if (current_player->character != 6) {
        log_engine("CHOOSE_TENTACLE_LOCATION can only be used by Mermaid (character 6)");
        return false;
    }
    
    // Valid location range: 0-8 (positions on the grid)
    if (*location < 0 || *location > 8) {
        log_engine("Invalid tentacle location %d (must be 0-8)", *location);
        return false;
    }
    
    // Check if location is already occupied by a tentacle
    for (int i = 0; i < g->tentacle_TOKEN_locate.SIZE; i++) {
        if (g->tentacle_TOKEN_locate.array[i] == *location) {
            log_engine("Location %d is already occupied by a tentacle", *location);
            return false;
        }
    }
    
    // Check if location is occupied by a player
    for (int p = 0; p < 4; p++) {
        int player_pos = coordinates_to_position(g->players[p].locate[0], g->players[p].locate[1]);
        if (player_pos == *location) {
            log_engine("Location %d is occupied by player %d", *location, p);
            return false;
        }
    }
    
    return true;
}

void process_choose_tentacle_location_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Place tentacle at chosen location
    pushbackVector(&g->tentacle_TOKEN_locate, *location);
    
    uint8_t x, y;
    position_to_coordinates(*location, &x, &y);
    
    log_engine("Mermaid placed tentacle at position %d (%d,%d). Total tentacles: %d", 
               *location, x, y, g->tentacle_TOKEN_locate.SIZE);
}

enum state get_next_state_choose_tentacle_location(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_TENTACLE_LOCATION;
    
    // After placing tentacle, return to main menu
    return CHOOSE_MOVE;
}

// ========== MOVE_TO_TANTACLE State Implementation ==========

bool validate_move_to_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* target_location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mermaid (character 6)
    if (current_player->character != 6) {
        log_engine("MOVE_TO_TANTACLE can only be used by Mermaid (character 6)");
        return false;
    }
    
    // Check if target location is valid
    if (*target_location < 0 || *target_location > 8) {
        log_engine("Invalid move location %d (must be 0-8)", *target_location);
        return false;
    }
    
    // Check if target location is a tentacle or current position
    int current_pos = coordinates_to_position(current_player->locate[0], current_player->locate[1]);
    bool is_valid_target = (*target_location == current_pos);
    
    for (int i = 0; i < g->tentacle_TOKEN_locate.SIZE; i++) {
        if (g->tentacle_TOKEN_locate.array[i] == *target_location) {
            is_valid_target = true;
            break;
        }
    }
    
    if (!is_valid_target) {
        log_engine("Cannot move to location %d: not a tentacle location or current position", *target_location);
        return false;
    }
    
    return true;
}

void process_move_to_tantacle_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* target_location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    uint8_t old_x = current_player->locate[0];
    uint8_t old_y = current_player->locate[1];
    uint8_t new_x, new_y;
    
    position_to_coordinates(*target_location, &new_x, &new_y);
    
    // Move mermaid to target location
    current_player->locate[0] = new_x;
    current_player->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(old_x, old_y);
    
    log_engine("Mermaid moved from position %d (%d,%d) to tentacle location %d (%d,%d)", 
               old_pos, old_x, old_y, *target_location, new_x, new_y);
}

enum state get_next_state_move_to_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return MOVE_TO_TANTACLE;
    
    // After moving to tentacle, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSE_TANTACLE State Implementation ==========

bool validate_choose_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* tentacle_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mermaid (character 6)
    if (current_player->character != 6) {
        log_engine("CHOOSE_TANTACLE can only be used by Mermaid (character 6)");
        return false;
    }
    
    // Check if there are any tentacles to choose from
    if (g->tentacle_TOKEN_locate.SIZE == 0) {
        log_engine("No tentacles available to choose");
        return false;
    }
    
    // Check if tentacle index is valid (0-based)
    if (*tentacle_index < 0 || *tentacle_index >= g->tentacle_TOKEN_locate.SIZE) {
        log_engine("Invalid tentacle index %d (must be 0-%d)", *tentacle_index, g->tentacle_TOKEN_locate.SIZE - 1);
        return false;
    }
    
    return true;
}

void process_choose_tantacle_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* tentacle_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Get selected tentacle location
    int32_t tentacle_location = g->tentacle_TOKEN_locate.array[*tentacle_index];
    uint8_t x, y;
    position_to_coordinates(tentacle_location, &x, &y);
    
    log_engine("Mermaid selected tentacle %d at position %d (%d,%d)", 
               *tentacle_index, tentacle_location, x, y);
    
    // Store selected tentacle for future operations
    // For now, just log the selection
}

enum state get_next_state_choose_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_TANTACLE;
    
    // After choosing tentacle, proceed to move the selected tentacle
    return MOVE_TANTACLE;
}

// ========== MOVE_TANTACLE State Implementation ==========

bool validate_move_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* new_location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mermaid (character 6)
    if (current_player->character != 6) {
        log_engine("MOVE_TANTACLE can only be used by Mermaid (character 6)");
        return false;
    }
    
    // Check if new location is valid
    if (*new_location < 0 || *new_location > 8) {
        log_engine("Invalid new tentacle location %d (must be 0-8)", *new_location);
        return false;
    }
    
    // Check if new location is not occupied by another tentacle
    for (int i = 0; i < g->tentacle_TOKEN_locate.SIZE; i++) {
        if (g->tentacle_TOKEN_locate.array[i] == *new_location) {
            log_engine("Location %d is already occupied by another tentacle", *new_location);
            return false;
        }
    }
    
    // Check if new location is not occupied by a player
    for (int p = 0; p < 4; p++) {
        int player_pos = coordinates_to_position(g->players[p].locate[0], g->players[p].locate[1]);
        if (player_pos == *new_location) {
            log_engine("Location %d is occupied by player %d", *new_location, p);
            return false;
        }
    }
    
    return true;
}

void process_move_tantacle_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* new_location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // For this implementation, move the first tentacle
    // In a complete implementation, this would be the previously selected tentacle
    if (g->tentacle_TOKEN_locate.SIZE > 0) {
        int32_t old_location = g->tentacle_TOKEN_locate.array[0];
        g->tentacle_TOKEN_locate.array[0] = *new_location;
        
        uint8_t old_x, old_y, new_x, new_y;
        position_to_coordinates(old_location, &old_x, &old_y);
        position_to_coordinates(*new_location, &new_x, &new_y);
        
        log_engine("Mermaid moved tentacle from position %d (%d,%d) to position %d (%d,%d)", 
                   old_location, old_x, old_y, *new_location, new_x, new_y);
    } else {
        log_engine("No tentacles available to move");
    }
}

enum state get_next_state_move_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return MOVE_TANTACLE;
    
    // After moving tentacle, return to main menu
    return CHOOSE_MOVE;
}

// ========== DROPCARD_MOVE_TANTACLE State Implementation ==========

bool validate_dropcard_move_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Mermaid (character 6)
    if (current_player->character != 6) {
        log_engine("DROPCARD_MOVE_TANTACLE can only be used by Mermaid (character 6)");
        return false;
    }
    
    // Check if card index is valid (1-based, 0 means skip)
    if (*card_index == 0) return true; // Skip action
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for hand (size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Check if there are tentacles to move
    if (g->tentacle_TOKEN_locate.SIZE == 0) {
        log_engine("No tentacles available to move");
        return false;
    }
    
    return true;
}

void process_dropcard_move_tantacle_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Mermaid chose not to drop a card for tentacle movement");
        return;
    }
    
    // Get and drop the card
    int32_t card_id = current_player->hand.array[*card_index - 1];
    eraseVector(&current_player->hand, *card_index - 1);
    pushbackVector(&current_player->graveyard, card_id);
    
    // Move tentacle as reward for dropping card
    // For simplicity, move the first tentacle one position
    if (g->tentacle_TOKEN_locate.SIZE > 0) {
        int32_t old_location = g->tentacle_TOKEN_locate.array[0];
        int32_t new_location = (old_location + 1) % 9; // Wrap around
        
        // Find empty location if wrapped position is occupied
        while (true) {
            bool occupied = false;
            
            // Check tentacles
            for (int i = 1; i < g->tentacle_TOKEN_locate.SIZE; i++) {
                if (g->tentacle_TOKEN_locate.array[i] == new_location) {
                    occupied = true;
                    break;
                }
            }
            
            // Check players
            if (!occupied) {
                for (int p = 0; p < 4; p++) {
                    int player_pos = coordinates_to_position(g->players[p].locate[0], g->players[p].locate[1]);
                    if (player_pos == new_location) {
                        occupied = true;
                        break;
                    }
                }
            }
            
            if (!occupied) break;
            new_location = (new_location + 1) % 9;
            if (new_location == old_location) break; // Prevent infinite loop
        }
        
        g->tentacle_TOKEN_locate.array[0] = new_location;
        
        uint8_t old_x, old_y, new_x, new_y;
        position_to_coordinates(old_location, &old_x, &old_y);
        position_to_coordinates(new_location, &new_x, &new_y);
        
        log_engine("Mermaid dropped card ID %d and moved tentacle from position %d (%d,%d) to position %d (%d,%d)", 
                   card_id, old_location, old_x, old_y, new_location, new_x, new_y);
    } else {
        log_engine("Mermaid dropped card ID %d but no tentacles to move", card_id);
    }
}

enum state get_next_state_dropcard_move_tantacle(game* g, void* input_data) {
    if (!g || !input_data) return DROPCARD_MOVE_TANTACLE;
    
    // After dropping card and moving tentacle, return to main menu
    return CHOOSE_MOVE;
}

// ========== APPEND_DESTINY_TOKEN State Implementation ==========

bool validate_append_destiny_token(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* token_value = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Scheherazade (character 9)
    if (current_player->character != 9) {
        log_engine("APPEND_DESTINY_TOKEN can only be used by Scheherazade (character 9)");
        return false;
    }
    
    // Valid token values: -3 to -1 (skill cards) or 1 to 10 (basic cards)
    if ((*token_value < -3 || *token_value > 10) || *token_value == 0) {
        log_engine("Invalid token value %d (must be -3 to -1 or 1 to 10)", *token_value);
        return false;
    }
    
    return true;
}

void process_append_destiny_token_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* token_value = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Add new destiny token location (use token_value as location for now)
    int32_t location = (*token_value > 0) ? *token_value : (-*token_value + 6); // Map negative values to 7-9
    pushbackVector(&current_player->scheherazade.destiny_TOKEN_locate, location);
    
    // Add token type (default to blue = 1)
    pushbackVector(&current_player->scheherazade.destiny_TOKEN_type, 1);
    
    log_engine("Scheherazade appended destiny token with value %d at location %d (total tokens: %d)", 
               *token_value, location, current_player->scheherazade.destiny_TOKEN_locate.SIZE);
}

enum state get_next_state_append_destiny_token(game* g, void* input_data) {
    if (!g || !input_data) return APPEND_DESTINY_TOKEN;
    
    // After appending token, return to main menu
    return CHOOSE_MOVE;
}

// ========== FLIP_TOKEN_TO_RED State Implementation ==========

bool validate_flip_token_to_red(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* token_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Scheherazade (character 9)
    if (current_player->character != 9) {
        log_engine("FLIP_TOKEN_TO_RED can only be used by Scheherazade (character 9)");
        return false;
    }
    
    // Check if choice is valid (0 = don't flip, others = token values)
    if (*token_choice == 0) return true; // Don't flip
    
    if ((*token_choice < -3 || *token_choice > 10) || (*token_choice >= -3 && *token_choice <= 0 && *token_choice != -1 && *token_choice != -2 && *token_choice != -3)) {
        log_engine("Invalid token choice %d for flipping", *token_choice);
        return false;
    }
    
    // Check if there are tokens to flip
    if (current_player->scheherazade.destiny_TOKEN_locate.SIZE == 0) {
        log_engine("No destiny tokens available to flip");
        return false;
    }
    
    return true;
}

void process_flip_token_to_red_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* token_choice = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*token_choice == 0) {
        log_engine("Scheherazade chose not to flip any token to red");
        return;
    }
    
    // Find and flip matching token to red
    bool found = false;
    for (int i = 0; i < current_player->scheherazade.destiny_TOKEN_locate.SIZE; i++) {
        // For simplicity, flip the first blue token found
        if (current_player->scheherazade.destiny_TOKEN_type.array[i] == 1) { // Blue token
            current_player->scheherazade.destiny_TOKEN_type.array[i] = 2; // Change to red
            found = true;
            
            log_engine("Scheherazade flipped token %d at location %d from blue to red", 
                       i, current_player->scheherazade.destiny_TOKEN_locate.array[i]);
            break;
        }
    }
    
    if (!found) {
        log_engine("No blue tokens found to flip to red");
    }
}

enum state get_next_state_flip_token_to_red(game* g, void* input_data) {
    if (!g || !input_data) return FLIP_TOKEN_TO_RED;
    
    // After flipping token, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSE_TOKEN State Implementation ==========

bool validate_choose_token(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* token_index = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Scheherazade (character 9)
    if (current_player->character != 9) {
        log_engine("CHOOSE_TOKEN can only be used by Scheherazade (character 9)");
        return false;
    }
    
    // Check if giving up (-1) or valid token index
    if (*token_index == -1) return true; // Give up
    
    if (*token_index < 0 || *token_index >= current_player->scheherazade.destiny_TOKEN_locate.SIZE) {
        log_engine("Invalid token index %d (must be -1 or 0-%d)", 
                   *token_index, current_player->scheherazade.destiny_TOKEN_locate.SIZE - 1);
        return false;
    }
    
    return true;
}

void process_choose_token_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* token_index = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*token_index == -1) {
        log_engine("Scheherazade gave up choosing token");
        current_player->scheherazade.selectToken = -1;
        return;
    }
    
    // Select the token
    current_player->scheherazade.selectToken = *token_index;
    
    int32_t token_location = current_player->scheherazade.destiny_TOKEN_locate.array[*token_index];
    int32_t token_type = current_player->scheherazade.destiny_TOKEN_type.array[*token_index];
    
    log_engine("Scheherazade selected destiny token %d at location %d (type: %s)", 
               *token_index, token_location, (token_type == 1) ? "blue" : "red");
}

enum state get_next_state_choose_token(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_TOKEN;
    
    // After choosing token, return to main menu
    return CHOOSE_MOVE;
}

// ========== TOKEN_GOAL State Implementation ==========

bool validate_token_goal(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* goal_location = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Scheherazade (character 9)
    if (current_player->character != 9) {
        log_engine("TOKEN_GOAL can only be used by Scheherazade (character 9)");
        return false;
    }
    
    // Check if a token is selected
    if (current_player->scheherazade.selectToken == -1) {
        log_engine("No token selected for moving");
        return false;
    }
    
    // Valid goal locations: -3 to -1 (skill) or 1 to 10 (basic)
    if ((*goal_location < -3 || *goal_location > 10) || *goal_location == 0) {
        log_engine("Invalid goal location %d (must be -3 to -1 or 1 to 10)", *goal_location);
        return false;
    }
    
    return true;
}

void process_token_goal_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* goal_location = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    int selected_token = current_player->scheherazade.selectToken;
    if (selected_token == -1) {
        log_engine("No token selected to move");
        return;
    }
    
    // Get old location
    int32_t old_location = current_player->scheherazade.destiny_TOKEN_locate.array[selected_token];
    
    // Move token to goal location
    int32_t new_location = (*goal_location > 0) ? *goal_location : (-*goal_location + 6);
    current_player->scheherazade.destiny_TOKEN_locate.array[selected_token] = new_location;
    
    log_engine("Scheherazade moved destiny token %d from location %d to goal location %d", 
               selected_token, old_location, new_location);
    
    // Reset selection
    current_player->scheherazade.selectToken = -1;
}

enum state get_next_state_token_goal(game* g, void* input_data) {
    if (!g || !input_data) return TOKEN_GOAL;
    
    // After moving token to goal, return to main menu
    return CHOOSE_MOVE;
}

// ========== SET_TARGET_LOCATE_TO_NEARBY State Implementation ==========

bool validate_set_target_locate_to_nearby(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Scheherazade (character 9)
    if (current_player->character != 9) {
        log_engine("SET_TARGET_LOCATE_TO_NEARBY can only be used by Scheherazade (character 9)");
        return false;
    }
    
    // Valid location range: 1-9
    if (*location < 1 || *location > 9) {
        log_engine("Invalid location %d (must be 1-9)", *location);
        return false;
    }
    
    return true;
}

void process_set_target_locate_to_nearby_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* location = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Get target player
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    
    // Convert location to coordinates (1-9 to 0-8)
    int pos = *location - 1;
    uint8_t new_x, new_y;
    position_to_coordinates(pos, &new_x, &new_y);
    
    // Get old position
    uint8_t old_x = target->locate[0];
    uint8_t old_y = target->locate[1];
    int old_pos = coordinates_to_position(old_x, old_y);
    
    // Set target to nearby location
    target->locate[0] = new_x;
    target->locate[1] = new_y;
    
    log_engine("Scheherazade moved target from position %d (%d,%d) to nearby location %d (%d,%d)", 
               old_pos, old_x, old_y, pos, new_x, new_y);
}

enum state get_next_state_set_target_locate_to_nearby(game* g, void* input_data) {
    if (!g || !input_data) return SET_TARGET_LOCATE_TO_NEARBY;
    
    // After setting target location, return to main menu
    return CHOOSE_MOVE;
}

// ========== SEND_CARD State Implementation ==========

bool validate_send_card(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Check if current player is Alice (character 3) or Scheherazade (character 9)
    if (current_player->character != 3 && current_player->character != 9) {
        log_engine("SEND_CARD can only be used by Alice (character 3) or Scheherazade (character 9)");
        return false;
    }
    
    // 0 means stop sending
    if (*card_choice == 0) return true;
    
    // Positive values: hand (1-based), negative values: graveyard (1-based)
    if (*card_choice > 0) {
        // Sending from hand
        if (*card_choice > current_player->hand.SIZE) {
            log_engine("Invalid hand card index %d (hand size: %d)", *card_choice, current_player->hand.SIZE);
            return false;
        }
    } else {
        // Sending from graveyard
        int graveyard_index = -*card_choice;
        if (graveyard_index > current_player->graveyard.SIZE) {
            log_engine("Invalid graveyard card index %d (graveyard size: %d)", graveyard_index, current_player->graveyard.SIZE);
            return false;
        }
    }
    
    return true;
}

void process_send_card_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_choice = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_choice == 0) {
        log_engine("Scheherazade stopped sending cards");
        return;
    }
    
    // Get target player
    int target_player_id = 1 - g->now_turn_player_id;
    player* target = &g->players[target_player_id];
    
    int32_t card_id;
    
    if (*card_choice > 0) {
        // Send from hand
        card_id = current_player->hand.array[*card_choice - 1];
        eraseVector(&current_player->hand, *card_choice - 1);
        
        log_engine("Scheherazade sent card ID %d from hand to target", card_id);
    } else {
        // Send from graveyard
        int graveyard_index = -*card_choice - 1;
        card_id = current_player->graveyard.array[graveyard_index];
        eraseVector(&current_player->graveyard, graveyard_index);
        
        log_engine("Scheherazade sent card ID %d from graveyard to target", card_id);
    }
    
    // Add card to target's hand
    pushbackVector(&target->hand, card_id);
    
    log_engine("Target received card ID %d (hand size now: %d)", card_id, target->hand.SIZE);
}

enum state get_next_state_send_card(game* g, void* input_data) {
    if (!g || !input_data) return SEND_CARD;
    
    // After sending card, return to main menu
    return CHOOSE_MOVE;
}

// ========== CHOOSE_MOVE_DIS State Implementation ==========

bool validate_choose_move_dis(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* distance = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    // Valid distance range depends on the last card used and movement limits
    // For general validation, allow distances from 0 to the current movement value
    if (*distance < 0 || *distance > g->nowMOV) {
        log_engine("Invalid movement distance %d (must be 0-%d based on current MOV)", *distance, g->nowMOV);
        return false;
    }
    
    return true;
}

void process_choose_move_dis_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* distance = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*distance == 0) {
        log_engine("Player chose not to move (distance: 0)");
        return;
    }
    
    // Get current position
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    int current_pos = coordinates_to_position(current_x, current_y);
    
    // Calculate new position based on distance
    // For simplicity, move horizontally by the distance (with wrapping)
    uint8_t new_x = (current_x + *distance) % 3;
    uint8_t new_y = current_y;
    
    // Check if new position is valid and not occupied
    bool position_valid = true;
    
    // Check if position is occupied by opponent
    for (int p = 0; p < 4; p++) {
        if (p != g->now_turn_player_id) {
            if (g->players[p].locate[0] == new_x && g->players[p].locate[1] == new_y) {
                position_valid = false;
                log_engine("Target position (%d,%d) is occupied by player %d", new_x, new_y, p);
                break;
            }
        }
    }
    
    if (!position_valid) {
        // Try alternative positions
        for (int offset = 1; offset <= 2; offset++) {
            uint8_t alt_x = (current_x + *distance + offset) % 3;
            uint8_t alt_y = current_y;
            
            bool alt_valid = true;
            for (int p = 0; p < 4; p++) {
                if (p != g->now_turn_player_id) {
                    if (g->players[p].locate[0] == alt_x && g->players[p].locate[1] == alt_y) {
                        alt_valid = false;
                        break;
                    }
                }
            }
            
            if (alt_valid) {
                new_x = alt_x;
                new_y = alt_y;
                position_valid = true;
                break;
            }
        }
    }
    
    if (position_valid) {
        // Update player position
        current_player->locate[0] = new_x;
        current_player->locate[1] = new_y;
        
        int new_pos = coordinates_to_position(new_x, new_y);
        
        log_engine("Player moved distance %d from position %d (%d,%d) to position %d (%d,%d)", 
                   *distance, current_pos, current_x, current_y, new_pos, new_x, new_y);
    } else {
        log_engine("No valid position found for movement distance %d", *distance);
    }
}

enum state get_next_state_choose_move_dis(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVE_DIS;
    
    // After choosing movement distance, return to main menu
    return CHOOSE_MOVE;
}