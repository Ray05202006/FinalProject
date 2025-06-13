#include "bot.h"
#include <stdlib.h>
#include <math.h>

typedef struct {
    float aggression_factor;
    float defense_factor;
    float energy_management_factor;
    float positioning_factor;
} strategy_weights_t;

static strategy_weights_t get_strategy_weights(bot_difficulty_t difficulty) {
    strategy_weights_t weights;
    
    switch (difficulty) {
        case BOT_DIFFICULTY_EASY:
            weights.aggression_factor = 0.3f;
            weights.defense_factor = 0.8f;
            weights.energy_management_factor = 0.5f;
            weights.positioning_factor = 0.4f;
            break;
            
        case BOT_DIFFICULTY_MEDIUM:
            weights.aggression_factor = 0.6f;
            weights.defense_factor = 0.6f;
            weights.energy_management_factor = 0.7f;
            weights.positioning_factor = 0.7f;
            break;
            
        case BOT_DIFFICULTY_HARD:
            weights.aggression_factor = 0.8f;
            weights.defense_factor = 0.9f;
            weights.energy_management_factor = 0.9f;
            weights.positioning_factor = 0.9f;
            break;
            
        default:
            weights = get_strategy_weights(BOT_DIFFICULTY_MEDIUM);
            break;
    }
    
    return weights;
}

float evaluate_game_state(game* game_state, uint8_t player_id) {
    if (!game_state) return 0.0f;
    
    player* bot_player = &game_state->players[player_id];
    player* opponent = &game_state->players[1 - player_id];
    
    float score = 0.0f;
    
    // Health advantage
    float health_ratio = (float)bot_player->life / (float)bot_player->maxlife;
    float opponent_health_ratio = (float)opponent->life / (float)opponent->maxlife;
    score += (health_ratio - opponent_health_ratio) * 10.0f;
    
    // Energy advantage
    score += (bot_player->energy - opponent->energy) * 2.0f;
    
    // Hand size advantage
    score += (bot_player->hand.SIZE - opponent->hand.SIZE) * 1.5f;
    
    // Positioning (closer to center is generally better)
    int bot_distance_from_center = abs(bot_player->locate[0] - 5);
    int opponent_distance_from_center = abs(opponent->locate[0] - 5);
    score += (opponent_distance_from_center - bot_distance_from_center) * 0.5f;
    
    // Distance to opponent (optimal range consideration)
    int distance_to_opponent = abs(bot_player->locate[0] - opponent->locate[0]);
    if (distance_to_opponent >= 2 && distance_to_opponent <= 3) {
        score += 2.0f; // Optimal attack range
    } else if (distance_to_opponent > 5) {
        score -= 1.0f; // Too far away
    } else if (distance_to_opponent == 1) {
        score -= 0.5f; // Too close, vulnerable
    }
    
    return score;
}

int calculate_threat_level(game* game_state, uint8_t player_id) {
    player* bot_player = &game_state->players[player_id];
    player* opponent = &game_state->players[1 - player_id];
    
    int threat = 0;
    
    // High threat if low on health
    if (bot_player->life <= bot_player->maxlife / 4) {
        threat += 3;
    } else if (bot_player->life <= bot_player->maxlife / 2) {
        threat += 1;
    }
    
    // Threat based on opponent's capabilities
    if (opponent->energy >= 4 && opponent->hand.SIZE >= 2) {
        threat += 2;
    }
    
    // Threat based on distance
    int distance = abs(bot_player->locate[0] - opponent->locate[0]);
    if (distance <= 2 && opponent->hand.SIZE > 0) {
        threat += 1;
    }
    
    return threat;
}

bool should_prioritize_defense(game* game_state, uint8_t player_id) {
    strategy_weights_t weights = get_strategy_weights(get_bot_difficulty());
    int threat_level = calculate_threat_level(game_state, player_id);
    
    return threat_level >= 2 && weights.defense_factor > 0.5f;
}

bool should_prioritize_offense(game* game_state, uint8_t player_id) {
    strategy_weights_t weights = get_strategy_weights(get_bot_difficulty());
    player* bot_player = &game_state->players[player_id];
    player* opponent = &game_state->players[1 - player_id];
    
    // Aggressive when opponent is weak
    bool opponent_weak = opponent->life <= opponent->maxlife / 3;
    
    // Aggressive when we have advantage
    bool has_advantage = bot_player->energy > opponent->energy && 
                        bot_player->hand.SIZE >= opponent->hand.SIZE;
    
    return (opponent_weak || has_advantage) && weights.aggression_factor > 0.5f;
}

int get_optimal_card_for_situation(game* game_state, uint8_t player_id, enum state action_type) {
    player* bot_player = &game_state->players[player_id];
    
    if (bot_player->hand.SIZE == 0) {
        return 0;
    }
    
    // Simple heuristic: use cards based on priority
    // In a real implementation, you would analyze card properties
    
    switch (action_type) {
        case USE_ATK:
            // For attack, prefer higher value cards when possible
            return 1; // Use first card for simplicity
            
        case USE_DEF:
            // For defense, use any available card
            return 1;
            
        case USE_MOV:
            // For movement, consider position and goals
            return 1;
            
        default:
            return 1;
    }
}

bool should_conserve_energy(game* game_state, uint8_t player_id) {
    strategy_weights_t weights = get_strategy_weights(get_bot_difficulty());
    player* bot_player = &game_state->players[player_id];
    
    // Conserve energy when low and no immediate threats
    int threat_level = calculate_threat_level(game_state, player_id);
    
    return bot_player->energy <= 2 && threat_level < 2 && 
           weights.energy_management_factor > 0.6f;
}

int get_best_movement_direction(game* game_state, uint8_t player_id) {
    player* bot_player = &game_state->players[player_id];
    player* opponent = &game_state->players[1 - player_id];
    
    strategy_weights_t weights = get_strategy_weights(get_bot_difficulty());
    
    int current_pos = bot_player->locate[0];
    int opponent_pos = opponent->locate[0];
    int distance = abs(current_pos - opponent_pos);
    
    // If we should prioritize defense, move away when too close
    if (should_prioritize_defense(game_state, player_id) && distance <= 2) {
        return (current_pos < opponent_pos) ? 0 : 1; // Move away
    }
    
    // If we should prioritize offense, move closer but maintain optimal range
    if (should_prioritize_offense(game_state, player_id)) {
        if (distance > 3) {
            return (current_pos < opponent_pos) ? 1 : 0; // Move closer
        } else if (distance <= 1) {
            return (current_pos < opponent_pos) ? 0 : 1; // Move away slightly
        }
    }
    
    // Default: move towards optimal range (2-3 distance)
    if (distance > 3) {
        return (current_pos < opponent_pos) ? 1 : 0; // Move closer
    } else {
        return (current_pos < opponent_pos) ? 0 : 1; // Move away
    }
}

int get_preferred_card_purchase(game* game_state, uint8_t player_id) {
    player* bot_player = &game_state->players[player_id];
    
    // Analyze current deck composition and needs
    int attack_cards = 0;
    int defense_cards = 0;
    int move_cards = 0;
    
    // Count cards in hand (simplified analysis)
    // In real implementation, you'd analyze actual card types
    for (int i = 0; i < bot_player->hand.SIZE; i++) {
        // This would require card type analysis
        attack_cards++; // Placeholder
    }
    
    // Buy based on current needs
    if (should_prioritize_defense(game_state, player_id)) {
        return 2; // Buy defense cards
    }
    
    if (should_prioritize_offense(game_state, player_id)) {
        return 1; // Buy attack cards
    }
    
    // Default to movement for positioning
    return 3;
}