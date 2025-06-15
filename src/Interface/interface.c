#include "interface.h"
#include "../core/game_engine.h" // For init_game, engine_provide_state_to_client_api, process_action
#include "../tui/tui_validation.h" // For anti-cheat validation
#include <string.h>             // For memcpy
#include <stdio.h>              // For printf (optional, for debugging)

// Initializes the client interface for standalone mode.
void init_client() {
    // We'll initialize the game separately after character selection
    printf("Interface: Client initialized (standalone mode).\n");
}

// Receives the current game state from the engine in standalone mode.
void receive(game *game_status) {
    if (game_status == NULL) {
        fprintf(stderr, "Interface Error: game_status pointer is NULL in receive.\n");
        return;
    }
    // Option 1: If game_engine.h provides a direct copy function
    engine_provide_state_to_client_api(game_status);

    // Option 2: If game_engine.h provides a getter for the state pointer
    /*
    game* current_engine_state = get_current_game_state();
    if (current_engine_state) {
        memcpy(game_status, current_engine_state, sizeof(game));
    } else {
        fprintf(stderr, "Interface Error: Failed to get game state from engine.\n");
        // Handle error, perhaps by zeroing out game_status or setting an error state
        memset(game_status, 0, sizeof(game)); 
    }
    */
}

// Sends action data to the game engine in standalone mode with anti-cheat validation.
void send_data(void *data, size_t size) {
    if (data == NULL) {
        fprintf(stderr, "Interface Error: data pointer is NULL in send_data.\n");
        log_engine("SECURITY: Rejected NULL data pointer");
        return;
    }
    
    if (size != sizeof(int) && size != sizeof(int8_t) && size != sizeof(int32_t)) {
        fprintf(stderr, "Interface Error: Invalid data size %zu\n", size);
        log_engine("SECURITY: Rejected invalid data size %zu", size);
        return;
    }
    
    // Get current game state for validation
    game current_game_state;
    receive(&current_game_state);
    
    // Get current state from engine
    enum state current_state = get_current_state();
    
    // ANTI-CHEAT: Final validation before sending to engine
    validation_result validation = validate_state_input(current_state, data, &current_game_state);
    
    if (!validation.is_valid) {
        // LOG POTENTIAL CHEATING ATTEMPT
        log_engine("SECURITY VIOLATION: Invalid input detected!");
        log_engine("  State: %d", current_state);
        log_engine("  Input: %d", *(int*)data);
        log_engine("  Error: %s", validation.error_message);
        log_engine("  Player: %d", current_game_state.now_turn_player_id);
        
        // In competition mode, this would trigger cheating detection
        fprintf(stderr, "SECURITY: Input validation failed - potential cheating detected!\n");
        fprintf(stderr, "  Rejected input: %d for state: %d\n", *(int*)data, current_state);
        fprintf(stderr, "  Reason: %s\n", validation.error_message);
        
        // For now, reject the input. In competition mode, this could 
        // trigger game forfeit or penalty
        return;
    }
    
    // Input is validated and clean - safe to send to engine
    log_engine("Interface: Validated clean input %d for state %d", *(int*)data, current_state);
    
    // DEBUG: Log what interface receives (only after validation)
    int* int_data = (int*)data;
    log_engine("Interface: DEBUG: Sending validated data=%d, size=%zu", *int_data, size);
    
    // Process the validated input - engine receives only clean data
    log_engine("Interface: Sending validated action to engine (state: %d)", current_state);
    process_state_input(data);
    
    enum state new_state = get_current_state();
    log_engine("Interface: Action processed successfully, new state: %d", new_state);
    
    // Additional integrity check - ensure state transition is valid
    if (new_state == current_state && current_state != CHOOSE_MOVE) {
        // State didn't change when it should have - potential issue
        log_engine("WARNING: State didn't change after processing input (state: %d, input: %d)", 
                  current_state, *(int*)data);
    }
}

// Destroys/cleans up the client interface for standalone mode.
void destroy_client() {
    // In standalone mode, there might be no specific resources to clean up
    // that were allocated by this interface layer itself.
    // Game engine cleanup, if any, would be handled elsewhere or not needed if it's static.
    printf("Interface: Destroying client (standalone mode).\n");
}