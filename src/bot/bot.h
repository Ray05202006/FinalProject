#ifndef BOT_H
#define BOT_H

#include "../../API/architecture.h"
#include "character_strategies.h"

typedef enum {
    BOT_DIFFICULTY_EASY,
    BOT_DIFFICULTY_MEDIUM,
    BOT_DIFFICULTY_HARD
} bot_difficulty_t;

// 動作類型枚舉（對應 CHOOSE_MOVE 狀態的選項）
typedef enum {
    BOT_ACTION_FOCUS = 0,
    BOT_ACTION_ATTACK = 1,
    BOT_ACTION_DEFEND = 2,
    BOT_ACTION_MOVE = 3,
    BOT_ACTION_SKILL = 4,
    BOT_ACTION_SPECIAL = 5,
    BOT_ACTION_BUY = 6,
    BOT_ACTION_METAMORPHOSIS = 7,
    BOT_ACTION_ALCHEMY = 8,
    BOT_ACTION_AWAKEN = 9,
    BOT_ACTION_END_TURN = 10,
    BOT_ACTION_COUNT = 11
} bot_action_type_t;

// 動作優先級結構體
typedef struct action_priority_t {
    bot_action_type_t actions[BOT_ACTION_COUNT];
    float priorities[BOT_ACTION_COUNT];
    int count;
} action_priority_t;

// 動作有效性檢測結果
typedef struct {
    bool valid_actions[BOT_ACTION_COUNT];
    int valid_count;
} action_validity_t;

typedef struct {
    bot_difficulty_t difficulty;
    uint8_t player_id;
    uint8_t character_id;
    bool aggressive_mode;
    bool conservative_mode;
} bot_config_t;

void init_bot(bot_config_t* config);
void cleanup_bot();
int32_t get_bot_decision(game* game_state);
void set_bot_difficulty(bot_difficulty_t difficulty);
bot_difficulty_t get_bot_difficulty();

int32_t simple_bot_choose_move(game* game_state);
int32_t bot_decide_choose_move(game* game_state);
int32_t bot_decide_use_card(game* game_state, enum state card_type);
int32_t bot_decide_buy_card_type(game* game_state);
int32_t bot_decide_remove_card(game* game_state);
int32_t bot_decide_movement_direction(game* game_state);
int32_t bot_decide_skill_usage(game* game_state);

bool bot_should_focus(game* game_state);
bool bot_should_attack(game* game_state);
bool bot_should_defend(game* game_state);
bool bot_should_move(game* game_state);
bool bot_should_buy_card(game* game_state);
bool bot_should_end_turn(game* game_state);

// 優先級決策系統
action_validity_t get_valid_actions(game* game_state);
int32_t get_action_by_priority(game* game_state, action_priority_t* priority_config);
action_priority_t get_default_action_priority(game* game_state);
bool is_action_valid(game* game_state, bot_action_type_t action);

// 角色專屬策略函數
int32_t character_based_decide_buy_card_type(game* game_state);
int32_t character_based_decide_action_priority(game* game_state);
int32_t character_based_decide_target(game* game_state);
bool character_based_should_use_ultimate(game* game_state);
int32_t character_based_evaluate_position(game* game_state);

#endif // BOT_H