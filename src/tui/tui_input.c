#include "tui.h"
#include "tui_validation.h"
#include "../Interface/interface.h"
#include "../util/card_data.h"
#include <unistd.h>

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

// Process game state specific input (core game logic)
void process_game_state_input(int ch, game *current_game_state) {
    if (current_game_state->now_turn_player_id != 0) {
        return; // Not player's turn
    }
    
    switch (current_game_state->status) {
        case CHOOSE_MOVE:
            if (ch >= '0' && ch <= '9') {
                int action = ch - '0';
                
                // DEBUG: Log the input conversion
                log_tui("DEBUG: Input char='%c', converted action=%d", ch, action);
                refresh();
                
                // Special handling for action 1 (might be start of 10)
                if (action == 1) {
                    mvprintw(LINES - 2, 0, "Action 1 (Attack) or 10 (End Turn)? Press 0 for 10, Enter for 1: ");
                    refresh();
                    usleep(500000); // Wait 0.5 seconds to show prompt
                    
                    timeout(TIMEOUT_DURATION_MS);
                    int next_ch = getch();
                    timeout(RESET_TIMEOUT_MS);
                    
                    if (next_ch == '0') {
                        action = 10;
                        mvprintw(LINES - 2, 0, "Ending turn...                                                ");
                    } else {
                        action = 1;
                        mvprintw(LINES - 2, 0, "Using attack cards...                                         ");
                    }
                    refresh();
                }
                
                validation_result result = validate_choose_move_input(action, current_game_state);
                if (result.is_valid) {
                    // DEBUG: Log what we're sending
                    log_tui("DEBUG: Sending action=%d to engine", action);
                    refresh();
                    send_data(&action, sizeof(action));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    clear();
                    mvprintw(LINES /2, 0, "ERROR: %s", result.error_message);
                    refresh();
                    usleep(500000); // Wait 0.5 seconds to show error
                }
            }
            break;
            
        case BUY_CARD_TYPE:
            if ((ch >= '0' && ch <= '9') || ch == '-') {
                int card_type;
                if (ch == '-') {
                    // Handle skill card types (-1, -2, -3)
                    mvprintw(LINES - 2, 0, "Enter skill type (1:ATK, 2:DEF, 3:MOV): ");
                    refresh();
                    timeout(TIMEOUT_DURATION_MS);
                    char skill_type = getch();
                    timeout(RESET_TIMEOUT_MS);
                    if (skill_type >= '1' && skill_type <= '3') {
                        card_type = -(skill_type - '0');
                        log_tui("BUY_CARD_TYPE: Selected skill type %d", card_type);
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid skill type");
                        refresh();
                        break;
                    }
                } else {
                    // Handle basic card types (0-9, where 0 is cancel)
                    card_type = ch - '0';
                    if (card_type == 0) {
                        log_tui("BUY_CARD_TYPE: Cancelled purchase");
                    } else {
                        log_tui("BUY_CARD_TYPE: Selected basic card type %d", card_type);
                    }
                }
                
                send_data(&card_type, sizeof(card_type));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHOOSE_MOVING_DIR:
            if (ch == '0' || ch == '1') {
                int8_t direction = ch - '0';
                
                validation_result result = validate_direction_input(direction, current_game_state);
                if (result.is_valid) {
                    send_data(&direction, sizeof(direction));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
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
                    card_idx = 0;
                } else {
                    card_idx = ch - '0';
                }
                
                // else if (total_skills <= 9) {
                //     card_idx = ch - '0';
                // } else {
                //     card_idx = get_multi_digit_input("Skill card", total_skills);
                //     if (card_idx == -1) {
                //         break;
                //     }
                    
                // }
                
                if (card_idx == 0 || card_idx <= total_skills) {
                    log_tui("USE_SKILL: Selected skill card index %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                    refresh();
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid skill card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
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
            
        case USE_ATK:
            if (ch == 27) { // ESC key - stop using attack cards
                int32_t stop_action = 0;
                log_tui("ESC: Sending stop action (0) to engine for USE_ATK");
                send_data(&stop_action, sizeof(stop_action));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size == 0) {
                    mvprintw(LINES - 1, 0, "ERROR: No cards in hand");
                    refresh();
                    break;
                }
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Attack card", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("Selected card index: %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Attack card", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case USE_DEF:
            if (ch == 27) { // ESC key - stop using defense cards
                int32_t stop_action = 0;
                log_tui("ESC: Sending stop action (0) to engine for USE_DEF");
                send_data(&stop_action, sizeof(stop_action));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size == 0) {
                    mvprintw(LINES - 1, 0, "ERROR: No cards in hand");
                    refresh();
                    break;
                }
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Defense card", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("Selected card index: %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Defense card", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case USE_MOV:
            if (ch == 27) { // ESC key - stop using move cards
                int32_t stop_action = 0;
                log_tui("ESC: Sending stop action (0) to engine for USE_MOV");
                send_data(&stop_action, sizeof(stop_action));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size == 0) {
                    mvprintw(LINES - 1, 0, "ERROR: No cards in hand");
                    refresh();
                    break;
                }
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Move card", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("Selected card index: %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Move card", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
                
        case REMOVE_HG:
            if (ch == '0') {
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
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Hand card to focus", hand_size);
                    if (card_idx == -1) {
                        break;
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
                int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                int grave_idx;
                
                if (graveyard_size <= 9) {
                    mvprintw(LINES - 2, 0, "Enter graveyard card index (1-%d): ", graveyard_size);
                    refresh();
                    timeout(GRAVEYARD_INPUT_TIMEOUT_MS);
                    int grave_ch = getch();
                    timeout(RESET_TIMEOUT_MS);
                    if (grave_ch >= '1' && grave_ch <= '9') {
                        grave_idx = -(grave_ch - '0');
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid graveyard index");
                        refresh();
                        break;
                    }
                } else {
                    int positive_idx = get_multi_digit_input("Graveyard card to focus", graveyard_size);
                    if (positive_idx == -1) {
                        break;
                    }
                    grave_idx = -positive_idx;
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
            
        case USE_METAMORPHOSIS:
            if ((ch >= '0' && ch <= '9') || ch == '\n' || ch == '\r') {
                int meta_idx;
                int meta_count = current_game_state->players[0].metamorphosis.SIZE;
                
                if (ch >= '0' && ch <= '9') {
                    if (ch == '0') {
                        meta_idx = 0; // Cancel
                        log_tui("USE_METAMORPHOSIS: Cancelled");
                    } else if (meta_count <= 9) {
                        meta_idx = (ch - '0') - 1; // Convert to 0-based
                        log_tui("USE_METAMORPHOSIS: Selected metamorphosis %d (0-based)", meta_idx);
                    } else {
                        meta_idx = get_multi_digit_input("Metamorphosis card", meta_count) - 1; // Convert to 0-based
                        if (meta_idx == -2) { // get_multi_digit_input returns -1, so -1-1 = -2
                            break;
                        }
                        log_tui("USE_METAMORPHOSIS: Selected metamorphosis %d (0-based)", meta_idx);
                    }
                } else { // Enter key
                    if (meta_count > 9) {
                        meta_idx = get_multi_digit_input("Metamorphosis card", meta_count) - 1; // Convert to 0-based
                        if (meta_idx == -2) {
                            break;
                        }
                        log_tui("USE_METAMORPHOSIS: Selected metamorphosis %d (0-based)", meta_idx);
                    } else {
                        break; // No need for enter key if <= 9 cards
                    }
                }
                
                if (meta_idx >= 0 && meta_idx < meta_count) {
                    send_data(&meta_idx, sizeof(meta_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else if (meta_idx == 0) {
                    send_data(&meta_idx, sizeof(meta_idx)); // Send cancel
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid metamorphosis index");
                    refresh();
                }
            }
            break;
            
        case CHOOSE_IDENTITY:
            if (ch >= '1' && ch <= '3') {
                int8_t identity = ch - '0';
                log_tui("CHOOSE_IDENTITY: Selected identity %d", identity);
                send_data(&identity, sizeof(identity));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHANGE_IDENTITY:
            if (ch == '0' || ch == '1') {
                int8_t change = ch - '0';
                log_tui("CHANGE_IDENTITY: %s", change ? "Yes" : "No");
                send_data(&change, sizeof(change));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case GET_KI:
            if (ch >= '0' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (ch == '0') {
                    card_idx = 0;
                    log_tui("GET_KI: Not using any card");
                } else if (hand_size <= 9) {
                    card_idx = ch - '0';
                    log_tui("GET_KI: Selected hand card %d", card_idx);
                } else {
                    card_idx = get_multi_digit_input("Hand card for KI", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                    log_tui("GET_KI: Selected hand card %d", card_idx);
                }
                
                send_data(&card_idx, sizeof(card_idx));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Hand card for KI", hand_size);
                    if (card_idx != -1) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case SPEND_KI_FOR_ATK:
        case SPEND_KI_FOR_DRAW:
        case SPEND_KI_FOR_MOV:
            if (ch >= '0' && ch <= '9') {
                int ki_amount;
                int max_ki = current_game_state->players[0].mulan.KI_TOKEN;
                
                if (max_ki <= 9) {
                    ki_amount = ch - '0';
                } else {
                    ki_amount = get_multi_digit_input("KI tokens to spend", max_ki);
                    if (ki_amount == -1) {
                        break;
                    }
                }
                
                if (ki_amount <= max_ki) {
                    log_tui("SPEND_KI: Using %d KI tokens", ki_amount);
                    send_data(&ki_amount, sizeof(ki_amount));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Not enough KI tokens (have %d)", max_ki);
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int max_ki = current_game_state->players[0].mulan.KI_TOKEN;
                if (max_ki > 9) {
                    int ki_amount = get_multi_digit_input("KI tokens to spend", max_ki);
                    if (ki_amount != -1 && ki_amount <= max_ki) {
                        send_data(&ki_amount, sizeof(ki_amount));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    } else if (ki_amount > max_ki) {
                        mvprintw(LINES - 1, 0, "ERROR: Not enough KI tokens");
                        refresh();
                    }
                }
            }
            break;
            
        case USE_AWAKEN_TOKEN:
            if (ch >= '0' && ch <= '3') {
                int8_t tokens = ch - '0';
                int max_tokens = current_game_state->players[0].sleepingBeauty.AWAKEN_TOKEN;
                
                if (tokens <= max_tokens) {
                    log_tui("USE_AWAKEN_TOKEN: Using %d tokens", tokens);
                    send_data(&tokens, sizeof(tokens));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Not enough awaken tokens (have %d)", max_tokens);
                    refresh();
                }
            }
            break;
            
        case LOST_LIFE_FOR_USESKILL:
            if (ch == '0' || ch == '2' || ch == '4' || ch == '6') {
                int8_t life_loss = ch - '0';
                log_tui("LOST_LIFE_FOR_USESKILL: Losing %d life", life_loss);
                send_data(&life_loss, sizeof(life_loss));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case RECYCLE_CARD:
            if (ch >= '0' && ch <= '9') {
                int card_idx;
                int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                
                if (ch == '0') {
                    card_idx = 0;
                    log_tui("RECYCLE_CARD: Not triggering");
                } else if (graveyard_size <= 9) {
                    card_idx = ch - '0';
                    log_tui("RECYCLE_CARD: Selected graveyard card %d", card_idx);
                } else {
                    card_idx = get_multi_digit_input("Graveyard card to recycle", graveyard_size);
                    if (card_idx == -1) {
                        break;
                    }
                    log_tui("RECYCLE_CARD: Selected graveyard card %d", card_idx);
                }
                
                send_data(&card_idx, sizeof(card_idx));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '\n' || ch == '\r') {
                int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                if (graveyard_size > 9) {
                    int card_idx = get_multi_digit_input("Graveyard card to recycle", graveyard_size);
                    if (card_idx != -1) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case CHOOSE_TENTACLE_LOCATION:
            if (ch >= '1' && ch <= '9') {
                int32_t location = ch - '0';
                log_tui("CHOOSE_TENTACLE_LOCATION: Selected location %d", location);
                send_data(&location, sizeof(location));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case MOVE_TO_TANTACLE:
            if (ch >= '1' && ch <= '9') {
                int32_t location = ch - '0';
                log_tui("MOVE_TO_TANTACLE: Moving to location %d", location);
                send_data(&location, sizeof(location));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHOOSE_TANTACLE:
            if (ch >= '1' && ch <= '9') {
                int tentacle_count = current_game_state->tentacle_TOKEN_locate.SIZE;
                int tentacle_idx = ch - '0';
                
                if (tentacle_idx <= tentacle_count) {
                    log_tui("CHOOSE_TANTACLE: Selected tentacle %d", tentacle_idx);
                    send_data(&tentacle_idx, sizeof(tentacle_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid tentacle index");
                    refresh();
                }
            }
            break;
            
        case MOVE_TANTACLE:
            if (ch >= '1' && ch <= '9') {
                int32_t new_location = ch - '0';
                log_tui("MOVE_TANTACLE: Moving tentacle to location %d", new_location);
                send_data(&new_location, sizeof(new_location));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case DROPCARD_MOVE_TANTACLE:
            if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Hand card to drop", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("DROPCARD_MOVE_TANTACLE: Dropping card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Hand card to drop", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case CHOOSECARDS:
            if (ch >= '1' && ch <= '9') {
                int card_count = current_game_state->nowShowingCards.SIZE;
                int card_choice = ch - '0';
                
                if (card_choice <= card_count) {
                    int32_t card_id = current_game_state->nowShowingCards.array[card_choice - 1];
                    log_tui("CHOOSECARDS: Selected card ID %d", card_id);
                    send_data(&card_id, sizeof(card_id));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card choice");
                    refresh();
                }
            }
            break;
            
        case TAKE_TO_HAND:
            if (ch == '0' || ch == '1') {
                int8_t take_to_hand = ch - '0';
                log_tui("TAKE_TO_HAND: %s", take_to_hand ? "Take to hand" : "Put to graveyard");
                send_data(&take_to_hand, sizeof(take_to_hand));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHOOSE_MOVE_DIS:
            if (ch >= '1' && ch <= '9') {
                int8_t distance = ch - '0';
                log_tui("CHOOSE_MOVE_DIS: Moving distance %d", distance);
                send_data(&distance, sizeof(distance));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case SEND_CARD:
            if (ch == '0') {
                int32_t stop_sending = 0;
                log_tui("SEND_CARD: Stop sending cards");
                send_data(&stop_sending, sizeof(stop_sending));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Hand card to send", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("SEND_CARD: Sending hand card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '-') {
                int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                int grave_idx;
                
                if (graveyard_size <= 9) {
                    mvprintw(LINES - 2, 0, "Enter graveyard card index (1-%d): ", graveyard_size);
                    refresh();
                    timeout(GRAVEYARD_INPUT_TIMEOUT_MS);
                    int grave_ch = getch();
                    timeout(RESET_TIMEOUT_MS);
                    if (grave_ch >= '1' && grave_ch <= '9') {
                        grave_idx = -(grave_ch - '0');
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid graveyard index");
                        refresh();
                        break;
                    }
                } else {
                    int positive_idx = get_multi_digit_input("Graveyard card to send", graveyard_size);
                    if (positive_idx == -1) {
                        break;
                    }
                    grave_idx = -positive_idx;
                }
                
                log_tui("SEND_CARD: Sending graveyard card %d", grave_idx);
                send_data(&grave_idx, sizeof(grave_idx));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Hand card to send", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case DROP_ONE_DRAW_ONE:
            if (ch == '0') {
                int32_t no_drop = 0;
                log_tui("DROP_ONE_DRAW_ONE: Not dropping any card");
                send_data(&no_drop, sizeof(no_drop));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Hand card to drop", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("DROP_ONE_DRAW_ONE: Dropping card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Hand card to drop", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case PUT_TO_ANOTHER_SIDE:
            if (ch == '0' || ch == '1') {
                int8_t move_to_side = ch - '0';
                log_tui("PUT_TO_ANOTHER_SIDE: %s", move_to_side ? "Move to another side" : "Stay");
                send_data(&move_to_side, sizeof(move_to_side));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHOOSE_MOVE_NEARBY:
            if (ch == '0') {
                int8_t no_move = 0;
                log_tui("CHOOSE_MOVE_NEARBY: No move");
                send_data(&no_move, sizeof(no_move));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '1') {
                int8_t move_right = 1;
                log_tui("CHOOSE_MOVE_NEARBY: Move right");
                send_data(&move_right, sizeof(move_right));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '-') {
                mvprintw(LINES - 2, 0, "Enter 1 for left move: ");
                refresh();
                timeout(TIMEOUT_DURATION_MS);
                int move_ch = getch();
                timeout(RESET_TIMEOUT_MS);
                if (move_ch == '1') {
                    int8_t move_left = -1;
                    log_tui("CHOOSE_MOVE_NEARBY: Move left");
                    send_data(&move_left, sizeof(move_left));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid move direction");
                    refresh();
                }
            }
            break;
            
        case KEEP_OR_BACK:
            if (ch == '0' || ch == '1') {
                int8_t keep_card = ch - '0';
                log_tui("KEEP_OR_BACK: %s", keep_card ? "Keep card" : "Drop card");
                send_data(&keep_card, sizeof(keep_card));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case LOST_LIFE_FOR_REMOVECARD:
            if (ch == '0' || ch == '1') {
                int8_t lose_life = ch - '0';
                log_tui("LOST_LIFE_FOR_REMOVECARD: %s", lose_life ? "Lose life" : "Don't lose life");
                send_data(&lose_life, sizeof(lose_life));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case KAGUYA_MOVE_TARGET:
            if (ch >= '1' && ch <= '9') {
                int8_t distance = ch - '0';
                mvprintw(LINES - 2, 0, "Direction: L for left, R for right: ");
                refresh();
                timeout(TIMEOUT_DURATION_MS);
                int dir_ch = getch();
                timeout(RESET_TIMEOUT_MS);
                
                if (dir_ch == 'L' || dir_ch == 'l') {
                    int8_t move_value = -distance;
                    log_tui("KAGUYA_MOVE_TARGET: Moving left %d", distance);
                    send_data(&move_value, sizeof(move_value));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else if (dir_ch == 'R' || dir_ch == 'r') {
                    int8_t move_value = distance;
                    log_tui("KAGUYA_MOVE_TARGET: Moving right %d", distance);
                    send_data(&move_value, sizeof(move_value));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid direction");
                    refresh();
                }
            }
            break;
            
        case CHOOSE_SPECIAL_CARD:
            if (ch >= '1' && ch <= '9') {
                int special_count = current_game_state->players[0].specialDeck.SIZE;
                int card_choice = ch - '0';
                
                if (card_choice <= special_count) {
                    int32_t card_id = current_game_state->players[0].specialDeck.array[card_choice - 1];
                    log_tui("CHOOSE_SPECIAL_CARD: Selected special card ID %d", card_id);
                    send_data(&card_id, sizeof(card_id));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid special card choice");
                    refresh();
                }
            }
            break;
            
        case APPEND_DESTINY_TOKEN:
            if ((ch >= '1' && ch <= '9') || ch == '-') {
                int32_t token_type;
                if (ch == '-') {
                    mvprintw(LINES - 2, 0, "Enter skill type (1:ATK, 2:DEF, 3:MOV): ");
                    refresh();
                    timeout(TIMEOUT_DURATION_MS);
                    char skill_type = getch();
                    timeout(RESET_TIMEOUT_MS);
                    if (skill_type >= '1' && skill_type <= '3') {
                        token_type = -(skill_type - '0');
                        log_tui("APPEND_DESTINY_TOKEN: Skill type %d", token_type);
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid skill type");
                        refresh();
                        break;
                    }
                } else {
                    token_type = ch - '0';
                    log_tui("APPEND_DESTINY_TOKEN: Basic type %d", token_type);
                }
                
                send_data(&token_type, sizeof(token_type));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case SET_TARGET_LOCATE_TO_NEARBY:
            if (ch >= '1' && ch <= '9') {
                int32_t location = ch - '0';
                log_tui("SET_TARGET_LOCATE_TO_NEARBY: Location %d", location);
                send_data(&location, sizeof(location));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case DROP_H:
            if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Hand card to drop", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("DROP_H: Dropping hand card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Hand card to drop", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case USE_POSION:
            if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Poison card", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("USE_POSION: Using poison card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Poison card", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case TRIGGER_COMBO:
            if (ch == '0' || ch == '1') {
                int8_t trigger = ch - '0';
                log_tui("TRIGGER_COMBO: %s", trigger ? "YES" : "NO");
                send_data(&trigger, sizeof(trigger));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case USEBASIC:
            if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Basic card", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("USEBASIC: Using basic card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Basic card", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case KNOCKBACK:
        case MOVE_TARGET:
        case PUT_TARGET_POSITION:
        case SPEND_ENERGY:
        case SPEND_LIFE:
        case RECYCLE_MATCH:
        case SPEND_COMBO:
            if (ch >= '0' && ch <= '9') {
                int32_t value;
                
                if (ch == '0') {
                    value = 0;
                } else {
                    value = ch - '0';
                }
                
                log_tui("State %s: Value %d", get_state_name(current_game_state->status), value);
                send_data(&value, sizeof(value));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '\n' || ch == '\r') {
                int value = get_multi_digit_input("Enter value", 999);
                if (value != -1) {
                    send_data(&value, sizeof(value));
                    mvprintw(LINES - 1, 0, "                                                              ");
                }
            }
            break;
            
        case SHUFFLE_POSION_TO_DECK:
            if (ch == '0' || ch == '1') {
                int8_t shuffle = ch - '0';
                log_tui("SHUFFLE_POSION_TO_DECK: %s", shuffle ? "Shuffle to deck" : "Put to graveyard");
                send_data(&shuffle, sizeof(shuffle));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHOOSE_CARD_BACK:
            if (ch == '0') {
                int32_t cancel = 0;
                log_tui("CHOOSE_CARD_BACK: Cancel");
                send_data(&cancel, sizeof(cancel));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                
                if (graveyard_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Graveyard card", graveyard_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= graveyard_size) {
                    log_tui("CHOOSE_CARD_BACK: Shuffling graveyard card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid graveyard index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int graveyard_size = current_game_state->players[0].graveyard.SIZE;
                if (graveyard_size > 9) {
                    int card_idx = get_multi_digit_input("Graveyard card", graveyard_size);
                    if (card_idx != -1 && card_idx <= graveyard_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case SLEEP_ATK_HERTSELF:
            if (ch >= '1' && ch <= '9') {
                int32_t self_damage = ch - '0';
                log_tui("SLEEP_ATK_HERTSELF: Self damage %d", self_damage);
                send_data(&self_damage, sizeof(self_damage));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case DROP_CARD:
            if (ch == '0') {
                int32_t end_drop = 0;
                log_tui("DROP_CARD: End dropping");
                send_data(&end_drop, sizeof(end_drop));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch >= '1' && ch <= '9') {
                int card_idx;
                int hand_size = current_game_state->players[0].hand.SIZE;
                
                if (hand_size <= 9) {
                    card_idx = ch - '0';
                } else {
                    card_idx = get_multi_digit_input("Card to drop/save", hand_size);
                    if (card_idx == -1) {
                        break;
                    }
                }
                
                if (card_idx <= hand_size) {
                    log_tui("DROP_CARD: Card %d", card_idx);
                    send_data(&card_idx, sizeof(card_idx));
                    mvprintw(LINES - 1, 0, "                                                              ");
                } else {
                    mvprintw(LINES - 1, 0, "ERROR: Invalid card index");
                    refresh();
                }
            } else if (ch == '\n' || ch == '\r') {
                int hand_size = current_game_state->players[0].hand.SIZE;
                if (hand_size > 9) {
                    int card_idx = get_multi_digit_input("Card to drop/save", hand_size);
                    if (card_idx != -1 && card_idx <= hand_size) {
                        send_data(&card_idx, sizeof(card_idx));
                        mvprintw(LINES - 1, 0, "                                                              ");
                    }
                }
            }
            break;
            
        case FLIP_TOKEN_TO_RED:
            if ((ch >= '1' && ch <= '9') || ch == '-' || ch == '0') {
                int8_t token_type;
                if (ch == '0') {
                    token_type = 0;
                    log_tui("FLIP_TOKEN_TO_RED: Not flipping");
                } else if (ch == '-') {
                    mvprintw(LINES - 2, 0, "Enter skill type (1:ATK, 2:DEF, 3:MOV): ");
                    refresh();
                    timeout(TIMEOUT_DURATION_MS);
                    char skill_type = getch();
                    timeout(RESET_TIMEOUT_MS);
                    if (skill_type >= '1' && skill_type <= '3') {
                        token_type = -(skill_type - '0');
                        log_tui("FLIP_TOKEN_TO_RED: Skill type %d", token_type);
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid skill type");
                        refresh();
                        break;
                    }
                } else {
                    token_type = ch - '0';
                    log_tui("FLIP_TOKEN_TO_RED: Basic type %d", token_type);
                }
                
                send_data(&token_type, sizeof(token_type));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case CHOOSE_TOKEN:
            if (ch >= '1' && ch <= '9') {
                int8_t token_idx = ch - '0';
                log_tui("CHOOSE_TOKEN: Token index %d", token_idx);
                send_data(&token_idx, sizeof(token_idx));
                mvprintw(LINES - 1, 0, "                                                              ");
            } else if (ch == '-') {
                mvprintw(LINES - 2, 0, "Enter 1 to give up: ");
                refresh();
                timeout(TIMEOUT_DURATION_MS);
                int give_up = getch();
                timeout(RESET_TIMEOUT_MS);
                if (give_up == '1') {
                    int8_t give_up_token = -1;
                    log_tui("CHOOSE_TOKEN: Give up");
                    send_data(&give_up_token, sizeof(give_up_token));
                    mvprintw(LINES - 1, 0, "                                                              ");
                }
            }
            break;
            
        case TOKEN_GOAL:
            if ((ch >= '1' && ch <= '9') || ch == '-') {
                int8_t goal_location;
                if (ch == '-') {
                    mvprintw(LINES - 2, 0, "Enter skill type (1:ATK, 2:DEF, 3:MOV): ");
                    refresh();
                    timeout(TIMEOUT_DURATION_MS);
                    char skill_type = getch();
                    timeout(RESET_TIMEOUT_MS);
                    if (skill_type >= '1' && skill_type <= '3') {
                        goal_location = -(skill_type - '0');
                        log_tui("TOKEN_GOAL: Skill location %d", goal_location);
                    } else {
                        mvprintw(LINES - 1, 0, "ERROR: Invalid skill type");
                        refresh();
                        break;
                    }
                } else {
                    goal_location = ch - '0';
                    log_tui("TOKEN_GOAL: Basic location %d", goal_location);
                }
                
                send_data(&goal_location, sizeof(goal_location));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
            
        case GET_ULTRA:
            if (ch >= '1' && ch <= '9') {
                int8_t special_choice = ch - '0';
                log_tui("GET_ULTRA: Special card choice %d", special_choice);
                send_data(&special_choice, sizeof(special_choice));
                mvprintw(LINES - 1, 0, "                                                              ");
            }
            break;
                
        default:
            mvprintw(LINES - 2, 0, "Current state input handling not yet implemented");
            refresh();
            break;
    }
}

