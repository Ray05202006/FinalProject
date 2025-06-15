#include "tui.h"
#include "tui_validation.h"
#include "../Interface/interface.h"
#include "../bot/bot.h"
#include <ncurses.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

// Main TUI game loop
void run_tui() {
    game game_state;
    selection_state_t selection;
    int ch;
    bool game_running = true;
    enum state previous_state = CHOOSE_MOVE; // Track previous state for auto-exit navigation
    selection.current_mode = 0;
    
    // Initialize selection state
    init_selection_state(&selection);
    
    // Initialize AI bot
    bot_config_t bot_config = {
        .difficulty = BOT_DIFFICULTY_MEDIUM,
        .player_id = 1,
        .character_id = 0,
        .aggressive_mode = false,
        .conservative_mode = false
    };
    init_bot(&bot_config);
    
    log_tui("Starting TUI main loop");
    
    while (game_running) {
        refresh();
        // Receive current game state
        receive(&game_state);
        
        // Auto-enter navigation mode for card selection states
        if (game_state.status == USE_ATK || game_state.status == USE_DEF || game_state.status == USE_MOV 
            || game_state.status == USE_SKILL || game_state.status == USEBASIC) {
            if (selection.current_mode == NAVIGATION_MODE && !selection.just_sent_stop_action) {
                selection.current_mode = SELECT_CARD_MODE;
                selection.selected_box = BOX_PLAYER_HAND;
                selection.highlighted_box = BOX_PLAYER_HAND;
                selection.selected_card_index = 1;  // 1-based
                log_tui("Auto-entered SELECT_CARD_MODE for %s", 
                       game_state.status == USE_ATK ? "USE_ATK" :
                       game_state.status == USE_DEF ? "USE_DEF" : "USE_MOV");
            } else if (selection.just_sent_stop_action) {
                log_tui("Skipped auto-enter due to just_sent_stop_action flag");
            }
        }
        // Auto-exit navigation mode when leaving card selection states
        /*else if ((previous_state == USE_ATK || previous_state == USE_DEF || previous_state == USE_MOV) && 
                 game_state.status != USE_ATK && game_state.status != USE_DEF && game_state.status != USE_MOV) {
            selection.current_mode = 0;
            selection.just_sent_stop_action = false;  // Reset flag when state changes
            log_tui("Game state changed from %s, reset just_sent_stop_action flag", 
                   previous_state == USE_ATK ? "USE_ATK" :
                   previous_state == USE_DEF ? "USE_DEF" : "USE_MOV");
        }*/
        
        // Display the current game state with selection
        display_game_state_with_selection(&game_state, &selection);
        
        // Display enhanced state prompts
        display_state_prompts(&game_state);
        
        // Check for game end conditions
        bool player0_dead = (game_state.players[0].life == 0);
        bool player1_dead = (game_state.players[1].life == 0);
        
        if (player0_dead || player1_dead) {
            clear();
            attron(COLOR_PAIR(1)); // Red text
            if (player0_dead) {
                mvprintw(LINES/2, (COLS - 20) / 2, "AI Player Wins!");
            } else {
                mvprintw(LINES/2, (COLS - 20) / 2, "You Win!");
            }
            attroff(COLOR_PAIR(1));
            mvprintw(LINES/2 + 2, (COLS - 30) / 2, "Press any key to continue...");
            getch();
            game_running = false;
            break;
        }
        
        // Handle input only during player's turn
        printf("[TUI DEBUG] Main loop: now_turn_player_id=%d, state=%d\n",
               game_state.now_turn_player_id, game_state.status);
        
        if (game_state.now_turn_player_id == 0) { // Human player's turn
            printf("[TUI DEBUG] Human player turn processing\n");
            refresh();
            // Get input (non-blocking)
            timeout(RESET_TIMEOUT_MS); // 100ms timeout
            ch = getch();
            
            if (ch != ERR) {
                if (ch == 'q' || ch == 'Q') {
                    game_running = false;
                    break;
                } else if (ch == 'h' || ch == 'H') {
                    // Disable timeout for help screen
                    timeout(-1); // Blocking mode
                    display_help_screen(&game_state);
                    // Re-enable timeout after help screen
                    timeout(RESET_TIMEOUT_MS); // Back to non-blocking with 100ms timeout
                } else if (ch == 'n' || ch == 'N') {
                    // Toggle navigation mode (only when not in card selection states)
                        if (selection.current_mode == 0) {
                            selection.current_mode = NAVIGATION_MODE;
                        }
                } else {
                    // Use enhanced input processing with validation
                    process_enhanced_input(ch, &game_state, &selection);
                }
            }
        } else { // AI player's turn
            printf("[TUI DEBUG] AI player turn processing (player %d)\n", game_state.now_turn_player_id);
            // Show AI thinking message
            clear();
            attron(COLOR_PAIR(3)); // Yellow text
            mvprintw(LINES/2, 0, "AI is thinking...");
            attroff(COLOR_PAIR(3));
            refresh();
            // Use AI bot decision (enhanced logic)
            usleep(500000); // Wait 0.5 seconds to simulate thinking
            ai_make_decision(&game_state);
        }
        
        refresh();
        // Update previous state for next iteration
        previous_state = game_state.status;
        
        // Small delay to prevent excessive CPU usage
        usleep(50000); // 50ms delay
    }
    
    // Cleanup AI bot
    cleanup_bot();
    
    log_tui("TUI main loop ended");
}

// Process player input based on current game state
void process_player_input(int ch, game *current_game_state) {
    // For backward compatibility - delegate to game state input
    process_game_state_input(ch, current_game_state);
}

// Enhanced AI decision function using bot module
void ai_make_decision(game* game_state) {
    printf("[AI DEBUG] ai_make_decision called for state %d, player %d\n",
           game_state->status, game_state->now_turn_player_id);
    int32_t decision = get_bot_decision(game_state);
    printf("[AI DEBUG] Bot decision result: %d\n", decision);
    send_data(&decision, sizeof(decision));
    printf("[AI DEBUG] Decision sent via send_data\n");
}

// Simple AI simulation function (kept for backward compatibility)
void simulate_ai_turn(game* game_state) {
    // Very basic AI logic - just choose focus (action 0) or end turn (action 10)
    int32_t ai_action;
    
    switch (game_state->status) {
        case CHOOSE_MOVE:
            // Simple AI decision: focus if energy < 3, otherwise attack
            if (game_state->players[1].energy < 3) {
                ai_action = 0; // Focus
            } else if (game_state->players[1].hand.SIZE > 0) {
                ai_action = 1; // Try to attack
            } else {
                ai_action = 10; // End turn
            }
            send_data(&ai_action, sizeof(ai_action));
            break;
            
        case USE_ATK:
        case USE_DEF: 
        case USE_MOV:
            // AI chooses first available card or stops
            if (game_state->players[1].hand.SIZE > 0) {
                ai_action = 1; // Use first card
            } else {
                ai_action = 0; // Stop using cards
            }
            send_data(&ai_action, sizeof(ai_action));
            break;
            
        case BUY_CARD_TYPE:
            // AI chooses a random card type
            ai_action = 1 + (rand() % 3); // Choose attack, defense, or move
            send_data(&ai_action, sizeof(ai_action));
            break;
            
        case REMOVE_HG:
            // AI focuses (removes) first hand card or cancels if no cards
            if (game_state->players[1].hand.SIZE > 0) {
                ai_action = 1; // Remove first hand card
            } else {
                ai_action = 0; // Cancel focus
            }
            send_data(&ai_action, sizeof(ai_action));
            break;
            
        case CHOOSE_MOVING_DIR:
            // AI chooses movement direction - left to move towards player
            ai_action = 0; // Always choose left to move towards position 5
            send_data(&ai_action, sizeof(ai_action));
            break;
            
        default:
            // For other states, send a default action
            ai_action = 0;
            send_data(&ai_action, sizeof(ai_action));
            break;
    }
}

// ========== ENHANCED INPUT PROCESSING WITH VALIDATION ==========

// Process validated state input with comprehensive error handling
bool process_validated_state_input(int key, game* game_state) {
    if (!game_state) {
        log_tui("ERROR: Game state is NULL in process_validated_state_input");
        return false;
    }
    
    // Skip validation for navigation and special keys
    if (key == 'h' || key == 'H' || key == 'q' || key == 'Q' || key == 'n' || key == 'N' || 
        key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT ||
        key == 'j' || key == 'J' || key == 'k' || key == 'K' || key == 27 || key == '\n' || key == '\r') {
        return false; // Let other handlers process these
    }
    
    // For direct numeric input states, convert key to integer
    int input_value = 0;
    bool valid_numeric = false;
    
    // Handle numeric input
    if (key >= '0' && key <= '9') {
        input_value = key - '0';
        if (input_value == 1) {
            if(game_state->status == CHOOSE_MOVE){
                    mvprintw(LINES - 2, 0, "Action 1 (Attack) or 10 (End Turn)? Press 0 for 10, Enter for 1: ");
                    refresh();
                    usleep(500000); // Wait 0.5 seconds to show prompt
                    
                    timeout(TIMEOUT_DURATION_MS);
                    int next_ch = getch();
                    timeout(RESET_TIMEOUT_MS);
                    
                    if (next_ch == '0') {
                        input_value = 10;
                        mvprintw(LINES - 2, 0, "Ending turn...                                                ");
                    } else {
                        input_value = 1;
                        mvprintw(LINES - 2, 0, "Using attack cards...                                         ");
                    }
                    refresh();
            }
            else{
                input_value = 1; // Default to action 1 for other states
            }
        }
        valid_numeric = true;
    } else if (key == '-') {
        // Handle negative input - need to get more characters
        // For now, return false to let existing handler process
        return false;
    } else {
        // Non-numeric input for states that expect numbers
        //display_error_message("輸入錯誤：請輸入數字");
        return true; // We handled it (even if error)
    }
    
    if (valid_numeric) {
        // Validate input using our comprehensive validation system
        validation_result result = validate_state_input(game_state->status, &input_value, game_state);
        
        if (result.is_valid) {
            // Input is valid, send to engine
            log_tui("Validated input %d for state %d", input_value, game_state->status);
            send_data(&input_value, sizeof(input_value));
            
            // Show success feedback briefly
            display_success_message("輸入已確認");
            return true;
        } else {
            // Input is invalid, show error with suggestion
            if (strlen(result.suggestion) > 0) {
                //display_error_with_suggestion(result.error_message, result.suggestion);
            } else {
                //display_error_message(result.error_message);
            }
            log_tui("Invalid input %d for state %d: %s", input_value, game_state->status, result.error_message);
            return true; // We handled it (error case)
        }
    }
    
    return false; // Let other handlers process
}

// Display error message in a designated area
void display_error_message(const char* message) {
    if (!message) return;
    
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    
    // Error display area (just above the prompt area)
    int error_y = rows /2;
    int error_x = 0;
    int max_width = cols - 8;
    
    // Clear error area
    clear();
    // Display error with red color
    attron(COLOR_PAIR(1)); // Red
    mvprintw(error_y, error_x, "❌ 錯誤: %.*s", max_width - 10, message);
    attroff(COLOR_PAIR(1));
    
    refresh();
    
    // Keep error visible for a short time
    usleep(500000); // 500ms
}

// Display error with suggestion
void display_error_with_suggestion(const char* error_msg, const char* suggestion) {
    if (!error_msg) return;
    
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    
    // Error display area
    int error_y = rows/2;
    int error_x = 0;
    int max_width = cols - 8;
    
    
    // Display error with red color
    attron(COLOR_PAIR(1)); // Red
    mvprintw(error_y, error_x, "❌ 錯誤: %.*s", max_width - 10, error_msg);
    attroff(COLOR_PAIR(1));
    
    // Display suggestion with yellow color
    if (suggestion && strlen(suggestion) > 0) {
        attron(COLOR_PAIR(3)); // Yellow
        mvprintw(error_y + 1, error_x, "💡 建議: %.*s", max_width - 10, suggestion);
        attroff(COLOR_PAIR(3));
    }
    
    refresh();
    
    // Keep visible for longer since there's more information
    usleep(500000); // 300ms
}

// Display success message
void display_success_message(const char* message) {
    if (!message) return;
    
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    
    // Success display area
    int success_y = rows - 8;
    int success_x = 4;
    int max_width = cols - 8;
    
    // Clear area
    move(success_y, success_x);
    for (int i = 0; i < max_width && i < 200; i++) {
        addch(' ');
    }
    
    // Display success with green color
    attron(COLOR_PAIR(2)); // Green
    mvprintw(success_y, success_x, "✅ %.*s", max_width - 4, message);
    attroff(COLOR_PAIR(2));
    
    refresh();
    
    // Brief flash
    usleep(150000); // 150ms
    
    // Clear the message
    move(success_y, success_x);
    for (int i = 0; i < max_width && i < 200; i++) {
        addch(' ');
    }
    refresh();
}

// Enhanced input processing that tries validation first
bool process_enhanced_input(int key, game* game_state, selection_state_t* selection) {
    // First try our validation system for direct state input
        if (process_validated_state_input(key, game_state)) {
            return true; // We handled it
        }
    
    
    // Navigation keys
    if ((selection->current_mode == NAVIGATION_MODE ||
         selection->current_mode == SELECT_KIND_SKILL_MODE ||
         selection->current_mode == SELECT_CARD_MODE) &&
        (key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT ||
         key == 'j' || key == 'J' || key == 'k' || key == 'K' ||
         key == '\n' || key == '\r' || key == 27 )) {
        process_navigation_input(key, selection, game_state);
        return true;
    }
    
    // Toggle navigation mode
    if (key == 'n' || key == 'N') {
        if (selection->current_mode == 0) {
            selection->current_mode = NAVIGATION_MODE;
            log_tui("Entered navigation mode");
        }
        return true;
    }
    
    // Fallback to original game state input processing
    process_game_state_input(key, game_state);
    return true;
}
