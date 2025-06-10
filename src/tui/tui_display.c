#include "tui.h"
#include <ncurses.h>
#include <string.h>

// Forward declaration for combat range checking
bool is_target_in_range(game* g, int target_player_id);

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

// Utility function to draw a highlighted box for selected areas
void draw_highlighted_box(int x, int y, int width, int height, bool is_selected) {
    if (is_selected) {
        attron(COLOR_PAIR(3)); // Yellow for selection
        attron(A_BOLD);
    }
    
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
    
    if (is_selected) {
        attroff(A_BOLD);
        attroff(COLOR_PAIR(3));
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
    int main_width = 100;
    int main_height = 12;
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
    int play_area_width = (main_width - 24) / 2;
    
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
    
    // Position grid with horizontal layout
    int grid_width = 50; // Wider to show horizontal grid
    draw_box(inner_x, row, grid_width, 3);
    mvprintw(row, inner_x + 2, "角色位置 (1-9橫排格子)");
    
    // Display horizontal grid with player positions
    int p0_pos = current_game_state->players[0].locate[0] + 1; // Linear position
    int p1_pos = current_game_state->players[1].locate[0] + 1; // Linear position
    
    // Draw the grid: [1][2][3][4][5][6][7][8][9]
    char grid_display[60] = "";
    for (int pos = 1; pos <= 9; pos++) {
        char cell[8];
        if (pos == p0_pos && pos == p1_pos) {
            snprintf(cell, sizeof(cell), "[P0P1]"); // Both players (shouldn't happen)
        } else if (pos == p0_pos) {
            snprintf(cell, sizeof(cell), "[P0]");
        } else if (pos == p1_pos) {
            snprintf(cell, sizeof(cell), "[P1]");
        } else {
            snprintf(cell, sizeof(cell), "[%d]", pos);
        }
        strcat(grid_display, cell);
    }
    mvprintw(row + 1, inner_x + 2, "%s", grid_display);
    
    // --- Fourth row ---
    
    row = inner_y + 12;
    
    // Player play area
    draw_box(inner_x, row, play_area_width, 3);
    mvprintw(row, inner_x + 2, "玩家出牌區域");
    // Display cards in play area
    if (current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE > 0) {
        mvprintw(row + 1, inner_x + 2, "已使用: ");
        for (int i = 0; i < current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE && i < 6; i++) {
            mvprintw(row + 1, inner_x + 8 + i * 6, "ID%d", current_game_state->players[current_game_state->now_turn_player_id].usecards.array[i]);
        }
    } else {
        mvprintw(row + 1, inner_x + 2, "無已使用卡牌");
    }
    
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
    mvprintw(row+1, inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[0].hand.SIZE);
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
    
    // Display current turn accumulated values in top-right corner
    attron(COLOR_PAIR(3)); // Yellow text for visibility
    int turn_values_x = COLS - 30; // Adjust based on window width
    if (turn_values_x < 1) turn_values_x = 1;
    mvprintw(1, turn_values_x, "ATK:%d DEF:%d MOV:%d", 
             current_game_state->nowATK, current_game_state->nowDEF, current_game_state->nowMOV);
    attroff(COLOR_PAIR(3));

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
    
    // Add bounds checking to prevent core dump
    if (ai_char >= 0 && ai_char < 10) {
        mvprintw(LINES/2 - 1, (COLS - 40) / 2, "AI opponent selected: %s", characters[ai_char]);
    } else {
        mvprintw(LINES/2 - 1, (COLS - 40) / 2, "AI opponent selected: Unknown (ID: %d)", ai_char);
    }
    
    mvprintw(LINES/2 + 1, (COLS - 40) / 2, "Preparing game...");
    attroff(COLOR_PAIR(5));
    refresh();
    napms(1500); // Display for 1.5 seconds
}

// Initialize selection state
void init_selection_state(selection_state_t *selection) {
    selection->selected_box = BOX_PLAYER_HAND; // Start with player hand
    selection->selected_card_index = 0;
    selection->navigation_mode = false;
}

// Process navigation input (arrow keys)
void process_navigation_input(int key, selection_state_t *selection) {
    switch (key) {
        case KEY_UP:
            // Move up in the grid
            if (selection->selected_box >= BOX_PLAYER_SKILLS) {
                // From bottom row to middle rows
                switch (selection->selected_box) {
                    case BOX_PLAYER_SKILLS:
                        selection->selected_box = BOX_PLAYER_PLAY_AREA;
                        break;
                    case BOX_PLAYER_HAND:
                        selection->selected_box = BOX_PLAYER_PLAY_AREA;
                        break;
                    case BOX_PLAYER_DECK:
                        selection->selected_box = BOX_PLAYER_METAMORPHOSIS;
                        break;
                    case BOX_PLAYER_GRAVEYARD:
                        selection->selected_box = BOX_BASIC_DECK;
                        break;
                    case BOX_PLAYER_PLAY_AREA:
                        selection->selected_box = BOX_POSITION_GRID;
                        break;
                    case BOX_PLAYER_METAMORPHOSIS:
                        selection->selected_box = BOX_OPPONENT_METAMORPHOSIS;
                        break;
                    default:
                        break;
                }
            } else if (selection->selected_box >= BOX_POSITION_GRID) {
                // From middle to top rows
                switch (selection->selected_box) {
                    case BOX_POSITION_GRID:
                        selection->selected_box = BOX_OPPONENT_PLAY_AREA;
                        break;
                    case BOX_OPPONENT_PLAY_AREA:
                        selection->selected_box = BOX_OPPONENT_SKILLS;
                        break;
                    case BOX_OPPONENT_METAMORPHOSIS:
                        selection->selected_box = BOX_OPPONENT_HAND;
                        break;
                    case BOX_BASIC_DECK:
                        selection->selected_box = BOX_OPPONENT_GRAVEYARD;
                        break;
                    default:
                        break;
                }
            }
            break;
            
        case KEY_DOWN:
            // Move down in the grid
            if (selection->selected_box <= BOX_OPPONENT_GRAVEYARD) {
                // From top row to middle rows
                switch (selection->selected_box) {
                    case BOX_OPPONENT_SKILLS:
                        selection->selected_box = BOX_OPPONENT_PLAY_AREA;
                        break;
                    case BOX_OPPONENT_HAND:
                        selection->selected_box = BOX_OPPONENT_METAMORPHOSIS;
                        break;
                    case BOX_OPPONENT_DECK:
                        selection->selected_box = BOX_BASIC_DECK;
                        break;
                    case BOX_OPPONENT_GRAVEYARD:
                        selection->selected_box = BOX_BASIC_DECK;
                        break;
                    case BOX_OPPONENT_PLAY_AREA:
                        selection->selected_box = BOX_POSITION_GRID;
                        break;
                    case BOX_OPPONENT_METAMORPHOSIS:
                        selection->selected_box = BOX_PLAYER_METAMORPHOSIS;
                        break;
                    default:
                        break;
                }
            } else if (selection->selected_box <= BOX_PLAYER_METAMORPHOSIS) {
                // From middle to bottom rows
                switch (selection->selected_box) {
                    case BOX_POSITION_GRID:
                        selection->selected_box = BOX_PLAYER_PLAY_AREA;
                        break;
                    case BOX_PLAYER_PLAY_AREA:
                        selection->selected_box = BOX_PLAYER_SKILLS;
                        break;
                    case BOX_PLAYER_METAMORPHOSIS:
                        selection->selected_box = BOX_PLAYER_HAND;
                        break;
                    case BOX_BASIC_DECK:
                        selection->selected_box = BOX_PLAYER_GRAVEYARD;
                        break;
                    default:
                        break;
                }
            }
            break;
            
        case KEY_LEFT:
            // Move left in the current row
            if (selection->selected_box >= BOX_PLAYER_SKILLS && selection->selected_box <= BOX_PLAYER_GRAVEYARD) {
                // Bottom row
                if (selection->selected_box > BOX_PLAYER_SKILLS) {
                    selection->selected_box--;
                }
            } else if (selection->selected_box >= BOX_OPPONENT_SKILLS && selection->selected_box <= BOX_OPPONENT_GRAVEYARD) {
                // Top row
                if (selection->selected_box > BOX_OPPONENT_SKILLS) {
                    selection->selected_box--;
                }
            } else if (selection->selected_box == BOX_PLAYER_METAMORPHOSIS) {
                selection->selected_box = BOX_PLAYER_PLAY_AREA;
            } else if (selection->selected_box == BOX_OPPONENT_METAMORPHOSIS) {
                selection->selected_box = BOX_OPPONENT_PLAY_AREA;
            }
            break;
            
        case KEY_RIGHT:
            // Move right in the current row
            if (selection->selected_box >= BOX_PLAYER_SKILLS && selection->selected_box < BOX_PLAYER_GRAVEYARD) {
                // Bottom row
                selection->selected_box++;
            } else if (selection->selected_box >= BOX_OPPONENT_SKILLS && selection->selected_box < BOX_OPPONENT_GRAVEYARD) {
                // Top row
                selection->selected_box++;
            } else if (selection->selected_box == BOX_PLAYER_PLAY_AREA) {
                selection->selected_box = BOX_PLAYER_METAMORPHOSIS;
            } else if (selection->selected_box == BOX_OPPONENT_PLAY_AREA) {
                selection->selected_box = BOX_OPPONENT_METAMORPHOSIS;
            }
            break;
    }
    
    // Reset card index when changing boxes
    selection->selected_card_index = 0;
}

// Display game state with selection highlighting
void display_game_state_with_selection(game *current_game_state, selection_state_t *selection) {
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
    int main_width = 150;
    int main_height = 25;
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
    draw_highlighted_box(inner_x, row, box_width, 3, selection->selected_box == BOX_OPPONENT_SKILLS);
    mvprintw(row, inner_x + 2, "對手技能牌");
    
    // Opponent hand
    draw_highlighted_box(inner_x + box_width + spacing, row, box_width, 3, selection->selected_box == BOX_OPPONENT_HAND);
    mvprintw(row, inner_x + box_width + spacing + 2, "對手手牌");
    
    // Opponent deck
    draw_highlighted_box(inner_x + (box_width + spacing) * 2, row, box_width, 3, selection->selected_box == BOX_OPPONENT_DECK);
    mvprintw(row, inner_x + (box_width + spacing) * 2 + 2, "對手Deck");
    mvprintw(row+1, inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[1].deck.SIZE);
    
    // Opponent graveyard
    draw_highlighted_box(inner_x + (box_width + spacing) * 3, row, box_width, 3, selection->selected_box == BOX_OPPONENT_GRAVEYARD);
    mvprintw(row, inner_x + (box_width + spacing) * 3 + 2, "對手墓地");
    mvprintw(row+1, inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[1].graveyard.SIZE);
    
    // --- Second row ---
    
    row = inner_y + 4;
    int play_area_width = (main_width - 24) / 2;
    
    // Opponent play area
    draw_highlighted_box(inner_x, row, play_area_width, 3, selection->selected_box == BOX_OPPONENT_PLAY_AREA);
    mvprintw(row, inner_x + 2, "對手出牌區域");
    
    // Opponent metamorphosis cards
    draw_highlighted_box(inner_x + play_area_width + spacing, row, play_area_width, 3, selection->selected_box == BOX_OPPONENT_METAMORPHOSIS);
    mvprintw(row, inner_x + play_area_width + spacing + 2, "對手已解鎖蛻變牌");
    
    // Basic card deck (right side box)
    int basic_deck_x = inner_x + 2*play_area_width + 2*spacing;
    int basic_deck_width = 15;
    int basic_deck_height = 6;
    draw_highlighted_box(basic_deck_x, row, basic_deck_width, basic_deck_height, selection->selected_box == BOX_BASIC_DECK);
    mvprintw(row, basic_deck_x + 2, "基礎牌庫");
    
    // Calculate and display total basic cards
    int total_basic_cards = 0;
    for (int type = 0; type < 4; type++) {
        for (int level = 0; level < 3; level++) {
            total_basic_cards += current_game_state->basicBuyDeck[type][level].SIZE;
        }
    }
    mvprintw(row + 1, basic_deck_x + 2, "總共: %d 張", total_basic_cards);
    mvprintw(row + 2, basic_deck_x + 2, "攻擊: %d+%d+%d", 
            current_game_state->basicBuyDeck[0][0].SIZE,
            current_game_state->basicBuyDeck[0][1].SIZE,
            current_game_state->basicBuyDeck[0][2].SIZE);
    mvprintw(row + 3, basic_deck_x + 2, "防禦: %d+%d+%d", 
            current_game_state->basicBuyDeck[1][0].SIZE,
            current_game_state->basicBuyDeck[1][1].SIZE,
            current_game_state->basicBuyDeck[1][2].SIZE);
    mvprintw(row + 4, basic_deck_x + 2, "移動: %d+%d+%d", 
            current_game_state->basicBuyDeck[2][0].SIZE,
            current_game_state->basicBuyDeck[2][1].SIZE,
            current_game_state->basicBuyDeck[2][2].SIZE);
    mvprintw(row + 5, basic_deck_x + 2, "通用: %d", 
            current_game_state->basicBuyDeck[3][0].SIZE);
    
    // --- Middle row ---
    
    row = inner_y + 8;
    
    // Position grid with horizontal layout
    int grid_width = 50; // Wider to show horizontal grid
    draw_highlighted_box(inner_x, row, grid_width, 3, selection->selected_box == BOX_POSITION_GRID);
    mvprintw(row, inner_x + 2, "角色位置 (1-9橫排格子)");
    
    // Display horizontal grid with player positions
    int p0_pos = current_game_state->players[0].locate[0] + 1; // Linear position
    int p1_pos = current_game_state->players[1].locate[0] + 1; // Linear position
    
    // Draw the grid: [1][2][3][4][5][6][7][8][9]
    char grid_display[60] = "";
    for (int pos = 1; pos <= 9; pos++) {
        char cell[8];
        if (pos == p0_pos && pos == p1_pos) {
            snprintf(cell, sizeof(cell), "[P0P1]"); // Both players (shouldn't happen)
        } else if (pos == p0_pos) {
            snprintf(cell, sizeof(cell), "[P0]");
        } else if (pos == p1_pos) {
            snprintf(cell, sizeof(cell), "[P1]");
        } else {
            snprintf(cell, sizeof(cell), "[%d]", pos);
        }
        strcat(grid_display, cell);
    }
    mvprintw(row + 1, inner_x + 2, "%s", grid_display);
    
    // --- Fourth row ---
    
    row = inner_y + 12;
    
    // Player play area
    draw_highlighted_box(inner_x, row, play_area_width, 3, selection->selected_box == BOX_PLAYER_PLAY_AREA);
    mvprintw(row, inner_x + 2, "玩家出牌區域");
    // Display cards in play area
    if (current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE > 0) {
        mvprintw(row + 1, inner_x + 2, "已使用: ");
        for (int i = 0; i < current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE && i < 6; i++) {
            mvprintw(row + 1, inner_x + 8 + i * 6, "ID%d", current_game_state->players[current_game_state->now_turn_player_id].usecards.array[i]);
        }
    } else {
        mvprintw(row + 1, inner_x + 2, "無已使用卡牌");
    }
    
    // Player metamorphosis cards
    draw_highlighted_box(inner_x + play_area_width + spacing, row, play_area_width, 3, selection->selected_box == BOX_PLAYER_METAMORPHOSIS);
    mvprintw(row, inner_x + play_area_width + spacing + 2, "玩家已解鎖蛻變牌");
    
    // --- Bottom row for player ---
    
    row = inner_y + 16;
    
    // Player skill cards
    draw_highlighted_box(inner_x, row, box_width, 3, selection->selected_box == BOX_PLAYER_SKILLS);
    mvprintw(row, inner_x + 2, "玩家技能牌");
    
    // Player hand
    draw_highlighted_box(inner_x + box_width + spacing, row, box_width, 3, selection->selected_box == BOX_PLAYER_HAND);
    mvprintw(row, inner_x + box_width + spacing + 2, "玩家手牌");
    mvprintw(row+1, inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[0].hand.SIZE);
    if (current_game_state->players[0].hand.SIZE == 0) {
        mvprintw(row+1, inner_x + box_width + spacing + 2, "(Empty)");
    }
    
    // Player deck
    draw_highlighted_box(inner_x + (box_width + spacing) * 2, row, box_width, 3, selection->selected_box == BOX_PLAYER_DECK);
    mvprintw(row, inner_x + (box_width + spacing) * 2 + 2, "玩家Deck");
    mvprintw(row+1, inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[0].deck.SIZE);
    
    // Player graveyard
    draw_highlighted_box(inner_x + (box_width + spacing) * 3, row, box_width, 3, selection->selected_box == BOX_PLAYER_GRAVEYARD);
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
    
    // Display current turn accumulated values in top-right corner
    attron(COLOR_PAIR(3)); // Yellow text for visibility
    int turn_values_x = COLS - 30; // Adjust based on window width
    if (turn_values_x < 1) turn_values_x = 1;
    mvprintw(1, turn_values_x, "ATK:%d DEF:%d MOV:%d", 
             current_game_state->nowATK, current_game_state->nowDEF, current_game_state->nowMOV);
    attroff(COLOR_PAIR(3));

    attroff(COLOR_PAIR(6));

    // Display card details for the selected box
    display_card_details(current_game_state, selection);

    // Show navigation instructions
    if (selection->navigation_mode) {
        attron(COLOR_PAIR(3)); // Yellow text
        mvprintw(LINES - 3, 0, "Navigation Mode: Use arrow keys to move, Enter to select, Esc to exit");
        attroff(COLOR_PAIR(3));
    }

    // Display state-specific prompts
    display_state_prompts(current_game_state);

    mvprintw(LINES - 1, 0, "Press 'q' to quit, 'h' for help, 'n' for navigation mode");

    // Refresh the screen to show changes
    refresh();
}

// Display card details in the bottom area
void display_card_details(game *current_game_state, selection_state_t *selection) {
    // Calculate detail area position based on window size
    int detail_start_y = LINES - 10;  // Start 10 lines from bottom
    
    // Make sure detail area doesn't overlap with main game area
    // Main game area ends around line 16-18, so ensure we start after that
    if (detail_start_y < 19) {
        detail_start_y = 19;  // Minimum safe position
    }
    int detail_start_x = 2;
    int detail_width = COLS - 4;
    int detail_height = LINES - detail_start_y - 3;  // Leave 3 lines for prompts at bottom
    
    // Ensure minimum height
    if (detail_height < 3) {
        detail_height = 3;
    }
    
    // Clear the detail area
    for (int y = detail_start_y; y < detail_start_y + detail_height; y++) {
        for (int x = detail_start_x; x < detail_start_x + detail_width; x++) {
            mvaddch(y, x, ' ');
        }
    }
    
    // Draw border for detail area
    attron(COLOR_PAIR(4)); // Blue border
    draw_box(detail_start_x, detail_start_y, detail_width, detail_height);
    mvprintw(detail_start_y, detail_start_x + 2, "Card Details");
    attroff(COLOR_PAIR(4));
    
    int content_y = detail_start_y + 1;
    int content_x = detail_start_x + 2;
    
    // Display relevant cards based on selected box
    switch (selection->selected_box) {
        case BOX_PLAYER_HAND:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(content_y, content_x, "Player Hand (%d cards):", current_game_state->players[0].hand.SIZE);
            attroff(COLOR_PAIR(6));
            
            if (current_game_state->players[0].hand.SIZE > 0) {
                // Display cards with better formatting for double-digit indices
                int cards_per_row = 5; // Reduce to 5 cards per row for better spacing
                int card_width = 15;   // Increase width per card display for double digits
                
                for (uint32_t i = 0; i < current_game_state->players[0].hand.SIZE; i++) {
                    int card_id = current_game_state->players[0].hand.array[i];
                    int row = i / cards_per_row;
                    int col = i % cards_per_row;
                    
                    int display_x = content_x + 2 + (col * card_width);
                    int display_y = content_y + 1 + row;
                    
                    if (display_y < detail_start_y + detail_height - 1) { // Make sure we don't overflow
                        // Format with right-aligned index for consistent spacing
                        mvprintw(display_y, display_x, "%2d:ID%-3d", i + 1, card_id);
                    }
                }
            } else {
                mvprintw(content_y + 1, content_x + 2, "No cards in hand");
            }
            break;
            
        case BOX_PLAYER_DECK:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(content_y, content_x, "Player Deck (%d cards):", current_game_state->players[0].deck.SIZE);
            attroff(COLOR_PAIR(6));
            mvprintw(content_y + 1, content_x + 2, "Cards are shuffled in deck");
            break;
            
        case BOX_PLAYER_GRAVEYARD:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(content_y, content_x, "Player Graveyard (%d cards):", current_game_state->players[0].graveyard.SIZE);
            attroff(COLOR_PAIR(6));
            
            if (current_game_state->players[0].graveyard.SIZE > 0) {
                // Display cards with better formatting for double-digit indices
                int cards_per_row = 5; // Reduce to 5 cards per row for better spacing
                int card_width = 15;   // Increase width per card display for double digits
                
                for (uint32_t i = 0; i < current_game_state->players[0].graveyard.SIZE; i++) {
                    int card_id = current_game_state->players[0].graveyard.array[i];
                    int row = i / cards_per_row;
                    int col = i % cards_per_row;
                    
                    int display_x = content_x + 2 + (col * card_width);
                    int display_y = content_y + 1 + row;
                    
                    if (display_y < detail_start_y + detail_height - 1) { // Make sure we don't overflow
                        // Format with right-aligned index for consistent spacing
                        mvprintw(display_y, display_x, "%2d:ID%-3d", i + 1, card_id);
                    }
                }
            } else {
                mvprintw(content_y + 1, content_x + 2, "No cards in graveyard");
            }
            break;
            
        case BOX_OPPONENT_HAND:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(content_y, content_x, "Opponent Hand (%d cards):", current_game_state->players[1].hand.SIZE);
            attroff(COLOR_PAIR(1));
            mvprintw(content_y + 1, content_x + 2, "Opponent cards are hidden");
            break;
            
        case BOX_OPPONENT_DECK:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(content_y, content_x, "Opponent Deck (%d cards):", current_game_state->players[1].deck.SIZE);
            attroff(COLOR_PAIR(1));
            mvprintw(content_y + 1, content_x + 2, "Cards are shuffled in deck");
            break;
            
        case BOX_OPPONENT_GRAVEYARD:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(content_y, content_x, "Opponent Graveyard (%d cards):", current_game_state->players[1].graveyard.SIZE);
            attroff(COLOR_PAIR(1));
            
            if (current_game_state->players[1].graveyard.SIZE > 0) {
                // Display cards with better formatting for double-digit indices
                int cards_per_row = 5; // Reduce to 5 cards per row for better spacing
                int card_width = 15;   // Increase width per card display for double digits
                
                for (uint32_t i = 0; i < current_game_state->players[1].graveyard.SIZE; i++) {
                    int card_id = current_game_state->players[1].graveyard.array[i];
                    int row = i / cards_per_row;
                    int col = i % cards_per_row;
                    
                    int display_x = content_x + 2 + (col * card_width);
                    int display_y = content_y + 1 + row;
                    
                    if (display_y < detail_start_y + detail_height - 1) { // Make sure we don't overflow
                        // Format with right-aligned index for consistent spacing
                        mvprintw(display_y, display_x, "%2d:ID%-3d", i + 1, card_id);
                    }
                }
            } else {
                mvprintw(content_y + 1, content_x + 2, "No cards in graveyard");
            }
            break;
            
        case BOX_BASIC_DECK:
            attron(COLOR_PAIR(5)); // Magenta text for basic deck
            mvprintw(content_y, content_x, "Basic Card Deck Status:");
            attroff(COLOR_PAIR(5));
            
            // Display in compact horizontal format
            const char* type_names[] = {"ATK", "DEF", "MOV", "GEN"};
            int type_colors[] = {1, 4, 2, 5}; // Red, Blue, Green, Magenta
            
            int col_width = 15;
            for (int type = 0; type < 4; type++) {
                int display_x = content_x + 2 + (type * col_width);
                
                attron(COLOR_PAIR(type_colors[type]));
                mvprintw(content_y + 1, display_x, "%s Cards:", type_names[type]);
                attroff(COLOR_PAIR(type_colors[type]));
                
                for (int level = 0; level < 3; level++) {
                    mvprintw(content_y + 2 + level, display_x, "LV%d: %d", 
                            level + 1, current_game_state->basicBuyDeck[type][level].SIZE);
                }
            }
            
            // Total card count
            int total_cards = 0;
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    total_cards += current_game_state->basicBuyDeck[type][level].SIZE;
                }
            }
            attron(COLOR_PAIR(6)); // Cyan for total
            mvprintw(content_y + 6, content_x + 2, "Total Basic Cards: %d", total_cards);
            attroff(COLOR_PAIR(6));
            break;
            
        case BOX_PLAYER_SKILLS:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(content_y, content_x, "Player Skill Cards:");
            attroff(COLOR_PAIR(6));
            mvprintw(content_y + 1, content_x + 2, "Character-specific powerful cards");
            mvprintw(content_y + 2, content_x + 2, "These cards have unique abilities");
            break;
            
        case BOX_OPPONENT_SKILLS:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(content_y, content_x, "Opponent Skill Cards:");
            attroff(COLOR_PAIR(1));
            mvprintw(content_y + 1, content_x + 2, "Opponent's character-specific cards");
            break;
            
        case BOX_PLAYER_PLAY_AREA:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(content_y, content_x, "Player Play Area:");
            attroff(COLOR_PAIR(6));
            mvprintw(content_y + 1, content_x + 2, "Cards currently in play");
            mvprintw(content_y + 2, content_x + 2, "Active effects and ongoing abilities");
            break;
            
        case BOX_OPPONENT_PLAY_AREA:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(content_y, content_x, "Opponent Play Area:");
            attroff(COLOR_PAIR(1));
            mvprintw(content_y + 1, content_x + 2, "Opponent's cards currently in play");
            break;
            
        case BOX_PLAYER_METAMORPHOSIS:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(content_y, content_x, "Player Metamorphosis Cards:");
            attroff(COLOR_PAIR(6));
            mvprintw(content_y + 1, content_x + 2, "Unlocked transformation cards");
            mvprintw(content_y + 2, content_x + 2, "Powerful abilities gained through gameplay");
            break;
            
        case BOX_OPPONENT_METAMORPHOSIS:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(content_y, content_x, "Opponent Metamorphosis Cards:");
            attroff(COLOR_PAIR(1));
            mvprintw(content_y + 1, content_x + 2, "Opponent's unlocked transformation cards");
            break;
            
        case BOX_POSITION_GRID:
            attron(COLOR_PAIR(2)); // Green text
            mvprintw(content_y, content_x, "Position Grid:");
            attroff(COLOR_PAIR(2));
            mvprintw(content_y + 1, content_x + 2, "Character positions on the battlefield");
            mvprintw(content_y + 2, content_x + 2, "Distance affects attack range and movement");
            break;
            
        default:
            mvprintw(content_y, content_x, "Select a box to view details");
            break;
    }
}

// Display state-specific prompts for user guidance
void display_state_prompts(game *current_game_state) {
    if (!current_game_state || current_game_state->now_turn_player_id != 0) {
        return; // Only show prompts during player's turn
    }
    
    int prompt_y = LINES - 4;
    attron(COLOR_PAIR(2)); // Green text for prompts
    
    switch (current_game_state->status) {
        case CHOOSE_MOVE:
            mvprintw(prompt_y, 0, "Choose action: 0=Focus 1=Attack 2=Defense 3=Move 4=Skill 6=Buy");
            mvprintw(prompt_y + 1, 0, "For End Turn: Press 1 then 0");
            mvprintw(prompt_y + 2, 0, "Accumulated this turn: ATK=%d DEF=%d MOV=%d", 
                    current_game_state->nowATK, current_game_state->nowDEF, current_game_state->nowMOV);
            break;
            
        case USE_ATK:
            mvprintw(prompt_y, 0, "Select attack card (1-%d) or 0 to stop:", 
                    current_game_state->players[0].hand.SIZE);
            mvprintw(prompt_y + 1, 0, "Current attack power: %d", current_game_state->nowATK);
            break;
            
        case USE_DEF:
            mvprintw(prompt_y, 0, "Select defense card (1-%d) or 0 to stop:", 
                    current_game_state->players[0].hand.SIZE);
            mvprintw(prompt_y + 1, 0, "Current defense: %d", current_game_state->nowDEF);
            break;
            
        case USE_MOV:
            mvprintw(prompt_y, 0, "Select move card (1-%d) or 0 to stop:", 
                    current_game_state->players[0].hand.SIZE);
            mvprintw(prompt_y + 1, 0, "Current movement: %d", current_game_state->nowMOV);
            break;
            
        case BUY_CARD_TYPE:
            mvprintw(prompt_y, 0, "Buy card: 1-3=ATK LV1-3  4-6=DEF LV1-3  7-9=MOV LV1-3  10=General  0=Cancel");
            mvprintw(prompt_y + 1, 0, "Card costs energy/coins (not implemented yet)");
            break;
            
        case USE_SKILL:
            mvprintw(prompt_y, 0, "Select skill card (1-%d):", 
                    current_game_state->players[0].hand.SIZE);
            break;
            
        case CHOOSE_MOVING_DIR:
            mvprintw(prompt_y, 0, "Choose movement direction: 0=Left 1=Right");
            mvprintw(prompt_y + 1, 0, "Movement points: %d", current_game_state->nowMOV);
            break;
            
        case REMOVE_HG:
            mvprintw(prompt_y, 0, "Focus (Remove card): 1-%d=Hand  -%d to -1=Graveyard  0=Cancel", 
                    current_game_state->players[0].hand.SIZE,
                    current_game_state->players[0].graveyard.SIZE);
            mvprintw(prompt_y + 1, 0, "Hand: %d cards  Graveyard: %d cards",
                    current_game_state->players[0].hand.SIZE,
                    current_game_state->players[0].graveyard.SIZE);
            break;
            
        case DROP_H:
            mvprintw(prompt_y, 0, "Drop hand card (1-%d):", 
                    current_game_state->players[0].hand.SIZE);
            break;
            
        case USE_POSION:
            mvprintw(prompt_y, 0, "Select poison card (1-%d):", 
                    current_game_state->players[0].hand.SIZE);
            break;
        default:
            mvprintw(prompt_y, 0, "Current state: %s - Input required", 
                    get_state_name(current_game_state->status));
            break;
    }
    
    attroff(COLOR_PAIR(2));
}

// Helper function to get state name as string
const char* get_state_name(enum state status) {
    switch (status) {
        case CHOOSE_IDENTITY: return "CHOOSE_IDENTITY";
        case CHOOSE_TENTACLE_LOCATION: return "CHOOSE_TENTACLE_LOCATION";
        case CHOOSE_SPECIAL_CARD: return "CHOOSE_SPECIAL_CARD";
        case APPEND_DESTINY_TOKEN: return "APPEND_DESTINY_TOKEN";
        case SET_TARGET_LOCATE_TO_NEARBY: return "SET_TARGET_LOCATE_TO_NEARBY";
        case CHOOSE_MOVE: return "CHOOSE_MOVE";
        case BUY_CARD_TYPE: return "BUY_CARD_TYPE";
        case REMOVE_HG: return "REMOVE_HG";
        case DROP_H: return "DROP_H";
        case USE_ATK: return "USE_ATK";
        case USE_DEF: return "USE_DEF";
        case USE_MOV: return "USE_MOV";
        case USE_POSION: return "USE_POSION";
        case CHOOSE_MOVING_DIR: return "CHOOSE_MOVING_DIR";
        case USE_SKILL: return "USE_SKILL";
        case TRIGGER_COMBO: return "TRIGGER_COMBO";
        case USEBASIC: return "USEBASIC";
        case KNOCKBACK: return "KNOCKBACK";
        case MOVE_TARGET: return "MOVE_TARGET";
        case PUT_TARGET_POSITION: return "PUT_TARGET_POSITION";
        case SHUFFLE_POSION_TO_DECK: return "SHUFFLE_POSION_TO_DECK";
        case CHOOSE_CARD_BACK: return "CHOOSE_CARD_BACK";
        case SLEEP_ATK_HERTSELF: return "SLEEP_ATK_HERTSELF";
        case USE_AWAKEN_TOKEN: return "USE_AWAKEN_TOKEN";
        case LOST_LIFE_FOR_USESKILL: return "LOST_LIFE_FOR_USESKILL";
        case RECYCLE_CARD: return "RECYCLE_CARD";
        case CHOOSECARDS: return "CHOOSECARDS";
        case TAKE_TO_HAND: return "TAKE_TO_HAND";
        case CHANGE_IDENTITY: return "CHANGE_IDENTITY";
        case CHOOSE_MOVE_DIS: return "CHOOSE_MOVE_DIS";
        case SEND_CARD: return "SEND_CARD";
        case GET_KI: return "GET_KI";
        case SPEND_KI_FOR_ATK: return "SPEND_KI_FOR_ATK";
        case SPEND_KI_FOR_DRAW: return "SPEND_KI_FOR_DRAW";
        case SPEND_KI_FOR_MOV: return "SPEND_KI_FOR_MOV";
        case DROP_ONE_DRAW_ONE: return "DROP_ONE_DRAW_ONE";
        case PUT_TO_ANOTHER_SIDE: return "PUT_TO_ANOTHER_SIDE";
        case CHOOSE_MOVE_NEARBY: return "CHOOSE_MOVE_NEARBY";
        case KEEP_OR_BACK: return "KEEP_OR_BACK";
        case LOST_LIFE_FOR_REMOVECARD: return "LOST_LIFE_FOR_REMOVECARD";
        case KAGUYA_MOVE_TARGET: return "KAGUYA_MOVE_TARGET";
        case MOVE_TO_TANTACLE: return "MOVE_TO_TANTACLE";
        case CHOOSE_TANTACLE: return "CHOOSE_TANTACLE";
        case MOVE_TANTACLE: return "MOVE_TANTACLE";
        case DROPCARD_MOVE_TANTACLE: return "DROPCARD_MOVE_TANTACLE";
        case SPEND_ENERGY: return "SPEND_ENERGY";
        case SPEND_LIFE: return "SPEND_LIFE";
        case RECYCLE_MATCH: return "RECYCLE_MATCH";
        case DROP_CARD: return "DROP_CARD";
        case SPEND_COMBO: return "SPEND_COMBO";
        case FLIP_TOKEN_TO_RED: return "FLIP_TOKEN_TO_RED";
        case CHOOSE_TOKEN: return "CHOOSE_TOKEN";
        case TOKEN_GOAL: return "TOKEN_GOAL";
        case GET_ULTRA: return "GET_ULTRA";
        case USE_METAMORPHOSIS: return "USE_METAMORPHOSIS";
        default: return "UNKNOWN_STATUS";
    }
}
