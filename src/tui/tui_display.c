#include "tui.h"
#include <ncurses.h>
#include <string.h>

// Display game state
void display_game_state(game *current_game_state) {
    // Clear the screen
    clear();

    if (current_game_state == NULL) {
        attron(COLOR_PAIR(1)); // Red text
        mvprintw(LINES / 2, (COLS - 25) / 2, "Error: No game state received!");
        attroff(COLOR_PAIR(1));
        mvprintw(LINES - 1, 0, "Press 'q' to quit");
        refresh();
        return;
    }

    // Print a title
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(0, (COLS - 14) / 2, "Twisted Fables");
    attroff(COLOR_PAIR(3));

    // Get character names
    const char *characters[] = {
        "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
        "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
    };

    // Display Player Information
    attron(COLOR_PAIR(7)); // White text
    mvprintw(2, 2, "Player 0 (You): %s", 
             characters[current_game_state->players[0].character]);
    mvprintw(3, 2, "HP: %d/%d | DEF: %d/%d | Energy: %d", 
             current_game_state->players[0].life, current_game_state->players[0].maxlife,
             current_game_state->players[0].defense, current_game_state->players[0].maxdefense,
             current_game_state->players[0].energy);
    
    mvprintw(5, 2, "Player 1 (AI): %s", 
             characters[current_game_state->players[1].character]);
    mvprintw(6, 2, "HP: %d/%d | DEF: %d/%d | Energy: %d", 
             current_game_state->players[1].life, current_game_state->players[1].maxlife,
             current_game_state->players[1].defense, current_game_state->players[1].maxdefense,
             current_game_state->players[1].energy);

    // Display Current Turn and Game Status
    mvprintw(8, 2, "Current Turn: Player %d (%s)", 
             current_game_state->now_turn_player_id,
             current_game_state->now_turn_player_id == 0 ? "You" : "AI");
    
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
    mvprintw(9, 2, "Game Status: %s", status_str);

    // Display game mode
    mvprintw(10, 2, "Game Mode: %s", 
             current_game_state->playerMode == 0 ? "1v1" : 
             current_game_state->playerMode == 1 ? "2v2" : "Unknown");
    
    // Display relic mode status
    mvprintw(11, 2, "Relic Mode: %s", 
             current_game_state->relicMode == 0 ? "Off" : "On");

    // Display Player 0's hand
    mvprintw(13, 2, "Your Hand:");
    for (uint32_t i = 0; i < current_game_state->players[0].hand.SIZE && i < 5; ++i) {
        mvprintw(14 + i, 4, "Card ID: %d", current_game_state->players[0].hand.array[i]);
    }
    if (current_game_state->players[0].hand.SIZE == 0) {
        mvprintw(14, 4, "(Empty)");
    }

    // Display Player 0's deck size and graveyard size
    mvprintw(20, 2, "Your Deck: %d cards | Graveyard: %d cards", 
             current_game_state->players[0].deck.SIZE, 
             current_game_state->players[0].graveyard.SIZE);

    // Character-specific information
    mvprintw(22, 2, "Character Special Abilities:");
    switch(current_game_state->players[0].character) {
        case 0: // Little Red Riding Hood
            mvprintw(23, 4, "Saved Cards: %d, %d, %d", 
                    current_game_state->players[0].redHood.saveCard[0],
                    current_game_state->players[0].redHood.saveCard[1],
                    current_game_state->players[0].redHood.saveCard[2]);
            break;
        case 1: // Snow White
            mvprintw(23, 4, "Poison Cards: %d", 
                    current_game_state->players[0].snowWhite.remindPosion.SIZE);
            break;
        case 2: // Sleeping Beauty
            mvprintw(23, 4, "Awaken Tokens: %d | Status: %s", 
                    current_game_state->players[0].sleepingBeauty.AWAKEN_TOKEN,
                    current_game_state->players[0].sleepingBeauty.AWAKEN ? "Awake" : "Asleep");
            break;
        // ... Add more character-specific displays as needed
        default:
            mvprintw(23, 4, "No special ability display implemented");
            break;
    }

    attroff(COLOR_PAIR(7));

    mvprintw(LINES - 1, 0, "Press 'q' to quit, 'h' for help");

    // Refresh the screen to show changes
    refresh();
}

// Display help screen
void display_help_screen(game *current_game_state) {
    // Clear the screen and show help
    clear();
    attron(COLOR_PAIR(6)); // Cyan text
    mvprintw(0, (COLS - 10) / 2, "HELP MENU");
    attroff(COLOR_PAIR(6));
    
    mvprintw(2, 2, "Game Controls:");
    mvprintw(3, 4, "q - Quit game");
    mvprintw(4, 4, "h - Toggle this help screen");
    mvprintw(5, 4, "1-9 - Select numbered options when available");
    mvprintw(6, 4, "Arrow Keys - Navigate menus");
    mvprintw(7, 4, "Enter - Confirm selection");
    
    mvprintw(9, 2, "Game Status Information:");
    mvprintw(10, 4, "Your character and the AI character have different abilities.");
    mvprintw(11, 4, "Each turn you can choose to focus, use cards, or buy new cards.");
    mvprintw(12, 4, "Attack cards damage the opponent, Defense cards protect you.");
    mvprintw(13, 4, "Movement cards help with positioning and special abilities.");
    
    mvprintw(15, 2, "Current Game State:");
    mvprintw(16, 4, "Mode: %s", 
             current_game_state->playerMode == 0 ? "1v1" : 
             current_game_state->playerMode == 1 ? "2v2" : "Unknown");
    
    const char *characters[] = {
        "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
        "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
    };
    
    mvprintw(17, 4, "Your Character: %s (ID: %d)", 
             current_game_state->players[0].character < 10 ? 
             characters[current_game_state->players[0].character] : "Unknown",
             current_game_state->players[0].character);
    
    mvprintw(LINES - 2, 2, "Press any key to return to the game...");
    refresh();
    getch(); // Wait for any key press
}

// Display character selection results
void display_character_selection(int player_char, int ai_char) {
    const char *characters[] = {
        "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
        "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
    };
    
    clear();
    attron(COLOR_PAIR(5)); // Magenta text
    mvprintw(LINES/2 - 1, (COLS - 40) / 2, "AI opponent selected: %s", characters[ai_char]);
    mvprintw(LINES/2 + 1, (COLS - 40) / 2, "Preparing game...");
    attroff(COLOR_PAIR(5));
    refresh();
    napms(1500); // Display for 1.5 seconds
}
