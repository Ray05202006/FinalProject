#include "game_engine.h"
#include "energy_system.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../character/character_manager.h"
#include <stdarg.h>

#define MAX_DECK_SIZE 256

// Static instance of the game state
static game current_game_state;

// State machine handlers array
static state_handler state_handlers[USE_METAMORPHOSIS + 1];

// Logging system
static FILE* engine_log_file = NULL;

// Position system helper functions (forward declarations)
int coordinates_to_position(uint8_t x, uint8_t y);
bool is_valid_position(uint8_t x, uint8_t y);

// Combat system helper functions (forward declarations)
bool is_target_in_range(game* g, int target_player_id);
int calculate_final_damage(int attack_value, int defense_value);
void apply_damage_to_player(game* g, int target_player_id, int damage);

// State machine initialization (forward declaration)
void init_state_machine(state_handlers);

// Note: init_client and destroy_client are implemented in Interface/interface.c

// ========== Logging System Implementation ==========

void init_engine_logging() {
    engine_log_file = fopen("engine.log", "w");
    if (engine_log_file) {
        // Write initial message directly to avoid circular dependency
        fprintf(engine_log_file, "[INIT] Engine logging initialized\n");
        fflush(engine_log_file);
        printf("[ENGINE] Engine logging initialized\n");
    } else {
        printf("[ENGINE] Warning: Could not open engine.log for writing\n");
    }
}

void close_engine_logging() {
    if (engine_log_file) {
        fprintf(engine_log_file, "[CLOSE] Engine logging closed\n");
        fflush(engine_log_file);
        printf("[ENGINE] Engine logging closed\n");
        fclose(engine_log_file);
        engine_log_file = NULL;
    }
}

void log_engine(const char* format, ...) {
    va_list args;
    time_t now;
    struct tm* timeinfo;
    char timestamp[32];
    
    // Get current time
    time(&now);
    timeinfo = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);
    
    // Write to log file
    if (engine_log_file) {
        fprintf(engine_log_file, "[%s] ", timestamp);
        va_start(args, format);
        vfprintf(engine_log_file, format, args);
        va_end(args);
        fprintf(engine_log_file, "\n");
        fflush(engine_log_file); // Ensure immediate write
    }
    
    // Also write to console for debugging
    printf("[ENGINE] ");
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

// Setup a game with specific characters and starting configuration
void setup_game(uint8_t player0_character, uint8_t player1_character) {
    // Initialize logging first
    init_engine_logging();
    
    // Clear the entire game state structure
    memset(&current_game_state, 0, sizeof(game));

    current_game_state.playerMode = 0; // 0 for 1v1 MODE
    current_game_state.relicMode = 0;  // 0 for no Relic Mode initially
    current_game_state.now_turn_player_id = 0; // Player 0 starts

    initialize_character(&current_game_state.players[0], player0_character);
    initialize_character(&current_game_state.players[1], player1_character);
    
    // Initialize game-wide vectors
    current_game_state.tentacle_TOKEN_locate = initVector();
    current_game_state.relicDeck = initVector();
    current_game_state.relicGraveyard = initVector();
    current_game_state.nowShowingCards = initVector();

    // Initialize card data system FIRST
    if (!init_card_data()) {
        log_engine("Failed to initialize card data!");
        return;
    }
    
    // Initialize basicBuyDeck after card data is loaded
    setup_basicBuyDeck();

    // Setup starting decks for both players
    setup_character_deck(&current_game_state.players[0]);
    setup_character_deck(&current_game_state.players[1]);
    
    // Log the basic buy deck sizes after character deck setup
    log_engine("After character deck setup:");
    log_engine("  Attack: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[0][0].SIZE, 
               current_game_state.basicBuyDeck[0][1].SIZE, 
               current_game_state.basicBuyDeck[0][2].SIZE);
    log_engine("  Defense: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[1][0].SIZE, 
               current_game_state.basicBuyDeck[1][1].SIZE, 
               current_game_state.basicBuyDeck[1][2].SIZE);
    log_engine("  Move: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[2][0].SIZE, 
               current_game_state.basicBuyDeck[2][1].SIZE, 
               current_game_state.basicBuyDeck[2][2].SIZE);
    log_engine("  General: LV1=%d", current_game_state.basicBuyDeck[3][0].SIZE);
    
    // Initialize character positions on the grid (1v1 mode: 1-9 positions)
    // Linear grid layout: 1 2 3 4 5 6 7 8 9
    // Players start at positions 4 and 6
    current_game_state.players[0].locate[0] = 3; // Player 0 starts at position 4
    current_game_state.players[0].locate[1] = 0; // Y coordinate  
    current_game_state.players[1].locate[0] = 5; // Player 1 starts at position 6
    current_game_state.players[1].locate[1] = 0; // Y coordinate
    
    log_engine("Initial positions: Player 0 at (%d,%d) position %d, Player 1 at (%d,%d) position %d",
               current_game_state.players[0].locate[0], current_game_state.players[0].locate[1],
               coordinates_to_position(current_game_state.players[0].locate[0], current_game_state.players[0].locate[1]),
               current_game_state.players[1].locate[0], current_game_state.players[1].locate[1],
               coordinates_to_position(current_game_state.players[1].locate[0], current_game_state.players[1].locate[1]));
    
    // Initialize energy system
    energy_system_init();
    
    // Initialize energy for both players
    energy_reset_player(&current_game_state, 0);
    energy_reset_player(&current_game_state, 1);
    
    // Initialize state machine
    init_state_machine();

    current_game_state.status = CHOOSE_MOVE; // Initial game state

    // Initialize game variables
    current_game_state.nowATK = 0;
    current_game_state.nowDEF = 0;
    current_game_state.nowMOV = 0;
    current_game_state.nowUsingCardID = 0;
    current_game_state.totalDamage = 0;

    // Clear relics array
    memset(current_game_state.relic, 0, sizeof(current_game_state.relic));

    log_engine("Game initialized: Player 0 (%d) vs Player 1 (%d)", 
           player0_character, player1_character);
    process_action_phase(&current_game_state); // Start the action phase
    log_engine("Game setup complete. Players ready to start.");
    for(int i = 1; i <= current_game_state.players[0].deck.SIZE; i++) {
        log_engine("Player 0 Hand Card %d: ID %d", i, current_game_state.players[0].hand.array[i]);
    }
    for(int i = 1; i <= current_game_state.players[1].deck.SIZE; i++) {
        log_engine("Player 1 Hand Card %d: ID %d", i, current_game_state.players[1].hand.array[i]);
    }
}

// Returns a pointer to the current game state
game* get_current_game_state() {
    return &current_game_state;
}

// Basic action processing
void process_action(void *action_data, size_t size) {
    if (!action_data || size == 0) {
        log_engine("Invalid action data");
        return;
    }
    
    log_engine("Processing action of size %zu", size);
    // Basic action processing - to be extended
}

// Turn management
void next_turn() {
    // Process end phase for current player
    process_end_phase(&current_game_state);
    
    // Switch to next player
    current_game_state.now_turn_player_id = 1 - current_game_state.now_turn_player_id;
    log_engine("Turn changed to player %d", current_game_state.now_turn_player_id);
    
    // Process turn start phase for new player
    process_turn_start_phase(&current_game_state);
    
    // Process cleanup phase
    process_cleanup_phase(&current_game_state);
    
    // Begin action phase
    process_action_phase(&current_game_state);
}

// Check if game has ended
bool check_game_end_condition() {
    for (int i = 0; i < 2; i++) {
        if (current_game_state.players[i].life <= 0) {
            log_engine("Game ended! Player %d has been defeated (life: %d)", i, current_game_state.players[i].life);
            log_engine("Player %d wins the game!", 1 - i);
            current_game_state.status = CHOOSE_MOVE; // Set to safe state for cleanup
            return true; // Game has ended
        }
    }
    return false; // Game continues
}

// Setup basic buy deck for purchasing cards
void setup_basicBuyDeck() {
    // Initialize all basic buy deck vectors
    for (int card_type = 0; card_type < 4; card_type++) {
        for (int level = 0; level < 3; level++) {
            current_game_state.basicBuyDeck[card_type][level] = initVector();
        }
    }
    
    // Attack cards
    int32_t found_cards[3];
    int count;
    
    // Level 1-3 Attack cards - 18 copies each level
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 1, found_cards, &count);
    log_engine("DEBUG: Found %d LV1 attack cards", count);
    for (int j = 0; j < count; j++) {
        log_engine("DEBUG: Adding LV1 attack card ID %d", found_cards[j]);
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[0][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[0][0], found_cards[j]); // LV1 attack
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 2, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[0][1].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[0][1], found_cards[j]); // LV2 attack
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 3, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[0][2].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[0][2], found_cards[j]); // LV3 attack
            }
        }
    }
    
    // Defense cards - 18 copies each level
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 1, found_cards, &count);
    log_engine("DEBUG: Found %d LV1 defense cards", count);
    for (int j = 0; j < count; j++) {
        log_engine("DEBUG: Adding LV1 defense card ID %d", found_cards[j]);
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[1][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[1][0], found_cards[j]); // LV1 defense
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 2, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[1][1].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[1][1], found_cards[j]); // LV2 defense
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 3, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[1][2].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[1][2], found_cards[j]); // LV3 defense
            }
        }
    }
    
    // Move cards - 18 copies each level
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 1, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[2][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[2][0], found_cards[j]); // LV1 move
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 2, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[2][1].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[2][1], found_cards[j]); // LV2 move
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 3, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[2][2].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[2][2], found_cards[j]); // LV3 move
            }
        }
    }
    
    // General cards (only level 1) - 18 copies
    get_basic_cards_by_type_level(CARD_TYPE_GENERAL, 1, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state.basicBuyDeck[3][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state.basicBuyDeck[3][0], found_cards[j]); // General
            }
        }
    }
    
    // Log the final sizes of all basic buy decks
    log_engine("Basic buy deck initialized:");
    log_engine("  Attack: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[0][0].SIZE, 
               current_game_state.basicBuyDeck[0][1].SIZE, 
               current_game_state.basicBuyDeck[0][2].SIZE);
    log_engine("  Defense: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[1][0].SIZE, 
               current_game_state.basicBuyDeck[1][1].SIZE, 
               current_game_state.basicBuyDeck[1][2].SIZE);
    log_engine("  Move: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[2][0].SIZE, 
               current_game_state.basicBuyDeck[2][1].SIZE, 
               current_game_state.basicBuyDeck[2][2].SIZE);
    log_engine("  General: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state.basicBuyDeck[3][0].SIZE, 
               current_game_state.basicBuyDeck[3][1].SIZE, 
               current_game_state.basicBuyDeck[3][2].SIZE);
}

// Helper function to simulate engine providing state to client
void engine_provide_state_to_client_api(game *target_game_state_buffer) {
    if (target_game_state_buffer) {
        memcpy(target_game_state_buffer, &current_game_state, sizeof(game));
    }
}

// Process input based on current state
void process_state_input(void* input_data) {
    if (!input_data) {
        log_engine("Invalid input data");
        return;
    }
    
    game* g = &current_game_state; // Use the static game state
    enum state current = g->status;

    
    state_handler* handler = &state_handlers[current];
    if (!handler->validate_input || !handler->process_action || !handler->get_next_state) {
        log_engine("State %d not implemented yet", current);
        return;
    }
    
    // Validate input
    if (!handler->validate_input(g, input_data)) {
        log_engine("Invalid input for state %d", current);
        return;
    }
    
    // Process action
    handler->process_action(g, input_data);
    
    // Get next state
    enum state next_state = handler->get_next_state(g, input_data);
    g->status = next_state;
    
    log_engine("State transition: %d -> %d", current, next_state);
}

// Get current game state
enum state get_current_state() {
    return current_game_state.status;
}

// Set game state
void set_game_state(enum state new_state) {
    current_game_state.status = new_state;
    log_engine("State changed to %d", new_state);
}

// ========== Turn Phase Implementation ==========

void process_turn_start_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing turn start for player %d", g->now_turn_player_id);
    
    // Initialize energy system for this turn
    energy_turn_start(g, g->now_turn_player_id);
    
    // Reset turn variables
    g->nowATK = 0;
    g->nowDEF = 0;
    g->nowMOV = 0;
    g->nowUsingCardID = 0;
    g->totalDamage = 0;
    
    // Character-specific turn start effects
    switch(current_player->character) {
        case 2: // Sleeping Beauty
            if (current_player->sleepingBeauty.dayNightmareDrawRemind) {
                // Process day nightmare effect
                log_engine("Processing day nightmare effect for Sleeping Beauty");
            }
            break;
        case 9: // Scheherazade
            // Process destiny token effects
            log_engine("Processing destiny token effects for Scheherazade");
            break;
        default:
            break;
    }
}

void process_cleanup_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing cleanup phase for player %d", g->now_turn_player_id);
    
    // Discard non-continuous cards from play area
    current_player->usecards.SIZE = 0;
    
    // Reset defense to 0
    current_player->defense = 0;
}

void process_action_phase(game* g) {
    if (!g) return;
    
    log_engine("Processing action phase for player %d", g->now_turn_player_id);
    // Action phase is handled by the main game loop and state machine
    // Set state to CHOOSE_MOVE to allow player actions
    g->status = CHOOSE_MOVE;
}

void process_end_phase(game* g) {
    if (!g) return;
    
    player* current_player = &g->players[g->now_turn_player_id];
    log_engine("Processing end phase for player %d", g->now_turn_player_id);
    
    // Process energy system turn end (resets energy to 0)
    energy_turn_end(g, g->now_turn_player_id);
    
    // Discard all hand cards
    for (int i = 0; i < current_player->hand.SIZE; i++) {
        pushbackVector(&current_player->graveyard, current_player->hand.array[i]);
    }
    current_player->hand.SIZE = 0;
    
    // Clean up play area (keep continuous effects)
    current_player->usecards.SIZE = 0;
    
    // Draw 6 cards
    for (int i = 0; i < 6 && current_player->deck.SIZE > 0; i++) {
        int32_t card = current_player->deck.array[current_player->deck.SIZE - 1];
        current_player->deck.SIZE--;
        pushbackVector(&current_player->hand, card);
    }
}

// ========== Combat System Helper Functions ==========

// Calculate distance between two positions on the grid
int calculate_distance(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
    return abs(x1 - x2) + abs(y1 - y2); // Manhattan distance
}

// Check if target is within attack range (adjacent positions)
bool is_target_in_range(game* g, int target_player_id) {
    if (!g || target_player_id < 0 || target_player_id >= 2) return false;
    
    int attacker_id = g->now_turn_player_id;
    if (attacker_id == target_player_id) return false; // Can't attack yourself
    
    uint8_t attacker_x = g->players[attacker_id].locate[0];
    uint8_t attacker_y = g->players[attacker_id].locate[1];
    uint8_t target_x = g->players[target_player_id].locate[0];
    uint8_t target_y = g->players[target_player_id].locate[1];
    
    int distance = calculate_distance(attacker_x, attacker_y, target_x, target_y);
    
    // Adjacent attack range: distance of 1
    return distance <= 1;
}

// Calculate final damage after defense
int calculate_final_damage(int attack_value, int defense_value) {
    int final_damage = attack_value - defense_value;
    return (final_damage > 0) ? final_damage : 0; // Minimum 0 damage
}

// Apply damage to target player
void apply_damage_to_player(game* g, int target_player_id, int damage) {
    if (!g || target_player_id < 0 || target_player_id >= 2 || damage <= 0) return;
    
    player* target = &g->players[target_player_id];
    target->life -= damage;
    
    if (target->life < 0) {
        target->life = 0;
    }
    
    log_engine("Applied %d damage to player %d, remaining life: %d", 
               damage, target_player_id, target->life);
}

