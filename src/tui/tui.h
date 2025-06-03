#ifndef TUI_H
#define TUI_H

#include "../../API/architecture.h" // Include game structures
#include <ncurses.h>

// --- Core TUI functions ---
// Initialize the TUI system
void init_tui();
// Run the main TUI loop
void run_tui();
// Simple AI simulation function  
void simulate_ai_turn(game* game_state);
// Cleanup and close the TUI
void close_tui();

// --- Display functions ---
// Draw a box with given coordinates and dimensions
void draw_box(int x, int y, int width, int height);
// Display the current game state
void display_game_state(game *current_game_state);
// Display help screen
void display_help_screen(game *current_game_state);

// --- Input handling functions ---
// Process player input based on game state
void process_player_input(int key, game *current_game_state);

// --- Game setup functions ---
// Choose game mode
int choose_game_mode();
// Choose character
int choose_character();
// Display character selection results
void display_character_selection(int player_char, int ai_char);

#endif // TUI_H
