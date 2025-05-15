#include "tui.h"
#include <ncurses.h>

// Function to choose game mode
int choose_game_mode() {
    int choice = 0; // Default to 1v1 mode (playerMode = 0)
    int ch;
    int highlight = 0; // Currently highlighted option
    
    const char *modes[] = {
        "1v1 Mode",
        "2v2 Mode (Coming Soon)",
        "Relic Mode (Coming Soon)"
    };
    
    const char *descriptions[] = {
        "Standard 1v1 game between two players",
        "Team-based 2v2 game with four players (not yet implemented)",
        "Special mode with relics that provide unique abilities (not yet implemented)"
    };
    
    int num_modes = sizeof(modes) / sizeof(modes[0]);
    
    // Start key listening loop
    keypad(stdscr, TRUE); // Enable function keys
    curs_set(0);         // Hide cursor
    noecho();            // Don't echo keypresses
    
    while (1) {
        // Clear the screen and redraw
        clear();
        
        // Display title
        attron(COLOR_PAIR(2) | A_BOLD); // Green bold text
        mvprintw(0, (COLS - 20) / 2, "Choose Game Mode");
        attroff(COLOR_PAIR(2) | A_BOLD);
        
        // Display mode selection
        for (int i = 0; i < num_modes; i++) {
            if (i == highlight) {
                attron(COLOR_PAIR(3) | A_REVERSE); // Highlighted
                mvprintw(i + 2, 2, "%d: %s", i + 1, modes[i]);
                attroff(COLOR_PAIR(3) | A_REVERSE);
                
                // Display description for highlighted mode
                attron(COLOR_PAIR(6)); // Cyan text
                mvprintw(num_modes + 4, 2, "Description: %s", descriptions[i]);
                attroff(COLOR_PAIR(6));
            } else {
                mvprintw(i + 2, 2, "%d: %s", i + 1, modes[i]);
            }
        }
        
        // Display navigation instructions
        attron(COLOR_PAIR(7)); // White text
        mvprintw(num_modes + 2, 2, "Use UP/DOWN arrows to navigate, ENTER to select, or press 1-3");
        attroff(COLOR_PAIR(7));
        
        refresh();
        
        // Get user input
        ch = getch();
        
        switch (ch) {
            case KEY_UP:
                highlight = (highlight - 1 + num_modes) % num_modes;
                break;
            case KEY_DOWN:
                highlight = (highlight + 1) % num_modes;
                break;
            case '\n': // Enter key
                choice = highlight;
                
                // Only 1v1 mode (index 0) is implemented
                if (choice != 0) {
                    // Display message that these modes are not yet implemented
                    clear();
                    attron(COLOR_PAIR(1)); // Red text
                    mvprintw(LINES/2, (COLS - 50) / 2, "This mode is not yet implemented. Defaulting to 1v1 mode.");
                    attroff(COLOR_PAIR(1));
                    refresh();
                    napms(2000); // Display message for 2 seconds
                    choice = 0; // Default to 1v1 mode
                }
                
                return choice;
            default:
                // Check if a valid number key was pressed
                if (ch >= '1' && ch <= '3') {
                    choice = ch - '1'; // Convert ASCII to integer index (0-2)
                    
                    // Only 1v1 mode (index 0) is implemented
                    if (choice != 0) {
                        // Display message that these modes are not yet implemented
                        clear();
                        attron(COLOR_PAIR(1)); // Red text
                        mvprintw(LINES/2, (COLS - 50) / 2, "This mode is not yet implemented. Defaulting to 1v1 mode.");
                        attroff(COLOR_PAIR(1));
                        refresh();
                        napms(2000); // Display message for 2 seconds
                        choice = 0; // Default to 1v1 mode
                    }
                    
                    return choice;
                }
                break;
        }
    }
    
    return 0; // Default to 1v1 mode (playerMode = 0)
}
