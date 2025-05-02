#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "../core/game_state.h"

// Initialize SDL2, window and renderer
void initUI(void);

// Load textures and other graphical assets
void loadGameResources(void);

// Poll SDL events and translate to game inputs
void processInput(GameState* state);

// Render the current game state to the screen
void updateGameUI(GameState* state);

#endif // UI_MANAGER_H