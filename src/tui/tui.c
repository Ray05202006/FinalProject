#include "tui.h"
#include <ncurses.h>
#include <stdlib.h>
#include <string.h> // For strcmp
#include "../Interface/interface.h"      // For client API functions
#include "../core/game_engine.h" // For init_game()

// Basic TUI initialization
void init_tui() {
    initscr();            // Start curses mode
    cbreak();             // Line buffering disabled, Pass on everty thing to me
    noecho();             // Don't echo() while we do getch
    keypad(stdscr, TRUE); // Enable function keys (F1, F2, arrow keys, etc.)
    curs_set(0);          // Hide the cursor

    if (!has_colors()) {
        endwin();
        fprintf(stderr, "Error: Your terminal does not support colors.\n");
        exit(1);
    }
    start_color();        // Enable color manipulation
    // Initialize color pairs (example)
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);
    init_pair(4, COLOR_BLUE, COLOR_BLACK);
    init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(6, COLOR_CYAN, COLOR_BLACK);
    init_pair(7, COLOR_WHITE, COLOR_BLACK);

    // You can add more initialization here, like creating windows
    // For now, just refresh the screen
    refresh();
}

// Placeholder for displaying game state
void display_game_state(game *current_game_state) {
    // Clear the screen
    clear();

    if (current_game_state == NULL) {
        attron(COLOR_PAIR(1)); // Red text
        mvprintw(LINES / 2, (COLS - 25) / 2, "Error: No game state receive_ind!");
        attroff(COLOR_PAIR(1));
        mvprintw(LINES - 1, 0, "Press 'q' to quit");
        refresh();
        return;
    }

    // Example: Print a title
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(0, (COLS - 14) / 2, "Twisted Fables");
    attroff(COLOR_PAIR(3));

    // Display Player Information
    attron(COLOR_PAIR(7)); // White text
    mvprintw(2, 2, "Player 0 (You): HP: %d/%d | DEF: %d | Energy: %d", 
             current_game_state->players[0].life, current_game_state->players[0].maxlife,
             current_game_state->players[0].defense, current_game_state->players[0].energy);
    mvprintw(3, 2, "Player 1 (AI):  HP: %d/%d | DEF: %d | Energy: %d", 
             current_game_state->players[1].life, current_game_state->players[1].maxlife,
             current_game_state->players[1].defense, current_game_state->players[1].energy);

    // Display Current Turn and Game Status
    mvprintw(5, 2, "Current Turn: Player %d", current_game_state->now_turn_player_id);
    
    // Convert game status enum to string for display
    char status_str[50];
    switch (current_game_state->status) {
        case CHOOSE_IDENTITY: strcpy(status_str, "CHOOSE_IDENTITY"); break;
        case CHOOSE_TENTACLE_LOCATION: strcpy(status_str, "CHOOSE_TENTACLE_LOCATION"); break;
        case CHOOSE_SPECIAL_CARD: strcpy(status_str, "CHOOSE_SPECIAL_CARD"); break;
        case APPEND_DESTINY_TOKEN: strcpy(status_str, "APPEND_DESTINY_TOKEN"); break;
        case SET_TARGET_LOCATE_TO_NEARBY: strcpy(status_str, "SET_TARGET_LOCATE_TO_NEARBY"); break;
        case CHOOSE_MOVE: strcpy(status_str, "CHOOSE_MOVE"); break;
        case BUY_CARD_TYPE: strcpy(status_str, "BUY_CARD_TYPE"); break;
        case REMOVE_HG: strcpy(status_str, "REMOVE_HG"); break;
        case DROP_H: strcpy(status_str, "DROP_H"); break;
        case USE_ATK: strcpy(status_str, "USE_ATK"); break;
        case USE_DEF: strcpy(status_str, "USE_DEF"); break;
        case USE_MOV: strcpy(status_str, "USE_MOV"); break;
        case USE_POSION: strcpy(status_str, "USE_POSION"); break;
        case CHOOSE_MOVING_DIR: strcpy(status_str, "CHOOSE_MOVING_DIR"); break;
        case USE_SKILL: strcpy(status_str, "USE_SKILL"); break;
        case TRIGGER_COMBO: strcpy(status_str, "TRIGGER_COMBO"); break;
        case USEBASIC: strcpy(status_str, "USEBASIC"); break;
        case KNOCKBACK: strcpy(status_str, "KNOCKBACK"); break;
        case MOVE_TARGET: strcpy(status_str, "MOVE_TARGET"); break;
        case PUT_TARGET_POSITION: strcpy(status_str, "PUT_TARGET_POSITION"); break;
        case SHUFFLE_POSION_TO_DECK: strcpy(status_str, "SHUFFLE_POSION_TO_DECK"); break;
        case CHOOSE_CARD_BACK: strcpy(status_str, "CHOOSE_CARD_BACK"); break;
        case SLEEP_ATK_HERTSELF: strcpy(status_str, "SLEEP_ATK_HERTSELF"); break;
        case USE_AWAKEN_TOKEN: strcpy(status_str, "USE_AWAKEN_TOKEN"); break;
        case LOST_LIFE_FOR_USESKILL: strcpy(status_str, "LOST_LIFE_FOR_USESKILL"); break;
        case RECYCLE_CARD: strcpy(status_str, "RECYCLE_CARD"); break;
        case CHOOSECARDS: strcpy(status_str, "CHOOSECARDS"); break;
        case TAKE_TO_HAND: strcpy(status_str, "TAKE_TO_HAND"); break;
        case CHANGE_IDENTITY: strcpy(status_str, "CHANGE_IDENTITY"); break;
        case CHOOSE_MOVE_DIS: strcpy(status_str, "CHOOSE_MOVE_DIS"); break;
        case SEND_CARD: strcpy(status_str, "SEND_CARD"); break;
        case GET_KI: strcpy(status_str, "GET_KI"); break;
        case SPEND_KI_FOR_ATK: strcpy(status_str, "SPEND_KI_FOR_ATK"); break;
        case SPEND_KI_FOR_DRAW: strcpy(status_str, "SPEND_KI_FOR_DRAW"); break;
        case SPEND_KI_FOR_MOV: strcpy(status_str, "SPEND_KI_FOR_MOV"); break;
        case DROP_ONE_DRAW_ONE: strcpy(status_str, "DROP_ONE_DRAW_ONE"); break;
        case PUT_TO_ANOTHER_SIDE: strcpy(status_str, "PUT_TO_ANOTHER_SIDE"); break;
        case CHOOSE_MOVE_NEARBY: strcpy(status_str, "CHOOSE_MOVE_NEARBY"); break;
        case KEEP_OR_BACK: strcpy(status_str, "KEEP_OR_BACK"); break;
        case LOST_LIFE_FOR_REMOVECARD: strcpy(status_str, "LOST_LIFE_FOR_REMOVECARD"); break;
        case KAGUYA_MOVE_TARGET: strcpy(status_str, "KAGUYA_MOVE_TARGET"); break;
        case MOVE_TO_TANTACLE: strcpy(status_str, "MOVE_TO_TANTACLE"); break;
        case CHOOSE_TANTACLE: strcpy(status_str, "CHOOSE_TANTACLE"); break;
        case MOVE_TANTACLE: strcpy(status_str, "MOVE_TANTACLE"); break;
        case DROPCARD_MOVE_TANTACLE: strcpy(status_str, "DROPCARD_MOVE_TANTACLE"); break;
        case SPEND_ENERGY: strcpy(status_str, "SPEND_ENERGY"); break;
        case SPEND_LIFE: strcpy(status_str, "SPEND_LIFE"); break;
        case RECYCLE_MATCH: strcpy(status_str, "RECYCLE_MATCH"); break;
        case DROP_CARD: strcpy(status_str, "DROP_CARD"); break;
        case SPEND_COMBO: strcpy(status_str, "SPEND_COMBO"); break;
        case FLIP_TOKEN_TO_RED: strcpy(status_str, "FLIP_TOKEN_TO_RED"); break;
        case CHOOSE_TOKEN: strcpy(status_str, "CHOOSE_TOKEN"); break;
        case TOKEN_GOAL: strcpy(status_str, "TOKEN_GOAL"); break;
        case GET_ULTRA: strcpy(status_str, "GET_ULTRA"); break;
        case USE_METAMORPHOSIS: strcpy(status_str, "USE_METAMORPHOSIS"); break;
        default: strcpy(status_str, "UNKNOWN_STATUS"); break;
    }
    mvprintw(6, 2, "Game Status: %s", status_str);

    // Display Player 0's hand (example: first 5 card IDs)
    mvprintw(8, 2, "Your Hand:");
    for (uint32_t i = 0; i < current_game_state->players[0].hand.SIZE && i < 5; ++i) {
        mvprintw(9 + i, 4, "Card ID: %d", current_game_state->players[0].hand.array[i]);
    }
    if (current_game_state->players[0].hand.SIZE == 0) {
        mvprintw(9, 4, "(Empty)");
    }


    attroff(COLOR_PAIR(7));

    mvprintw(LINES - 1, 0, "Press 'q' to quit. (Input handling not yet implemented)");

    // Refresh the screen to show changes
    refresh();
}

// Main TUI loop
void run_tui() {
    int ch;
    game current_game_state_buffer; // Buffer to hold the game state receive_ind

    // Initial receive_in and display
    receive_in(&current_game_state_buffer); // Get initial game state
    display_game_state(&current_game_state_buffer);

    while ((ch = getch()) != 'q') {
        // For now, we just re-fetch and re-display on any key (except 'q')
        // Later, specific keys will be processed to form actions to send to the engine
        
        // Placeholder for sending an action (not implemented yet)
        // if (ch == 'a') { // Example: press 'a' to send a dummy action
        //     int dummy_action = 1;
        //     send_data(&dummy_action, sizeof(dummy_action));
        // }

        receive_in(&current_game_state_buffer); // Get updated game state
        display_game_state(&current_game_state_buffer);

        if (ch == KEY_RESIZE) {
            display_game_state(&current_game_state_buffer); // Re-render on resize
        }
    }
}

// Cleanup and close TUI
void close_tui() {
    endwin(); // End curses mode
}

// Optional: A main function for standalone TUI testing (can be in a separate file later)

int main() {
    init_client();      // Initialize the game engine state first
    init_tui();
    run_tui();
    close_tui();
    return 0;
}

