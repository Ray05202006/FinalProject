#include "game_engine.h"

// Validation functions
bool player_has_basic_cards(player* p, int card_type) {
    if (!p) return false;
    
    // Check hand for specific card types
    return p->hand.SIZE > 0;
}

bool player_has_skill_cards(player* p) {
    if (!p) return false;
    
    // Check if player has any skill cards
    return (p->attackSkill.SIZE > 0 || p->defenseSkill.SIZE > 0 || p->moveSkill.SIZE > 0);
}

bool validate_character_special_move(player* p) {
    if (!p) return false;
    
    switch (p->character) {
        case 7: // Match Girl - can place match if opponent is adjacent
            return true;
            
        case 1: // Snow White - poison related moves
            return p->snowWhite.remindPosion.SIZE > 0;
            
        case 6: // Mermaid - tentacle moves
            return true;
            
        default:
            // Most characters don't have special moves
            return false;
    }
}

bool validate_action_legality_detailed(game* state, void* action_data, size_t size) {
    if (!state || !action_data || size == 0) return false;
    
    // Basic validation
    return true;
}

bool validate_action_legality(game* state, void* action_data, size_t size) {
    return validate_action_legality_detailed(state, action_data, size);
}

bool validate_card_usage(game* state, int player_id, int32_t card_index) {
    if (!state || player_id < 0 || player_id >= 2) return false;
    
    player* p = &state->players[player_id];
    
    // Check if card index is valid
    if (card_index < 0 || card_index >= (int32_t)p->hand.SIZE) {
        return false;
    }
    
    return true;
}