#include "tui.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../Interface/interface.h"
#include "../core/game_engine.h"
#include "../core/rng.h"
#include <locale.h>

// Basic TUI initialization
void init_tui() {
    setlocale(LC_ALL,"");
    initscr();            // Start curses mode
    cbreak();             // Line buffering disabled, Pass on everything to me
    noecho();             // Don't echo() while we do getch
    keypad(stdscr, TRUE); // Enable function keys (F1, F2, arrow keys, etc.)
    curs_set(0);          // Hide the cursor
    init_engine_logging();
    init_tui_logging();   // Initialize TUI logging system
    
    // Initialize the unified input system
    init_input_system();

    if (!has_colors()) {
        endwin();
        fprintf(stderr, "Error: Your terminal does not support colors.\n");
        exit(1);
    }
    start_color();        // Enable color manipulation
    // Initialize color pairs
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    init_pair(4, COLOR_BLUE, COLOR_BLACK);
    init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(6, COLOR_CYAN, COLOR_BLACK);
    init_pair(7, COLOR_WHITE, COLOR_BLACK);

    // Refresh the screen
    refresh();
}

// Main TUI loop is implemented in tui_game_loop.c

// Cleanup and close TUI
void close_tui() {
    // Cleanup the unified input system
    cleanup_input_system();
    close_tui_logging();
    endwin(); // End curses mode
}

// Main function for the TUI program
int main() {
    // Seed the random number generator
    rng_seed((uint64_t)time(NULL));
    
    // Initialize the TUI
    init_tui();
    
    // Choose game mode
    int game_mode = choose_game_mode();
    
    // Choose player character
    int player_character = choose_character();
    
    // Pick a random AI character (different from player character)
    int ai_character;
    do {
        ai_character = rng_below(6); // Random character 0-5
    } while (ai_character == player_character);
    
    // Display character selections
    display_character_selection(player_character, ai_character);
    
    // Initialize the client before setting up game
    init_client();
    
    // Set up the game with the chosen characters and mode
    game* game_state = get_current_game_state();
    setup_game(player_character, ai_character);
    
    // Set game mode (already done in setup_game, but being explicit here)
    game_state->playerMode = game_mode;
    
    // Display game starting message
    clear();
    attron(COLOR_PAIR(2)); // Green text
    mvprintw(LINES/2, (COLS - 40) / 2, "Game starting! Press any key to continue...");
    attroff(COLOR_PAIR(2));
    refresh();
    getch(); // Wait for keypress
    
    // Run the TUI main loop
    run_tui();
    
    // Clean up
    close_tui();
    destroy_client();
    
    return 0;
}
