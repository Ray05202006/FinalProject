#include "tui.h"
#include "../Interface/interface.h"
#include "../core/game_engine.h"

// Process player input based on game state
void process_player_input(int ch, game *current_game_state) {
    if (current_game_state->now_turn_player_id == 0) { // Player's turn
        switch (current_game_state->status) {
            case CHOOSE_MOVE:
                // Handle choose move state
                if (ch >= '0' && ch <= '9') {
                    int action = ch - '0';
                    
                    // Special handling for action 1 (might be start of 10)
                    if (action == 1) {
                        // Clear the input area and show prompt
                        mvprintw(LINES - 2, 0, "Action 1 (Attack) or 10 (End Turn)? Press 0 for 10, Enter for 1: ");
                        refresh();
                        
                        timeout(TIMEOUT_DURATION_MS); // 3 second timeout
                        int next_ch = getch();
                        timeout(RESET_TIMEOUT_MS); // Reset timeout
                        
                        if (next_ch == '0') {
                            action = 10; // End turn
                            mvprintw(LINES - 2, 0, "Ending turn...                                                ");
                        } else {
                            action = 1; // Use attack
                            mvprintw(LINES - 2, 0, "Using attack cards...                                         ");
                        }
                        refresh();
                    }
                    
                    // Send the chosen action to the game engine
                    send_data(&action, sizeof(action));
                }
                break;
                
            case USE_ATK:
            case USE_DEF:
            case USE_MOV:
                // Handle card use states
                if (ch >= '0' && ch <= '9') {
                    int card_idx = ch - '0';
                    // Send the chosen card index to the game engine
                    send_data(&card_idx, sizeof(card_idx));
                }
                break;
                
            case BUY_CARD_TYPE:
                // Handle buying card
                if ((ch >= '1' && ch <= '9') || ch == '-') {
                    int card_type;
                    if (ch == '-') {
                        // Handle skill card types (-1, -2, -3)
                        mvprintw(LINES - 2, 0, "Enter skill type (1-3): ");
                        refresh();
                        char skill_type = getch();
                        if (skill_type >= '1' && skill_type <= '3') {
                            card_type = -(skill_type - '0');
                            send_data(&card_type, sizeof(card_type));
                        }
                    } else {
                        // Handle basic card types (1-9)
                        card_type = ch - '0';
                        send_data(&card_type, sizeof(card_type));
                    }
                }
                break;
                
            case CHOOSE_MOVING_DIR:
                if (ch == '0' || ch == '1') {
                    int8_t direction = ch - '0';
                    send_data(&direction, sizeof(direction));
                }
                break;
                
            case USE_SKILL:
                if (ch >= '1' && ch <= '9') {
                    int card_idx = ch - '0';
                    send_data(&card_idx, sizeof(card_idx));
                }
                break;
                
            case REMOVE_HG:
                // Handle Focus (Remove card) state
                if (ch == '0') {
                    // Cancel focus
                    int action = 0;
                    send_data(&action, sizeof(action));
                } else if (ch >= '1' && ch <= '9') {
                    // Remove from hand (positive index)
                    int card_idx = ch - '0';
                    send_data(&card_idx, sizeof(card_idx));
                } else if (ch == '-') {
                    // Handle negative input for graveyard removal
                    mvprintw(LINES - 2, 0, "Enter graveyard card index (1-%d): ", 
                            current_game_state->players[0].graveyard.SIZE);
                    refresh();
                    timeout(GRAVEYARD_INPUT_TIMEOUT_MS); // 5 second timeout
                    int grave_ch = getch();
                    timeout(RESET_TIMEOUT_MS); // Reset timeout
                    if (grave_ch >= '1' && grave_ch <= '9') {
                        int grave_idx = -(grave_ch - '0'); // Make negative
                        send_data(&grave_idx, sizeof(grave_idx));
                    }
                }
                break;
                
            // Default handler for other states
            default:
                // For unhandled states, display a message
                mvprintw(LINES - 2, 0, "Current state input handling not yet implemented");
                refresh();
                break;
        }
    } else {
        // AI's turn - just display a message
        mvprintw(LINES - 2, 0, "Waiting for AI to make a move...");
        refresh();
        // The system will automatically handle AI moves
    }
}
