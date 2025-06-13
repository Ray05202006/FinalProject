#include "bot.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

static bot_config_t bot_config = {
    .difficulty = BOT_DIFFICULTY_MEDIUM,
    .player_id = 1,
    .character_id = 0,
    .aggressive_mode = false,
    .conservative_mode = false
};

void init_bot(bot_config_t* config) {
    if (config) {
        bot_config = *config;
    }
    srand(time(NULL));
}

void cleanup_bot() {
    // Cleanup resources if needed
}

void set_bot_difficulty(bot_difficulty_t difficulty) {
    bot_config.difficulty = difficulty;
}

bot_difficulty_t get_bot_difficulty() {
    return bot_config.difficulty;
}

int32_t get_bot_decision(game* game_state) {
    if (!game_state) {
        return 0;
    }
    
    switch (game_state->status) {
        case CHOOSE_MOVE:
            return bot_decide_choose_move(game_state);
            
        case USE_ATK:
        case USE_DEF:
        case USE_MOV:
            return bot_decide_use_card(game_state, game_state->status);
            
        case BUY_CARD_TYPE:
            return bot_decide_buy_card_type(game_state);
            
        case REMOVE_HG:
            return bot_decide_remove_card(game_state);
            
        case CHOOSE_MOVING_DIR:
            return bot_decide_movement_direction(game_state);
            
        case USE_SKILL:
            return bot_decide_skill_usage(game_state);
            
        default:
            // For unknown states, return a safe default
            return 0;
    }
}

int32_t bot_decide_choose_move(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    
    // Check if bot should focus (gain energy)
    if (bot_should_focus(game_state)) {
        return 0; // Focus
    }
    
    // Check if bot should attack
    if (bot_should_attack(game_state)) {
        return 1; // Use attack cards
    }
    
    // Check if bot should defend (when low on health)
    if (bot_should_defend(game_state)) {
        return 2; // Use defense cards
    }
    
    // Check if bot should move (when not in optimal position)
    if (bot_should_move(game_state)) {
        return 3; // Use move cards
    }
    
    // Check if bot should buy cards
    if (bot_should_buy_card(game_state)) {
        return 6; // Buy card
    }
    
    // Default: end turn
    return 10; // End turn
}

int32_t bot_decide_use_card(game* game_state, enum state card_type) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Simple strategy: use first available card of the requested type
    for (int i = 0; i < bot_player->hand.SIZE; i++) {        
        // Basic card type checking (simplified)
        // In a real implementation, you'd check card properties from card data
        bool should_use = false;
        
        switch (card_type) {
            case USE_ATK:
                // Use any card for attack (simplified)
                should_use = true;
                break;
            case USE_DEF:
                // Use any card for defense (simplified)
                should_use = true;
                break;
            case USE_MOV:
                // Use any card for movement (simplified)
                should_use = true;
                break;
            default:
                break;
        }
        
        if (should_use) {
            return i + 1; // Return 1-based index
        }
    }
    
    return 0; // Stop using cards
}

int32_t bot_decide_buy_card_type(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Simple strategy based on current needs
    if (bot_player->life < bot_player->maxlife / 2) {
        return 2; // Buy defense cards when low on health
    }
    
    if (bot_player->energy >= 5) {
        return 1; // Buy attack cards when high on energy
    }
    
    return 3; // Default to move cards
}

int32_t bot_decide_remove_card(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Remove first card from hand if available
    if (bot_player->hand.SIZE > 0) {
        return 1; // Remove first hand card (1-based index)
    }
    
    return 0; // Cancel focus if no cards to remove
}

int32_t bot_decide_movement_direction(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    uint8_t opponent_id = 1 - bot_player_id;
    
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[opponent_id];
    
    // Move towards opponent for attack
    if (bot_player->locate[0] > opponent->locate[0]) {
        return 0; // Move left
    } else {
        return 1; // Move right
    }
}

int32_t bot_decide_skill_usage(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Use first available skill card
    for (int i = 0; i < bot_player->hand.SIZE; i++) {
        return i + 1; // Return 1-based index of first card
    }
    
    return 0; // No skills to use
}

bool bot_should_focus(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Focus is only allowed as the first action of the turn
    // Remove first_action_of_turn check - not in architecture
    if (false) { // Always skip this block
        return false;
    }
    
    // Focus when energy is low and we have cards to remove
    bool low_energy = bot_player->energy < 3;
    bool has_cards_to_remove = (bot_player->hand.SIZE > 0 || bot_player->graveyard.SIZE > 0);
    
    return low_energy && has_cards_to_remove;
}

bool bot_should_attack(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[1 - bot_player_id];
    
    // Attack when we have energy and cards, and opponent is in range
    bool has_energy = bot_player->energy >= 2;
    bool has_cards = bot_player->hand.SIZE > 0;
    bool opponent_in_range = abs(bot_player->locate[0] - opponent->locate[0]) <= 2;
    
    return has_energy && has_cards && opponent_in_range;
}

bool bot_should_defend(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Defend when health is low
    return bot_player->life <= bot_player->maxlife / 3;
}

bool bot_should_move(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[1 - bot_player_id];
    
    // Move when not in optimal attack range
    int distance = abs(bot_player->locate[0] - opponent->locate[0]);
    return distance > 2 && bot_player->hand.SIZE > 0;
}

bool bot_should_buy_card(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Buy cards when we have energy and small hand
    return bot_player->energy >= 4 && bot_player->hand.SIZE < 3;
}

bool bot_should_end_turn(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // End turn when low on energy or no useful actions
    return bot_player->energy < 2 || bot_player->hand.SIZE == 0;
}