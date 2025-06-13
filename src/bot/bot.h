#ifndef BOT_H
#define BOT_H

#include "../../API/architecture.h"

typedef enum {
    BOT_DIFFICULTY_EASY,
    BOT_DIFFICULTY_MEDIUM,
    BOT_DIFFICULTY_HARD
} bot_difficulty_t;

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

#endif // BOT_H