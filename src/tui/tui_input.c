#include "tui.h"
#include "tui_validation.h"
#include "../Interface/interface.h"
#include "../core/game_engine.h"
#include "../util/card_data.h"

// Helper function to get multi-digit input
int get_multi_digit_input(const char* prompt, int max_value) {
    char input_buffer[16] = {0};
    int buffer_pos = 0;
    int input_y = LINES - 2;
    
    // Clear input area and show prompt
    mvprintw(input_y, 0, "                                                                                ");
    mvprintw(input_y, 0, "%s (0-%d): ", prompt, max_value);
    refresh();
    
    timeout(-1); // No timeout for multi-digit input
    
    while (1) {
        int ch = getch();
        
        if (ch == '\n' || ch == '\r' || ch == KEY_ENTER) {
            // Enter pressed - parse input
            break;
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            // Backspace - remove last character
            if (buffer_pos > 0) {
                buffer_pos--;
                input_buffer[buffer_pos] = '\0';
                // Redraw prompt and current input
                mvprintw(input_y, 0, "                                                                                ");
                mvprintw(input_y, 0, "%s (0-%d): %s", prompt, max_value, input_buffer);
                refresh();
            }
        } else if (ch >= '0' && ch <= '9' && buffer_pos < 10) {
            // Digit pressed and buffer not full
            input_buffer[buffer_pos] = ch;
            buffer_pos++;
            input_buffer[buffer_pos] = '\0';
            // Redraw prompt and current input
            mvprintw(input_y, 0, "                                                                                ");
            mvprintw(input_y, 0, "%s (0-%d): %s", prompt, max_value, input_buffer);
            refresh();
        } else if (ch == 27) { // ESC key
            // Cancel input
            timeout(RESET_TIMEOUT_MS);
            return -1;
        }
    }
    
    timeout(RESET_TIMEOUT_MS); // Reset timeout
    
    // Parse the input
    if (buffer_pos == 0) {
        return 0; // Empty input defaults to 0
    }
    
    int result = atoi(input_buffer);
    if (result < 0 || result > max_value) {
        mvprintw(LINES - 1, 0, "ERROR: Input %d out of range (0-%d)", result, max_value);
        refresh();
        return -1; // Invalid range
    }
    
    return result;
}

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
                    
                    // Validate input before sending
                    validation_result result = validate_choose_move_input(action, current_game_state);
                    if (result.is_valid) {
                        send_data(&action, sizeof(action));
                        // Clear any previous error messages
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        // Show error message and don't send invalid input
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                }
                break;
                
            case USE_ATK:
            case USE_DEF:
            case USE_MOV:
                // Handle card use states
                if (ch >= '0' && ch <= '9') {
                    int card_idx;
                    int hand_size = current_game_state->players[0].hand.SIZE;
                    
                    // For single digit that's valid, use it directly
                    if (ch == '0') {
                        card_idx = 0; // Stop using cards
                    } else if (hand_size <= 9) {
                        card_idx = ch - '0'; // Single digit for small hands
                    } else {
                        // For larger hands, need multi-digit input
                        const char* state_name = (current_game_state->status == USE_ATK) ? "Attack card" :
                                                (current_game_state->status == USE_DEF) ? "Defense card" : "Move card";
                        card_idx = get_multi_digit_input(state_name, hand_size);
                        if (card_idx == -1) {
                            break; // User cancelled
                        }
                    }
                    
                    // Validate input before sending
                    validation_result result = validate_card_index_input(card_idx, current_game_state, current_game_state->status);
                    if (result.is_valid) {
                        send_data(&card_idx, sizeof(card_idx));
                        // Clear any previous error messages
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        // Show error message and don't send invalid input
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                } else if (ch == '\n' || ch == '\r') {
                    // Enter key for multi-digit input when hand size > 9
                    int hand_size = current_game_state->players[0].hand.SIZE;
                    if (hand_size > 9) {
                        const char* state_name = (current_game_state->status == USE_ATK) ? "Attack card" :
                                                (current_game_state->status == USE_DEF) ? "Defense card" : "Move card";
                        int card_idx = get_multi_digit_input(state_name, hand_size);
                        if (card_idx != -1) {
                            validation_result result = validate_card_index_input(card_idx, current_game_state, current_game_state->status);
                            if (result.is_valid) {
                                send_data(&card_idx, sizeof(card_idx));
                                mvprintw(LINES - 1, 0, "                                                              ");
                            } else {
                                mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                                refresh();
                            }
                        }
                    }
                }
                break;
                
            case BUY_CARD_TYPE:
                // Handle buying card
                if ((ch >= '0' && ch <= '9') || ch == '-') {
                    int card_type;
                    if (ch == '-') {
                        // Handle skill card types (-1, -2, -3)
                        mvprintw(LINES - 2, 0, "Enter skill type (1-3): ");
                        refresh();
                        char skill_type = getch();
                        if (skill_type >= '1' && skill_type <= '3') {
                            card_type = -(skill_type - '0');
                        } else {
                            mvprintw(LINES - 1, 0, "ERROR: Invalid skill type");
                            refresh();
                            break;
                        }
                    } else {
                        // Handle basic card types (0-9, where 0 is cancel)
                        card_type = ch - '0';
                    }
                    
                    // Validate input before sending
                    validation_result result = validate_buy_card_input(card_type, current_game_state);
                    if (result.is_valid) {
                        send_data(&card_type, sizeof(card_type));
                        // Clear any previous error messages
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        // Show error message and don't send invalid input
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                }
                break;
                
            case CHOOSE_MOVING_DIR:
                if (ch == '0' || ch == '1') {
                    int8_t direction = ch - '0';
                    
                    // Validate input before sending
                    validation_result result = validate_direction_input(direction, current_game_state);
                    if (result.is_valid) {
                        send_data(&direction, sizeof(direction));
                        // Clear any previous error messages
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        // Show error message and don't send invalid input
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                }
                break;
                
            case USE_SKILL:
                if (ch >= '0' && ch <= '9') {
                    int card_idx;
                    int total_skills = current_game_state->players[0].attackSkill.SIZE + 
                                     current_game_state->players[0].defenseSkill.SIZE + 
                                     current_game_state->players[0].moveSkill.SIZE;
                    
                    if (ch == '0') {
                        card_idx = 0; // Cancel or stop
                    } else if (total_skills <= 9) {
                        card_idx = ch - '0'; // Single digit for small skill decks
                    } else {
                        // For larger skill decks, need multi-digit input
                        card_idx = get_multi_digit_input("Skill card", total_skills);
                        if (card_idx == -1) {
                            break; // User cancelled
                        }
                    }
                    
                    // Basic validation for card index
                    if (card_idx == 0 || card_idx <= total_skills) {
                        send_data(&card_idx, sizeof(card_idx));
                        // Clear any previous error messages
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid skill card index");
                        refresh();
                    }
                } else if (ch == '\n' || ch == '\r') {
                    // Enter key for multi-digit input when skill count > 9
                    int total_skills = current_game_state->players[0].attackSkill.SIZE + 
                                     current_game_state->players[0].defenseSkill.SIZE + 
                                     current_game_state->players[0].moveSkill.SIZE;
                    if (total_skills > 9) {
                        int card_idx = get_multi_digit_input("Skill card", total_skills);
                        if (card_idx != -1 && (card_idx == 0 || card_idx <= total_skills)) {
                            send_data(&card_idx, sizeof(card_idx));
                            mvprintw(LINES - 1, 0, "                                                              ");
                        } else if (card_idx != -1) {
                            mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                            refresh();
                        }
                    }
                }
                break;
                
            case REMOVE_HG:
                // Handle Focus (Remove card) state
                if (ch == '0') {
                    // Cancel focus
                    int action = 0;
                    validation_result result = validate_focus_input(action, current_game_state);
                    if (result.is_valid) {
                        send_data(&action, sizeof(action));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                } else if (ch >= '1' && ch <= '9') {
                    // Remove from hand (positive index)
                    int card_idx;
                    int hand_size = current_game_state->players[0].hand.SIZE;
                    
                    if (hand_size <= 9) {
                        card_idx = ch - '0'; // Single digit for small hands
                    } else {
                        // For larger hands, need multi-digit input
                        card_idx = get_multi_digit_input("Hand card to focus", hand_size);
                        if (card_idx == -1) {
                            break; // User cancelled
                        }
                    }
                    
                    validation_result result = validate_focus_input(card_idx, current_game_state);
                    if (result.is_valid) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                } else if (ch == '-') {
                    // Handle negative input for graveyard removal
                    int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                    int grave_idx;
                    
                    if (graveyard_size <= 9) {
                        mvprintw(LINES - 2, 0, "Enter graveyard card index (1-%d): ", graveyard_size);
                        refresh();
                        timeout(GRAVEYARD_INPUT_TIMEOUT_MS);
                        int grave_ch = getch();
                        timeout(RESET_TIMEOUT_MS);
                        if (grave_ch >= '1' && grave_ch <= '9') {
                            grave_idx = -(grave_ch - '0'); // Make negative
                        } else {
                            mvprintw(LINES - 1, 0, "ERROR: Invalid graveyard index");
                            refresh();
                            break;
                        }
                    } else {
                        // For larger graveyards, use multi-digit input
                        int positive_idx = get_multi_digit_input("Graveyard card to focus", graveyard_size);
                        if (positive_idx == -1) {
                            break; // User cancelled
                        }
                        grave_idx = -positive_idx; // Make negative
                    }
                    
                    validation_result result = validate_focus_input(grave_idx, current_game_state);
                    if (result.is_valid) {
                        send_data(&grave_idx, sizeof(grave_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                        refresh();
                    }
                } else if (ch == '\n' || ch == '\r') {
                    // Enter key for multi-digit input when hand size > 9
                    int hand_size = current_game_state->players[0].hand.SIZE;
                    if (hand_size > 9) {
                        int card_idx = get_multi_digit_input("Hand card to focus", hand_size);
                        if (card_idx != -1) {
                            validation_result result = validate_focus_input(card_idx, current_game_state);
                            if (result.is_valid) {
                                send_data(&card_idx, sizeof(card_idx));
                                mvprintw(LINES - 1, 0, "                                                              ");
                            } else {
                                mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                                refresh();
                            }
                        }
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

// Initialize card selection state
void init_card_selection_state(card_selection_state_t *card_selection) {
    card_selection->card_selection_mode = false;
    card_selection->selected_hand_index = 0;
    card_selection->card_state = CHOOSE_MOVE;
    card_selection->preview_mode = false;
}

// Process card selection input
void process_card_selection_input(int key, game *current_game_state, card_selection_state_t *card_selection) {
    if (!current_game_state || !card_selection) return;
    
    int hand_size = current_game_state->players[0].hand.SIZE;
    if (hand_size == 0) {
        // No cards to select, exit card selection mode
        card_selection->card_selection_mode = false;
        return;
    }
    
    switch (key) {
        case KEY_LEFT:
            // Move to previous card
            if (card_selection->selected_hand_index > 0) {
                card_selection->selected_hand_index--;
            } else {
                // Wrap around to last card
                card_selection->selected_hand_index = hand_size - 1;
            }
            break;
            
        case KEY_RIGHT:
            // Move to next card
            if (card_selection->selected_hand_index < hand_size - 1) {
                card_selection->selected_hand_index++;
            } else {
                // Wrap around to first card
                card_selection->selected_hand_index = 0;
            }
            break;
            
        case KEY_UP:
        case KEY_DOWN:
            // Cycle through card selection (same as left/right for now)
            if (key == KEY_UP) {
                if (card_selection->selected_hand_index > 0) {
                    card_selection->selected_hand_index--;
                } else {
                    card_selection->selected_hand_index = hand_size - 1;
                }
            } else {
                if (card_selection->selected_hand_index < hand_size - 1) {
                    card_selection->selected_hand_index++;
                } else {
                    card_selection->selected_hand_index = 0;
                }
            }
            break;
            
        case '\n':
        case '\r':
        case ' ':
            // Select the card
            {
                int card_idx = card_selection->selected_hand_index + 1; // Convert to 1-based index
                
                // Validate the card selection
                validation_result result = validate_card_index_input(card_idx, current_game_state, card_selection->card_state);
                if (result.is_valid) {
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                    
                    // Stay in card selection mode to allow multiple card plays
                    // User can press ESC to exit or press 0 to stop
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                    refresh();
                }
            }
            break;
            
        case '0':
            // Stop using cards (equivalent to pressing 0 in old system)
            {
                int stop_action = 0;
                validation_result result = validate_card_index_input(stop_action, current_game_state, card_selection->card_state);
                if (result.is_valid) {
                    send_data(&stop_action, sizeof(stop_action));
                    mvprintw(LINES - 1, 0, "                                                              ");
                    card_selection->card_selection_mode = false;
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
                    refresh();
                }
            }
            break;
            
        case 27: // ESC key
            // Exit card selection mode
            card_selection->card_selection_mode = false;
            break;
            
        default:
            // Ignore other keys
            break;
    }
}

// Process card selection when in navigation mode
void process_card_selection_from_navigation(game *current_game_state, selection_state_t *selection) {
    if (!current_game_state || !selection) return;
    
    if (selection->highlighted_box != BOX_PLAYER_HAND && 
        selection->highlighted_box != BOX_PLAYER_ATTACK_SKILLS &&
        selection->highlighted_box != BOX_PLAYER_DEFENSE_SKILLS &&
        selection->highlighted_box != BOX_PLAYER_MOVE_SKILLS ) {
        return;
    }

    player* current_player = &current_game_state->players[0];
    if (current_player->hand.SIZE == 0) return;
    
    // Get the highlighted card index (convert from navigation card index to 1-based game index)
    int card_idx = selection->highlighted_card_index + 1;
    
    // Validate the card selection
    validation_result result = validate_card_index_input(card_idx, current_game_state, current_game_state->status);
    if (result.is_valid) {
        send_data(&card_idx, sizeof(card_idx));
        mvprintw(LINES - 1, 0, "                                                              ");
    } else {
        mvprintw(LINES - 1, 0, "ERROR: %s", result.error_message);
        refresh();
    }
}
