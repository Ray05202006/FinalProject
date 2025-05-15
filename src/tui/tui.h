#ifndef TUI_H
#define TUI_H

#include "../../API/architecture.h" // Include game structures

// Function to initialize the TUI
void init_tui();

// Function to run the main TUI loop (will be expanded later)
void run_tui();

// Function to cleanup and close the TUI
void close_tui();

// Function to display game state (will be called by run_tui)
void display_game_state(game *current_game_state);

#endif // TUI_H
