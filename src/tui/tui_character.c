#include "tui.h"
#include <ncurses.h>

// Function to choose character and return the selected character ID
int choose_character() {
    int choice = -1;
    int ch;
    int highlight = 0; // Currently highlighted option
    
    // Character options with specific IDs as noted in architecture.h
    const char *characters[] = {
        "Little Red Riding Hood", // ID 0
        "Snow White",            // ID 1
        "Sleeping Beauty",       // ID 2
        "Alice",                 // ID 3
        "Mulan",                 // ID 4
        "Kaguya",                // ID 5
        "Mermaid",               // ID 6
        "Match Girl",            // ID 7
        "Dorothy",               // ID 8
        "Scheherazade"           // ID 9
    };
    
    const char *character_descriptions[] = {
        "Has ability to save cards for later use", // Little Red Riding Hood
        "Uses poisonous cards against opponents",  // Snow White
        "Can awaken for powerful abilities",       // Sleeping Beauty
        "Changes identities for different skills", // Alice
        "Gathers KI tokens for special moves",     // Mulan
        "Utilizes defense as attack and can move targets", // Kaguya
        "Controls the battlefield with tentacles", // Mermaid
        "Uses matches for various effects",        // Match Girl
        "Builds combo tokens for ultra skills",    // Dorothy
        "Places destiny tokens for strategic advantage" // Scheherazade
    };
    
    int num_characters = sizeof(characters) / sizeof(characters[0]);

    // Start key listening loop
    keypad(stdscr, TRUE); // Enable function keys
    curs_set(0);         // Hide cursor
    noecho();            // Don't echo keypresses
    
    while (1) {
        // Clear the screen and redraw
        clear();
        
        // Display title
        attron(COLOR_PAIR(2) | A_BOLD); // Green bold text
        mvprintw(0, (COLS - 20) / 2, "Choose Your Character");
        attroff(COLOR_PAIR(2) | A_BOLD);
        
        // Display character selection
        for (int i = 0; i < num_characters; i++) {
            if (i == highlight) {
                attron(COLOR_PAIR(3) | A_REVERSE); // Highlighted
                mvprintw(i + 2, 2, "%d: %s", i, characters[i]);
                attroff(COLOR_PAIR(3) | A_REVERSE);
                
                // Display description for highlighted character
                attron(COLOR_PAIR(6)); // Cyan text
                mvprintw(num_characters + 4, 2, "Description: %s", character_descriptions[i]);
                attroff(COLOR_PAIR(6));
            } else {
                mvprintw(i + 2, 2, "%d: %s", i, characters[i]);
            }
        }
        
        // Display navigation instructions
        attron(COLOR_PAIR(7)); // White text
        mvprintw(num_characters + 2, 2, "Use UP/DOWN arrows to navigate, ENTER to select, or press 0-9");
        attroff(COLOR_PAIR(7));
        
        refresh();
        
        // Get user input
        ch = getch();
        
        switch (ch) {
            case KEY_UP:
                highlight = (highlight - 1 + num_characters) % num_characters;
                break;
            case KEY_DOWN:
                highlight = (highlight + 1) % num_characters;
                break;
            case '\n': // Enter key
                choice = highlight;
                // Display the selected character
                clear();
                attron(COLOR_PAIR(3)); // Yellow text
                mvprintw(LINES/2, (COLS - 30) / 2, "You selected: %s", characters[choice]);
                attroff(COLOR_PAIR(3));
                refresh();
                napms(1500); // Display for 1.5 seconds
                return choice;
            default:
                // Check if a valid number key was pressed
                if (ch >= '0' && ch <= '9') {
                    choice = ch - '0'; // Convert ASCII to integer value
                    if (choice < num_characters) {
                        // Display the selected character
                        clear();
                        attron(COLOR_PAIR(3)); // Yellow text
                        mvprintw(LINES/2, (COLS - 30) / 2, "You selected: %s", characters[choice]);
                        attroff(COLOR_PAIR(3));
                        refresh();
                        napms(1500); // Display for 1.5 seconds
                        return choice;
                    }
                }
                break;
        }
    }
    
    return 0; // Fallback to Little Red Riding Hood if something goes wrong
}
