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
    // Placeholder: Print a message indicating an action was received.
    // In a real implementation, this function would parse action_data
    // based on current_game_state.status and update the game state.
    printf("Game Engine: Received action of size %zu bytes. Processing not yet implemented.\n", size);
    if (action_data) {
        // Potentially log the first few bytes or type of action if known
    }
    // Example: after processing, the state might change
    // current_game_state.status = ...;
    // current_game_state.now_turn_player_id = ...;
}

// A function to simulate the engine providing its state to the client API
void engine_provide_state_to_client_api(game *target_game_state_buffer) {
    if (target_game_state_buffer) {
        memcpy(target_game_state_buffer, &current_game_state, sizeof(game));
    }
}