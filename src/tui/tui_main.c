#include "tui.h"
#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../Interface/interface.h"
#include "../core/game_engine.h"

// Basic TUI initialization
void init_tui() {
    initscr();            // Start curses mode
    cbreak();             // Line buffering disabled, Pass on everything to me
    noecho();             // Don't echo() while we do getch
    keypad(stdscr, TRUE); // Enable function keys (F1, F2, arrow keys, etc.)
    curs_set(0);          // Hide the cursor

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

// Main TUI loop
void run_tui() {
    int ch;
    game current_game_state_buffer; // Buffer to hold the game state
    bool show_help = false;
    
    // Initial receive and display
    receive_in(&current_game_state_buffer); // Get initial game state
    display_game_state(&current_game_state_buffer);

    // Main game loop
    while ((ch = getch()) != 'q') {
        // Process input based on current game state
        switch (ch) {
            case 'h': // Toggle help display
                show_help = !show_help;
                if (show_help) {
                    display_help_screen(&current_game_state_buffer);
                    show_help = false; // Reset help flag after displaying
                }
                break;
                
            default:
                // Handle player input
                process_player_input(ch, &current_game_state_buffer);
                break;
        }

        // Fetch updated game state after input processing
        receive_in(&current_game_state_buffer);
        
        // Display the updated game state
        if (!show_help) {
            display_game_state(&current_game_state_buffer);
        }

        // Handle window resize
        if (ch == KEY_RESIZE) {
            display_game_state(&current_game_state_buffer);
        }
    }
}

// Cleanup and close TUI
void close_tui() {
    endwin(); // End curses mode
}

// Main function for the TUI program
int main() {
    // Seed the random number generator
    srand(time(NULL));
    
    // Initialize the TUI
    init_tui();
    
    // Choose game mode
    int game_mode = choose_game_mode();
    
    // Choose player character
    int player_character = choose_character();
    
    // Pick a random AI character (different from player character)
    int ai_character;
    do {
        ai_character = rand() % 10; // Random character 0-9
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
