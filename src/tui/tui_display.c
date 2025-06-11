#include "tui.h"
#include "../util/card_data.h"
#include <ncurses.h>
#include <string.h>
#include <stdio.h>

// Forward declaration for combat range checking
bool is_target_in_range(game* g, int target_player_id);

// === Helper functions to reduce code duplication ===

// Common display initialization - returns false if should exit early
bool init_display_common(game *current_game_state) {
    // Clear the screen
    clear();

    if (current_game_state == NULL) {
        attron(COLOR_PAIR(1)); // Red text
        mvprintw(LINES / 2, (COLS - 25) / 2, "Error: No game state received!");
        attroff(COLOR_PAIR(1));
        mvprintw(LINES - 1, 0, "Press 'q' to quit");
        refresh();
        return false;
    }

    // Draw the top border
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(0, (COLS - 14) / 2, "Twisted Fables");
    attroff(COLOR_PAIR(3));

    return true;
}

// Get character names array (shared constant)
const char** get_character_names() {
    static const char *characters[] = {
        "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
        "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
    };
    return characters;
}

// Calculate main layout dimensions and positions
void calculate_main_layout(layout_info_t *layout, bool is_selection_mode) {
    if (is_selection_mode) {
        layout->main_width = 150;
        layout->main_height = 25;
    } else {
        layout->main_width = 100;
        layout->main_height = 12;
    }
    
    layout->start_x = (COLS - layout->main_width) / 2;
    layout->start_y = 2;
    layout->inner_x = layout->start_x + 2;
    layout->inner_y = layout->start_y + 2;
}

// Calculate detail area position and dimensions
void calculate_detail_area(detail_area_t *detail, int desired_height) {
    // Prompts use only LINES-4 (one line), LINES-1 for status, so we need 3 lines at bottom
    int prompt_area_height = 3;  // One prompt line + status line + padding
    int detail_end_y = LINES - prompt_area_height;  // End before prompt area
    
    // Try to make detail area the desired height, but adjust based on available space
    int detail_start_y = detail_end_y - desired_height;
    
    // Make sure detail area doesn't overlap with main game area
    // Main game area ends around line 16-18, so ensure we start after that
    int min_detail_start = 19;
    if (detail_start_y < min_detail_start) {
        detail_start_y = min_detail_start;
    }
    
    // Recalculate height based on actual positions
    int detail_height = detail_end_y - detail_start_y;
    
    // Ensure minimum height
    if (detail_height < 3) {
        detail_height = 3;
        detail_start_y = detail_end_y - detail_height;
    }
    
    detail->detail_start_x = 2;
    detail->detail_start_y = detail_start_y;
    detail->detail_width = COLS - 4;
    detail->detail_height = detail_height;
    detail->content_x = detail->detail_start_x + 2;
    detail->content_y = detail->detail_start_y + 1;
}

// Clear and draw detail area border with title
void draw_detail_area(const detail_area_t *detail, const char *title) {
    // Clear the detail area
    for (int y = detail->detail_start_y; y < detail->detail_start_y + detail->detail_height; y++) {
        for (int x = detail->detail_start_x; x < detail->detail_start_x + detail->detail_width; x++) {
            mvaddch(y, x, ' ');
        }
    }
    
    // Draw border for detail area
    attron(COLOR_PAIR(4)); // Blue border
    draw_box(detail->detail_start_x, detail->detail_start_y, detail->detail_width, detail->detail_height);
    mvprintw(detail->detail_start_y, detail->detail_start_x + 2, "%s", title);
    attroff(COLOR_PAIR(4));
}

// === End of helper functions ===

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
    // Use common initialization
    if (!init_display_common(current_game_state)) {
        return; // Early exit on error
    }

    // Get character names from shared function
    const char **characters = get_character_names();

    // Calculate layout using helper function
    layout_info_t layout;
    calculate_main_layout(&layout, false); // Not selection mode
    
    // Game metadata (outside the main box)
    int metadata_row = layout.start_y + layout.main_height + 1;
    
    // Draw the main outer box
    attron(COLOR_PAIR(7)); // White text
    draw_box(layout.start_x, layout.start_y, layout.main_width, layout.main_height);
    mvprintw(layout.start_y, layout.start_x + (layout.main_width - 3) / 2, "TUI");
    
    // Calculate positions for elements
    int box_width = (layout.main_width - 10) / 4;   // Width of each small box in the top/bottom rows
    int spacing = 2;                                 // Space between boxes
    
    // --- Top row for opponent (AI) ---
    
    int row = layout.inner_y;
    
    // Opponent skill cards
    draw_box(layout.inner_x, row, box_width, 3);
    mvprintw(row, layout.inner_x + 1, "對手技能牌"); // Ensure the terminal supports UTF-8
    
    // Opponent hand
    draw_box(layout.inner_x + box_width + spacing, row, box_width, 3);
    mvprintw(row, layout.inner_x + box_width + spacing + 2, "對手手牌");
    mvprintw(row+1, layout.inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[1].hand.SIZE);
    
    // Opponent deck
    draw_box(layout.inner_x + (box_width + spacing) * 2, row, box_width, 3);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 2 + 2, "對手Deck");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[1].deck.SIZE);
    
    // Opponent graveyard  
    draw_box(layout.inner_x + (box_width + spacing) * 3, row, box_width, 3);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 3 + 2, "對手墓地");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[1].graveyard.SIZE);
    
    // --- Second row ---
    
    row = layout.inner_y + 3;
    int play_area_width = (layout.main_width - 24) / 2;
    
    // Opponent status and play area
    draw_box(layout.inner_x, row, play_area_width, 3);
    mvprintw(row, layout.inner_x + 2, "對手狀態 & 出牌區域");
    
    // Display opponent's current stats prominently
    player* opponent = &current_game_state->players[1];
    attron(COLOR_PAIR(1)); // Red for opponent
    mvprintw(row + 1, layout.inner_x + 2, "HP:%d/%d DEF:%d ATK:%d", 
             opponent->life, opponent->maxlife, opponent->defense, 
             current_game_state->now_turn_player_id == 1 ? current_game_state->nowATK : 0);
    attroff(COLOR_PAIR(1));
    
    // Show if opponent has cards in play
    if (opponent->usecards.SIZE > 0) {
        mvprintw(row + 2, layout.inner_x + 2, "使用牌數: %d", opponent->usecards.SIZE);
    } else {
        mvprintw(row + 2, layout.inner_x + 2, "無已使用卡牌");
    }
    
    // Opponent metamorphosis cards
    draw_box(layout.inner_x + play_area_width + spacing, row, play_area_width, 3);
    mvprintw(row, layout.inner_x + play_area_width + spacing + 2, "對手已解鎖蛻變牌");
    
    // Basic card deck (right side box)
    int basic_deck_x = layout.inner_x + 2*play_area_width + 2*spacing;
    int basic_deck_width = 15;
    int basic_deck_height = 6;
    draw_box(basic_deck_x, row, basic_deck_width, basic_deck_height);
    mvprintw(row + basic_deck_height/2, basic_deck_x + basic_deck_width/2 - 3, "基礎牌庫");
    
    // --- Middle row ---
    
    row = layout.inner_y + 8;
    
    // Position grid with horizontal layout
    int grid_width = 50; // Wider to show horizontal grid
    draw_box(layout.inner_x, row, grid_width, 4); // Increase height for attack range info
    mvprintw(row, layout.inner_x + 2, "角色位置 (1-9橫排格子)");
    
    // Display horizontal grid with player positions
    int p0_pos = current_game_state->players[0].locate[0] + 1; // Linear position
    int p1_pos = current_game_state->players[1].locate[0] + 1; // Linear position
    
    // Grid display without distance calculation (handled by card selection mode)
    
    // Draw the grid: [1][2][3][4][5][6][7][8][9]
    char grid_display[80] = "";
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
        strncat(grid_display, cell, sizeof(grid_display) - strlen(grid_display) - 1);
    }
    mvprintw(row + 1, layout.inner_x + 2, "%s", grid_display);
    
    // --- Fourth row ---
    
    row = layout.inner_y + 12;
    
    // Player play area
    draw_box(layout.inner_x, row, play_area_width, 3);
    mvprintw(row, layout.inner_x + 2, "玩家出牌區域");
    // Display cards in play area
    if (current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE > 0) {
        mvprintw(row + 1, layout.inner_x + 2, "已使用: ");
        for (int i = 0; i < current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE && i < 3; i++) {
            int32_t card_id = current_game_state->players[current_game_state->now_turn_player_id].usecards.array[i];
            const char* card_name = get_card_name(card_id);
            int card_level = get_card_level(card_id);
            
            // Show abbreviated card name (first 8 chars) with level
            mvprintw(row + 1, layout.inner_x + 8 + i * 15, "%.8s(LV%d)", card_name, card_level);
        }
        if (current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE > 3) {
            mvprintw(row + 2, layout.inner_x + 2, "...+%d more", 
                    current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE - 3);
        }
    } else {
        mvprintw(row + 1, layout.inner_x + 2, "無已使用卡牌");
    }
    
    // Player metamorphosis cards
    draw_box(layout.inner_x + play_area_width + spacing, row, play_area_width, 3);
    mvprintw(row, layout.inner_x + play_area_width + spacing + 2, "玩家已解鎖蛻變牌");
    
    // --- Bottom row for player ---
    
    row = layout.inner_y + 16;
    
    // Player skill cards
    draw_box(layout.inner_x, row, box_width, 3);
    mvprintw(row, layout.inner_x + 2, "玩家技能牌");
    
    // Player hand
    draw_box(layout.inner_x + box_width + spacing, row, box_width, 3);
    mvprintw(row, layout.inner_x + box_width + spacing + 2, "玩家手牌");
    mvprintw(row+1, layout.inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[0].hand.SIZE);
    if (current_game_state->players[0].hand.SIZE == 0) {
        mvprintw(row+1, layout.inner_x + box_width + spacing + 2, "(Empty)");
    }
    
    // Player deck
    draw_box(layout.inner_x + (box_width + spacing) * 2, row, box_width, 3);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 2 + 2, "玩家Deck");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[0].deck.SIZE);
    
    // Player graveyard
    draw_box(layout.inner_x + (box_width + spacing) * 3, row, box_width, 3);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 3 + 2, "玩家墓地");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[0].graveyard.SIZE);
    
    // Character-specific information
    int char_info_row = layout.inner_y + 20;
    mvprintw(char_info_row, layout.inner_x, "Character Special Abilities:");
    // Check if the character index is valid based on architecture.h definitions
    if (current_game_state->players[0].character >= 0) {
        switch(current_game_state->players[0].character) {
            case 0: // Little Red Riding Hood
                mvprintw(char_info_row+1, layout.inner_x, "Saved Cards: %d, %d, %d", 
                        current_game_state->players[0].redHood.saveCard[0],
                        current_game_state->players[0].redHood.saveCard[1],
                        current_game_state->players[0].redHood.saveCard[2]);
                break;
            case 1: // Snow White
                mvprintw(char_info_row+1, layout.inner_x, "Poison Cards: %d", 
                        current_game_state->players[0].snowWhite.remindPosion.SIZE);
                break;
            case 2: // Sleeping Beauty
                mvprintw(char_info_row+1, layout.inner_x, "Awaken Tokens: %d | Status: %s", 
                        current_game_state->players[0].sleepingBeauty.AWAKEN_TOKEN,
                        current_game_state->players[0].sleepingBeauty.AWAKEN ? "Awake" : "Asleep");
                break;
            case 3: // Alice
                mvprintw(char_info_row+1, layout.inner_x, "Identity: %s", 
                        current_game_state->players[0].alice.identity == 0 ? "Red Queen" :
                        current_game_state->players[0].alice.identity == 1 ? "Mad Hatter" :
                        current_game_state->players[0].alice.identity == 2 ? "Cheshire Cat" : "None");
                break;
            case 4: // Mulan
                mvprintw(char_info_row+1, layout.inner_x, "Ki Tokens: %d", 
                        current_game_state->players[0].mulan.KI_TOKEN);
                break;
            case 5: // Kaguya
                break;
            case 6: // Mermaid
                mvprintw(char_info_row+1, layout.inner_x, "Tentacles: %d", 
                        current_game_state->tentacle_TOKEN_locate.SIZE);
                break;
            case 7: // Match Girl
                mvprintw(char_info_row+1, layout.inner_x, "remindMatch: %d",
                        current_game_state->players[0].matchGirl.remindMatch);
                break;
            case 8: // Dorothy
                mvprintw(char_info_row+1, layout.inner_x, "COMBO_TOKEN: %d", 
                        current_game_state->players[0].dorothy.COMBO_TOKEN);
                break;
            case 9: // Scheherazade
                break;
        }
    } else {
        mvprintw(char_info_row+1, layout.inner_x, "Invalid character selected.");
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
    selection->current_mode = NAVIGATION_MODE; // Start in navigation mode
    // Initialize new navigation state
    selection->highlighted_box = BOX_PLAYER_HAND;
    selection->highlighted_card_index = 0;
    selection->details_confirmed = false;
    selection->current_page = 0;
    selection->cards_per_page = 6; // Default: 6 cards per page
    selection->selected_skill_type = SKILL_ATK; // Default skill type
}

// Helper function to get total cards for current selection
int get_total_cards_for_selection(selection_state_t *selection, game *current_game_state) {
    if (!current_game_state) return 0;
    
    switch (selection->highlighted_box) {
        case BOX_PLAYER_HAND:
            return current_game_state->players[0].hand.SIZE;
        case BOX_PLAYER_ATTACK_SKILLS:
            return current_game_state->players[0].attackSkill.SIZE;
        case BOX_PLAYER_DEFENSE_SKILLS:
            return current_game_state->players[0].defenseSkill.SIZE;
        case BOX_PLAYER_MOVE_SKILLS:
            return current_game_state->players[0].moveSkill.SIZE;
        case BOX_PLAYER_GRAVEYARD:
            return current_game_state->players[0].graveyard.SIZE;
        default:
            return 0;
    }
}

// Helper function to handle pagination
bool handle_pagination(int key, selection_state_t *selection, game *current_game_state) {
    int total_cards = get_total_cards_for_selection(selection, current_game_state);
    if (total_cards == 0) return false;
    
    int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
    if (total_pages <= 1) return false; // No pagination needed
    
    bool handled = false;
    
    // Handle J/K keys for page navigation
    if (key == 'j' || key == 'J') {
        // Next page
        if (selection->current_page < total_pages - 1) {
            selection->current_page++;
            selection->selected_card_index = 0; // Reset to first card of new page
            handled = true;
        }
    } else if (key == 'k' || key == 'K') {
        // Previous page
        if (selection->current_page > 0) {
            selection->current_page--;
            selection->selected_card_index = 0; // Reset to first card of new page
            handled = true;
        }
    }
    
    return handled;
}

// Helper function to get box name for debugging
const char* get_box_name(selected_box_t box) {
    switch(box) {
        case BOX_OPPONENT_SKILLS: return "OPPONENT_SKILLS";
        case BOX_OPPONENT_HAND: return "OPPONENT_HAND";
        case BOX_OPPONENT_DECK: return "OPPONENT_DECK";
        case BOX_OPPONENT_GRAVEYARD: return "OPPONENT_GRAVEYARD";
        case BOX_OPPONENT_PLAY_AREA: return "OPPONENT_PLAY_AREA";
        case BOX_OPPONENT_METAMORPHOSIS: return "OPPONENT_METAMORPHOSIS";
        case BOX_BASIC_DECK: return "BASIC_DECK";
        case BOX_POSITION_GRID: return "POSITION_GRID";
        case BOX_PLAYER_PLAY_AREA: return "PLAYER_PLAY_AREA";
        case BOX_PLAYER_METAMORPHOSIS: return "PLAYER_METAMORPHOSIS";
        case BOX_PLAYER_SKILLS: return "PLAYER_SKILLS";
        case BOX_PLAYER_ATTACK_SKILLS: return "PLAYER_ATTACK_SKILLS";
        case BOX_PLAYER_DEFENSE_SKILLS: return "PLAYER_DEFENSE_SKILLS";
        case BOX_PLAYER_MOVE_SKILLS: return "PLAYER_MOVE_SKILLS";
        case BOX_PLAYER_HAND: return "PLAYER_HAND";
        case BOX_PLAYER_DECK: return "PLAYER_DECK";
        case BOX_PLAYER_GRAVEYARD: return "PLAYER_GRAVEYARD";
        default: return "UNKNOWN";
    }
}

// Process navigation input (arrow keys)
void process_navigation_input(int key, selection_state_t *selection, game *current_game_state) {
    switch (selection->current_mode) {
        case NAVIGATION_MODE:
            process_navigation_mode_input(key, selection, current_game_state);
            break;
        case SELECT_KIND_SKILL_MODE:
            process_select_kind_skill_mode_input(key, selection, current_game_state);
            break;
        case SELECT_CARD_MODE:
            process_select_card_mode_input(key, selection, current_game_state);
            break;
    }
}

// Process navigation mode input
void process_navigation_mode_input(int key, selection_state_t *selection, game *current_game_state) {
    selected_box_t old_box = selection->highlighted_box;
    
    switch (key) {
        case KEY_RIGHT:
            // Navigation mode right logic
            switch (selection->highlighted_box) {
                // Player area navigation
                case BOX_PLAYER_PLAY_AREA:
                    selection->highlighted_box = BOX_PLAYER_METAMORPHOSIS;
                    break;
                case BOX_PLAYER_METAMORPHOSIS:
                    selection->highlighted_box = BOX_BASIC_DECK;
                    break;
                case BOX_PLAYER_SKILLS:
                    selection->highlighted_box = BOX_PLAYER_HAND;
                    break;
                case BOX_PLAYER_HAND:
                    selection->highlighted_box = BOX_PLAYER_DECK;
                    break;
                case BOX_PLAYER_DECK:
                    selection->highlighted_box = BOX_PLAYER_GRAVEYARD;
                    break;
                // Opponent area navigation
                case BOX_OPPONENT_PLAY_AREA:
                    selection->highlighted_box = BOX_OPPONENT_METAMORPHOSIS;
                    break;
                case BOX_OPPONENT_METAMORPHOSIS:
                    selection->highlighted_box = BOX_BASIC_DECK;
                    break;
                case BOX_OPPONENT_SKILLS:
                    selection->highlighted_box = BOX_OPPONENT_HAND;
                    break;
                case BOX_OPPONENT_HAND:
                    selection->highlighted_box = BOX_OPPONENT_DECK;
                    break;
                case BOX_OPPONENT_DECK:
                    selection->highlighted_box = BOX_OPPONENT_GRAVEYARD;
                    break;
                default:
                    break;
            }
            break;
            
        case KEY_LEFT:
            // Navigation mode left logic (reverse of right)
            switch (selection->highlighted_box) {
                // Player area navigation
                case BOX_PLAYER_METAMORPHOSIS:
                    selection->highlighted_box = BOX_PLAYER_PLAY_AREA;
                    break;
                case BOX_BASIC_DECK:
                    // From basic deck, could go to either player or opponent metamorphosis
                    // Default to player
                    selection->highlighted_box = BOX_PLAYER_METAMORPHOSIS;
                    break;
                case BOX_PLAYER_HAND:
                    selection->highlighted_box = BOX_PLAYER_SKILLS;
                    break;
                case BOX_PLAYER_DECK:
                    selection->highlighted_box = BOX_PLAYER_HAND;
                    break;
                case BOX_PLAYER_GRAVEYARD:
                    selection->highlighted_box = BOX_PLAYER_DECK;
                    break;
                // Opponent area navigation
                case BOX_OPPONENT_METAMORPHOSIS:
                    selection->highlighted_box = BOX_OPPONENT_PLAY_AREA;
                    break;
                case BOX_OPPONENT_HAND:
                    selection->highlighted_box = BOX_OPPONENT_SKILLS;
                    break;
                case BOX_OPPONENT_DECK:
                    selection->highlighted_box = BOX_OPPONENT_HAND;
                    break;
                case BOX_OPPONENT_GRAVEYARD:
                    selection->highlighted_box = BOX_OPPONENT_DECK;
                    break;
                default:
                    break;
            }
            break;
            
        case KEY_UP:
            // Navigation mode up logic
            switch (selection->highlighted_box) {
                case BOX_PLAYER_SKILLS:
                    selection->highlighted_box = BOX_PLAYER_PLAY_AREA;
                    break;
                case BOX_PLAYER_PLAY_AREA:
                    selection->highlighted_box = BOX_OPPONENT_PLAY_AREA;
                    break;
                case BOX_OPPONENT_PLAY_AREA:
                    selection->highlighted_box = BOX_PLAYER_SKILLS;
                    break;
                case BOX_PLAYER_HAND:
                    selection->highlighted_box = BOX_PLAYER_METAMORPHOSIS;
                    break;
                case BOX_PLAYER_METAMORPHOSIS:
                    selection->highlighted_box = BOX_OPPONENT_METAMORPHOSIS;
                    break;
                case BOX_OPPONENT_METAMORPHOSIS:
                    selection->highlighted_box = BOX_OPPONENT_HAND;
                    break;
                case BOX_OPPONENT_HAND:
                    selection->highlighted_box = BOX_PLAYER_HAND;
                    break;
                case BOX_PLAYER_DECK:
                    selection->highlighted_box = BOX_OPPONENT_DECK;
                    break;
                case BOX_OPPONENT_DECK:
                    selection->highlighted_box = BOX_PLAYER_DECK;
                    break;
                case BOX_PLAYER_GRAVEYARD:
                    selection->highlighted_box = BOX_BASIC_DECK;
                    break;
                case BOX_BASIC_DECK:
                    selection->highlighted_box = BOX_OPPONENT_GRAVEYARD;
                    break;
                case BOX_OPPONENT_GRAVEYARD:
                    selection->highlighted_box = BOX_PLAYER_GRAVEYARD;
                    break;
                default:
                    break;
            }
            break;
            
        case KEY_DOWN:
            // Navigation mode down logic (reverse of up)
            switch (selection->highlighted_box) {
                case BOX_PLAYER_PLAY_AREA:
                    selection->highlighted_box = BOX_PLAYER_SKILLS;
                    break;
                case BOX_OPPONENT_PLAY_AREA:
                    selection->highlighted_box = BOX_PLAYER_PLAY_AREA;
                    break;
                case BOX_PLAYER_SKILLS:
                    selection->highlighted_box = BOX_OPPONENT_PLAY_AREA;
                    break;
                case BOX_PLAYER_METAMORPHOSIS:
                    selection->highlighted_box = BOX_PLAYER_HAND;
                    break;
                case BOX_OPPONENT_METAMORPHOSIS:
                    selection->highlighted_box = BOX_PLAYER_METAMORPHOSIS;
                    break;
                case BOX_OPPONENT_HAND:
                    selection->highlighted_box = BOX_OPPONENT_METAMORPHOSIS;
                    break;
                case BOX_PLAYER_HAND:
                    selection->highlighted_box = BOX_OPPONENT_HAND;
                    break;
                case BOX_PLAYER_DECK:
                    selection->highlighted_box = BOX_OPPONENT_DECK;
                    break;
                case BOX_OPPONENT_DECK:
                    selection->highlighted_box = BOX_PLAYER_DECK;
                    break;
                case BOX_BASIC_DECK:
                    selection->highlighted_box = BOX_PLAYER_GRAVEYARD;
                    break;
                case BOX_OPPONENT_GRAVEYARD:
                    selection->highlighted_box = BOX_BASIC_DECK;
                    break;
                case BOX_PLAYER_GRAVEYARD:
                    selection->highlighted_box = BOX_OPPONENT_GRAVEYARD;
                    break;
                default:
                    break;
            }
            break;
            
        case '\n':
        case '\r':
            // Enter key - confirm selection and show details in navigation mode
            selection->details_confirmed = true;
            selection->selected_box = selection->highlighted_box;
            selection->selected_card_index = selection->highlighted_card_index;
            
            // Then switch to appropriate mode
            if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
                selection->highlighted_box == BOX_OPPONENT_SKILLS) {
                selection->current_mode = SELECT_KIND_SKILL_MODE;
                selection->selected_skill_type = SKILL_ATK; // Default to ATK
            } else {
                selection->current_mode = SELECT_CARD_MODE;
                // Reset details_confirmed when entering SELECT_CARD_MODE
                // SELECT_CARD_MODE should not auto-show details
                selection->details_confirmed = false;
            }
            break;
    }
    
    // Reset card index when changing boxes
    if (old_box != selection->highlighted_box) {
        selection->highlighted_card_index = 0;
        selection->current_page = 0;
    }
}

// Process select kind skill mode input
void process_select_kind_skill_mode_input(int key, selection_state_t *selection, game *current_game_state) {
    switch (key) {
        case KEY_RIGHT:
            // ATK -> DEF -> MOV
            switch (selection->selected_skill_type) {
                case SKILL_ATK:
                    selection->selected_skill_type = SKILL_DEF;
                    break;
                case SKILL_DEF:
                    selection->selected_skill_type = SKILL_MOV;
                    break;
                case SKILL_MOV:
                    // Stay at MOV
                    break;
            }
            break;
            
        case KEY_LEFT:
            // ATK <- DEF <- MOV
            switch (selection->selected_skill_type) {
                case SKILL_ATK:
                    // Stay at ATK
                    break;
                case SKILL_DEF:
                    selection->selected_skill_type = SKILL_ATK;
                    break;
                case SKILL_MOV:
                    selection->selected_skill_type = SKILL_DEF;
                    break;
            }
            break;
            
        case '\n':
        case '\r':
            // Enter key - switch to SELECT_CARD_MODE and update highlighted box
            selection->current_mode = SELECT_CARD_MODE;
            // Reset details_confirmed when entering SELECT_CARD_MODE from skill mode
            selection->details_confirmed = false;
            // Update highlighted box based on selected skill type
            if (selection->highlighted_box == BOX_PLAYER_SKILLS) {
                switch (selection->selected_skill_type) {
                    case SKILL_ATK:
                        selection->highlighted_box = BOX_PLAYER_ATTACK_SKILLS;
                        break;
                    case SKILL_DEF:
                        selection->highlighted_box = BOX_PLAYER_DEFENSE_SKILLS;
                        break;
                    case SKILL_MOV:
                        selection->highlighted_box = BOX_PLAYER_MOVE_SKILLS;
                        break;
                }
            }
            break;
            
        case 27: // ESC key
            // Go back to navigation mode
            selection->current_mode = NAVIGATION_MODE;
            break;
    }
}

// Process select card mode input
void process_select_card_mode_input(int key, selection_state_t *selection, game *current_game_state) {
    // Handle pagination first (J/K keys)
    if (key == 'j' || key == 'J') {
        // Next page
        int total_cards = get_total_cards_for_selection(selection, current_game_state);
        int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
        if (selection->current_page < total_pages - 1) {
            selection->current_page++;
            selection->highlighted_card_index = 0;
        }
        return;
    } else if (key == 'k' || key == 'K') {
        // Previous page
        if (selection->current_page > 0) {
            selection->current_page--;
            selection->highlighted_card_index = 0;
        }
        return;
    }
    
    int total_cards = get_total_cards_for_selection(selection, current_game_state);
    if (total_cards == 0) return;
    
    int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
    int cards_on_current_page = (selection->current_page == total_pages - 1) ?
                               (total_cards - selection->current_page * selection->cards_per_page) :
                               selection->cards_per_page;
    
    switch (key) {
        case KEY_RIGHT:
            if (selection->highlighted_card_index < cards_on_current_page - 1) {
                selection->highlighted_card_index++;
            } else if (total_pages > 1 && selection->current_page < total_pages - 1) {
                // At last card of page, go to next page
                selection->current_page++;
                selection->highlighted_card_index = 0;
            }
            break;
            
        case KEY_LEFT:
            if (selection->highlighted_card_index > 0) {
                selection->highlighted_card_index--;
            } else if (total_pages > 1 && selection->current_page > 0) {
                // At first card of page, go to previous page's last card
                selection->current_page--;
                int prev_page_cards = (selection->current_page == total_pages - 2) ?
                                     (total_cards - selection->current_page * selection->cards_per_page) :
                                     selection->cards_per_page;
                selection->highlighted_card_index = prev_page_cards - 1;
            }
            break;
            
        case 27: // ESC key
            // Go back to navigation mode
            selection->current_mode = NAVIGATION_MODE;
            break;
    }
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
    draw_highlighted_box(inner_x, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_SKILLS);
    mvprintw(row, inner_x + 2, "對手技能牌");
    
    // Opponent hand
    draw_highlighted_box(inner_x + box_width + spacing, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_HAND);
    mvprintw(row, inner_x + box_width + spacing + 2, "對手手牌");
    mvprintw(row+1, inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[1].hand.SIZE);
    
    // Opponent deck
    draw_highlighted_box(inner_x + (box_width + spacing) * 2, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_DECK);
    mvprintw(row, inner_x + (box_width + spacing) * 2 + 2, "對手Deck");
    mvprintw(row+1, inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[1].deck.SIZE);
    
    // Opponent graveyard
    draw_highlighted_box(inner_x + (box_width + spacing) * 3, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_GRAVEYARD);
    mvprintw(row, inner_x + (box_width + spacing) * 3 + 2, "對手墓地");
    mvprintw(row+1, inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[1].graveyard.SIZE);
    
    // --- Second row ---
    
    row = inner_y + 4;
    int play_area_width = (main_width - 24) / 2;
    
    // Opponent status and play area
    draw_highlighted_box(inner_x, row, play_area_width, 3, selection->highlighted_box == BOX_OPPONENT_PLAY_AREA);
    mvprintw(row, inner_x + 2, "對手狀態 & 出牌區域");
    
    // Display opponent's current stats prominently
    player* opponent = &current_game_state->players[1];
    attron(COLOR_PAIR(1)); // Red for opponent
    mvprintw(row + 1, inner_x + 2, "HP:%d/%d DEF:%d ATK:%d", 
             opponent->life, opponent->maxlife, opponent->defense, 
             current_game_state->now_turn_player_id == 1 ? current_game_state->nowATK : 0);
    attroff(COLOR_PAIR(1));
    
    // Show if opponent has cards in play
    if (opponent->usecards.SIZE > 0) {
        mvprintw(row + 2, inner_x + 2, "使用牌數: %d", opponent->usecards.SIZE);
    } else {
        mvprintw(row + 2, inner_x + 2, "無已使用卡牌");
    }
    
    // Opponent metamorphosis cards
    draw_highlighted_box(inner_x + play_area_width + spacing, row, play_area_width, 3, selection->highlighted_box == BOX_OPPONENT_METAMORPHOSIS);
    mvprintw(row, inner_x + play_area_width + spacing + 2, "對手已解鎖蛻變牌");
    
    // Basic card deck (right side box)
    int basic_deck_x = inner_x + 2*play_area_width + 2*spacing;
    int basic_deck_width = 15;
    int basic_deck_height = 6;
    draw_highlighted_box(basic_deck_x, row, basic_deck_width, basic_deck_height, selection->highlighted_box == BOX_BASIC_DECK);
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
    draw_highlighted_box(inner_x, row, grid_width, 4, selection->highlighted_box == BOX_POSITION_GRID); // Increase height for attack range info
    mvprintw(row, inner_x + 2, "角色位置 (1-9橫排格子)");
    
    // Display horizontal grid with player positions
    int p0_pos = current_game_state->players[0].locate[0] + 1; // Linear position
    int p1_pos = current_game_state->players[1].locate[0] + 1; // Linear position
    
    // Calculate distance between players for attack range display
    int distance = abs(current_game_state->players[0].locate[0] - current_game_state->players[1].locate[0]);
    bool in_attack_range = distance <= 1;
    
    // Draw the grid: [1][2][3][4][5][6][7][8][9]
    // Use individual cell rendering to support color highlighting for attack range
    int current_x = inner_x + 2;
    
    // Check if we should show attack range highlighting
    bool show_attack_range = false;
    int32_t selected_card_id = 0;
    int attack_range = 1; // Default attack range
    
    // Check if in navigation mode, highlighting hand, and in attack state
    if (selection->current_mode != NAVIGATION_MODE && selection->highlighted_box == BOX_PLAYER_HAND &&
        current_game_state->status == USE_ATK && current_game_state->players[0].hand.SIZE > 0) {
        
        // Get the highlighted card from hand
        if (selection->highlighted_card_index < current_game_state->players[0].hand.SIZE) {
            selected_card_id = current_game_state->players[0].hand.array[selection->highlighted_card_index];
            card_type type = get_card_type(selected_card_id);
            
            // Only show range for attack cards
            if (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL) {
                show_attack_range = true;
                int card_level = get_card_level(selected_card_id);
                attack_range = card_level; // Range based on card level
            }
        }
    }
    
    for (int pos = 1; pos <= 9; pos++) {
        char cell[8];
        bool in_range = false;
        
        // Check if this position is in attack range
        if (show_attack_range && pos != p0_pos) {
            in_range = (abs(p0_pos - pos) <= attack_range);
        }
        
        // Apply red color highlighting for positions in attack range
        if (in_range) {
            attron(COLOR_PAIR(1)); // Red highlighting for attack range
        }
        
        if (pos == p0_pos && pos == p1_pos) {
            snprintf(cell, sizeof(cell), "[P0P1]"); // Both players (shouldn't happen)
        } else if (pos == p0_pos) {
            snprintf(cell, sizeof(cell), "[P0]");
        } else if (pos == p1_pos) {
            snprintf(cell, sizeof(cell), "[P1]");
        } else {
            snprintf(cell, sizeof(cell), "[%d]", pos);
        }
        
        // Print the cell at the current position
        mvprintw(row + 1, current_x, "%s", cell);
        current_x += strlen(cell);
        
        // Turn off color highlighting
        if (in_range) {
            attroff(COLOR_PAIR(1));
        }
    }
    
    // Display attack range information
    if (in_attack_range) {
        attron(COLOR_PAIR(1)); // Red for in range
        mvprintw(row + 2, inner_x + 2, "ATTACK RANGE: YES (Distance: %d)", distance);
        attroff(COLOR_PAIR(1));
    } else {
        attron(COLOR_PAIR(4)); // Blue for out of range
        mvprintw(row + 2, inner_x + 2, "ATTACK RANGE: NO (Distance: %d, Need: ≤1)", distance);
        attroff(COLOR_PAIR(4));
    }
    
    // --- Fourth row ---
    
    row = inner_y + 12;
    
    // Player play area
    draw_highlighted_box(inner_x, row, play_area_width, 3, selection->highlighted_box == BOX_PLAYER_PLAY_AREA);
    mvprintw(row, inner_x + 2, "玩家出牌區域");
    // Display cards in play area
    if (current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE > 0) {
        mvprintw(row + 1, inner_x + 2, "已使用: ");
        for (int i = 0; i < current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE && i < 3; i++) {
            int32_t card_id = current_game_state->players[current_game_state->now_turn_player_id].usecards.array[i];
            const char* card_name = get_card_name(card_id);
            int card_level = get_card_level(card_id);
            
            // Show abbreviated card name (first 8 chars) with level
            mvprintw(row + 1, inner_x + 8 + i * 15, "%.8s(LV%d)", card_name, card_level);
        }
        if (current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE > 3) {
            mvprintw(row + 2, inner_x + 2, "...+%d more", 
                    current_game_state->players[current_game_state->now_turn_player_id].usecards.SIZE - 3);
        }
    } else {
        mvprintw(row + 1, inner_x + 2, "無已使用卡牌");
    }
    
    // Player metamorphosis cards
    draw_highlighted_box(inner_x + play_area_width + spacing, row, play_area_width, 3, selection->highlighted_box == BOX_PLAYER_METAMORPHOSIS);
    mvprintw(row, inner_x + play_area_width + spacing + 2, "玩家已解鎖蛻變牌");
    
    // --- Bottom row for player ---
    
    row = inner_y + 16;
    
    // Player skill cards - split into three sub-areas
    bool any_skill_selected = (selection->highlighted_box == BOX_PLAYER_SKILLS ||
                              selection->highlighted_box == BOX_PLAYER_ATTACK_SKILLS ||
                              selection->highlighted_box == BOX_PLAYER_DEFENSE_SKILLS ||
                              selection->highlighted_box == BOX_PLAYER_MOVE_SKILLS);
    draw_highlighted_box(inner_x, row, box_width, 3, any_skill_selected);
    mvprintw(row, inner_x + 2, "玩家技能牌");
    
    // Sub-areas for different skill types (compact display)
    int skill_area_width = (box_width - 4) / 3; // Divide into 3 sections
    
    // Attack skills - enhanced highlighting for SELECT_KIND_SKILL_MODE
    bool atk_selected = (selection->highlighted_box == BOX_PLAYER_ATTACK_SKILLS) ||
                       (selection->current_mode == SELECT_KIND_SKILL_MODE &&
                        selection->highlighted_box == BOX_PLAYER_SKILLS &&
                        selection->selected_skill_type == SKILL_ATK);
    if (atk_selected) {
        attron(COLOR_PAIR(1)); // Red for attack
        if (selection->current_mode == SELECT_KIND_SKILL_MODE && selection->selected_skill_type == SKILL_ATK) {
            attron(A_BOLD | A_BLINK); // Make it blink when in skill type mode
        }
    }
    mvprintw(row+1, inner_x + 2, "ATK:%d", current_game_state->players[0].attackSkill.SIZE);
    if (atk_selected) {
        if (selection->current_mode == SELECT_KIND_SKILL_MODE && selection->selected_skill_type == SKILL_ATK) {
            attroff(A_BOLD | A_BLINK);
        }
        attroff(COLOR_PAIR(1));
    }
    
    // Defense skills - enhanced highlighting for SELECT_KIND_SKILL_MODE
    bool def_selected = (selection->highlighted_box == BOX_PLAYER_DEFENSE_SKILLS) ||
                       (selection->current_mode == SELECT_KIND_SKILL_MODE &&
                        selection->highlighted_box == BOX_PLAYER_SKILLS &&
                        selection->selected_skill_type == SKILL_DEF);
    if (def_selected) {
        attron(COLOR_PAIR(4)); // Blue for defense
        if (selection->current_mode == SELECT_KIND_SKILL_MODE && selection->selected_skill_type == SKILL_DEF) {
            attron(A_BOLD | A_BLINK); // Make it blink when in skill type mode
        }
    }
    mvprintw(row+1, inner_x + 2 + skill_area_width, "DEF:%d", current_game_state->players[0].defenseSkill.SIZE);
    if (def_selected) {
        if (selection->current_mode == SELECT_KIND_SKILL_MODE && selection->selected_skill_type == SKILL_DEF) {
            attroff(A_BOLD | A_BLINK);
        }
        attroff(COLOR_PAIR(4));
    }
    
    // Move skills - enhanced highlighting for SELECT_KIND_SKILL_MODE
    bool mov_selected = (selection->highlighted_box == BOX_PLAYER_MOVE_SKILLS) ||
                       (selection->current_mode == SELECT_KIND_SKILL_MODE &&
                        selection->highlighted_box == BOX_PLAYER_SKILLS &&
                        selection->selected_skill_type == SKILL_MOV);
    if (mov_selected) {
        attron(COLOR_PAIR(2)); // Green for move
        if (selection->current_mode == SELECT_KIND_SKILL_MODE && selection->selected_skill_type == SKILL_MOV) {
            attron(A_BOLD | A_BLINK); // Make it blink when in skill type mode
        }
    }
    mvprintw(row+1, inner_x + 2 + skill_area_width * 2, "MOV:%d", current_game_state->players[0].moveSkill.SIZE);
    if (mov_selected) {
        if (selection->current_mode == SELECT_KIND_SKILL_MODE && selection->selected_skill_type == SKILL_MOV) {
            attroff(A_BOLD | A_BLINK);
        }
        attroff(COLOR_PAIR(2));
    }
    
    // Player hand
    draw_highlighted_box(inner_x + box_width + spacing, row, box_width, 3, selection->highlighted_box == BOX_PLAYER_HAND);
    mvprintw(row, inner_x + box_width + spacing + 2, "玩家手牌");
    mvprintw(row+1, inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[0].hand.SIZE);
    if (current_game_state->players[0].hand.SIZE == 0) {
        mvprintw(row+1, inner_x + box_width + spacing + 2, "(Empty)");
    }
    
    // Player deck
    draw_highlighted_box(inner_x + (box_width + spacing) * 2, row, box_width, 3, selection->highlighted_box == BOX_PLAYER_DECK);
    mvprintw(row, inner_x + (box_width + spacing) * 2 + 2, "玩家Deck");
    mvprintw(row+1, inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[0].deck.SIZE);
    
    // Player graveyard
    draw_highlighted_box(inner_x + (box_width + spacing) * 3, row, box_width, 3, selection->highlighted_box == BOX_PLAYER_GRAVEYARD);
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

    // Display card details only when selection is confirmed
    if (selection->details_confirmed) {
        display_card_details(current_game_state, selection);
    }

    // Display state-specific prompts
    display_state_prompts(current_game_state);

    // Show bottom status line - navigation instructions or general help
    attron(COLOR_PAIR(3)); // Yellow text
    switch (selection->current_mode) {
        case NAVIGATION_MODE:
            mvprintw(LINES - 1, 0, "Navigation Mode: ↑↓←→ navigate, Enter select | q=quit h=help n=toggle");
            break;
        case SELECT_KIND_SKILL_MODE:
            {
                const char* skill_names[] = {"ATK", "DEF", "MOV"};
                // Enhanced status line with color coding for current selection
                mvprintw(LINES - 1, 0, "Skill Type Mode: ←→ select type, Enter confirm, ESC back | Current: ");
                
                // Display skill types with color coding
                int current_x = 74; // Start position after the text above
                for (int i = 0; i < 3; i++) {
                    if (i == selection->selected_skill_type) {
                        // Highlight current selection
                        if (i == SKILL_ATK) attron(COLOR_PAIR(1) | A_BOLD); // Red for ATK
                        else if (i == SKILL_DEF) attron(COLOR_PAIR(4) | A_BOLD); // Blue for DEF
                        else if (i == SKILL_MOV) attron(COLOR_PAIR(2) | A_BOLD); // Green for MOV
                        
                        mvprintw(LINES - 1, current_x, "[%s]", skill_names[i]);
                        current_x += strlen(skill_names[i]) + 3; // +3 for brackets and space
                        
                        attroff(COLOR_PAIR(1) | COLOR_PAIR(2) | COLOR_PAIR(4) | A_BOLD);
                    } else {
                        mvprintw(LINES - 1, current_x, " %s ", skill_names[i]);
                        current_x += strlen(skill_names[i]) + 2; // +2 for spaces
                    }
                }
            }
            break;
        case SELECT_CARD_MODE:
            mvprintw(LINES - 1, 0, "Card Selection Mode: ←→ select card, J/K page, ESC back | Page %d/%d Card %d",
                    selection->current_page + 1,
                    (get_total_cards_for_selection(selection, current_game_state) + selection->cards_per_page - 1) / selection->cards_per_page,
                    selection->highlighted_card_index + 1);
            break;
    }
    attroff(COLOR_PAIR(3));

    // Refresh the screen to show changes
    refresh();
}

// Display card details in the bottom area
void display_card_details(game *current_game_state, selection_state_t *selection) {
    // Calculate and draw detail area
    detail_area_t detail;
    calculate_detail_area(&detail, 6); // Try to make detail area 6 lines high
    draw_detail_area(&detail, "Card Details");
    
    // Calculate right side area for card effect description
    int right_area_x = detail.content_x + 75; // Start after card list area
    int right_area_width = detail.detail_width - 77; // Remaining width
    int selected_card_id = -1;
    
    // Display relevant cards based on selected box
    switch (selection->selected_box) {
        case BOX_PLAYER_HAND:
            
            if (current_game_state->players[0].hand.SIZE > 0) {
                // Calculate pagination for hand cards
                int total_cards = current_game_state->players[0].hand.SIZE;
                int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = (start_index + selection->cards_per_page > total_cards) ? 
                               total_cards : start_index + selection->cards_per_page;
                
                // Display page info for hand cards
                if (total_pages > 1) {
                    attron(COLOR_PAIR(3)); // Yellow
                    mvprintw(detail.content_y, detail.content_x + 40, "Page:%d/%d (J/K切換)", 
                            selection->current_page + 1, total_pages);
                    attroff(COLOR_PAIR(3));
                }
                
                // Display cards with names and stats
                int cards_per_row = 3; // Reduce to 3 cards per row for card names
                int card_width = 25;   // Increase width for card names and stats
                
                for (int i = start_index; i < end_index; i++) {
                    int card_id = current_game_state->players[0].hand.array[i];
                    int display_index = i - start_index; // Index within current page
                    int row = (display_index / cards_per_row) * 2; // 2 lines per card
                    int col = display_index % cards_per_row;
                    
                    int display_x = detail.content_x + 2 + (col * card_width);
                    int display_y = detail.content_y + row;
                    
                    if (display_y + 1 < detail.detail_start_y + detail.detail_height - 1) { // Make sure we don't overflow
                        // Check if this card is selected
                        bool is_selected = (i == start_index + selection->selected_card_index);
                        
                        // Record selected card ID for effect display
                        if (is_selected) {
                            selected_card_id = card_id;
                        }
                        
                        // Check if this card is valid for current game state
                        bool is_valid = true;
                        if (current_game_state->status == USE_ATK || 
                            current_game_state->status == USE_DEF || 
                            current_game_state->status == USE_MOV) {
                            card_type type = get_card_type(card_id);
                            switch (current_game_state->status) {
                                case USE_ATK:
                                    is_valid = (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL);
                                    break;
                                case USE_DEF:
                                    is_valid = (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL);
                                    break;
                                case USE_MOV:
                                    is_valid = (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL);
                                    break;
                                default:
                                    break;
                            }
                        }
                        
                        // Apply highlighting for selected card
                        if (is_selected) {
                            if (is_valid) {
                                attron(COLOR_PAIR(2)); // Green for valid selected card
                            } else {
                                attron(COLOR_PAIR(1)); // Red for invalid selected card
                            }
                            attron(A_BOLD);
                        } else if (!is_valid && (current_game_state->status == USE_ATK || 
                                               current_game_state->status == USE_DEF || 
                                               current_game_state->status == USE_MOV)) {
                            attron(COLOR_PAIR(8)); // Dim for invalid cards
                        }
                        
                        // Show card name
                        const char* card_name = get_card_name(card_id);
                        int card_level = get_card_level(card_id);
                        
                        if (strlen(card_name) > 20) {
                            mvprintw(display_y, display_x, "%2d:%.17s...", i + 1, card_name);
                        } else {
                            mvprintw(display_y, display_x, "%2d:%s", i + 1, card_name);
                        }
                        
                        // Show level and values on next line
                        int atk = get_card_attack_value_real(card_id);
                        int def = get_card_defense_value_real(card_id);
                        int mov = get_card_move_value_real(card_id);
                        mvprintw(display_y + 1, display_x, "   LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                        
                        // Remove highlighting
                        if (is_selected) {
                            attroff(A_BOLD);
                            if (is_valid) {
                                attroff(COLOR_PAIR(2));
                            } else {
                                attroff(COLOR_PAIR(1));
                            }
                        } else if (!is_valid && (current_game_state->status == USE_ATK || 
                                               current_game_state->status == USE_DEF || 
                                               current_game_state->status == USE_MOV)) {
                            attroff(COLOR_PAIR(8));
                        }
                        
                        // Attack range preview is now handled in the main grid rendering function
                    }
                }
            } else {
                mvprintw(detail.content_y + 1, detail.content_x + 2, "No cards in hand");
            }
            break;
            
        case BOX_PLAYER_DECK:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(detail.content_y, detail.content_x, "Player Deck (%d cards):", current_game_state->players[0].deck.SIZE);
            attroff(COLOR_PAIR(6));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Cards are shuffled in deck");
            break;
            
        case BOX_PLAYER_GRAVEYARD:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(detail.content_y, detail.content_x, "Player Graveyard (%d cards):", current_game_state->players[0].graveyard.SIZE);
            attroff(COLOR_PAIR(6));
            
            if (current_game_state->players[0].graveyard.SIZE > 0) {
                // Display cards with names and stats
                int cards_per_row = 3; // Reduce to 3 cards per row for card names
                int card_width = 25;   // Increase width for card names and stats
                
                for (uint32_t i = 0; i < current_game_state->players[0].graveyard.SIZE; i++) {
                    int card_id = current_game_state->players[0].graveyard.array[i];
                    int row = (i / cards_per_row) * 2; // 2 lines per card
                    int col = i % cards_per_row;
                    
                    int display_x = detail.content_x + 2 + (col * card_width);
                    int display_y = detail.content_y + 1 + row;
                    
                    if (display_y + 1 < detail.detail_start_y + detail.detail_height - 1) { // Make sure we don't overflow
                        // Show card name
                        const char* card_name = get_card_name(card_id);
                        int card_level = get_card_level(card_id);
                        
                        if (strlen(card_name) > 20) {
                            mvprintw(display_y, display_x, "%2d:%.17s...", i + 1, card_name);
                        } else {
                            mvprintw(display_y, display_x, "%2d:%s", i + 1, card_name);
                        }
                        
                        // Show level and values on next line
                        int atk = get_card_attack_value_real(card_id);
                        int def = get_card_defense_value_real(card_id);
                        int mov = get_card_move_value_real(card_id);
                        mvprintw(display_y + 1, display_x, "   LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    }
                }
            } else {
                mvprintw(detail.content_y + 1, detail.content_x + 2, "No cards in graveyard");
            }
            break;
            
        case BOX_OPPONENT_HAND:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(detail.content_y, detail.content_x, "Opponent Hand (%d cards):", current_game_state->players[1].hand.SIZE);
            attroff(COLOR_PAIR(1));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Opponent cards are hidden");
            
            // Show opponent's current stats
            player* opp = &current_game_state->players[1];
            mvprintw(detail.content_y + 2, detail.content_x + 2, "Opponent Stats:");
            attron(COLOR_PAIR(1)); // Red for emphasis
            mvprintw(detail.content_y + 3, detail.content_x + 4, "Health: %d/%d", opp->life, opp->maxlife);
            mvprintw(detail.content_y + 4, detail.content_x + 4, "Defense: %d/%d", opp->defense, opp->maxdefense);
            mvprintw(detail.content_y + 5, detail.content_x + 4, "Current ATK: %d", 
                     current_game_state->now_turn_player_id == 1 ? current_game_state->nowATK : 0);
            attroff(COLOR_PAIR(1));
            break;
            
        case BOX_OPPONENT_DECK:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(detail.content_y, detail.content_x, "Opponent Deck (%d cards):", current_game_state->players[1].deck.SIZE);
            attroff(COLOR_PAIR(1));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Cards are shuffled in deck");
            break;
            
        case BOX_OPPONENT_GRAVEYARD:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(detail.content_y, detail.content_x, "Opponent Graveyard (%d cards):", current_game_state->players[1].graveyard.SIZE);
            attroff(COLOR_PAIR(1));
            
            if (current_game_state->players[1].graveyard.SIZE > 0) {
                // Display cards with names and stats
                int cards_per_row = 3; // Reduce to 3 cards per row for card names
                int card_width = 25;   // Increase width for card names and stats
                
                for (uint32_t i = 0; i < current_game_state->players[1].graveyard.SIZE; i++) {
                    int card_id = current_game_state->players[1].graveyard.array[i];
                    int row = (i / cards_per_row) * 2; // 2 lines per card
                    int col = i % cards_per_row;
                    
                    int display_x = detail.content_x + 2 + (col * card_width);
                    int display_y = detail.content_y + 1 + row;
                    
                    if (display_y + 1 < detail.detail_start_y + detail.detail_height - 1) { // Make sure we don't overflow
                        // Show card name
                        const char* card_name = get_card_name(card_id);
                        int card_level = get_card_level(card_id);
                        
                        if (strlen(card_name) > 20) {
                            mvprintw(display_y, display_x, "%2d:%.17s...", i + 1, card_name);
                        } else {
                            mvprintw(display_y, display_x, "%2d:%s", i + 1, card_name);
                        }
                        
                        // Show level and values on next line
                        int atk = get_card_attack_value_real(card_id);
                        int def = get_card_defense_value_real(card_id);
                        int mov = get_card_move_value_real(card_id);
                        mvprintw(display_y + 1, display_x, "   LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    }
                }
            } else {
                mvprintw(detail.content_y + 1, detail.content_x + 2, "No cards in graveyard");
            }
            break;
            
        case BOX_BASIC_DECK:
            attron(COLOR_PAIR(5)); // Magenta text for basic deck
            mvprintw(detail.content_y, detail.content_x, "Basic Card Deck Status:");
            attroff(COLOR_PAIR(5));
            
            // Display in compact horizontal format
            const char* type_names[] = {"ATK", "DEF", "MOV", "GEN"};
            int type_colors[] = {1, 4, 2, 5}; // Red, Blue, Green, Magenta
            
            int col_width = 15;
            for (int type = 0; type < 4; type++) {
                int display_x = detail.content_x + 2 + (type * col_width);
                
                attron(COLOR_PAIR(type_colors[type]));
                mvprintw(detail.content_y + 1, display_x, "%s Cards:", type_names[type]);
                attroff(COLOR_PAIR(type_colors[type]));
                if(type == 3) {
                    mvprintw(detail.content_y + 2, display_x, "TTL: %d", current_game_state->basicBuyDeck[type][0].SIZE);
                }
                else{
                    for (int level = 0; level < 3; level++) {
                        mvprintw(detail.content_y + 2 + level, display_x, "LV%d: %d", 
                                level + 1, current_game_state->basicBuyDeck[type][level].SIZE);
                    }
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
            mvprintw(detail.content_y + 6, detail.content_x + 2, "Total Basic Cards: %d", total_cards);
            attroff(COLOR_PAIR(6));
            break;
            
        case BOX_PLAYER_SKILLS:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(detail.content_y, detail.content_x, "Player Skill Cards:");
            attroff(COLOR_PAIR(6));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Character-specific powerful cards");
            mvprintw(detail.content_y + 2, detail.content_x + 2, "These cards have unique abilities");
            break;
            
        case BOX_PLAYER_ATTACK_SKILLS:
        case BOX_PLAYER_DEFENSE_SKILLS:
        case BOX_PLAYER_MOVE_SKILLS:
            {
                // Determine which skill deck to display
                vector* skill_deck = NULL;
                const char* skill_type = "";
                int color_pair = 6;
                
                if (selection->selected_box == BOX_PLAYER_ATTACK_SKILLS) {
                    skill_deck = &current_game_state->players[0].attackSkill;
                    skill_type = "Attack Skill";
                    color_pair = 1; // Red
                } else if (selection->selected_box == BOX_PLAYER_DEFENSE_SKILLS) {
                    skill_deck = &current_game_state->players[0].defenseSkill;
                    skill_type = "Defense Skill";
                    color_pair = 4; // Blue
                } else if (selection->selected_box == BOX_PLAYER_MOVE_SKILLS) {
                    skill_deck = &current_game_state->players[0].moveSkill;
                    skill_type = "Move Skill";
                    color_pair = 2; // Green
                }
                
                // attron(COLOR_PAIR(color_pair));
                // mvprintw(detail.content_y, detail.content_x, "Player %s Cards (%d):", skill_type, skill_deck->SIZE);
                // attroff(COLOR_PAIR(color_pair));
                
                if (skill_deck->SIZE > 0) {
                    // Calculate pagination
                    int total_cards = skill_deck->SIZE;
                    int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
                    int start_index = selection->current_page * selection->cards_per_page;
                    int end_index = (start_index + selection->cards_per_page > total_cards) ? 
                                   total_cards : start_index + selection->cards_per_page;
                    
                    // Display page info at bottom right of detail area
                    if (total_pages > 1) {
                        attron(COLOR_PAIR(3)); // Yellow
                        mvprintw(detail.detail_start_y + detail.detail_height - 1, detail.detail_start_x + detail.detail_width / 2 - 20, 
                                "Page:%d/%d (J/K切換)", selection->current_page + 1, total_pages);
                        attroff(COLOR_PAIR(3));
                    }
                    
                    // Display cards with names and stats
                    int cards_per_row = 3;
                    int card_width = 25;
                    
                    for (int i = start_index; i < end_index; i++) {
                        int32_t card_id = skill_deck->array[i];
                        int display_index = i - start_index; // Index within current page
                        int row = (display_index / cards_per_row) * 2;
                        int col = display_index % cards_per_row;
                        
                        int display_x = detail.content_x + 2 + (col * card_width);
                        int display_y = detail.content_y + row;
                        
                        if (display_y + 1 < detail.detail_start_y + detail.detail_height - 1) {
                            // Check if this card is selected
                            bool is_selected = (i == start_index + selection->selected_card_index);
                            
                            // Record selected card ID for effect display
                            if (is_selected) {
                                selected_card_id = card_id;
                            }
                            
                            // Apply highlighting for selected card
                            if (is_selected) {
                                attron(COLOR_PAIR(color_pair));
                                attron(A_BOLD);
                            }
                            
                            // Show card name
                            const char* card_name = get_card_name(card_id);
                            int card_level = get_card_level(card_id);
                            
                            if (strlen(card_name) > 20) {
                                mvprintw(display_y, display_x, "%2d:%.17s...", i + 1, card_name);
                            } else {
                                mvprintw(display_y, display_x, "%2d:%s", i + 1, card_name);
                            }
                            
                            // Show level and values on next line
                            int atk = get_card_attack_value_real(card_id);
                            int def = get_card_defense_value_real(card_id);
                            int mov = get_card_move_value_real(card_id);
                            mvprintw(display_y + 1, display_x, "   LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                            
                            // Remove highlighting
                            if (is_selected) {
                                attroff(A_BOLD);
                                attroff(COLOR_PAIR(color_pair));
                            }
                        }
                    }
                } else {
                    mvprintw(detail.content_y + 1, detail.content_x + 2, "No %s cards available", skill_type);
                }
            }
            break;
            
        case BOX_OPPONENT_SKILLS:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(detail.content_y, detail.content_x, "Opponent Skill Cards:");
            attroff(COLOR_PAIR(1));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Opponent's character-specific cards");
            break;
            
        case BOX_PLAYER_PLAY_AREA:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(detail.content_y, detail.content_x, "Player Play Area:");
            attroff(COLOR_PAIR(6));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Cards currently in play");
            mvprintw(detail.content_y + 2, detail.content_x + 2, "Active effects and ongoing abilities");
            break;
            
        case BOX_OPPONENT_PLAY_AREA:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(detail.content_y, detail.content_x, "Opponent Status & Play Area:");
            attroff(COLOR_PAIR(1));
            
            player* opponent = &current_game_state->players[1];
            
            // Health status with color coding
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Health Status:");
            if (opponent->life <= opponent->maxlife / 4) {
                attron(COLOR_PAIR(1)); // Red for critical health
                mvprintw(detail.content_y + 2, detail.content_x + 4, "CRITICAL: %d/%d HP", opponent->life, opponent->maxlife);
                attroff(COLOR_PAIR(1));
            } else if (opponent->life <= opponent->maxlife / 2) {
                attron(COLOR_PAIR(3)); // Yellow for low health
                mvprintw(detail.content_y + 2, detail.content_x + 4, "LOW: %d/%d HP", opponent->life, opponent->maxlife);
                attroff(COLOR_PAIR(3));
            } else {
                attron(COLOR_PAIR(2)); // Green for good health
                mvprintw(detail.content_y + 2, detail.content_x + 4, "HEALTHY: %d/%d HP", opponent->life, opponent->maxlife);
                attroff(COLOR_PAIR(2));
            }
            
            // Defense and attack info
            mvprintw(detail.content_y + 3, detail.content_x + 2, "Current Defense: %d/%d", opponent->defense, opponent->maxdefense);
            mvprintw(detail.content_y + 4, detail.content_x + 2, "Current Attack Power: %d", 
                     current_game_state->now_turn_player_id == 1 ? current_game_state->nowATK : 0);
            
            // Cards in play
            if (opponent->usecards.SIZE > 0) {
                mvprintw(detail.content_y + 5, detail.content_x + 2, "Cards in play: %d", opponent->usecards.SIZE);
            } else {
                mvprintw(detail.content_y + 5, detail.content_x + 2, "No cards currently in play");
            }
            break;
            
        case BOX_PLAYER_METAMORPHOSIS:
            attron(COLOR_PAIR(6)); // Cyan text
            mvprintw(detail.content_y, detail.content_x, "Player Metamorphosis Cards:");
            attroff(COLOR_PAIR(6));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Unlocked transformation cards");
            mvprintw(detail.content_y + 2, detail.content_x + 2, "Powerful abilities gained through gameplay");
            break;
            
        case BOX_OPPONENT_METAMORPHOSIS:
            attron(COLOR_PAIR(1)); // Red text for opponent
            mvprintw(detail.content_y, detail.content_x, "Opponent Metamorphosis Cards:");
            attroff(COLOR_PAIR(1));
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Opponent's unlocked transformation cards");
            break;
            
        case BOX_POSITION_GRID:
            attron(COLOR_PAIR(2)); // Green text
            mvprintw(detail.content_y, detail.content_x, "Position Grid & Attack Range:");
            attroff(COLOR_PAIR(2));
            
            int p0_x = current_game_state->players[0].locate[0];
            int p1_x = current_game_state->players[1].locate[0];
            int distance = abs(p0_x - p1_x);
            bool in_range = distance <= 1;
            
            mvprintw(detail.content_y + 1, detail.content_x + 2, "Player 0 position: %d | Player 1 position: %d", p0_x + 1, p1_x + 1);
            mvprintw(detail.content_y + 2, detail.content_x + 2, "Distance between players: %d positions", distance);
            
            if (in_range) {
                attron(COLOR_PAIR(1)); // Red for in range
                mvprintw(detail.content_y + 3, detail.content_x + 2, "ATTACK STATUS: IN RANGE - Can attack!");
                attroff(COLOR_PAIR(1));
            } else {
                attron(COLOR_PAIR(4)); // Blue for out of range
                mvprintw(detail.content_y + 3, detail.content_x + 2, "ATTACK STATUS: OUT OF RANGE - Need distance ≤ 1");
                attroff(COLOR_PAIR(4));
            }
            
            mvprintw(detail.content_y + 4, detail.content_x + 2, "Attack range: Adjacent positions only (distance = 1)");
            mvprintw(detail.content_y + 5, detail.content_x + 2, "Use movement cards to get closer for attacks");
            break;
            
        default:
            mvprintw(detail.content_y, detail.content_x, "Select a box to view details");
            break;
    }
    
    // Display selected card effect description in the right area
    if (selected_card_id != -1 && right_area_width > 20) { // Only if we have space
        // Draw a border for the effect area
        int effect_area_height = 4; // Height for effect description area
        for (int i = 0; i < effect_area_height; i++) {
            mvprintw(detail.content_y + i, right_area_x - 1, "|");
        }
        
        // Display effect title
        attron(COLOR_PAIR(3)); // Yellow for title
        mvprintw(detail.content_y, right_area_x, "Card Effect:");
        attroff(COLOR_PAIR(3));
        
        // Get and display card name and effect
        const char* card_name = get_card_name(selected_card_id);
        const char* card_effect = get_card_effect(selected_card_id);
        
        // Display card name
        attron(COLOR_PAIR(2)); // Green for card name
        if (strlen(card_name) > right_area_width - 2) {
            mvprintw(detail.content_y + 1, right_area_x, "%.30s...", card_name);
        } else {
            mvprintw(detail.content_y + 1, right_area_x, "%s", card_name);
        }
        attroff(COLOR_PAIR(2));
        
        // Display effect description (word wrap if needed)
        int effect_y = detail.content_y + 2;
        int max_chars_per_line = right_area_width - 2; // Leave some margin
        int effect_len = strlen(card_effect);
        
        if (effect_len <= max_chars_per_line) {
            mvprintw(effect_y, right_area_x, "%s", card_effect);
        } else {
            // Simple word wrap - split at max_chars_per_line
            char line_buffer[256];
            int pos = 0;
            int line_count = 0;
            
            while (pos < effect_len && line_count < 2) { // Max 2 lines for effect
                int line_len = (effect_len - pos > max_chars_per_line) ? max_chars_per_line : (effect_len - pos);
                strncpy(line_buffer, card_effect + pos, line_len);
                line_buffer[line_len] = '\0';
                
                mvprintw(effect_y + line_count, right_area_x, "%s", line_buffer);
                pos += line_len;
                line_count++;
            }
            
            // If there's still more text, add "..."
            if (pos < effect_len) {
                mvprintw(effect_y + line_count - 1, right_area_x + max_chars_per_line - 3, "...");
            }
        }
    }
}

// Display state-specific prompts for user guidance
void display_state_prompts(game *current_game_state) {
    if (!current_game_state || current_game_state->now_turn_player_id != 0) {
        return; // Only show prompts during player's turn
    }
    
    int prompt_y = LINES - 3;
    attron(COLOR_PAIR(2)); // Green text for prompts
    
    switch (current_game_state->status) {
        case CHOOSE_MOVE:
            mvprintw(prompt_y, 0, "0:Focus 1:ATK 2:DEF 3:MOV 4:SKILL 5:SPECIAL 6:BUY 7:Metamorphosis 8:CharSpecial 9:DropPoison 10:End | ATK=%d DEF=%d MOV=%d", 
                    current_game_state->nowATK, current_game_state->nowDEF, current_game_state->nowMOV);
            break;
            
        case USE_ATK:
            {
                bool enemy_in_range = is_target_in_range(current_game_state, 1 - current_game_state->now_turn_player_id);
                if (enemy_in_range) {
                    attron(COLOR_PAIR(1)); // Red for in range
                    mvprintw(prompt_y, 0, "Select attack card (1-%d) or 0 to stop | ATK:%d | Enemy IN RANGE", 
                            current_game_state->players[0].hand.SIZE, current_game_state->nowATK);
                    attroff(COLOR_PAIR(1));
                } else {
                    attron(COLOR_PAIR(4)); // Blue for out of range
                    mvprintw(prompt_y, 0, "Select attack card (1-%d) or 0 to stop | ATK:%d | Enemy OUT OF RANGE", 
                            current_game_state->players[0].hand.SIZE, current_game_state->nowATK);
                    attroff(COLOR_PAIR(4));
                }
            }
            break;
            
        case USE_DEF:
            mvprintw(prompt_y, 0, "Select defense card (1-%d) or 0 to stop | Current DEF: %d", 
                    current_game_state->players[0].hand.SIZE, current_game_state->nowDEF);
            break;
            
        case USE_MOV:
            mvprintw(prompt_y, 0, "Select move card (1-%d) or 0 to stop | Current MOV: %d", 
                    current_game_state->players[0].hand.SIZE, current_game_state->nowMOV);
            break;
            
        case BUY_CARD_TYPE:
            mvprintw(prompt_y, 0, "Buy card: 1=ATK LV1(%d$) 2=ATK LV2(%d$) 3=ATK LV3(%d$) 4=DEF LV1(%d$) 5=DEF LV2(%d$) 6=DEF LV3(%d$)", 
                    get_card_buy_cost(1), get_card_buy_cost(2), get_card_buy_cost(3), 
                    get_card_buy_cost(4), get_card_buy_cost(5), get_card_buy_cost(6));
            mvprintw(prompt_y + 1, 0, "         7=MOV LV1(%d$) 8=MOV LV2(%d$) 9=MOV LV3(%d$) 10=General(%d$) 0=Cancel",
                    get_card_buy_cost(7), get_card_buy_cost(8), get_card_buy_cost(9), get_card_buy_cost(10));
            break;
            
        case USE_SKILL:
            {
                int total_skills = current_game_state->players[0].attackSkill.SIZE + 
                                 current_game_state->players[0].defenseSkill.SIZE + 
                                 current_game_state->players[0].moveSkill.SIZE;
                mvprintw(prompt_y, 0, "Select skill card (1-%d): ATK(1-%d) DEF(%d-%d) MOV(%d-%d) or 0 to stop", 
                        total_skills,
                        current_game_state->players[0].attackSkill.SIZE,
                        current_game_state->players[0].attackSkill.SIZE + 1,
                        current_game_state->players[0].attackSkill.SIZE + current_game_state->players[0].defenseSkill.SIZE,
                        current_game_state->players[0].attackSkill.SIZE + current_game_state->players[0].defenseSkill.SIZE + 1,
                        total_skills);
            }
            break;
            
        case CHOOSE_MOVING_DIR:
            mvprintw(prompt_y, 0, "Choose movement direction: 0=Left 1=Right | Movement points: %d", current_game_state->nowMOV);
            break;
            
        case REMOVE_HG:
            mvprintw(prompt_y, 0, "Focus: 1-%d=Hand -%d to -1=Graveyard 0=Cancel | Hand:%d Grave:%d", 
                    current_game_state->players[0].hand.SIZE,
                    current_game_state->players[0].graveyard.SIZE,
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

// Display game state with card selection highlighting
void display_game_state_with_card_selection(game *current_game_state, card_selection_state_t *card_selection) {
    // Use the regular display as the base
    display_game_state(current_game_state);
    
    // Add card selection overlay if in card selection mode
    if (card_selection && card_selection->card_selection_mode) {
        // Display attack range preview first if in attack mode
        if (card_selection->card_state == USE_ATK && card_selection->preview_mode) {
            display_attack_range_preview(current_game_state, card_selection);
        }
        
        // Show simplified card selection info in the bottom area
        display_simple_card_selection(current_game_state, card_selection);
        
        // Show card selection instructions (use bottom line to avoid overlap)
        attron(COLOR_PAIR(3)); // Yellow text
        mvprintw(LINES - 1, 0, "卡牌選擇: ←→ 瀏覽, Enter/Space 選擇, 0 停止, ESC 退出 | q=quit h=help");
        attroff(COLOR_PAIR(3));
    }
    
    refresh();
}

// Display card selection details in the bottom area
void display_card_selection_details(game *current_game_state, card_selection_state_t *card_selection) {
    if (!current_game_state || !card_selection || !card_selection->card_selection_mode) {
        return;
    }
    
    // Calculate and draw detail area
    detail_area_t detail;
    calculate_detail_area(&detail, 8); // Try to make detail area 8 lines high
    
    const char* mode_name = (card_selection->card_state == USE_ATK) ? "攻擊卡" :
                           (card_selection->card_state == USE_DEF) ? "防禦卡" : "移動卡";
    char title[50];
    snprintf(title, sizeof(title), "選擇%s", mode_name);
    draw_detail_area(&detail, title);
    
    // Display hand cards with highlighting
    player* current_player = &current_game_state->players[0];
    if (current_player->hand.SIZE > 0) {
        mvprintw(detail.content_y, detail.content_x, "手牌:");
        
        int cards_per_row = 4; // 4 cards per row for better visibility
        int card_width = (detail.detail_width - 4) / cards_per_row;
        
        for (uint32_t i = 0; i < current_player->hand.SIZE; i++) {
            int32_t card_id = current_player->hand.array[i];
            int row = (i / cards_per_row) * 2; // 2 lines per card
            int col = i % cards_per_row;
            
            int display_x = detail.content_x + (col * card_width);
            int display_y = detail.content_y + 1 + row;
            
            if (display_y + 1 < detail.detail_start_y + detail.detail_height - 1) {
                const char* card_name = get_card_name(card_id);
                int card_level = get_card_level(card_id);
                
                // Highlight selected card
                if (i == card_selection->selected_hand_index) {
                    attron(COLOR_PAIR(3)); // Yellow highlighting
                    attron(A_BOLD);
                    
                    // Check if this card is valid for the current action
                    bool is_valid = false;
                    card_type type = get_card_type(card_id);
                    switch (card_selection->card_state) {
                        case USE_ATK:
                            is_valid = (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL);
                            break;
                        case USE_DEF:
                            is_valid = (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL);
                            break;
                        case USE_MOV:
                            is_valid = (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL);
                            break;
                        default:
                            is_valid = false;
                    }
                    
                    if (!is_valid) {
                        attron(COLOR_PAIR(1)); // Red for invalid cards
                    }
                }
                
                // Show card name and basic info
                if (strlen(card_name) > 15) {
                    mvprintw(display_y, display_x, "%-2d:%.12s...", i + 1, card_name);
                } else {
                    mvprintw(display_y, display_x, "%-2d:%s", i + 1, card_name);
                }
                
                // Show level and values on next line
                int atk = get_card_attack_value_real(card_id);
                int def = get_card_defense_value_real(card_id);
                int mov = get_card_move_value_real(card_id);
                mvprintw(display_y + 1, display_x, "   LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                
                if (i == card_selection->selected_hand_index) {
                    attroff(A_BOLD);
                    attroff(COLOR_PAIR(3));
                    attroff(COLOR_PAIR(1));
                }
            }
        }
    } else {
        mvprintw(detail.content_y + 1, detail.content_x, "手牌為空");
    }
}

// Display attack range preview
// NOTE: Grid rendering is now handled in the main display function to avoid duplication
void display_attack_range_preview(game *current_game_state, card_selection_state_t *card_selection) {
    // This function is now a no-op since attack range highlighting is integrated
    // into the main grid rendering function to prevent duplicate rendering
    return;
}

// Display simplified card selection info that doesn't interfere with layout
void display_simple_card_selection(game *current_game_state, card_selection_state_t *card_selection) {
    if (!current_game_state || !card_selection || !card_selection->card_selection_mode) {
        return;
    }
    
    player* current_player = &current_game_state->players[0];
    if (current_player->hand.SIZE == 0) {
        mvprintw(LINES - 2, 0, "手牌為空");
        return;
    }
    
    // Display selected card info in a single line at the bottom
    int selected_idx = card_selection->selected_hand_index;
    if (selected_idx < current_player->hand.SIZE) {
        int32_t card_id = current_player->hand.array[selected_idx];
        const char* card_name = get_card_name(card_id);
        int card_level = get_card_level(card_id);
        int atk = get_card_attack_value_real(card_id);
        int def = get_card_defense_value_real(card_id);
        int mov = get_card_move_value_real(card_id);
        
        // Check if this card is valid for the current action
        bool is_valid = false;
        card_type type = get_card_type(card_id);
        switch (card_selection->card_state) {
            case USE_ATK:
                is_valid = (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL);
                break;
            case USE_DEF:
                is_valid = (type == CARD_TYPE_DEFENSE || type == CARD_TYPE_GENERAL);
                break;
            case USE_MOV:
                is_valid = (type == CARD_TYPE_MOVE || type == CARD_TYPE_GENERAL);
                break;
            default:
                is_valid = false;
        }
        
        // Show card info with color coding
        if (is_valid) {
            attron(COLOR_PAIR(2)); // Green for valid cards
        } else {
            attron(COLOR_PAIR(1)); // Red for invalid cards
        }
        
        const char* mode_name = (card_selection->card_state == USE_ATK) ? "攻擊" :
                               (card_selection->card_state == USE_DEF) ? "防禦" : "移動";
        
        mvprintw(LINES - 2, 0, "選擇%s卡 [%d/%d]: %s LV%d (A%d/D%d/M%d) %s", 
                mode_name, selected_idx + 1, current_player->hand.SIZE, 
                card_name, card_level, atk, def, mov,
                is_valid ? "✓" : "✗");
        
        if (is_valid) {
            attroff(COLOR_PAIR(2));
        } else {
            attroff(COLOR_PAIR(1));
        }
    }
}

// Display attack range for a specific selected card
// NOTE: Grid rendering is now handled in the main display function to avoid duplication
void display_attack_range_for_selected_card(game *current_game_state, int32_t card_id) {
    // This function is now a no-op since attack range highlighting is integrated
    // into the main grid rendering function to prevent duplicate rendering
    return;
}
