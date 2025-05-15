#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "../../API/architecture.h" // Adjust path as necessary
#include <stddef.h>
#include <stdio.h>  // For printf in process_action (temporary)
#include <string.h> // For memset
#include <stdlib.h> // For exit (if needed)
#include <time.h>   // For random seed

// Initializes the game to a starting state
void init_game();

// Setup a game with specific characters and starting configuration
void setup_game(uint8_t player0_character, uint8_t player1_character);

// Returns a pointer to the current game state
// The TUI/AI will use client.c's receive(), which will internally get this
// For now, this is a direct way for the engine to manage its state
game* get_current_game_state();

// Processes an action received from a client (TUI or AI)
// This will be called by the mechanism that handles client.c's send()
// For now, it might just log the action or do nothing
void process_action(void *action_data, size_t size);

// A function to simulate the engine providing its state to the client API
// In a real scenario, client.c's receive() would trigger something like this
// or read from a shared memory location updated by the engine.
void engine_provide_state_to_client_api(game *target_game_state_buffer);


#endif // GAME_ENGINE_H
