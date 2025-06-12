#include "interface.h"
#include "../core/game_engine.h" // For init_game, engine_provide_state_to_client_api, process_action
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

// Sends action data to the game engine in standalone mode.
void send_data(void *data, size_t size) {
    if (data == NULL) {
        fprintf(stderr, "Interface Error: data pointer is NULL in send_data.\n");
        return;
    }
    
    // DEBUG: Log what interface receives
    int* int_data = (int*)data;
    log_engine("Interface: DEBUG: Received data=%d, size=%zu\n", *int_data, size);
    printf("Interface: DEBUG: Raw bytes: %02x %02x %02x %02x\n",
           ((unsigned char*)data)[0], ((unsigned char*)data)[1],
           ((unsigned char*)data)[2], ((unsigned char*)data)[3]);
    
    // Process the input directly - engine manages its own state
    log_engine("Interface: Sending action to engine (current state: %d)\n", get_current_state());
    process_state_input(data);
    log_engine("Interface: Action processed, new state: %d\n", get_current_state());
}

// Destroys/cleans up the client interface for standalone mode.
void destroy_client() {
    // In standalone mode, there might be no specific resources to clean up
    // that were allocated by this interface layer itself.
    // Game engine cleanup, if any, would be handled elsewhere or not needed if it's static.
    printf("Interface: Destroying client (standalone mode).\n");
}