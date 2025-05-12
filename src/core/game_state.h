#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "../../API/architecture.h"
#include <stdbool.h>

// Alias API's game struct to GameState for turn manager
typedef game GameState;

// Reset all fields of GameState to default zero values
void resetGameState(GameState* state);

// Save current GameState to a binary file
bool saveGameState(const GameState* state, const char* filePath);

// Load GameState from a binary file
bool loadGameState(GameState* state, const char* filePath);

// Clone a GameState (heap allocation); caller must free
GameState* cloneGameState(const GameState* state);

#endif // GAME_STATE_H