#include "tui.h"
#include <ncurses.h>
#include <string.h>

// Utility function to draw a box with single line characters
void draw_box(int x, int y, int width, int height) {
    // Draw the corners
    mvaddch(y, x, ACS_ULCORNER);
    mvaddch(y, x + width - 1, ACS_URCORNER);
    mvaddch(y + height - 1, x, ACS_LLCORNER);
    mvaddch(y + height - 1, x + width - 1, ACS_LRCORNER);
    
    // Draw the horizontal lines
    for (int i = 1; i < width - 1; i++) {
        mvaddch(y, x + i, ACS_HLINE);
        mvaddch(y + height - 1, x + i, ACS_HLINE);
    }
    
    // Draw the vertical lines
    for (int i = 1; i < height - 1; i++) {
        mvaddch(y + i, x, ACS_VLINE);
        mvaddch(y + i, x + width - 1, ACS_VLINE);
    }
}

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

    // Draw the top border
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(0, (COLS - 14) / 2, "Twisted Fables");
    attroff(COLOR_PAIR(3));

    // Get character names
    const char *characters[] = {
        "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
        "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
    };

    // Create a centered main box that will contain all the game elements
    int main_width = 70;
    int main_height = 24;
    int start_x = (COLS - main_width) / 2;
    int start_y = 2;
    
    // Game metadata (outside the main box)
    int metadata_row = start_y + main_height + 1;
    
    // Draw the main outer box
    attron(COLOR_PAIR(7)); // White text
    draw_box(start_x, start_y, main_width, main_height);
    mvprintw(start_y, start_x + (main_width - 3) / 2, "TUI");
    
    // Calculate positions relative to the main box
    int inner_x = start_x + 2;
    int inner_y = start_y + 2;
    int box_width = (main_width - 10) / 4;   // Width of each small box in the top/bottom rows
    int spacing = 2;                         // Space between boxes
    
    // --- Top row for opponent (AI) ---
    
    int row = inner_y;
    
    // Opponent skill cards
    draw_box(inner_x, row, box_width, 3);
    mvprintw(row, inner_x + 2, "對手技能牌"); // Ensure the terminal supports UTF-8
    
    // Opponent hand
    draw_box(inner_x + box_width + spacing, row, box_width, 3);
    mvprintw(row, inner_x + box_width + spacing + 2, "對手手牌");
    
    // Opponent deck
    draw_box(inner_x + (box_width + spacing) * 2, row, box_width, 3);
    mvprintw(row, inner_x + (box_width + spacing) * 2 + 2, "對手Deck");
    mvprintw(row+1, inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[1].deck.SIZE);
    
    // Opponent graveyard
    draw_box(inner_x + (box_width + spacing) * 3, row, box_width, 3);
    mvprintw(row, inner_x + (box_width + spacing) * 3 + 2, "對手墓地");
    mvprintw(row+1, inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[1].graveyard.SIZE);
    
    // --- Second row ---
    
    row = inner_y + 4;
    int play_area_width = (main_width - 18) / 2;
    
    // Opponent play area
    draw_box(inner_x, row, play_area_width, 3);
    mvprintw(row, inner_x + 2, "對手出牌區域");
    
    // Opponent metamorphosis cards
    draw_box(inner_x + play_area_width + spacing, row, play_area_width, 3);
    mvprintw(row, inner_x + play_area_width + spacing + 2, "對手已解鎖蛻變牌");
    
    // Basic card deck (right side box)
    int basic_deck_x = inner_x + 2*play_area_width + 2*spacing;
    int basic_deck_width = 15;
    int basic_deck_height = 6;
    draw_box(basic_deck_x, row, basic_deck_width, basic_deck_height);
    mvprintw(row + basic_deck_height/2, basic_deck_x + basic_deck_width/2 - 3, "基礎牌庫");
    
    // --- Middle row ---
    
    row = inner_y + 8;
    int position_width = 15;
    
    // Position grid
    draw_box(inner_x, row, position_width, 3);
    mvprintw(row, inner_x + 2, "角色位置(格子)");
    
    // --- Fourth row ---
    
    row = inner_y + 12;
    
    // Player play area
    draw_box(inner_x, row, play_area_width, 3);
    mvprintw(row, inner_x + 2, "玩家出牌區域");
    
    // Player metamorphosis cards
    draw_box(inner_x + play_area_width + spacing, row, play_area_width, 3);
    mvprintw(row, inner_x + play_area_width + spacing + 2, "玩家已解鎖蛻變牌");
    
    // --- Bottom row for player ---
    
    row = inner_y + 16;
    
    // Player skill cards
    draw_box(inner_x, row, box_width, 3);
    mvprintw(row, inner_x + 2, "玩家技能牌");
    
    // Player hand
    draw_box(inner_x + box_width + spacing, row, box_width, 3);
    mvprintw(row, inner_x + box_width + spacing + 2, "玩家手牌");
    for (uint32_t i = 0; i < current_game_state->players[0].hand.SIZE && i < 3; ++i) {
        mvprintw(row+1+i, inner_x + box_width + spacing + 2, "Card ID: %d", current_game_state->players[0].hand.array[i]);
    }
    if (current_game_state->players[0].hand.SIZE == 0) {
        mvprintw(row+1, inner_x + box_width + spacing + 2, "(Empty)");
    }
    
    // Player deck
    draw_box(inner_x + (box_width + spacing) * 2, row, box_width, 3);
    mvprintw(row, inner_x + (box_width + spacing) * 2 + 2, "玩家Deck");
    mvprintw(row+1, inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[0].deck.SIZE);
    
    // Player graveyard
    draw_box(inner_x + (box_width + spacing) * 3, row, box_width, 3);
    mvprintw(row, inner_x + (box_width + spacing) * 3 + 2, "玩家墓地");
    mvprintw(row+1, inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[0].graveyard.SIZE);
    
    // Character-specific information
    int char_info_row = inner_y + 20;
    mvprintw(char_info_row, inner_x, "Character Special Abilities:");
    // Check if the character index is valid based on architecture.h definitions
    if (current_game_state->players[0].character >= 0) {
        switch(current_game_state->players[0].character) {
            case 0: // Little Red Riding Hood
                mvprintw(char_info_row+1, inner_x, "Saved Cards: %d, %d, %d", 
                        current_game_state->players[0].redHood.saveCard[0],
                        current_game_state->players[0].redHood.saveCard[1],
                        current_game_state->players[0].redHood.saveCard[2]);
                break;
            case 1: // Snow White
                mvprintw(char_info_row+1, inner_x, "Poison Cards: %d", 
                        current_game_state->players[0].snowWhite.remindPosion.SIZE);
                break;
            case 2: // Sleeping Beauty
                mvprintw(char_info_row+1, inner_x, "Awaken Tokens: %d | Status: %s", 
                        current_game_state->players[0].sleepingBeauty.AWAKEN_TOKEN,
                        current_game_state->players[0].sleepingBeauty.AWAKEN ? "Awake" : "Asleep");
                break;
            case 3: // Alice
                mvprintw(char_info_row+1, inner_x, "Identity: %s", 
                        current_game_state->players[0].alice.identity == 0 ? "Red Queen" :
                        current_game_state->players[0].alice.identity == 1 ? "Mad Hatter" :
                        current_game_state->players[0].alice.identity == 2 ? "Cheshire Cat" : "None");
                break;
            case 4: // Mulan
                mvprintw(char_info_row+1, inner_x, "Ki Tokens: %d", 
                        current_game_state->players[0].mulan.KI_TOKEN);
                break;
            case 5: // Kaguya
                break;
            case 6: // Mermaid
                mvprintw(char_info_row+1, inner_x, "Tentacles: %d", 
                        current_game_state->tentacle_TOKEN_locate.SIZE);
                break;
            case 7: // Match Girl
                mvprintw(char_info_row+1, inner_x, "remindMatch: %d",
                        current_game_state->players[0].matchGirl.remindMatch);
                break;
            case 8: // Dorothy
                mvprintw(char_info_row+1, inner_x, "COMBO_TOKEN: %d", 
                        current_game_state->players[0].dorothy.COMBO_TOKEN);
                break;
            case 9: // Scheherazade
                break;
        }
    } else {
        mvprintw(char_info_row+1, inner_x, "Invalid character selected.");
    }

    attroff(COLOR_PAIR(7));

    // Game metadata (outside the main box)
    attron(COLOR_PAIR(6)); // Cyan text
    mvprintw(metadata_row, 2, "Player 0 (You): %s", 
             characters[current_game_state->players[0].character]);
    mvprintw(metadata_row+1, 2, "HP: %d/%d | DEF: %d/%d | Energy: %d", 
             current_game_state->players[0].life, current_game_state->players[0].maxlife,
             current_game_state->players[0].defense, current_game_state->players[0].maxdefense,
             current_game_state->players[0].energy);
    
    mvprintw(metadata_row+2, 2, "Player 1 (AI): %s", 
             characters[current_game_state->players[1].character]);
    mvprintw(metadata_row+3, 2, "HP: %d/%d | DEF: %d/%d | Energy: %d", 
             current_game_state->players[1].life, current_game_state->players[1].maxlife,
             current_game_state->players[1].defense, current_game_state->players[1].maxdefense,
             current_game_state->players[1].energy);

    mvprintw(metadata_row, COLS/2, "Current Turn: Player %d (%s)", 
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
    mvprintw(metadata_row+1, COLS/2, "Game Status: %s", status_str);

    // Display game mode and relic mode
    mvprintw(metadata_row+2, COLS/2, "Game Mode: %s", 
             current_game_state->playerMode == 0 ? "1v1" : 
             current_game_state->playerMode == 1 ? "2v2" : "Unknown");
    mvprintw(metadata_row+3, COLS/2, "Relic Mode: %s", 
             current_game_state->relicMode == 0 ? "Off" : "On");

    attroff(COLOR_PAIR(6));

    mvprintw(LINES - 1, 0, "Press 'q' to quit, 'h' for help");

    // Refresh the screen to show changes
    refresh();
} // This closing bracket was missing

// Display help screen
void display_help_screen(game *current_game_state) {
    // Clear the screen and show help
    clear();
    
    // Title
    attron(COLOR_PAIR(6)); // Cyan text
    mvprintw(0, (COLS - 10) / 2, "HELP MENU");
    attroff(COLOR_PAIR(6));
    
    // Game Controls section
    attron(COLOR_PAIR(2)); // Green text for section headers
    mvprintw(2, 2, "Game Controls:");
    attroff(COLOR_PAIR(2));
    mvprintw(3, 4, "q - Quit game");
    mvprintw(4, 4, "h - Toggle this help screen");
    mvprintw(5, 4, "0-9 - Select numbered options when available");
    mvprintw(6, 4, "Enter - Confirm selection");
    
    // Game moves section  
    attron(COLOR_PAIR(2)); // Green text for section headers
    mvprintw(8, 2, "Available Moves (when it's your turn):");
    attroff(COLOR_PAIR(2));
    mvprintw(9, 4, "0 - Focus (draw card + gain energy)");
    mvprintw(10, 4, "1 - Use Attack cards");
    mvprintw(11, 4, "2 - Use Defense cards");
    mvprintw(12, 4, "3 - Use Movement cards");
    mvprintw(13, 4, "6 - Buy new cards");
    mvprintw(14, 4, "10 - End turn");
    
    // Game Information section
    attron(COLOR_PAIR(2)); // Green text for section headers
    mvprintw(16, 2, "Game Information:");
    attroff(COLOR_PAIR(2));
    mvprintw(17, 4, "Each character has unique abilities and special cards.");
    mvprintw(18, 4, "Attack cards damage opponent, Defense cards protect you.");
    mvprintw(19, 4, "Movement cards provide positioning and special effects.");
    mvprintw(20, 4, "Win by reducing opponent's life to 0.");
    
    // Current Game State section
    attron(COLOR_PAIR(2)); // Green text for section headers
    mvprintw(22, 2, "Current Game State:");
    attroff(COLOR_PAIR(2));
    mvprintw(23, 4, "Mode: %s", 
             current_game_state->playerMode == 0 ? "1v1" : 
             current_game_state->playerMode == 1 ? "2v2" : "Unknown");
    
    const char *characters[] = {
        "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
        "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
    };
    
    mvprintw(24, 4, "Your Character: %s (ID: %d)", 
             current_game_state->players[0].character < 10 ? 
             characters[current_game_state->players[0].character] : "Unknown",
             current_game_state->players[0].character);
    
    mvprintw(25, 4, "AI Character: %s (ID: %d)", 
             current_game_state->players[1].character < 10 ? 
             characters[current_game_state->players[1].character] : "Unknown",
             current_game_state->players[1].character);
    
    // Return instruction with emphasis
    attron(COLOR_PAIR(3)); // Yellow text for important message
    mvprintw(LINES - 2, (COLS - 40) / 2, "Press ANY KEY to return to the game...");
    attroff(COLOR_PAIR(3));
    
    refresh();
    
    // Wait for any key press (this will now work correctly with timeout disabled)
    getch();
    
    // Clear screen after user presses key to ensure clean return
    clear();
    refresh();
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
