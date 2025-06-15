#include "tui.h"
#include "tui_validation.h"
#include "../util/card_data.h"
#include "../core/common.h"
#include <ncurses.h>
#include <string.h>
#include <stdio.h>
#include "../core/attributes.h"


// Forward declaration for combat range checking
bool is_target_in_range(game* g, int target_player_id);

// ==================== CONSTANTS AND SHARED DATA ====================

// Shared character names array
static const char *CHARACTER_NAMES[] = {
    "Little Red Riding Hood", "Snow White", "Sleeping Beauty", "Alice",
    "Mulan", "Kaguya", "Mermaid", "Match Girl", "Dorothy", "Scheherazade"
};

// Box navigation mapping for horizontal movement
// 方向鍵右: 玩家出牌區域->玩家已解鎖蛻變牌->基礎牌庫
//          對手出牌區域->對手已解鎖蛻變牌->基礎牌庫
//          玩家技能牌庫->玩家手牌->玩家deck->玩家墓地
//          對手技能牌庫->對手手牌->對手deck->對手墓地
static const struct {
    selected_box_t from;
    selected_box_t to_right;
    selected_box_t to_left;
} HORIZONTAL_NAV[] = {
    // Player area navigation - 玩家出牌區域->玩家已解鎖蛻變牌->基礎牌庫
    {BOX_PLAYER_PLAY_AREA, BOX_PLAYER_METAMORPHOSIS, BOX_PLAYER_PLAY_AREA},
    {BOX_PLAYER_METAMORPHOSIS, BOX_BASIC_DECK, BOX_PLAYER_PLAY_AREA},
    {BOX_BASIC_DECK, BOX_BASIC_DECK, BOX_PLAYER_METAMORPHOSIS}, // Basic deck has no right movement from player side
    // Player cards navigation - 玩家技能牌庫->玩家手牌->玩家deck->玩家墓地
    {BOX_PLAYER_SKILLS, BOX_PLAYER_HAND, BOX_PLAYER_SKILLS},
    {BOX_PLAYER_HAND, BOX_PLAYER_DECK, BOX_PLAYER_SKILLS},
    {BOX_PLAYER_DECK, BOX_PLAYER_GRAVEYARD, BOX_PLAYER_HAND},
    {BOX_PLAYER_GRAVEYARD, BOX_PLAYER_GRAVEYARD, BOX_PLAYER_DECK},
    // Opponent area navigation - 對手出牌區域->對手已解鎖蛻變牌->基礎牌庫
    {BOX_OPPONENT_PLAY_AREA, BOX_OPPONENT_METAMORPHOSIS, BOX_OPPONENT_PLAY_AREA},
    {BOX_OPPONENT_METAMORPHOSIS, BOX_BASIC_DECK, BOX_OPPONENT_PLAY_AREA},
    // Opponent cards navigation - 對手技能牌庫->對手手牌->對手deck->對手墓地
    {BOX_OPPONENT_SKILLS, BOX_OPPONENT_HAND, BOX_OPPONENT_SKILLS},
    {BOX_OPPONENT_HAND, BOX_OPPONENT_DECK, BOX_OPPONENT_SKILLS},
    {BOX_OPPONENT_DECK, BOX_OPPONENT_GRAVEYARD, BOX_OPPONENT_HAND},
    {BOX_OPPONENT_GRAVEYARD, BOX_OPPONENT_GRAVEYARD, BOX_OPPONENT_DECK}
};

// ==================== UTILITY FUNCTIONS ====================

// Get character names array (shared function)
const char** get_character_names() {
    return CHARACTER_NAMES;
}

// Get box name for debugging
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

// ==================== DRAWING FUNCTIONS ====================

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
    
    draw_box(x, y, width, height);
    
    if (is_selected) {
        attroff(A_BOLD);
        attroff(COLOR_PAIR(3));
    }
}

// ==================== LAYOUT FUNCTIONS ====================

// Common display initialization - returns false if should exit early
bool init_display_common(game *current_game_state) {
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
    int prompt_area_height = 5;  // One prompt line + status line + padding
    int detail_end_y = LINES - prompt_area_height;
    int detail_start_y = detail_end_y - desired_height;
    int min_detail_start = 19;
    
    if (detail_start_y < min_detail_start) {
        detail_start_y = min_detail_start;
    }
    
    int detail_height = detail_end_y - detail_start_y;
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

// ==================== COMPONENT DISPLAY FUNCTIONS ====================

// Display player stats in a consistent format
void display_player_stats(player *p, int x, int y, bool is_opponent, int current_turn_player, int nowATK) {
    int color = is_opponent ? 1 : 6; // Red for opponent, Cyan for player
    attron(COLOR_PAIR(color));
    
    mvprintw(y, x, "HP:%d/%d DEF:%d ATK:%d", 
             p->life, p->maxlife, p->defense, 
             (current_turn_player == (is_opponent ? 1 : 0)) ? nowATK : 0);
    
    attroff(COLOR_PAIR(color));
}

// Display card collection info (hand, deck, graveyard)
void display_card_collection(int x, int y, const char *label, int card_count, bool is_highlighted) {
    draw_highlighted_box(x, y, 20, 3, is_highlighted); // Standardized width
    mvprintw(y, x + 2, "%s", label);
    mvprintw(y+1, x + 2, "%d cards", card_count);
}

// Display skill type with highlighting
void display_skill_type_highlight(int x, int y, const char *label, int count, bool is_selected, 
                                int color_pair, selection_state_t *selection) {
    if (is_selected) {
        attron(COLOR_PAIR(color_pair));
        if (selection->current_mode == SELECT_KIND_SKILL_MODE) {
            attron(A_BOLD | A_BLINK);
        }
    }
    
    mvprintw(y, x, "%s:%d", label, count);
    
    if (is_selected) {
        if (selection->current_mode == SELECT_KIND_SKILL_MODE) {
            attroff(A_BOLD | A_BLINK);
        }
        attroff(COLOR_PAIR(color_pair));
    }
}

// Display character special abilities
void display_character_abilities(game *current_game_state, int x, int y) {
    mvprintw(y, x, "Character Special Abilities:");
    
    if (current_game_state->players[0].character < 0) {
        mvprintw(y+1, x, "Invalid character selected.");
        return;
    }
    
    switch(current_game_state->players[0].character) {
        case 0: // Little Red Riding Hood
            mvprintw(y+1, x, "Saved Cards: %d, %d, %d", 
                    current_game_state->players[0].redHood.saveCard[0],
                    current_game_state->players[0].redHood.saveCard[1],
                    current_game_state->players[0].redHood.saveCard[2]);
            break;
        case 1: // Snow White
            mvprintw(y+1, x, "Poison Cards: %d", 
                    current_game_state->players[0].snowWhite.remindPosion.SIZE);
            break;
        case 2: // Sleeping Beauty
            mvprintw(y+1, x, "Awaken Tokens: %d | Status: %s", 
                    current_game_state->players[0].sleepingBeauty.AWAKEN_TOKEN,
                    current_game_state->players[0].sleepingBeauty.AWAKEN ? "Awake" : "Asleep");
            break;
        case 3: // Alice
            mvprintw(y+1, x, "Identity: %s", 
                    current_game_state->players[0].alice.identity == 0 ? "Red Queen" :
                    current_game_state->players[0].alice.identity == 1 ? "Mad Hatter" :
                    current_game_state->players[0].alice.identity == 2 ? "Cheshire Cat" : "None");
            break;
        case 4: // Mulan
            mvprintw(y+1, x, "Ki Tokens: %d", 
                    current_game_state->players[0].mulan.KI_TOKEN);
            break;
        case 5: // Kaguya
            break;
        case 6: // Mermaid
            mvprintw(y+1, x, "Tentacles: %d", 
                    current_game_state->tentacle_TOKEN_locate.SIZE);
            break;
        case 7: // Match Girl
            mvprintw(y+1, x, "remindMatch: %d",
                    current_game_state->players[0].matchGirl.remindMatch);
            break;
        case 8: // Dorothy
            mvprintw(y+1, x, "COMBO_TOKEN: %d", 
                    current_game_state->players[0].dorothy.COMBO_TOKEN);
            break;
        case 9: // Scheherazade
            break;
    }
}

// Display game status string
void display_game_status(game *current_game_state, int x, int y) {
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
    mvprintw(y, x, "Game Status: %s", status_str);
}

// ==================== NAVIGATION HELPER FUNCTIONS ====================

// Get next box for horizontal navigation
selected_box_t get_next_box_horizontal(selected_box_t current_box, bool go_right) {
    for (int i = 0; i < sizeof(HORIZONTAL_NAV) / sizeof(HORIZONTAL_NAV[0]); i++) {
        if (HORIZONTAL_NAV[i].from == current_box) {
            return go_right ? HORIZONTAL_NAV[i].to_right : HORIZONTAL_NAV[i].to_left;
        }
    }
    return current_box; // No mapping found, stay in current box
}

// Get next box for vertical navigation
// 方向鍵上: 玩家技能牌庫->玩家出牌區域->對手出牌區域->玩家技能牌庫
//          玩家手牌->玩家已解鎖蛻變牌->對手已解鎖蛻變牌->對手手牌
//          玩家deck->對手deck
//          玩家墓地->基礎牌庫->對手墓地
selected_box_t get_next_box_vertical(selected_box_t current_box, bool go_down) {
    if (go_down) {
        // 方向鍵下 (相反路徑)
        switch (current_box) {
            // 循環: 玩家技能牌庫<-玩家出牌區域<-對手出牌區域<-玩家技能牌庫
            case BOX_PLAYER_SKILLS: return BOX_OPPONENT_PLAY_AREA;
            case BOX_PLAYER_PLAY_AREA: return BOX_PLAYER_SKILLS;
            case BOX_OPPONENT_PLAY_AREA: return BOX_PLAYER_PLAY_AREA;
            // 循環: 玩家手牌<-玩家已解鎖蛻變牌<-對手已解鎖蛻變牌<-對手手牌
            case BOX_PLAYER_HAND: return BOX_OPPONENT_HAND;
            case BOX_PLAYER_METAMORPHOSIS: return BOX_PLAYER_HAND;
            case BOX_OPPONENT_METAMORPHOSIS: return BOX_PLAYER_METAMORPHOSIS;
            case BOX_OPPONENT_HAND: return BOX_OPPONENT_METAMORPHOSIS;
            // 雙向: 玩家deck<-對手deck
            case BOX_PLAYER_DECK: return BOX_OPPONENT_DECK;
            case BOX_OPPONENT_DECK: return BOX_PLAYER_DECK;
            // 循環: 玩家墓地<-基礎牌庫<-對手墓地
            case BOX_PLAYER_GRAVEYARD: return BOX_OPPONENT_GRAVEYARD;
            case BOX_BASIC_DECK: return BOX_PLAYER_GRAVEYARD;
            case BOX_OPPONENT_GRAVEYARD: return BOX_BASIC_DECK;
            default: return current_box;
        }
    } else { // go_up
        // 方向鍵上
        switch (current_box) {
            // 循環: 玩家技能牌庫->玩家出牌區域->對手出牌區域->玩家技能牌庫
            case BOX_PLAYER_SKILLS: return BOX_PLAYER_PLAY_AREA;
            case BOX_PLAYER_PLAY_AREA: return BOX_OPPONENT_PLAY_AREA;
            case BOX_OPPONENT_PLAY_AREA: return BOX_PLAYER_SKILLS;
            // 循環: 玩家手牌->玩家已解鎖蛻變牌->對手已解鎖蛻變牌->對手手牌
            case BOX_PLAYER_HAND: return BOX_PLAYER_METAMORPHOSIS;
            case BOX_PLAYER_METAMORPHOSIS: return BOX_OPPONENT_METAMORPHOSIS;
            case BOX_OPPONENT_METAMORPHOSIS: return BOX_OPPONENT_HAND;
            case BOX_OPPONENT_HAND: return BOX_PLAYER_HAND;
            // 雙向: 玩家deck->對手deck
            case BOX_PLAYER_DECK: return BOX_OPPONENT_DECK;
            case BOX_OPPONENT_DECK: return BOX_PLAYER_DECK;
            // 循環: 玩家墓地->基礎牌庫->對手墓地
            case BOX_PLAYER_GRAVEYARD: return BOX_BASIC_DECK;
            case BOX_BASIC_DECK: return BOX_OPPONENT_GRAVEYARD;
            case BOX_OPPONENT_GRAVEYARD: return BOX_PLAYER_GRAVEYARD;
            default: return current_box;
        }
    }
}

// Reset card selection state when changing boxes
void reset_card_selection_state(selection_state_t *selection, selected_box_t old_box) {
    if (old_box != selection->highlighted_box) {
        selection->highlighted_card_index = 1;  // 1-based
        selection->current_page = 0;
    }
}

// ==================== MODE PROCESSING FUNCTIONS ====================

// Process navigation mode input
void process_navigation_mode_input(int key, selection_state_t *selection, game *current_game_state) {
    selected_box_t old_box = selection->highlighted_box;
    
    switch (key) {
        case KEY_RIGHT:
            // 方向鍵只移動高亮，不確認選擇
            selection->highlighted_box = get_next_box_horizontal(selection->highlighted_box, true);
            // 重置 details_confirmed 狀態，因為只是導航
            selection->details_confirmed = false;
            break;
        case KEY_LEFT:
            selection->highlighted_box = get_next_box_horizontal(selection->highlighted_box, false);
            selection->details_confirmed = false;
            break;
        case KEY_UP:
            selection->highlighted_box = get_next_box_vertical(selection->highlighted_box, false);
            selection->details_confirmed = false;
            break;
        case KEY_DOWN:
            selection->highlighted_box = get_next_box_vertical(selection->highlighted_box, true);
            selection->details_confirmed = false;
            break;
        case '\n':
        case '\r':
            // Enter key - 根據區域決定行為
            selection->selected_box = selection->highlighted_box;
            
            if (selection->highlighted_box == BOX_PLAYER_HAND ||
                selection->highlighted_box == BOX_PLAYER_GRAVEYARD ||
                selection->highlighted_box == BOX_OPPONENT_HAND ||
                selection->highlighted_box == BOX_OPPONENT_GRAVEYARD)  {
                // 手牌區域 -> 進入 SELECT_CARD_MODE
                selection->current_mode = SELECT_CARD_MODE;
                selection->details_confirmed = false;
            } else if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
                       selection->highlighted_box == BOX_OPPONENT_SKILLS) {
                // 技能牌庫 -> SELECT_KIND_SKILL_MODE (保持不變)
                selection->current_mode = SELECT_KIND_SKILL_MODE;
                selection->selected_skill_type = SKILL_ATK; // 預設為 ATK
                selection->details_confirmed = false;
            } else {
                // 其他所有區域 -> 只顯示詳細資訊
                selection->details_confirmed = true;
            }
            break;
    }
    
    reset_card_selection_state(selection, old_box);
}

// Process select kind skill mode input
void process_select_kind_skill_mode_input(int key, selection_state_t *selection, game *current_game_state) {
    switch (key) {
        case KEY_RIGHT:
            // ATK -> DEF -> MOV
            switch (selection->selected_skill_type) {
                case SKILL_ATK: selection->selected_skill_type = SKILL_DEF; break;
                case SKILL_DEF: selection->selected_skill_type = SKILL_MOV; break;
                case SKILL_MOV: break; // Stay at MOV
            }
            break;
        case KEY_LEFT:
            // ATK <- DEF <- MOV
            switch (selection->selected_skill_type) {
                case SKILL_ATK: break; // Stay at ATK
                case SKILL_DEF: selection->selected_skill_type = SKILL_ATK; break;
                case SKILL_MOV: selection->selected_skill_type = SKILL_DEF; break;
            }
            break;
        case '\n':
        case '\r':
            // Enter key - switch to SELECT_CARD_MODE and update highlighted box
            selection->current_mode = SELECT_CARD_MODE;
            selection->details_confirmed = false;
            // Update highlighted box based on selected skill type
            if (selection->highlighted_box == BOX_PLAYER_SKILLS ||
                selection->highlighted_box == BOX_OPPONENT_SKILLS) {
                switch (selection->selected_skill_type) {
                    case SKILL_ATK: 
                        selection->selected_box= BOX_PLAYER_ATTACK_SKILLS;
                        selection->highlighted_box = BOX_PLAYER_ATTACK_SKILLS;
                        selection->highlighted_card_index = 1; // Reset card index (1-based)
                        break;
                    case SKILL_DEF:
                        selection->selected_box = BOX_PLAYER_DEFENSE_SKILLS;
                        selection->highlighted_box = BOX_PLAYER_DEFENSE_SKILLS;
                        selection->highlighted_card_index = 1; // Reset card index (1-based)
                        break;
                    case SKILL_MOV:
                        selection->selected_box = BOX_PLAYER_MOVE_SKILLS;
                        selection->highlighted_box = BOX_PLAYER_MOVE_SKILLS;
                        selection->highlighted_card_index = 1; // Reset card index (1-based)
                        break;
                }
            }
            break;
        case 27: // ESC key
            selection->current_mode = NAVIGATION_MODE;
            break;
    }
}

// Process select card mode input
void process_select_card_mode_input(int key, selection_state_t *selection, game *current_game_state) {
    // Handle pagination first (J/K keys)
    // J: 前一頁, K: 下一頁
    if (key == 'j' || key == 'J') {
        // J: 前一頁
        if (selection->current_page > 0) {
            selection->current_page--;
            selection->highlighted_card_index = 1;  // 1-based
        }
        return;
    } else if (key == 'k' || key == 'K') {
        // K: 下一頁
        int total_cards = get_total_cards_for_selection(selection, current_game_state);
        int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
        if (selection->current_page < total_pages - 1) {
            selection->current_page++;
            selection->highlighted_card_index = 1;  // 1-based
        }
        return;
    }
    
    int total_cards = get_total_cards_for_selection(selection, current_game_state);
    
    int total_pages = (total_cards + selection->cards_per_page - 1) / selection->cards_per_page;
    int cards_on_current_page = (selection->current_page == total_pages - 1) ?
                               (total_cards - selection->current_page * selection->cards_per_page) :
                               selection->cards_per_page;
    
    switch (key) {
        case KEY_RIGHT:
            if (selection->highlighted_card_index < cards_on_current_page) {
                selection->highlighted_card_index++;
            } else if (total_pages > 1 && selection->current_page < total_pages - 1) {
                selection->current_page++;
                selection->highlighted_card_index = 1;  // 1-based
            }
            break;
        case KEY_LEFT:
            if (selection->highlighted_card_index > 1) {  // 1-based minimum
                selection->highlighted_card_index--;
            } else if (total_pages > 1 && selection->current_page > 0) {
                selection->current_page--;
                int prev_page_cards = (selection->current_page == total_pages - 2) ?
                                     (total_cards - selection->current_page * selection->cards_per_page) :
                                     selection->cards_per_page;
                selection->highlighted_card_index = prev_page_cards;  // 1-based
            }
            break;
        case '\n':
        case '\r':
            // Enter key in SELECT_CARD_MODE - 顯示詳細資訊
            selection->selected_card_index = selection->highlighted_card_index;
            if(current_game_state->status == USE_ATK || current_game_state->status == USE_DEF || current_game_state->status == USE_MOV ||
                current_game_state->status == USE_SKILL || current_game_state->status == USEBASIC) {
                log_tui("Selected card index: %d", selection->selected_card_index);
                validation_result result = validate_card_index_input(selection->selected_card_index, current_game_state);
                if (result.is_valid) {
                    send_data(&selection->selected_card_index, sizeof(selection->selected_card_index));
                    // Clear any previous error messages
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    // Show error message and don't send invalid input
                    mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                    refresh();
                }
            }else {
                selection->details_confirmed = true;
            }
            break;
        case 27: // ESC key
            if( selection->details_confirmed) {
                // If details were confirmed, go back to navigation mode
                selection->current_mode = NAVIGATION_MODE;
                log_tui("ESC: details_confirmed, returned to NAVIGATION_MODE");
            } else {
                // Check if we're in card selection states (USE_ATK/USE_DEF/USE_MOV)
                if(current_game_state->status == USE_ATK || 
                    current_game_state->status == USE_DEF || 
                    current_game_state->status == USE_MOV) {
                    // Send 0 to engine to stop using cards
                    int stop_action = 0;
                    log_tui("ESC: Sending stop action (0) to engine for %s", 
                           current_game_state->status == USE_ATK ? "USE_ATK" :
                           current_game_state->status == USE_DEF ? "USE_DEF" : "USE_MOV");
                    send_data(&stop_action, sizeof(stop_action));
                    // Always return to NAVIGATION_MODE after stopping card usage
                    selection->current_mode = NAVIGATION_MODE;
                    selection->just_sent_stop_action = true;  // Prevent immediate re-entry
                    log_tui("ESC: Returned to NAVIGATION_MODE after stopping card usage");
                } else if(current_game_state->status == USE_SKILL || 
                          current_game_state->status == USEBASIC) {
                            int stop_action = 0;
                            log_tui("ESC: Sending stop action (0) to engine for %s", 
                                   current_game_state->status == USE_SKILL ? "USE_SKILL" : "USEBASIC");
                            send_data(&stop_action, sizeof(stop_action));
                            current_game_state->status = CHOOSE_MOVE;
                            selection->current_mode = NAVIGATION_MODE;

                    log_tui("ESC: Returned to NAVIGATION_MODE from USE_SKILL/USEBASIC");
                }else {
                    // In other modes, use original logic
                    if( (selection->highlighted_box == BOX_PLAYER_HAND ||
                        selection->highlighted_box == BOX_PLAYER_GRAVEYARD ||
                        selection->highlighted_box == BOX_OPPONENT_HAND ||
                        selection->highlighted_box == BOX_OPPONENT_GRAVEYARD) 
                    && selection->current_mode == SELECT_CARD_MODE) {
                        selection->current_mode = NAVIGATION_MODE;
                        log_tui("ESC: From player hand SELECT_CARD_MODE to NAVIGATION_MODE");
                    } else {
                        selection->current_mode = SELECT_KIND_SKILL_MODE;
                        selection->selected_box = BOX_PLAYER_SKILLS;
                        log_tui("ESC: Reset to SELECT_KIND_SKILL_MODE");
                    }
                }
            }
            selection->details_confirmed = false;
            selection->highlighted_box = selection->selected_box; // Reset highlighted box
            selection->selected_card_index = 1; // Reset selected card index (1-based)
            selection->current_page = 0; // Reset to first page
            refresh();
            break;
    }
}

// Process navigation input (arrow keys) - main dispatcher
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

// ==================== STATUS BAR DISPLAY FUNCTIONS ====================

// Display status bar for navigation mode
void display_status_bar_navigation() {
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(LINES - 1, 4, "Navigation Mode: ↑↓←→ navigate, Enter select | q=quit h=help n=toggle");
    attroff(COLOR_PAIR(3));
}

// Display status bar for skill type selection mode
void display_status_bar_skill_type(selection_state_t *selection) {
    const char* skill_names[] = {"ATK", "DEF", "MOV"};
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(LINES - 1, 4, "Skill Type Mode: ←→ select type, Enter confirm, ESC back | Current: ");
    
    // Display skill types with color coding
    int current_x = 74;
    for (int i = 0; i < 3; i++) {
        if (i == selection->selected_skill_type) {
            // Highlight current selection
            if (i == SKILL_ATK) attron(COLOR_PAIR(1) | A_BOLD); // Red for ATK
            else if (i == SKILL_DEF) attron(COLOR_PAIR(4) | A_BOLD); // Blue for DEF
            else if (i == SKILL_MOV) attron(COLOR_PAIR(2) | A_BOLD); // Green for MOV
            
            mvprintw(LINES - 1, current_x, "[%s]", skill_names[i]);
            current_x += strlen(skill_names[i]) + 3;
            
            attroff(COLOR_PAIR(1) | COLOR_PAIR(2) | COLOR_PAIR(4) | A_BOLD);
        } else {
            mvprintw(LINES - 1, current_x, " %s ", skill_names[i]);
            current_x += strlen(skill_names[i]) + 2;
        }
    }
    attroff(COLOR_PAIR(3));
}

// Display status bar for card selection mode
void display_status_bar_card_select(selection_state_t *selection, game *current_game_state) {
    attron(COLOR_PAIR(3)); // Yellow text
    mvprintw(LINES - 1, 4, "Card Selection Mode: ←→ select card, J/K page, ESC back | Page %d/%d Card %d",
            selection->current_page + 1,
            (get_total_cards_for_selection(selection, current_game_state) + selection->cards_per_page - 1) / selection->cards_per_page,
            selection->highlighted_card_index);
    attroff(COLOR_PAIR(3));
}

// ==================== INITIALIZATION FUNCTIONS ====================

// Initialize selection state
void init_selection_state(selection_state_t *selection) {
    selection->selected_box = BOX_PLAYER_HAND;
    selection->selected_card_index = 1;  // 1-based
    selection->current_mode = NAVIGATION_MODE;
    selection->highlighted_box = BOX_PLAYER_HAND;
    selection->highlighted_card_index = 1;  // 1-based
    selection->details_confirmed = false;
    selection->current_page = 0;
    selection->cards_per_page = 6;
    selection->selected_skill_type = SKILL_ATK;
    selection->just_sent_stop_action = false;
}

// Display game state with selection highlighting (main function)
void display_game_state_with_selection(game *current_game_state, selection_state_t *selection) {
    if (!init_display_common(current_game_state)) {
        return;
    }

    layout_info_t layout;
    calculate_main_layout(&layout, true); // Selection mode
    
    int metadata_row = layout.start_y + layout.main_height;
    
    // Draw the main outer box
    attron(COLOR_PAIR(7));
    draw_box(layout.start_x, layout.start_y, layout.main_width, layout.main_height);
    mvprintw(layout.start_y, layout.start_x + (layout.main_width - 3) / 2, "TUI");
    
    int box_width = (layout.main_width - 10) / 4;
    int spacing = 2;
    int row = layout.inner_y;
    
    // Top row - opponent with highlighting
    draw_highlighted_box(layout.inner_x, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_SKILLS);
    mvprintw(row, layout.inner_x + 2, "對手技能牌");
    
    draw_highlighted_box(layout.inner_x + box_width + spacing, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_HAND);
    mvprintw(row, layout.inner_x + box_width + spacing + 2, "對手手牌");
    mvprintw(row+1, layout.inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[1].hand.SIZE);
    
    draw_highlighted_box(layout.inner_x + (box_width + spacing) * 2, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_DECK);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 2 + 2, "對手Deck");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[1].deck.SIZE);
    
    draw_highlighted_box(layout.inner_x + (box_width + spacing) * 3, row, box_width, 3, selection->highlighted_box == BOX_OPPONENT_GRAVEYARD);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 3 + 2, "對手墓地");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[1].graveyard.SIZE);
    
    // Second row
    row = layout.inner_y + 4;
    int play_area_width = (layout.main_width - 30) / 2;
    
    draw_highlighted_box(layout.inner_x, row, play_area_width, 3, selection->highlighted_box == BOX_OPPONENT_PLAY_AREA);
    mvprintw(row, layout.inner_x + 2, "對手狀態 & 出牌區域");
    display_player_stats(&current_game_state->players[1], layout.inner_x + 2, row + 1, true, 
                        current_game_state->now_turn_player_id, current_game_state->nowATK);
    mvprintw(row + 1, layout.inner_x + 2 +play_area_width / 2, "%d cards", current_game_state->players[1].usecards.SIZE);
    
    draw_highlighted_box(layout.inner_x + play_area_width + spacing, row, play_area_width, 5, selection->highlighted_box == BOX_OPPONENT_METAMORPHOSIS);
    mvprintw(row, layout.inner_x + play_area_width + spacing + 2, "對手已解鎖蛻變牌");
    // Display each name of metamorphosis cards the player has(最多3張)
    for (int i = 1; i <= current_game_state->players[1].metamorphosis.SIZE && i < 3; i++) {
        int card_id = current_game_state->players[1].metamorphosis.array[i];
        const char *card_name = get_card_name(card_id);
        mvprintw(row + i, layout.inner_x + play_area_width + spacing + 2, "%s", card_name);
    }
    if (current_game_state->players[1].metamorphosis.SIZE == 0) {
        mvprintw(row + 1, layout.inner_x + play_area_width + spacing + 2, "無已解鎖蛻變牌");
    }
    
    // Basic deck
    int basic_deck_x = layout.inner_x + (play_area_width + spacing) * 2;
    draw_highlighted_box(basic_deck_x, row, 18, 7, selection->highlighted_box == BOX_BASIC_DECK);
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
    
    // Position grid
    row = layout.inner_y + 8;
    draw_highlighted_box(layout.inner_x, row, 50, 3, selection->highlighted_box == BOX_POSITION_GRID);
    mvprintw(row, layout.inner_x + 2, "角色位置 (1-9橫排格子)");
    
    // Display position grid
    // Display horizontal grid with player positions
    int p0_pos = current_game_state->players[0].locate[0] + 1; // Linear position
    int p1_pos = current_game_state->players[1].locate[0] + 1; // Linear position
    
    // Grid display without distance calculation (handled by card selection mode)
    
    // Draw the grid: [1][2][3][4][5][6][7][8][9]
    // Check if we should show attack range highlighting
    bool show_attack_range = false;
    int32_t selected_card_id = 0;
    int attack_range = 1; // Default attack range
    
    // Check if in navigation mode, selecting hand, and in attack state
    if (selection->current_mode == SELECT_CARD_MODE && selection->selected_box == BOX_PLAYER_HAND && 
        current_game_state->players[0].hand.SIZE > 0) {
        
        // Get the selected card from hand
        if (selection->highlighted_card_index - 1 < current_game_state->players[0].hand.SIZE) {
            selected_card_id = current_game_state->players[0].hand.array[selection->highlighted_card_index - 1];
            card_type type = get_card_type(selected_card_id);
            
            // Only show range for attack cards
            if (type == CARD_TYPE_ATTACK || type == CARD_TYPE_GENERAL) {
                show_attack_range = true;
                int card_level = get_card_level(selected_card_id);
                attack_range = card_level; // Range based on card level
            }
        }
    }
    
    int range_x = layout.inner_x + 2; // Starting position for grid cells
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
        mvprintw(row + 1, range_x, "%s", cell);
        range_x += strlen(cell);
        
        // Turn off color highlighting
        if (in_range) {
            attroff(COLOR_PAIR(1));
        }
    }

    // Player area
    row = layout.inner_y + 11;
    draw_highlighted_box(layout.inner_x, row, play_area_width, 3, selection->highlighted_box == BOX_PLAYER_PLAY_AREA);
    mvprintw(row, layout.inner_x + 2, "玩家狀態 & 出牌區域");
    display_player_stats(&current_game_state->players[0], layout.inner_x + 2, row + 1, true, 
                        current_game_state->now_turn_player_id, current_game_state->nowATK);
    mvprintw(row + 1, layout.inner_x + 2 +play_area_width / 2, "%d cards", current_game_state->players[0].usecards.SIZE);
    
    draw_highlighted_box(layout.inner_x + play_area_width + spacing, row, play_area_width, 5, selection->highlighted_box == BOX_PLAYER_METAMORPHOSIS);
    mvprintw(row, layout.inner_x + play_area_width + spacing + 2, "玩家已解鎖蛻變牌");
    // Display each name of metamorphosis cards the player has(最多3張)
    for (int i = 1; i <= current_game_state->players[0].metamorphosis.SIZE && i < 3; i++) {
        mvprintw(row + i, layout.inner_x + play_area_width + spacing + 2, "%s", 
                 get_card_name(current_game_state->players[0].metamorphosis.array[i]));
    }
    if (current_game_state->players[0].metamorphosis.SIZE == 0) {
        mvprintw(row + 1, layout.inner_x + play_area_width + spacing + 2, "無已解鎖蛻變牌");
    }
    
    // Bottom row - player with skill type highlighting
    row = layout.inner_y + 16;
    
    bool any_skill_selected = (selection->highlighted_box == BOX_PLAYER_SKILLS ||
                              selection->highlighted_box == BOX_PLAYER_ATTACK_SKILLS ||
                              selection->highlighted_box == BOX_PLAYER_DEFENSE_SKILLS ||
                              selection->highlighted_box == BOX_PLAYER_MOVE_SKILLS);
    draw_highlighted_box(layout.inner_x, row, box_width, 3, any_skill_selected);
    mvprintw(row, layout.inner_x + 2, "玩家技能牌");
    
    // Skill type highlighting
    int skill_area_width = (box_width - 4) / 3;
    
    bool atk_selected = (selection->highlighted_box == BOX_PLAYER_ATTACK_SKILLS) ||
                       (selection->current_mode == SELECT_KIND_SKILL_MODE &&
                        selection->highlighted_box == BOX_PLAYER_SKILLS &&
                        selection->selected_skill_type == SKILL_ATK);
    display_skill_type_highlight(layout.inner_x + 2, row+1, "ATK", 
                               current_game_state->players[0].attackSkill.SIZE, atk_selected, 1, selection);
    
    bool def_selected = (selection->highlighted_box == BOX_PLAYER_DEFENSE_SKILLS) ||
                       (selection->current_mode == SELECT_KIND_SKILL_MODE &&
                        selection->highlighted_box == BOX_PLAYER_SKILLS &&
                        selection->selected_skill_type == SKILL_DEF);
    display_skill_type_highlight(layout.inner_x + 2 + skill_area_width, row+1, "DEF", 
                               current_game_state->players[0].defenseSkill.SIZE, def_selected, 4, selection);
    
    bool mov_selected = (selection->highlighted_box == BOX_PLAYER_MOVE_SKILLS) ||
                       (selection->current_mode == SELECT_KIND_SKILL_MODE &&
                        selection->highlighted_box == BOX_PLAYER_SKILLS &&
                        selection->selected_skill_type == SKILL_MOV);
    display_skill_type_highlight(layout.inner_x + 2 + skill_area_width * 2, row+1, "MOV", 
                               current_game_state->players[0].moveSkill.SIZE, mov_selected, 2, selection);
    
    // Player cards
    draw_highlighted_box(layout.inner_x + box_width + spacing, row, box_width, 3, selection->highlighted_box == BOX_PLAYER_HAND);
    mvprintw(row, layout.inner_x + box_width + spacing + 2, "玩家手牌");
    mvprintw(row+1, layout.inner_x + box_width + spacing + 2, "%d cards", current_game_state->players[0].hand.SIZE);
    
    draw_highlighted_box(layout.inner_x + (box_width + spacing) * 2, row, box_width, 3, selection->highlighted_box == BOX_PLAYER_DECK);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 2 + 2, "玩家Deck");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 2 + 2, "%d cards", current_game_state->players[0].deck.SIZE);
    
    draw_highlighted_box(layout.inner_x + (box_width + spacing) * 3, row, box_width, 3, selection->highlighted_box == BOX_PLAYER_GRAVEYARD);
    mvprintw(row, layout.inner_x + (box_width + spacing) * 3 + 2, "玩家墓地");
    mvprintw(row+1, layout.inner_x + (box_width + spacing) * 3 + 2, "%d cards", current_game_state->players[0].graveyard.SIZE);
    
    // Character abilities
    display_character_abilities(current_game_state, layout.inner_x, layout.inner_y + 20);
    
    attroff(COLOR_PAIR(7));

    // Game metadata
    attron(COLOR_PAIR(6));
    int metadata_x = layout.start_x + 2;
    mvprintw(metadata_row, metadata_x, "Current Turn: Player %d (%s) Energy:%d\tGame Mode: %s\t\t\tRelic Mode: %s", 
             current_game_state->now_turn_player_id,
             current_game_state->now_turn_player_id == 0 ? "You" : "AI",
             current_game_state->players[current_game_state->now_turn_player_id].energy,
             current_game_state->playerMode == 0 ? "1v1" :
             current_game_state->playerMode == 1 ? "2v2" : "Unknown",
             current_game_state->relicMode == 0 ? "Off" : "On");
    // metadata_x += 30;
    
    // display_game_status(current_game_state, metadata_x, metadata_row);
    // metadata_x += 30;
    // mvprintw(metadata_row, metadata_x, "Game Mode: %s", 
    //          current_game_state->playerMode == 0 ? "1v1" : 
    //          current_game_state->playerMode == 1 ? "2v2" : "Unknown");
    // metadata_x += 30;         
    // mvprintw(metadata_row, metadata_x, "Relic Mode: %s", 
    //          current_game_state->relicMode == 0 ? "Off" : "On");
    
    // Display current turn values
    attron(COLOR_PAIR(3));
    int turn_values_x = COLS - 30;
    if (turn_values_x < 1) turn_values_x = 1;
    mvprintw(1, turn_values_x, "ATK:%d DEF:%d MOV:%d", 
             current_game_state->nowATK, current_game_state->nowDEF, current_game_state->nowMOV);
    attroff(COLOR_PAIR(3));

    attroff(COLOR_PAIR(6));

    // Display card details if confirmed or in SELECT_CARD_MODE
    if (selection->details_confirmed || selection->current_mode == SELECT_CARD_MODE) {
        display_card_details(current_game_state, selection);
    }

    // Display state-specific prompts
    display_state_prompts(current_game_state);

    // Show appropriate status line
    switch (selection->current_mode) {
        case NAVIGATION_MODE:
            display_status_bar_navigation();
            break;
        case SELECT_KIND_SKILL_MODE:
            display_status_bar_skill_type(selection);
            break;
        case SELECT_CARD_MODE:
            display_status_bar_card_select(selection, current_game_state);
            break;
    }

    refresh();
}

// ==================== REMAINING FUNCTIONS (simplified implementations) ====================

// Display help screen
void display_help_screen(game *current_game_state) {
    clear();
    
    attron(COLOR_PAIR(6));
    mvprintw(0, (COLS - 10) / 2, "HELP MENU");
    attroff(COLOR_PAIR(6));
    
    attron(COLOR_PAIR(2));
    mvprintw(2, 2, "Game Controls:");
    attroff(COLOR_PAIR(2));
    mvprintw(3, 4, "q - Quit game");
    mvprintw(4, 4, "h - Toggle this help screen");
    mvprintw(5, 4, "Arrow keys - Navigate");
    mvprintw(6, 4, "Enter - Confirm selection");
    
    attron(COLOR_PAIR(3));
    mvprintw(LINES - 2, (COLS - 40) / 2, "Press ANY KEY to return to the game...");
    attroff(COLOR_PAIR(3));
    
    refresh();
    getch();
    clear();
    refresh();
}

// Display character selection results
void display_character_selection(int player_char, int ai_char) {
    clear();
    attron(COLOR_PAIR(5));
    
    if (ai_char >= 0 && ai_char < 10) {
        mvprintw(LINES/2 - 1, (COLS - 40) / 2, "AI opponent selected: %s", CHARACTER_NAMES[ai_char]);
    } else {
        mvprintw(LINES/2 - 1, (COLS - 40) / 2, "AI opponent selected: Unknown (ID: %d)", ai_char);
    }
    
    mvprintw(LINES/2 + 1, (COLS - 40) / 2, "Preparing game...");
    attroff(COLOR_PAIR(5));
    refresh();
    napms(1500);
}

// Enhanced card details display for SELECT_CARD_MODE with 3x2 grid layout and effect display
void display_card_details(game *current_game_state, selection_state_t *selection) {
    detail_area_t detail;
    calculate_detail_area(&detail, 7); // Increased height for card grid and effects
    draw_detail_area(&detail, "Card Details");
    
    int content_y = detail.content_y;
    int content_x = detail.content_x;
    
    switch (selection->selected_box) {
        case BOX_PLAYER_HAND:
            if (current_game_state->players[0].hand.SIZE > 0) {
                int total_pages = (current_game_state->players[0].hand.SIZE + selection->cards_per_page - 1) / selection->cards_per_page;
                
                // Display cards in 3x2 grid format
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = start_index + selection->cards_per_page;
                if (end_index > current_game_state->players[0].hand.SIZE) {
                    end_index = current_game_state->players[0].hand.SIZE;
                }
                
                // Left side: 3x2 card grid
                int grid_width = (detail.detail_width - 4) * 3 / 5; // 60% for card grid
                int effect_start_x = content_x + grid_width + 2;
                
                for (int i = start_index + 1; i <= end_index; i++) {
                    int32_t card_id = current_game_state->players[0].hand.array[i];
                    const char* card_name = get_card_name(card_id);
                    int card_level = get_card_level(card_id);
                    int display_index = i - start_index - 1;
                    
                    // Calculate grid position (3 columns, 2 rows)
                    int col = display_index % 3;
                    int row = display_index / 3;
                    int card_width = grid_width / 3;
                    int display_x = content_x + col * card_width;
                    int display_y = content_y + row * 3; // 4 lines per row
                    
                    // Highlight currently selected card (convert 1-based to 0-based for comparison)
                    if (display_index == selection->highlighted_card_index - 1) {
                        attron(COLOR_PAIR(3) | A_BOLD); // Yellow highlight
                    }
                    
                    // Display card number and name (truncated if needed)
                    char display_name[16];
                    if (strlen(card_name) > 12) {
                        snprintf(display_name, sizeof(display_name), "%.9s...", card_name);
                    } else {
                        snprintf(display_name, sizeof(display_name), "%s", card_name);
                    }
                    mvprintw(display_y, display_x, "%-2d:%s", i, display_name);
                    
                    // Display level and attribute values
                    int atk = get_card_attack_value_real(card_id);
                    int def = get_card_defense_value_real(card_id);
                    int mov = get_card_move_value_real(card_id);
                    mvprintw(display_y + 1, display_x, "LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    
                    if (i == selection->highlighted_card_index) { // Compare 1-based indices directly
                        attroff(COLOR_PAIR(3) | A_BOLD);
                    }
                }
                
                mvprintw(content_y + 5, effect_start_x - 15, "%d/%d (J/K換頁)",selection->current_page + 1, total_pages);
                
                // Right side: Display effect of selected card
                if (selection->highlighted_card_index <= current_game_state->players[0].hand.SIZE) { // 1-based: check if index is valid
                    int32_t selected_card_id = current_game_state->players[0].hand.array[selection->highlighted_card_index]; // 1-based: direct access
                    const char* effect = get_card_effect(selected_card_id);
                    
                    // Draw separator line
                    for (int y = content_y; y < content_y + 5; y++) {
                        mvaddch(y, effect_start_x - 1, ACS_VLINE);
                    }
                    
                    // Display effect title
                    attron(COLOR_PAIR(4)); // Blue for title
                    mvprintw(content_y, effect_start_x, "卡牌效果:");
                    attroff(COLOR_PAIR(4));
                    
                    // Display selected card name
                    const char* selected_name = get_card_name(selected_card_id);
                    mvprintw(content_y + 1, effect_start_x, "%s", selected_name);
                    
                    // Display effect text with word wrapping
                    if (effect && strcmp(effect, "No effect description available") != 0) {
                        int effect_width = (detail.detail_width - 4) * 1 / 5 - 2; // 60% width for effect text
                        int effect_y = content_y + 3;

                        wchar_t wide_effect[1024];
                        mbstowcs(wide_effect, effect, sizeof(wide_effect) / sizeof(wchar_t)); // UTF-8 轉寬字元

                        int current_y = effect_y;
                        int line_len = 0;    // 每行已使用寬字元數

                        for (int i = 0; wide_effect[i] != L'\0'; i++) {
                        if (wide_effect[i] == L'\n' || line_len >= effect_width) {
                            current_y++; // 換行
                            line_len = 0;

                            if (wide_effect[i] == L'\n') continue; // 如果是字串裡的換行，跳過這個字
                        }

                        mvaddnwstr(current_y, effect_start_x + line_len, &wide_effect[i], 1); // 顯示一個字
                        line_len++;
                        }
                    } else {
                        mvaddwstr(content_y + 3, effect_start_x, L"此卡牌無特殊效果");
                    }
                }
            }
            break;
            
        case BOX_PLAYER_DECK:
            mvprintw(content_y, content_x, "玩家牌庫詳細資訊 (%d 張牌)",
                    current_game_state->players[0].deck.SIZE);
            break;
            
        case BOX_PLAYER_GRAVEYARD:
            if (current_game_state->players[0].graveyard.SIZE > 0) {
                int total_pages = (current_game_state->players[0].graveyard.SIZE + selection->cards_per_page - 1) / selection->cards_per_page;
                
                // Display attack skill cards in 3x2 grid format
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = start_index + selection->cards_per_page;
                if (end_index > current_game_state->players[0].graveyard.SIZE) {
                    end_index = current_game_state->players[0].graveyard.SIZE;
                }
                
                // Left side: 3x2 card grid
                int grid_width = (detail.detail_width - 4) * 3 / 5; // 60% for card grid
                int effect_start_x = content_x + grid_width + 2;
                
                for (int i = start_index + 1; i <= end_index; i++) {
                    int32_t card_id = current_game_state->players[0].graveyard.array[i];
                    const char* card_name = get_card_name(card_id);
                    int card_level = get_card_level(card_id);
                    int display_index = i - start_index - 1;
                    
                    // Calculate grid position (3 columns, 2 rows)
                    int col = display_index % 3;
                    int row = display_index / 3;
                    int card_width = grid_width / 3;
                    int display_x = content_x + col * card_width;
                    int display_y = content_y + row * 3; // 4 lines per row
                    
                    // Highlight currently selected card (convert 1-based to 0-based for comparison)
                    if (display_index == selection->highlighted_card_index - 1) {
                        attron(COLOR_PAIR(1) | A_BOLD); // Red highlight for attack skills
                    }
                    
                    // Display card number and name (truncated if needed)
                    char display_name[16];
                    if (strlen(card_name) > 12) {
                        snprintf(display_name, sizeof(display_name), "%.9s...", card_name);
                    } else {
                        snprintf(display_name, sizeof(display_name), "%s", card_name);
                    }
                    mvprintw(display_y, display_x, "%-2d:%s", i, display_name);
                    
                    // Display level and attribute values
                    int atk = get_card_attack_value_real(card_id);
                    int def = get_card_defense_value_real(card_id);
                    int mov = get_card_move_value_real(card_id);
                    mvprintw(display_y + 1, display_x, "LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    
                    if (display_index == selection->highlighted_card_index - 1) {
                        attroff(COLOR_PAIR(1) | A_BOLD);
                    }
                }
                
                mvprintw(content_y + 6, effect_start_x - 15, "%d/%d (J/K換頁)",
                        selection->current_page + 1, total_pages);
                // Right side: Display effect of selected card
                if (start_index + selection->highlighted_card_index < current_game_state->players[0].graveyard.SIZE) {
                    int32_t selected_card_id = current_game_state->players[0].graveyard.array[start_index + selection->highlighted_card_index];
                    const char* effect = get_card_effect(selected_card_id);
                    
                    // Draw separator line
                    for (int y = content_y; y < content_y + 5; y++) {
                        mvaddch(y, effect_start_x - 1, ACS_VLINE);
                    }
                    
                    // Display effect title
                    attron(COLOR_PAIR(1)); // Red for attack skills
                    mvprintw(content_y, effect_start_x, "卡牌效果:");
                    attroff(COLOR_PAIR(1));
                    
                    // Display selected card name
                    const char* selected_name = get_card_name(selected_card_id);
                    mvprintw(content_y + 1, effect_start_x, "%s", selected_name);
                    
                    // Display effect text with word wrapping
                    if (effect && strcmp(effect, "No effect description available") != 0) {
                        int effect_width = (detail.detail_width - 4) * 1 / 5 - 2; // 60% width for effect text
                        int effect_y = content_y + 3;

                        wchar_t wide_effect[1024];
                        mbstowcs(wide_effect, effect, sizeof(wide_effect) / sizeof(wchar_t)); // UTF-8 轉寬字元

                        int current_y = effect_y;
                        int line_len = 0;    // 每行已使用寬字元數

                        for (int i = 0; wide_effect[i] != L'\0'; i++) {
                        if (wide_effect[i] == L'\n' || line_len >= effect_width) {
                            current_y++; // 換行
                            line_len = 0;

                            if (wide_effect[i] == L'\n') continue; // 如果是字串裡的換行，跳過這個字
                        }

                        mvaddnwstr(current_y, effect_start_x + line_len, &wide_effect[i], 1); // 顯示一個字
                        line_len++;
                        }
                    } else {
                        mvaddwstr(content_y + 3, effect_start_x, L"此卡牌無特殊效果");
                    }
                }
            }
            break;
            
        case BOX_PLAYER_ATTACK_SKILLS:
            if (current_game_state->players[0].attackSkill.SIZE > 0) {
                int total_pages = (current_game_state->players[0].attackSkill.SIZE + selection->cards_per_page - 1) / selection->cards_per_page;
                
                // Display attack skill cards in 3x2 grid format
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = start_index + selection->cards_per_page;
                if (end_index > current_game_state->players[0].attackSkill.SIZE) {
                    end_index = current_game_state->players[0].attackSkill.SIZE;
                }
                
                // Left side: 3x2 card grid
                int grid_width = (detail.detail_width - 4) * 3 / 5; // 60% for card grid
                int effect_start_x = content_x + grid_width + 2;
                
                for (int i = start_index + 1; i <= end_index; i++) {
                    int32_t card_id = current_game_state->players[0].attackSkill.array[i];
                    const char* card_name = get_card_name(card_id);
                    int card_level = get_card_level(card_id);
                    int display_index = i - start_index - 1;
                    
                    // Calculate grid position (3 columns, 2 rows)
                    int col = display_index % 3;
                    int row = display_index / 3;
                    int card_width = grid_width / 3;
                    int display_x = content_x + col * card_width;
                    int display_y = content_y + row * 3; // 4 lines per row
                    
                    // Highlight currently selected card (convert 1-based to 0-based for comparison)
                    if (display_index == selection->highlighted_card_index - 1) {
                        attron(COLOR_PAIR(1) | A_BOLD); // Red highlight for attack skills
                    }
                    
                    // Display card number and name (truncated if needed)
                    char display_name[16];
                    if (strlen(card_name) > 12) {
                        snprintf(display_name, sizeof(display_name), "%.9s...", card_name);
                    } else {
                        snprintf(display_name, sizeof(display_name), "%s", card_name);
                    }
                    mvprintw(display_y, display_x, "%-2d:%s", i, display_name);
                    
                    // Display level and attribute values
                    int atk = get_card_attack_value_real(card_id);
                    int def = get_card_defense_value_real(card_id);
                    int mov = get_card_move_value_real(card_id);
                    mvprintw(display_y + 1, display_x, "LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    
                    if (display_index == selection->highlighted_card_index - 1) {
                        attroff(COLOR_PAIR(1) | A_BOLD);
                    }
                }
                
                mvprintw(content_y + 6, effect_start_x - 15, "%d/%d (J/K換頁)",
                        selection->current_page + 1, total_pages);
                // Right side: Display effect of selected card
                if (start_index + selection->highlighted_card_index < current_game_state->players[0].attackSkill.SIZE) {
                    int32_t selected_card_id = current_game_state->players[0].attackSkill.array[start_index + selection->highlighted_card_index];
                    const char* effect = get_card_effect(selected_card_id);
                    
                    // Draw separator line
                    for (int y = content_y; y < content_y + 5; y++) {
                        mvaddch(y, effect_start_x - 1, ACS_VLINE);
                    }
                    
                    // Display effect title
                    attron(COLOR_PAIR(1)); // Red for attack skills
                    mvprintw(content_y, effect_start_x, "攻擊技能效果:");
                    attroff(COLOR_PAIR(1));
                    
                    // Display selected card name
                    const char* selected_name = get_card_name(selected_card_id);
                    mvprintw(content_y + 1, effect_start_x, "%s", selected_name);
                    
                    // Display effect text with word wrapping
                    if (effect && strcmp(effect, "No effect description available") != 0) {
                        int effect_width = (detail.detail_width - 4) * 1 / 5 - 2; // 60% width for effect text
                        int effect_y = content_y + 3;

                        wchar_t wide_effect[1024];
                        mbstowcs(wide_effect, effect, sizeof(wide_effect) / sizeof(wchar_t)); // UTF-8 轉寬字元

                        int current_y = effect_y;
                        int line_len = 0;    // 每行已使用寬字元數

                        for (int i = 0; wide_effect[i] != L'\0'; i++) {
                        if (wide_effect[i] == L'\n' || line_len >= effect_width) {
                            current_y++; // 換行
                            line_len = 0;

                            if (wide_effect[i] == L'\n') continue; // 如果是字串裡的換行，跳過這個字
                        }

                        mvaddnwstr(current_y, effect_start_x + line_len, &wide_effect[i], 1); // 顯示一個字
                        line_len++;
                        }
                    } else {
                        mvaddwstr(content_y + 3, effect_start_x, L"此卡牌無特殊效果");
                    }
                }
            }
            break;
            
        case BOX_PLAYER_DEFENSE_SKILLS:
            if (current_game_state->players[0].defenseSkill.SIZE > 0) {
                int total_pages = (current_game_state->players[0].defenseSkill.SIZE + selection->cards_per_page - 1) / selection->cards_per_page;
                
                // Display defense skill cards in 3x2 grid format
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = start_index + selection->cards_per_page;
                if (end_index > current_game_state->players[0].defenseSkill.SIZE) {
                    end_index = current_game_state->players[0].defenseSkill.SIZE;
                }
                
                // Left side: 3x2 card grid
                int grid_width = (detail.detail_width - 4) * 3 / 5; // 60% for card grid
                int effect_start_x = content_x + grid_width + 2;
                
                for (int i = start_index + 1; i <= end_index; i++) {
                    int32_t card_id = current_game_state->players[0].defenseSkill.array[i];
                    const char* card_name = get_card_name(card_id);
                    int card_level = get_card_level(card_id);
                    int display_index = i - start_index - 1;
                    
                    // Calculate grid position (3 columns, 2 rows)
                    int col = display_index % 3;
                    int row = display_index / 3;
                    int card_width = grid_width / 3;
                    int display_x = content_x + col * card_width;
                    int display_y = content_y + row * 3; // 4 lines per row
                    
                    // Highlight currently selected card (convert 1-based to 0-based for comparison)
                    if (display_index == selection->highlighted_card_index - 1) {
                        attron(COLOR_PAIR(4) | A_BOLD); // Blue highlight for defense skills
                    }
                    
                    // Display card number and name (truncated if needed)
                    char display_name[16];
                    if (strlen(card_name) > 12) {
                        snprintf(display_name, sizeof(display_name), "%.9s...", card_name);
                    } else {
                        snprintf(display_name, sizeof(display_name), "%s", card_name);
                    }
                    mvprintw(display_y, display_x, "%-2d:%s", i, display_name);
                    
                    // Display level and attribute values
                    int atk = get_card_attack_value_real(card_id);
                    int def = get_card_defense_value_real(card_id);
                    int mov = get_card_move_value_real(card_id);
                    mvprintw(display_y + 1, display_x, "LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    
                    if (display_index == selection->highlighted_card_index - 1) {
                        attroff(COLOR_PAIR(4) | A_BOLD);
                    }
                }
                
                mvprintw(content_y + 6, effect_start_x - 15, "%d/%d (J/K換頁)",
                        selection->current_page + 1, total_pages);
                
                // Right side: Display effect of selected card
                if (start_index + selection->highlighted_card_index < current_game_state->players[0].defenseSkill.SIZE) {
                    int32_t selected_card_id = current_game_state->players[0].defenseSkill.array[start_index + selection->highlighted_card_index];
                    const char* effect = get_card_effect(selected_card_id);
                    
                    // Draw separator line
                    for (int y = content_y; y < content_y + 5; y++) {
                        mvaddch(y, effect_start_x - 1, ACS_VLINE);
                    }
                    
                    // Display effect title
                    attron(COLOR_PAIR(4)); // Blue for defense skills
                    mvprintw(content_y, effect_start_x, "防禦技能效果:");
                    attroff(COLOR_PAIR(4));
                    
                    // Display selected card name
                    const char* selected_name = get_card_name(selected_card_id);
                    mvprintw(content_y + 1, effect_start_x, "%s", selected_name);
                    
                    // Display effect text with word wrapping
                    if (effect && strcmp(effect, "No effect description available") != 0) {
                        int effect_width = (detail.detail_width - 4) * 1 / 5 - 2; // 60% width for effect text
                        int effect_y = content_y + 3;

                        wchar_t wide_effect[1024];
                        mbstowcs(wide_effect, effect, sizeof(wide_effect) / sizeof(wchar_t)); // UTF-8 轉寬字元

                        int current_y = effect_y;
                        int line_len = 0;    // 每行已使用寬字元數

                        for (int i = 0; wide_effect[i] != L'\0'; i++) {
                        if (wide_effect[i] == L'\n' || line_len >= effect_width) {
                            current_y++; // 換行
                            line_len = 0;

                            if (wide_effect[i] == L'\n') continue; // 如果是字串裡的換行，跳過這個字
                        }

                        mvaddnwstr(current_y, effect_start_x + line_len, &wide_effect[i], 1); // 顯示一個字
                        line_len++;
                        }
                    } else {
                        mvaddwstr(content_y + 3, effect_start_x, L"此卡牌無特殊效果");
                    }
                }
            }
            break;
            
        case BOX_PLAYER_MOVE_SKILLS:
            if (current_game_state->players[0].moveSkill.SIZE > 0) {
                int total_pages = (current_game_state->players[0].moveSkill.SIZE + selection->cards_per_page - 1) / selection->cards_per_page;
                
                // Display move skill cards in 3x2 grid format
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = start_index + selection->cards_per_page;
                if (end_index > current_game_state->players[0].moveSkill.SIZE) {
                    end_index = current_game_state->players[0].moveSkill.SIZE;
                }
                
                // Left side: 3x2 card grid
                int grid_width = (detail.detail_width - 4) * 3 / 5; // 60% for card grid
                int effect_start_x = content_x + grid_width + 2;
                
                for (int i = start_index + 1; i <= end_index; i++) {
                    int32_t card_id = current_game_state->players[0].moveSkill.array[i];
                    const char* card_name = get_card_name(card_id);
                    int card_level = get_card_level(card_id);
                    int display_index = i - start_index - 1;
                    
                    // Calculate grid position (3 columns, 2 rows)
                    int col = display_index % 3;
                    int row = display_index / 3;
                    int card_width = grid_width / 3;
                    int display_x = content_x + col * card_width;
                    int display_y = content_y + row * 3; // 4 lines per row
                    
                    // Highlight currently selected card (convert 1-based to 0-based for comparison)
                    if (display_index == selection->highlighted_card_index - 1) {
                        attron(COLOR_PAIR(2) | A_BOLD); // Green highlight for move skills
                    }
                    
                    // Display card number and name (truncated if needed)
                    char display_name[16];
                    if (strlen(card_name) > 12) {
                        snprintf(display_name, sizeof(display_name), "%.9s...", card_name);
                    } else {
                        snprintf(display_name, sizeof(display_name), "%s", card_name);
                    }
                    mvprintw(display_y, display_x, "%-2d:%s", i, display_name);
                    
                    // Display level and attribute values
                    int atk = get_card_attack_value_real(card_id);
                    int def = get_card_defense_value_real(card_id);
                    int mov = get_card_move_value_real(card_id);
                    mvprintw(display_y + 1, display_x, "LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    
                    if (display_index == selection->highlighted_card_index - 1) {
                        attroff(COLOR_PAIR(2) | A_BOLD);
                    }
                }
                
                mvprintw(content_y + 6, effect_start_x - 15, "%d/%d (J/K換頁)",
                        selection->current_page + 1, total_pages);
                
                // Right side: Display effect of selected card
                if (start_index + selection->highlighted_card_index < current_game_state->players[0].moveSkill.SIZE) {
                    int32_t selected_card_id = current_game_state->players[0].moveSkill.array[start_index + selection->highlighted_card_index];
                    const char* effect = get_card_effect(selected_card_id);
                    
                    // Draw separator line
                    for (int y = content_y; y < content_y + 5; y++) {
                        mvaddch(y, effect_start_x - 1, ACS_VLINE);
                    }
                    
                    // Display effect title
                    attron(COLOR_PAIR(2)); // Green for move skills
                    mvprintw(content_y, effect_start_x, "移動技能效果:");
                    attroff(COLOR_PAIR(2));
                    
                    // Display selected card name
                    const char* selected_name = get_card_name(selected_card_id);
                    mvprintw(content_y + 1, effect_start_x, "%s", selected_name);
                    
                    // Display effect text with word wrapping
                    if (effect && strcmp(effect, "No effect description available") != 0) {
                        int effect_width = (detail.detail_width - 4) * 1 / 5 - 2; // 60% width for effect text
                        int effect_y = content_y + 3;

                        wchar_t wide_effect[1024];
                        mbstowcs(wide_effect, effect, sizeof(wide_effect) / sizeof(wchar_t)); // UTF-8 轉寬字元

                        int current_y = effect_y;
                        int line_len = 0;    // 每行已使用寬字元數

                        for (int i = 0; wide_effect[i] != L'\0'; i++) {
                        if (wide_effect[i] == L'\n' || line_len >= effect_width) {
                            current_y++; // 換行
                            line_len = 0;

                            if (wide_effect[i] == L'\n') continue; // 如果是字串裡的換行，跳過這個字
                        }

                        mvaddnwstr(current_y, effect_start_x + line_len, &wide_effect[i], 1); // 顯示一個字
                        line_len++;
                        }
                    } else {
                        mvaddwstr(content_y + 3, effect_start_x, L"此卡牌無特殊效果");
                    }
                }
            }
            break;
            
        case BOX_BASIC_DECK:
            mvprintw(content_y, content_x, "基礎牌庫詳細資訊");
            content_y++;
            // Calculate total basic cards
            int total_basic_cards = 0;
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    total_basic_cards += current_game_state->basicBuyDeck[type][level].SIZE;
                }
            }
            mvprintw(content_y, content_x, "總共: %d 張牌", total_basic_cards);
            content_y++;
            mvprintw(content_y, content_x, "攻擊牌: Lv1:%d Lv2:%d Lv3:%d",
                    current_game_state->basicBuyDeck[0][0].SIZE,
                    current_game_state->basicBuyDeck[0][1].SIZE,
                    current_game_state->basicBuyDeck[0][2].SIZE);
            content_y++;
            mvprintw(content_y, content_x, "防禦牌: Lv1:%d Lv2:%d Lv3:%d",
                    current_game_state->basicBuyDeck[1][0].SIZE,
                    current_game_state->basicBuyDeck[1][1].SIZE,
                    current_game_state->basicBuyDeck[1][2].SIZE);
            content_y++;
            mvprintw(content_y, content_x, "移動牌: Lv1:%d Lv2:%d Lv3:%d",
                    current_game_state->basicBuyDeck[2][0].SIZE,
                    current_game_state->basicBuyDeck[2][1].SIZE,
                    current_game_state->basicBuyDeck[2][2].SIZE);
            content_y++;
            mvprintw(content_y, content_x, "通用牌: %d 張",
                    current_game_state->basicBuyDeck[3][0].SIZE);
            break;
            
        case BOX_OPPONENT_HAND:
            mvprintw(content_y, content_x, "對手手牌 (%d 張牌)",
                    current_game_state->players[1].hand.SIZE);
            break;
            
        case BOX_OPPONENT_DECK:
            mvprintw(content_y, content_x, "對手牌庫 (%d 張牌)",
                    current_game_state->players[1].deck.SIZE);
            break;
            
        case BOX_OPPONENT_GRAVEYARD:
            if (current_game_state->players[1].graveyard.SIZE > 0) {
                int total_pages = (current_game_state->players[1].graveyard.SIZE + selection->cards_per_page - 1) / selection->cards_per_page;
                
                // Display attack skill cards in 3x2 grid format
                int start_index = selection->current_page * selection->cards_per_page;
                int end_index = start_index + selection->cards_per_page;
                if (end_index > current_game_state->players[1].graveyard.SIZE) {
                    end_index = current_game_state->players[1].graveyard.SIZE;
                }
                
                // Left side: 3x2 card grid
                int grid_width = (detail.detail_width - 4) * 3 / 5; // 60% for card grid
                int effect_start_x = content_x + grid_width + 2;
                
                for (int i = start_index + 1; i <= end_index; i++) {
                    int32_t card_id = current_game_state->players[1].graveyard.array[i];
                    const char* card_name = get_card_name(card_id);
                    int card_level = get_card_level(card_id);
                    int display_index = i - start_index - 1;
                    
                    // Calculate grid position (3 columns, 2 rows)
                    int col = display_index % 3;
                    int row = display_index / 3;
                    int card_width = grid_width / 3;
                    int display_x = content_x + col * card_width;
                    int display_y = content_y + row * 3; // 4 lines per row
                    
                    // Highlight currently selected card (convert 1-based to 0-based for comparison)
                    if (display_index == selection->highlighted_card_index - 1) {
                        attron(COLOR_PAIR(1) | A_BOLD); // Red highlight for attack skills
                    }
                    
                    // Display card number and name (truncated if needed)
                    char display_name[16];
                    if (strlen(card_name) > 12) {
                        snprintf(display_name, sizeof(display_name), "%.9s...", card_name);
                    } else {
                        snprintf(display_name, sizeof(display_name), "%s", card_name);
                    }
                    mvprintw(display_y, display_x, "%-2d:%s", i, display_name);
                    
                    // Display level and attribute values
                    int atk = get_card_attack_value_real(card_id);
                    int def = get_card_defense_value_real(card_id);
                    int mov = get_card_move_value_real(card_id);
                    mvprintw(display_y + 1, display_x, "LV%d A%d/D%d/M%d", card_level, atk, def, mov);
                    
                    if (display_index == selection->highlighted_card_index - 1) {
                        attroff(COLOR_PAIR(1) | A_BOLD);
                    }
                }
                
                mvprintw(content_y + 6, effect_start_x - 15, "%d/%d (J/K換頁)",
                        selection->current_page + 1, total_pages);
                // Right side: Display effect of selected card
                if (start_index + selection->highlighted_card_index < current_game_state->players[1].graveyard.SIZE) {
                    int32_t selected_card_id = current_game_state->players[1].graveyard.array[start_index + selection->highlighted_card_index];
                    const char* effect = get_card_effect(selected_card_id);
                    
                    // Draw separator line
                    for (int y = content_y; y < content_y + 5; y++) {
                        mvaddch(y, effect_start_x - 1, ACS_VLINE);
                    }
                    
                    // Display effect title
                    attron(COLOR_PAIR(1)); // Red for attack skills
                    mvprintw(content_y, effect_start_x, "卡牌效果:");
                    attroff(COLOR_PAIR(1));
                    
                    // Display selected card name
                    const char* selected_name = get_card_name(selected_card_id);
                    mvprintw(content_y + 1, effect_start_x, "%s", selected_name);
                    
                    // Display effect text with word wrapping
                    if (effect && strcmp(effect, "No effect description available") != 0) {
                        int effect_width = (detail.detail_width - 4) * 1 / 5 - 2; // 60% width for effect text
                        int effect_y = content_y + 3;

                        wchar_t wide_effect[1024];
                        mbstowcs(wide_effect, effect, sizeof(wide_effect) / sizeof(wchar_t)); // UTF-8 轉寬字元

                        int current_y = effect_y;
                        int line_len = 0;    // 每行已使用寬字元數

                        for (int i = 0; wide_effect[i] != L'\0'; i++) {
                        if (wide_effect[i] == L'\n' || line_len >= effect_width) {
                            current_y++; // 換行
                            line_len = 0;

                            if (wide_effect[i] == L'\n') continue; // 如果是字串裡的換行，跳過這個字
                        }

                        mvaddnwstr(current_y, effect_start_x + line_len, &wide_effect[i], 1); // 顯示一個字
                        line_len++;
                        }
                    } else {
                        mvaddwstr(content_y + 3, effect_start_x, L"此卡牌無特殊效果");
                    }
                }
            }
            break;
            
        default:
            mvprintw(content_y, content_x, "請選擇一個區域以查看詳細資訊");
            break;
    }
}


const char* get_state_name(enum state status) {
    switch (status) {
        case CHOOSE_MOVE: return "CHOOSE_MOVE";
        case USE_ATK: return "USE_ATK";
        case USE_DEF: return "USE_DEF";
        case USE_MOV: return "USE_MOV";
        case BUY_CARD_TYPE: return "BUY_CARD_TYPE";
        case USE_SKILL: return "USE_SKILL";
        case CHOOSE_MOVING_DIR: return "CHOOSE_MOVING_DIR";
        case REMOVE_HG: return "REMOVE_HG";
        case CHOOSE_IDENTITY: return "CHOOSE_IDENTITY";
        case CHANGE_IDENTITY: return "CHANGE_IDENTITY";
        case GET_KI: return "GET_KI";
        case SPEND_KI_FOR_ATK: return "SPEND_KI_FOR_ATK";
        case SPEND_KI_FOR_DRAW: return "SPEND_KI_FOR_DRAW";
        case SPEND_KI_FOR_MOV: return "SPEND_KI_FOR_MOV";
        case USE_AWAKEN_TOKEN: return "USE_AWAKEN_TOKEN";
        case LOST_LIFE_FOR_USESKILL: return "LOST_LIFE_FOR_USESKILL";
        case RECYCLE_CARD: return "RECYCLE_CARD";
        case CHOOSE_TENTACLE_LOCATION: return "CHOOSE_TENTACLE_LOCATION";
        case MOVE_TO_TANTACLE: return "MOVE_TO_TANTACLE";
        case CHOOSE_TANTACLE: return "CHOOSE_TANTACLE";
        case MOVE_TANTACLE: return "MOVE_TANTACLE";
        case DROPCARD_MOVE_TANTACLE: return "DROPCARD_MOVE_TANTACLE";
        case CHOOSECARDS: return "CHOOSECARDS";
        case TAKE_TO_HAND: return "TAKE_TO_HAND";
        case CHOOSE_MOVE_DIS: return "CHOOSE_MOVE_DIS";
        case SEND_CARD: return "SEND_CARD";
        case DROP_ONE_DRAW_ONE: return "DROP_ONE_DRAW_ONE";
        case PUT_TO_ANOTHER_SIDE: return "PUT_TO_ANOTHER_SIDE";
        case CHOOSE_MOVE_NEARBY: return "CHOOSE_MOVE_NEARBY";
        case KEEP_OR_BACK: return "KEEP_OR_BACK";
        case LOST_LIFE_FOR_REMOVECARD: return "LOST_LIFE_FOR_REMOVECARD";
        case KAGUYA_MOVE_TARGET: return "KAGUYA_MOVE_TARGET";
        case CHOOSE_SPECIAL_CARD: return "CHOOSE_SPECIAL_CARD";
        case APPEND_DESTINY_TOKEN: return "APPEND_DESTINY_TOKEN";
        case SET_TARGET_LOCATE_TO_NEARBY: return "SET_TARGET_LOCATE_TO_NEARBY";
        case DROP_H: return "DROP_H";
        case USE_POSION: return "USE_POSION";
        case TRIGGER_COMBO: return "TRIGGER_COMBO";
        case USEBASIC: return "USEBASIC";
        case KNOCKBACK: return "KNOCKBACK";
        case MOVE_TARGET: return "MOVE_TARGET";
        case PUT_TARGET_POSITION: return "PUT_TARGET_POSITION";
        case SHUFFLE_POSION_TO_DECK: return "SHUFFLE_POSION_TO_DECK";
        case CHOOSE_CARD_BACK: return "CHOOSE_CARD_BACK";
        case SLEEP_ATK_HERTSELF: return "SLEEP_ATK_HERTSELF";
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

// Compatibility functions (simplified)
void display_card_selection_details(game *current_game_state, selection_state_t *card_selection) {
    // Simplified implementation - functionality integrated into main display
}

// ========== ENHANCED STATE DISPLAY SYSTEM ==========

// Get comprehensive state prompt with detailed instructions
const char* get_state_prompt(enum state status, game* g) {
    if (!g) return "等待遊戲狀態...";
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    switch (status) {
        case CHOOSE_IDENTITY:
            return "【愛麗絲身份變換】選擇新身份：1=紅心皇后 2=瘋帽子 3=柴郡貓";
            
        case CHOOSE_TENTACLE_LOCATION:
            return "【美人魚觸手】選擇放置觸手的位置 (1-9)";
            
        case CHOOSE_SPECIAL_CARD:
            return "【特殊卡牌】從手牌選擇一張特殊卡牌使用";
            
        case APPEND_DESTINY_TOKEN:
            return "【山魯佐德命運TOKEN】選擇TOKEN類型：-3~-1=技能牌 1~10=基礎牌";
            
        case SET_TARGET_LOCATE_TO_NEARBY:
            return "【設定目標位置】選擇相鄰位置 (1-9)";
            
        case CHOOSE_MOVE:
            return "【選擇行動】0=專注 1=攻擊 2=防禦 3=移動 4=技能 5=特殊 6=購牌 7=變身 8=角色特殊 9=毒藥 10=結束";
            
        case BUY_CARD_TYPE:
            return "【購買卡牌】選擇卡牌類型：-3~-1=技能牌 1~10=基礎牌 0=取消";
            
        case REMOVE_HG:
            return "【移除卡牌】正數=手牌位置 負數=墓地位置 0=取消 (1-based indexing)";
            
        case DROP_H:
            return "【棄牌】選擇要棄掉的手牌位置 (1-based indexing)";
            
        case USE_ATK:
            return "【使用攻擊牌】選擇手牌中的攻擊或通用卡牌 0=停止使用";
            
        case USE_DEF:
            return "【使用防禦牌】選擇手牌中的防禦或通用卡牌 0=停止使用";
            
        case USE_MOV:
            return "【使用移動牌】選擇手牌中的移動或通用卡牌 0=停止使用";
            
        case USE_POSION:
            return "【白雪公主毒藥】選擇手牌中的毒藥卡牌使用";
            
        case CHOOSE_MOVING_DIR:
            return "【選擇移動方向】0=左 1=右";
            
        case USE_SKILL:
            return "【使用技能牌】選擇手牌中的技能卡牌";
            
        case TRIGGER_COMBO:
            if (current_player->character == 8) {
                return "【桃樂絲連擊】是否觸發連擊？0=否 1=是 (當前連擊TOKEN數量: %d)";
            }
            return "【觸發連擊】0=否 1=是";
            
        case USEBASIC:
            return "【選擇基礎牌】從手牌選擇一張基礎卡牌搭配技能使用";
            
        case KNOCKBACK:
            return "【擊退距離】輸入擊退目標的距離";
            
        case MOVE_TARGET:
            return "【移動目標】選擇目標移動後的位置 (1-9)";
            
        case PUT_TARGET_POSITION:
            return "【毒藥數量】選擇要推入目標牌庫的毒藥數量";
            
        case SHUFFLE_POSION_TO_DECK:
            return "【洗牌選擇】是否將毒藥洗入牌庫而非墓地？0=否 1=是";
            
        case CHOOSE_CARD_BACK:
            return "【回收卡牌】從墓地選擇卡牌洗回牌庫 0=取消";
            
        case SLEEP_ATK_HERTSELF:
            return "【睡美人自傷】輸入對自己造成的傷害值";
            
        case USE_AWAKEN_TOKEN:
            if (current_player->character == 2) {
                return "【睡美人覺醒TOKEN】使用覺醒TOKEN數量 (0-3) 當前TOKEN: %d";
            }
            return "【使用覺醒TOKEN】選擇使用的TOKEN數量 (0-3)";
            
        case LOST_LIFE_FOR_USESKILL:
            return "【生命消耗】選擇消耗的生命值 (必須為偶數: 0,2,4,6)";
            
        case RECYCLE_CARD:
            return "【回收卡牌】從墓地選擇卡牌回收 0=不觸發";
            
        case CHOOSECARDS:
            return "【選擇卡牌】從展示的卡牌中選擇一張 (輸入卡牌ID)";
            
        case TAKE_TO_HAND:
            return "【加入手牌】是否將卡牌加入手牌？0=否 1=是";
            
        case CHANGE_IDENTITY:
            return "【愛麗絲身份變換】是否變換身份？0=否 1=是";
            
        case CHOOSE_MOVE_DIS:
            return "【移動距離】選擇移動距離 (最大: %d)";
            
        case SEND_CARD:
            return "【傳送卡牌】正數=手牌 負數=墓地 0=停止傳送 (1-based indexing)";
            
        case GET_KI:
            if (current_player->character == 4) {
                return "【花木蘭氣TOKEN】丟棄防禦/通用牌獲得氣TOKEN 0=不使用";
            }
            return "【獲得氣TOKEN】選擇要丟棄的卡牌 0=不使用";
            
        case SPEND_KI_FOR_ATK:
            if (current_player->character == 4) {
                return "【花木蘭攻擊強化】使用氣TOKEN強化攻擊 (當前TOKEN: %d)";
            }
            return "【使用氣TOKEN強化攻擊】輸入使用的TOKEN數量";
            
        case SPEND_KI_FOR_DRAW:
            if (current_player->character == 4) {
                return "【花木蘭抽牌】使用氣TOKEN抽牌 (當前TOKEN: %d)";
            }
            return "【使用氣TOKEN抽牌】輸入使用的TOKEN數量";
            
        case SPEND_KI_FOR_MOV:
            if (current_player->character == 4) {
                return "【花木蘭移動強化】使用氣TOKEN強化移動 (當前TOKEN: %d)";
            }
            return "【使用氣TOKEN強化移動】輸入使用的TOKEN數量";
            
        case DROP_ONE_DRAW_ONE:
            return "【棄一抽一】選擇要棄掉的手牌 0=不執行";
            
        case PUT_TO_ANOTHER_SIDE:
            return "【移動到對面】是否將目標移動到對面？0=否 1=是";
            
        case CHOOSE_MOVE_NEARBY:
            return "【移動到相鄰位置】-1=左 0=不移動 1=右";
            
        case KEEP_OR_BACK:
            return "【保留或棄牌】1=保留卡牌 0=棄掉卡牌";
            
        case LOST_LIFE_FOR_REMOVECARD:
            return "【輝夜生命消耗】是否消耗生命移除卡牌？0=否 1=是";
            
        case KAGUYA_MOVE_TARGET:
            return "【輝夜移動目標】選擇移動方向 負數=左 正數=右 (距離為絕對值)";
            
        case MOVE_TO_TANTACLE:
            return "【美人魚移動到觸手】選擇要移動到的位置 (必須有觸手或原位置)";
            
        case CHOOSE_TANTACLE:
            return "【美人魚選擇觸手】選擇要操作的觸手 (1-based indexing)";
            
        case MOVE_TANTACLE:
            return "【美人魚移動觸手】選擇觸手移動後的位置 (1-9)";
            
        case DROPCARD_MOVE_TANTACLE:
            return "【美人魚棄牌移動觸手】選擇要棄掉的手牌來移動觸手";
            
        case SPEND_ENERGY:
            return "【消耗能量】輸入要消耗的能量值提升攻擊 0=不使用";
            
        case SPEND_LIFE:
            return "【消耗生命】輸入要消耗的生命值抽牌 0=不使用";
            
        case RECYCLE_MATCH:
            return "【火柴女孩回收】從目標墓地回收火柴牌數量";
            
        case DROP_CARD:
            return "【棄牌/保存】選擇要操作的卡牌 0=結束";
            
        case SPEND_COMBO:
            if (current_player->character == 8) {
                return "【桃樂絲超絕技】使用連擊TOKEN發動超絕技 (當前TOKEN: %d)";
            }
            return "【使用連擊TOKEN】輸入使用的TOKEN數量";
            
        case FLIP_TOKEN_TO_RED:
            return "【山魯佐德翻轉TOKEN】選擇要翻轉成紅色的TOKEN類型 0=不翻轉";
            
        case CHOOSE_TOKEN:
            return "【山魯佐德選擇TOKEN】選擇要行動的命運TOKEN -1=放棄";
            
        case TOKEN_GOAL:
            return "【TOKEN目標位置】選擇TOKEN移動的目標位置";
            
        case GET_ULTRA:
            return "【獲得超絕卡】生命首次低於門檻，選擇特殊卡牌加入手牌";
            
        case USE_METAMORPHOSIS:
            return "【使用變身】選擇要觸發的主動變身 (0-based indexing)";
            
        default:
            return "【未知狀態】請檢查遊戲狀態";
    }
}

// Get state-specific valid input ranges and examples
const char* get_state_input_hint(enum state status, game* g) {
    if (!g) return "";
    
    player* current_player = &g->players[g->now_turn_player_id];
    
    switch (status) {
        case CHOOSE_IDENTITY:
            return "有效輸入: 1, 2, 3";
            
        case CHOOSE_TENTACLE_LOCATION:
        case SET_TARGET_LOCATE_TO_NEARBY:
        case MOVE_TARGET:
        case MOVE_TO_TANTACLE:
        case MOVE_TANTACLE:
            return "有效輸入: 1-9 (對應位置格)";
            
        case CHOOSE_MOVE:
            return "有效輸入: 0-10";
            
        case BUY_CARD_TYPE:
            return "有效輸入: -3~-1, 1~10, 0(取消)";
            
        case USE_ATK:
        case USE_DEF:
        case USE_MOV:
        case USE_SKILL:
        case DROP_H:
        case USEBASIC:
        case DROP_ONE_DRAW_ONE:
        case DROP_CARD:
        case DROPCARD_MOVE_TANTACLE:
            return "有效輸入: 1-手牌數量, 0(取消/停止)";
            
        case REMOVE_HG:
        case SEND_CARD:
            return "有效輸入: 正數(手牌) 負數(墓地) 0(取消)";
            
        case CHOOSE_MOVING_DIR:
            return "有效輸入: 0(左), 1(右)";
            
        case TRIGGER_COMBO:
        case TAKE_TO_HAND:
        case CHANGE_IDENTITY:
        case PUT_TO_ANOTHER_SIDE:
        case KEEP_OR_BACK:
        case LOST_LIFE_FOR_REMOVECARD:
        case SHUFFLE_POSION_TO_DECK:
            return "有效輸入: 0(否), 1(是)";
            
        case USE_AWAKEN_TOKEN:
            return "有效輸入: 0-3";
            
        case CHOOSE_MOVE_NEARBY:
            return "有效輸入: -1(左), 0(不移動), 1(右)";
            
        case CHOOSE_TOKEN:
            return "有效輸入: TOKEN索引, -1(放棄)";
            
        case FLIP_TOKEN_TO_RED:
        case APPEND_DESTINY_TOKEN:
        case TOKEN_GOAL:
            return "有效輸入: -3~-1(技能), 1~10(基礎), 0(不執行)";
            
        case SPEND_KI_FOR_ATK:
        case SPEND_KI_FOR_DRAW:
        case SPEND_KI_FOR_MOV:
            if (current_player->character == 4) {
                return "有效輸入: 0 到 當前氣TOKEN數量";
            }
            return "有效輸入: 非負整數";
            
        case SPEND_COMBO:
            if (current_player->character == 8) {
                return "有效輸入: 0 到 當前連擊TOKEN數量";
            }
            return "有效輸入: 非負整數";
            
        case LOST_LIFE_FOR_USESKILL:
            return "有效輸入: 0, 2, 4, 6 (必須為偶數)";
            
        case SPEND_ENERGY:
            return "有效輸入: 0 到 當前能量值";
            
        case SPEND_LIFE:
            return "有效輸入: 0 到 當前生命值";
            
        default:
            return "請參考狀態說明輸入有效值";
    }
}

// Display comprehensive state prompts with current game context
void display_state_prompts(game *current_game_state) {
    if (!current_game_state) return;
    
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    
    // Calculate prompt area (bottom 6 lines)
    int prompt_start_y = rows - 7;
    int prompt_width = cols - 4;
    
    
    player* current_player = &current_game_state->players[current_game_state->now_turn_player_id];
    
    // Line 4: Main prompt
    const char* main_prompt = get_state_prompt(current_game_state->status, current_game_state);
    
    // Handle format strings with player data
    if (current_game_state->status == TRIGGER_COMBO && current_player->character == 8) {
        mvprintw(prompt_start_y + 3, 4, main_prompt, current_player->dorothy.COMBO_TOKEN);
    } else if (current_game_state->status == USE_AWAKEN_TOKEN && current_player->character == 2) {
        mvprintw(prompt_start_y + 3, 4, main_prompt, current_player->sleepingBeauty.AWAKEN_TOKEN);
    } else if (current_game_state->status == CHOOSE_MOVE_DIS) {
        mvprintw(prompt_start_y + 3, 4, main_prompt, current_game_state->nowMOV);
    } else if ((current_game_state->status == SPEND_KI_FOR_ATK || 
                current_game_state->status == SPEND_KI_FOR_DRAW || 
                current_game_state->status == SPEND_KI_FOR_MOV) && current_player->character == 4) {
        mvprintw(prompt_start_y + 3, 4, main_prompt, current_player->mulan.KI_TOKEN);
    } else if (current_game_state->status == SPEND_COMBO && current_player->character == 8) {
        mvprintw(prompt_start_y + 3, 4, main_prompt, current_player->dorothy.COMBO_TOKEN);
    } else {
        mvprintw(prompt_start_y + 3, 4, "%s", main_prompt);
    }
    
    // Line 5: Input hint
    const char* input_hint = get_state_input_hint(current_game_state->status, current_game_state);
    mvprintw(prompt_start_y + 4, 4, "提示: %s", input_hint);
    
    // Line 6: Additional context based on state
    const char* additional_context = "";
    switch (current_game_state->status) {
        case USE_ATK:
        case USE_DEF:
        case USE_MOV:
            additional_context = "ESC=返回選擇 ENTER=確認 方向鍵=導航";
            break;
        case BUY_CARD_TYPE:
            additional_context = "購牌需要消耗資源，請確認有足夠資源";
            break;
        case USE_SKILL:
            additional_context = "技能牌可能需要額外輸入，請注意後續提示";
            break;
        default:
            additional_context = "ESC=取消/返回 ENTER=確認輸入";
            break;
    }
    mvprintw(prompt_start_y + 5, 4, "操作: %s", additional_context);
    
    refresh();
}
