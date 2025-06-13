#include "tui.h"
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
        if (game_state.status == USE_ATK || game_state.status == USE_DEF || game_state.status == USE_MOV) {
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
        else if ((previous_state == USE_ATK || previous_state == USE_DEF || previous_state == USE_MOV) && 
                 game_state.status != USE_ATK && game_state.status != USE_DEF && game_state.status != USE_MOV) {
            selection.current_mode = 0;
            selection.just_sent_stop_action = false;  // Reset flag when state changes
            log_tui("Game state changed from %s, reset just_sent_stop_action flag", 
                   previous_state == USE_ATK ? "USE_ATK" :
                   previous_state == USE_DEF ? "USE_DEF" : "USE_MOV");
        }
        
        // Display the current game state with selection
        display_game_state_with_selection(&game_state, &selection);
        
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
        if (game_state.now_turn_player_id == 0) { // Human player's turn
            // Show input prompt
            attron(COLOR_PAIR(2)); // Green text
            mvprintw(LINES - 2, 0, "Your turn! Enter command (h for help, q to quit):");
            attroff(COLOR_PAIR(2));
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
                    if (game_state.status != USE_ATK && game_state.status != USE_DEF && game_state.status != USE_MOV) {
                        if (selection.current_mode == 0) {
                            selection.current_mode = NAVIGATION_MODE;
                        }
                        if (selection.current_mode == NAVIGATION_MODE) {
                            // Reset details confirmation when entering navigation mode
                            selection.details_confirmed = false;
                            log_tui("Entered navigation mode, highlighting %s",
                                    selection.highlighted_box == BOX_PLAYER_HAND ? "PLAYER_HAND" :
                                    selection.highlighted_box == BOX_PLAYER_METAMORPHOSIS ? "PLAYER_METAMORPHOSIS" :
                                    selection.highlighted_box == BOX_BASIC_DECK ? "BASIC_DECK" : "OTHER");
                        } else {
                            log_tui("Exited navigation mode");
                        }
                    }
                } else if ((selection.current_mode == NAVIGATION_MODE ||
                           selection.current_mode == SELECT_KIND_SKILL_MODE ||
                           selection.current_mode == SELECT_CARD_MODE) &&
                          (ch == KEY_UP || ch == KEY_DOWN || ch == KEY_LEFT || ch == KEY_RIGHT ||
                           ch == 'j' || ch == 'J' || ch == 'k' || ch == 'K')) {
                    // Process navigation input for all modes
                    process_navigation_input(ch, &selection, &game_state);
                } else if ((selection.current_mode == NAVIGATION_MODE ||
                           selection.current_mode == SELECT_KIND_SKILL_MODE ||
                           selection.current_mode == SELECT_CARD_MODE) && (ch == '\n' || ch == '\r')) {
                    // Handle Enter key for all navigation modes
                    process_navigation_input(ch, &selection, &game_state);
                } else if (ch == 27) { // ESC key
                    // Handle ESC key for all navigation modes
                    process_navigation_input(ch, &selection, &game_state);
                } else {
                    // Process game state specific input and player input
                    process_game_state_input(ch, &game_state);
                }
            }
        } else { // AI player's turn
            // Show AI thinking message
            attron(COLOR_PAIR(3)); // Yellow text
            mvprintw(LINES - 2, 0, "AI is thinking...");
            attroff(COLOR_PAIR(3));
            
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
    int32_t decision = get_bot_decision(game_state);
    send_data(&decision, sizeof(decision));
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
