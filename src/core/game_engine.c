// filepath: /home/raylinux/CP113-2/FinalProject/src/core/game_engine.c
#include "game_engine.h"
#include "../util/card.h" // For card functions
#include "../character/character_manager.h" // For character initialization


// Static instance of the game state
static game current_game_state;

// Setup a game with specific characters and starting configuration
void setup_game(uint8_t player0_character, uint8_t player1_character) {
    // Clear the entire game state structure
    memset(&current_game_state, 0, sizeof(game));

    current_game_state.playerMode = 0; // 0 for 1v1 MODE
    current_game_state.relicMode = 0;  // 0 for no Relic Mode initially
    current_game_state.now_turn_player_id = 0; // Player 0 starts

    initialize_character(&current_game_state.players[0], player0_character); // Initialize Player 0 
    initialize_character(&current_game_state.players[1], player1_character); // Initialize Player 1
    
    // Initialize game-wide vectors if any (mermaid's tentacle for example)
    current_game_state.tentacle_TOKEN_locate = initVector();

    // Initialize relic related vectors
    current_game_state.relicDeck = initVector();
    current_game_state.relicGraveyard = initVector();

    // Initialize basicBuyDeck (example: 3 levels for 4 types)
    setup_basicBuyDeck();

    current_game_state.status = CHOOSE_MOVE; // Initial game state: Player 0 chooses a move

    // Initialize other game state variables
    current_game_state.nowATK = 0;
    current_game_state.nowDEF = 0;
    current_game_state.nowMOV = 0;
    current_game_state.nowUsingCardID = 0;
    current_game_state.nowShowingCards = initVector();
    current_game_state.totalDamage = 0;

    // Relics array can be zeroed out
    memset(current_game_state.relic, 0, sizeof(current_game_state.relic));

    printf("Game engine initialized with characters: Player 0: %d, Player 1: %d\n", 
           player0_character, player1_character);
    printf("Player %d's turn.\n", current_game_state.now_turn_player_id);
}

// Returns a pointer to the current game state
game* get_current_game_state() {
    return &current_game_state;
}

// Processes an action received from a client (TUI or AI)
void process_action(void *action_data, size_t size) {
    if (action_data == NULL || size == 0) {
        printf("Game Engine: Invalid action data received.\n");
        return;
    }

    // Parse action based on current game state
    switch (current_game_state.status) {
        case CHOOSE_MOVE: {
            if (size == sizeof(int32_t)) {
                int32_t move = *(int32_t*)action_data;
                process_choose_move(move);
            }
            break;
        }
        
        case USE_ATK: {
            if (size == sizeof(int32_t)) {
                int32_t card_index = *(int32_t*)action_data;
                process_use_attack_card(card_index);
            }
            break;
        }
        
        case USE_DEF: {
            if (size == sizeof(int32_t)) {
                int32_t card_index = *(int32_t*)action_data;
                process_use_defense_card(card_index);
            }
            break;
        }
        
        case USE_MOV: {
            if (size == sizeof(int32_t)) {
                int32_t card_index = *(int32_t*)action_data;
                process_use_move_card(card_index);
            }
            break;
        }
        
        case BUY_CARD_TYPE: {
            if (size == sizeof(int32_t)) {
                int32_t card_type = *(int32_t*)action_data;
                process_buy_card(card_type);
            }
            break;
        }
        
        case CHOOSE_IDENTITY: {
            if (size == sizeof(int8_t)) {
                int8_t identity = *(int8_t*)action_data;
                process_choose_identity(identity);
            }
            break;
        }
        
        default:
            printf("Game Engine: Unhandled game state %d for action processing.\n", current_game_state.status);
            break;
    }
    
    printf("Game Engine: Processed action for state %d\n", current_game_state.status);
}

// A function to simulate the engine providing its state to the client API
void engine_provide_state_to_client_api(game *target_game_state_buffer) {
    if (target_game_state_buffer) {
        memcpy(target_game_state_buffer, &current_game_state, sizeof(game));
    }
}

// Action processing functions implementation
void process_choose_move(int32_t move) {
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    
    switch(move) {
        case 0: // Focus - draw card and gain energy
            draw_cards(current_player, 1);
            current_player->energy = (current_player->energy < 255) ? current_player->energy + 1 : 255;
            next_turn();
            break;
            
        case 1: // Use attack cards
            current_game_state.nowATK = 0;
            current_game_state.status = USE_ATK;
            break;
            
        case 2: // Use defense cards  
            current_game_state.nowDEF = 0;
            current_game_state.status = USE_DEF;
            break;
            
        case 3: // Use move cards
            current_game_state.nowMOV = 0;
            current_game_state.status = USE_MOV;
            break;
            
        case 6: // Buy card
            current_game_state.status = BUY_CARD_TYPE;
            break;
            
        case 10: // End turn
            next_turn();
            break;
            
        default:
            printf("Invalid move choice: %d\n", move);
            break;
    }
}

void process_use_attack_card(int32_t card_index) {
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    
    if (card_index == 0) {
        // Stop using attack cards, apply accumulated damage
        if (current_game_state.nowATK > 0) {
            // Apply damage to opponent
            int opponent_id = 1 - current_game_state.now_turn_player_id;
            player* opponent = &current_game_state.players[opponent_id];
            
            int damage = current_game_state.nowATK - opponent->defense;
            if (damage > 0) {
                opponent->life = (opponent->life > damage) ? opponent->life - damage : 0;
            }
        }
        current_game_state.nowATK = 0;
        current_game_state.status = CHOOSE_MOVE;
        return;
    }
    
    if (card_index > 0 && card_index <= current_player->hand.SIZE) {
        // Use the specified card from hand
        int32_t card_id = current_player->hand.array[card_index - 1];
        // Add card attack value to accumulated attack
        current_game_state.nowATK += get_card_attack_value(card_id);
        
        // Move card from hand to usecards
        pushbackVector(&current_player->usecards, card_id);
        eraseVector(&current_player->hand, card_index - 1);
    }
}

void process_use_defense_card(int32_t card_index) {
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    
    if (card_index == 0) {
        // Stop using defense cards, apply accumulated defense
        current_player->defense += current_game_state.nowDEF;
        current_game_state.nowDEF = 0;
        current_game_state.status = CHOOSE_MOVE;
        return;
    }
    
    if (card_index > 0 && card_index <= current_player->hand.SIZE) {
        int32_t card_id = current_player->hand.array[card_index - 1];
        current_game_state.nowDEF += get_card_defense_value(card_id);
        
        pushbackVector(&current_player->usecards, card_id);
        eraseVector(&current_player->hand, card_index - 1);
    }
}

void process_use_move_card(int32_t card_index) {
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    
    if (card_index == 0) {
        // Stop using move cards
        current_game_state.nowMOV = 0;
        current_game_state.status = CHOOSE_MOVE;
        return;
    }
    
    if (card_index > 0 && card_index <= current_player->hand.SIZE) {
        int32_t card_id = current_player->hand.array[card_index - 1];
        current_game_state.nowMOV += get_card_move_value(card_id);
        
        pushbackVector(&current_player->usecards, card_id);
        eraseVector(&current_player->hand, card_index - 1);
    }
}

void process_buy_card(int32_t card_type) {
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    
    // Simplified card buying logic
    if (current_player->energy > 0) {
        int32_t new_card_id = 100 + card_type; // Simple card ID generation
        pushbackVector(&current_player->graveyard, new_card_id);
        current_player->energy--;
    }
    
    current_game_state.status = CHOOSE_MOVE;
}

void process_choose_identity(int8_t identity) {
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    
    if (current_player->character == 3) { // Alice
        current_player->alice.identity = identity;
    }
    
    current_game_state.status = CHOOSE_MOVE;
}

// Turn management functions
void next_turn() {
    // Reset temporary values
    current_game_state.nowATK = 0;
    current_game_state.nowDEF = 0;
    current_game_state.nowMOV = 0;
    
    // Move used cards to graveyard
    player* current_player = &current_game_state.players[current_game_state.now_turn_player_id];
    for (uint32_t i = 0; i < current_player->usecards.SIZE; i++) {
        pushbackVector(&current_player->graveyard, current_player->usecards.array[i]);
    }
    clearVector(&current_player->usecards);
    
    // Reset defense to base value
    current_player->defense = current_player->maxdefense;
    
    // Switch to next player
    current_game_state.now_turn_player_id = 1 - current_game_state.now_turn_player_id;
    current_game_state.status = CHOOSE_MOVE;
    
    // Draw cards for new turn
    draw_cards(&current_game_state.players[current_game_state.now_turn_player_id], 2);
    
    check_game_end_condition();
}

void check_game_end_condition() {
    // Check if any player has 0 life
    for (int i = 0; i < 2; i++) {
        if (current_game_state.players[i].life == 0) {
            printf("Game Over! Player %d wins!\n", 1 - i);
            // Set a game end state or flag
            return;
        }
    }
}

// Helper functions for card values (simplified implementation)
int get_card_attack_value(int32_t card_id) {
    // Simplified: return basic attack value based on card ID
    if (card_id >= 110 && card_id <= 112) return card_id - 109; // LV1-3 attack cards
    return 1; // Default attack value
}

int get_card_defense_value(int32_t card_id) {
    if (card_id >= 120 && card_id <= 122) return card_id - 119; // LV1-3 defense cards
    return 1; // Default defense value
}

int get_card_move_value(int32_t card_id) {
    if (card_id >= 130 && card_id <= 132) return card_id - 129; // LV1-3 move cards  
    return 1; // Default move value
}