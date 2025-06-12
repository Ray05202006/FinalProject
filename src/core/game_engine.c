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
void init_state_machine();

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

// ========== State Machine Implementation ==========

// Forward declarations for state handlers
bool validate_choose_move(game* g, void* input_data);
void process_choose_move_action(game* g, void* input_data);
enum state get_next_state_choose_move(game* g, void* input_data);

bool validate_use_atk(game* g, void* input_data);
void process_use_atk_action(game* g, void* input_data);
enum state get_next_state_use_atk(game* g, void* input_data);

bool validate_use_def(game* g, void* input_data);
void process_use_def_action(game* g, void* input_data);
enum state get_next_state_use_def(game* g, void* input_data);

bool validate_use_mov(game* g, void* input_data);
void process_use_mov_action(game* g, void* input_data);
enum state get_next_state_use_mov(game* g, void* input_data);

bool validate_use_skill(game* g, void* input_data);
void process_use_skill_action(game* g, void* input_data);
enum state get_next_state_use_skill(game* g, void* input_data);

bool validate_buy_card_type(game* g, void* input_data);
void process_buy_card_type_action(game* g, void* input_data);
enum state get_next_state_buy_card_type(game* g, void* input_data);

bool validate_remove_hg(game* g, void* input_data);
void process_remove_hg_action(game* g, void* input_data);
enum state get_next_state_remove_hg(game* g, void* input_data);

bool validate_choose_moving_dir(game* g, void* input_data);
void process_choose_moving_dir_action(game* g, void* input_data);
enum state get_next_state_choose_moving_dir(game* g, void* input_data);

bool validate_choose_target(game* g, void* input_data);
void process_choose_target_action(game* g, void* input_data);
enum state get_next_state_choose_target(game* g, void* input_data);

// Initialize state machine with handlers
void init_state_machine() {
    // Initialize all handlers to NULL first
    memset(state_handlers, 0, sizeof(state_handlers));
    
    // Setup CHOOSE_MOVE state handler
    state_handlers[CHOOSE_MOVE].current_state = CHOOSE_MOVE;
    state_handlers[CHOOSE_MOVE].validate_input = validate_choose_move;
    state_handlers[CHOOSE_MOVE].process_action = process_choose_move_action;
    state_handlers[CHOOSE_MOVE].get_next_state = get_next_state_choose_move;
    
    // Setup USE_ATK state handler
    state_handlers[USE_ATK].current_state = USE_ATK;
    state_handlers[USE_ATK].validate_input = validate_use_atk;
    state_handlers[USE_ATK].process_action = process_use_atk_action;
    state_handlers[USE_ATK].get_next_state = get_next_state_use_atk;
    
    // Setup USE_DEF state handler
    state_handlers[USE_DEF].current_state = USE_DEF;
    state_handlers[USE_DEF].validate_input = validate_use_def;
    state_handlers[USE_DEF].process_action = process_use_def_action;
    state_handlers[USE_DEF].get_next_state = get_next_state_use_def;
    
    // Setup USE_MOV state handler
    state_handlers[USE_MOV].current_state = USE_MOV;
    state_handlers[USE_MOV].validate_input = validate_use_mov;
    state_handlers[USE_MOV].process_action = process_use_mov_action;
    state_handlers[USE_MOV].get_next_state = get_next_state_use_mov;
    
    // Setup USE_SKILL state handler
    state_handlers[USE_SKILL].current_state = USE_SKILL;
    state_handlers[USE_SKILL].validate_input = validate_use_skill;
    state_handlers[USE_SKILL].process_action = process_use_skill_action;
    state_handlers[USE_SKILL].get_next_state = get_next_state_use_skill;
    
    // Setup BUY_CARD_TYPE state handler
    state_handlers[BUY_CARD_TYPE].current_state = BUY_CARD_TYPE;
    state_handlers[BUY_CARD_TYPE].validate_input = validate_buy_card_type;
    state_handlers[BUY_CARD_TYPE].process_action = process_buy_card_type_action;
    state_handlers[BUY_CARD_TYPE].get_next_state = get_next_state_buy_card_type;
    
    // Setup REMOVE_HG state handler (Focus function)
    state_handlers[REMOVE_HG].current_state = REMOVE_HG;
    state_handlers[REMOVE_HG].validate_input = validate_remove_hg;
    state_handlers[REMOVE_HG].process_action = process_remove_hg_action;
    state_handlers[REMOVE_HG].get_next_state = get_next_state_remove_hg;
    
    // Setup CHOOSE_MOVING_DIR state handler
    state_handlers[CHOOSE_MOVING_DIR].current_state = CHOOSE_MOVING_DIR;
    state_handlers[CHOOSE_MOVING_DIR].validate_input = validate_choose_moving_dir;
    state_handlers[CHOOSE_MOVING_DIR].process_action = process_choose_moving_dir_action;
    state_handlers[CHOOSE_MOVING_DIR].get_next_state = get_next_state_choose_moving_dir;
    
    log_engine("State machine initialized");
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

// ========== CHOOSE_MOVE State Implementation ==========

bool validate_choose_move(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* move = (int32_t*)input_data;
    return (*move >= 0 && *move <= 10);
}

void process_choose_move_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* move = (int32_t*)input_data;
    log_engine("Processing CHOOSE_MOVE action: %d", *move);
    
    // Store the move choice for next state determination
    // The actual processing happens in get_next_state
}

enum state get_next_state_choose_move(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVE;
    
    int32_t* move = (int32_t*)input_data;
    
    switch(*move) {
        case 0: return REMOVE_HG;      // Focus
        case 1: return USE_ATK;        // Use attack card
        case 2: return USE_DEF;        // Use defense card
        case 3: return USE_MOV;        // Use move card
        case 4: return USE_SKILL;      // Use skill card
        case 5: return CHOOSE_SPECIAL_CARD; // Use special card
        case 6: return BUY_CARD_TYPE;  // Buy card
        case 7: return USE_METAMORPHOSIS; // Metamorphosis
        case 8: // Character special move - depends on character
            // TODO: Implement character-specific states
            return CHOOSE_MOVE;
        case 9: return USE_POSION;     // Use poison (Snow White)
        case 10: // End turn
            next_turn();
            return CHOOSE_MOVE;
        default:
            return CHOOSE_MOVE;
    }
}

// ========== USE_ATK State Implementation ==========

bool validate_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_ATK (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's an attack card
    int32_t card_id = current_player->hand.array[*card_index - 1];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_ATTACK && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not an attack or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_atk_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping attack card usage");
        
        // Check if we accumulated attack and if there's an enemy in range
        if (g->nowATK > 0) {
            int target_player_id = 1 - g->now_turn_player_id; // Always target opponent
            
            // Check if target is in range
            if (is_target_in_range(g, target_player_id)) {
                // Execute attack directly
                player* target = &g->players[target_player_id];
                log_engine("Enemy in range - applying damage: ATK %d vs DEF %d", g->nowATK, target->defense);
                
                // Calculate and apply damage
                int final_damage = calculate_final_damage(g->nowATK, target->defense);
                g->totalDamage = final_damage;
                
                if (final_damage > 0) {
                    apply_damage_to_player(g, target_player_id, final_damage);
                } else {
                    log_engine("Attack blocked by defense, no damage dealt");
                }
                
                // Reset attack and defense values after combat
                g->nowATK = 0;
                target->defense = 0; // Defense is consumed after being used
                
                log_engine("Combat resolved - damage: %d, target life: %d", final_damage, target->life);
                
                // Check for game end condition
                check_game_end_condition();
            } else {
                log_engine("No enemy in attack range - attack cancelled");
                g->nowATK = 0; // Reset attack since no valid target
            }
        }
        return;
    }
    
    // Get card from hand (convert to 0-based index)
    int32_t card_id = current_player->hand.array[*card_index - 1];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using attack card %d: %d", card_id, current_player->energy);
    
    // Add to attack value
    g->nowATK += get_card_attack_value_real(card_id);
    
    // Move card from hand to usecards
    pushbackVector(&current_player->usecards, card_id);
    
    // Remove from hand
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Energy system integration for attack cards
    uint8_t card_value = get_card_attack_value_real(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration added for attack card - energy gained from card value: %d", card_value);
    
    log_engine("Used attack card %d, total ATK: %d", card_id, g->nowATK);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using attack card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return USE_ATK;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Player chose to stop using attack cards
        // Combat is already resolved in process_use_atk_action, so return to main menu
        return CHOOSE_MOVE;
    }
    
    // Continue using attack cards
    return USE_ATK;
}

// ========== USE_DEF State Implementation ==========

bool validate_use_def(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_DEF (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a defense card
    int32_t card_id = current_player->hand.array[*card_index - 1];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_DEFENSE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a defense or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_def_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping defense card usage");
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index - 1];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using defense card %d: %d", card_id, current_player->energy);
    
    g->nowDEF += get_card_defense_value_real(card_id);
    current_player->defense += get_card_defense_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // DEBUG: Log if energy functions are being called
    log_engine("DEBUG: About to call energy functions for defense card");
    
    // Energy system integration for defense cards - BUG FIX
    uint8_t card_value = get_card_defense_value_real(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration FIXED - energy gained from card value: %d", card_value);
    
    log_engine("Used defense card %d, total DEF: %d, total energy: %d", card_id, g->nowDEF, current_player->energy);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using defense card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_def(game* g, void* input_data) {
    if (!g || !input_data) return USE_DEF;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        return CHOOSE_MOVE;
    }
    
    return USE_DEF;
}

// ========== USE_MOV State Implementation ==========

bool validate_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true;
    
    if (*card_index < 1 || *card_index > current_player->hand.SIZE) {
        log_engine("Invalid card index %d for USE_MOV (hand size: %d)", *card_index, current_player->hand.SIZE);
        return false;
    }
    
    // Get card and check if it's a move card
    int32_t card_id = current_player->hand.array[*card_index - 1];
    card_type type = get_card_type(card_id);
    
    if (type != CARD_TYPE_MOVE && type != CARD_TYPE_GENERAL) {
        log_engine("Card ID %d is not a move or general card (type: %d)", card_id, type);
        return false;
    }
    
    return true;
}

void process_use_mov_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping move card usage");
        return;
    }
    
    int32_t card_id = current_player->hand.array[*card_index - 1];
    
    // DEBUG: Log energy before card use
    log_engine("DEBUG: Energy before using move card %d: %d", card_id, current_player->energy);
    
    g->nowMOV += get_card_move_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    // Energy system integration for move cards
    uint8_t card_value = get_card_move_value_real(card_id);
    energy_handle_basic_card_use(g, g->now_turn_player_id, card_id, card_value);
    log_engine("DEBUG: Energy system integration added for move card - energy gained from card value: %d", card_value);
    
    log_engine("Used move card %d, total MOV: %d", card_id, g->nowMOV);
    
    // DEBUG: Log energy after energy system integration
    log_engine("DEBUG: Energy after using move card: %d (after energy integration)", current_player->energy);
}

enum state get_next_state_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return USE_MOV;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Check if movement direction selection is needed
        if (g->nowMOV > 0) {
            // Player has movement points, need to choose direction
            return CHOOSE_MOVING_DIR;
        } else {
            // No movement points, return to main menu
            return CHOOSE_MOVE;
        }
    }
    
    return USE_MOV;
}

// ========== USE_SKILL State Implementation ==========

bool validate_use_skill(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means stop using cards
    
    // Check if card index is valid (1-based)
    // Total skill cards = attackSkill + defenseSkill + moveSkill
    int total_skill_cards = current_player->attackSkill.SIZE + 
                           current_player->defenseSkill.SIZE + 
                           current_player->moveSkill.SIZE;
    
    if (*card_index < 1 || *card_index > total_skill_cards) {
        log_engine("Invalid skill card index %d (total skill cards: %d)", *card_index, total_skill_cards);
        return false;
    }
    
    return true;
}

void process_use_skill_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Stopping skill card usage");
        return;
    }
    
    // Map index to specific skill deck
    int32_t card_id = -1;
    vector* source_deck = NULL;
    int deck_index = -1;
    
    if (*card_index <= current_player->attackSkill.SIZE) {
        // Attack skill card
        deck_index = *card_index - 1;
        card_id = current_player->attackSkill.array[deck_index];
        source_deck = &current_player->attackSkill;
        log_engine("Using attack skill card ID %d", card_id);
    } else if (*card_index <= current_player->attackSkill.SIZE + current_player->defenseSkill.SIZE) {
        // Defense skill card
        deck_index = *card_index - current_player->attackSkill.SIZE - 1;
        card_id = current_player->defenseSkill.array[deck_index];
        source_deck = &current_player->defenseSkill;
        log_engine("Using defense skill card ID %d", card_id);
    } else {
        // Move skill card
        deck_index = *card_index - current_player->attackSkill.SIZE - current_player->defenseSkill.SIZE - 1;
        card_id = current_player->moveSkill.array[deck_index];
        source_deck = &current_player->moveSkill;
        log_engine("Using move skill card ID %d", card_id);
    }
    
    if (card_id != -1 && source_deck && deck_index >= 0) {
        // Add skill card to hand
        pushbackVector(&current_player->hand, card_id);
        
        // Remove from skill deck
        eraseVector(source_deck, deck_index);
        
        log_engine("Skill card ID %d added to hand", card_id);
    }
}

enum state get_next_state_use_skill(game* g, void* input_data) {
    if (!g || !input_data) return USE_SKILL;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        return CHOOSE_MOVE;
    }
    
    return USE_SKILL;
}

// ========== BUY_CARD_TYPE State Implementation ==========

bool validate_buy_card_type(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_type = (int32_t*)input_data;
    
    // Valid card types: -3 to -1 for skill cards, 1-10 for basic cards, 0 for cancel
    return ((*card_type >= -3 && *card_type <= -1) || 
            (*card_type >= 1 && *card_type <= 10) || 
            (*card_type == 0));
}

void process_buy_card_type_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_type = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_type == 0) {
        log_engine("Canceling card purchase");
        return;
    }
    
    log_engine("Processing BUY_CARD_TYPE action: type %d", *card_type);
    
    // Handle basic card purchase (1-10)
    if (*card_type >= 1 && *card_type <= 10) {
        int type_index, level_index;
        
        // Map card_type to deck indices
        if (*card_type >= 1 && *card_type <= 3) {
            // Attack cards: 1=LV1, 2=LV2, 3=LV3
            type_index = 0; // Attack
            level_index = *card_type - 1;
        } else if (*card_type >= 4 && *card_type <= 6) {
            // Defense cards: 4=LV1, 5=LV2, 6=LV3
            type_index = 1; // Defense
            level_index = *card_type - 4;
        } else if (*card_type >= 7 && *card_type <= 9) {
            // Move cards: 7=LV1, 8=LV2, 9=LV3
            type_index = 2; // Move
            level_index = *card_type - 7;
        } else if (*card_type == 10) {
            // General card
            type_index = 3; // General
            level_index = 0; // Only level 1
        } else {
            log_engine("Invalid basic card type: %d", *card_type);
            return;
        }
        
        if (g->basicBuyDeck[type_index][level_index].SIZE > 0) {
            // Get the card from the buy deck
            int32_t bought_card = g->basicBuyDeck[type_index][level_index].array[g->basicBuyDeck[type_index][level_index].SIZE - 1];
            g->basicBuyDeck[type_index][level_index].SIZE--;
            
            // Add to player's graveyard (common practice in deck builders)
            pushbackVector(&current_player->graveyard, bought_card);
            
            log_engine("Bought card ID %d (input %d), added to graveyard", bought_card, *card_type);
        } else {
            log_engine("No cards available for type %d (basicBuyDeck[%d][%d] is empty)", *card_type, type_index, level_index);
        }
    }
    // Handle skill card purchase (-3 to -1)
    else if (*card_type >= -3 && *card_type <= -1) {
        log_engine("Skill card purchase not implemented yet (type %d)", *card_type);
    }
}

enum state get_next_state_buy_card_type(game* g, void* input_data) {
    if (!g || !input_data) return BUY_CARD_TYPE;
    
    int32_t* card_type = (int32_t*)input_data;
    
    if (*card_type == 0) {
        // Cancel purchase, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After buying a card, return to main menu
    return CHOOSE_MOVE;
}

// ========== REMOVE_HG State Implementation (Focus Function) ==========

bool validate_remove_hg(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) return true; // 0 means cancel
    
    if (*card_index > 0) {
        // Positive: remove from hand (1-based index)
        return (*card_index <= (int32_t)current_player->hand.SIZE);
    } else {
        // Negative: remove from graveyard (1-based index)
        int graveyard_index = -(*card_index);
        return (graveyard_index <= (int32_t)current_player->graveyard.SIZE);
    }
}

void process_remove_hg_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int32_t* card_index = (int32_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    if (*card_index == 0) {
        log_engine("Canceling Focus action");
        return;
    }
    
    log_engine("Processing REMOVE_HG (Focus) action: index %d", *card_index);
    
    if (*card_index > 0) {
        // Remove from hand (positive index, 1-based)
        int hand_index = *card_index - 1; // Convert to 0-based
        int32_t removed_card = current_player->hand.array[hand_index];
        
        // Shift remaining cards down
        for (int i = hand_index; i < (int)current_player->hand.SIZE - 1; i++) {
            current_player->hand.array[i] = current_player->hand.array[i + 1];
        }
        current_player->hand.SIZE--;
        
        log_engine("Focused (removed) card ID %d from hand", removed_card);
    } else {
        // Remove from graveyard (negative index, 1-based)
        int graveyard_index = (-(*card_index)) - 1; // Convert to 0-based
        int32_t removed_card = current_player->graveyard.array[graveyard_index];
        
        // Shift remaining cards down
        for (int i = graveyard_index; i < (int)current_player->graveyard.SIZE - 1; i++) {
            current_player->graveyard.array[i] = current_player->graveyard.array[i + 1];
        }
        current_player->graveyard.SIZE--;
        
        log_engine("Focused (removed) card ID %d from graveyard", removed_card);
    }
}

enum state get_next_state_remove_hg(game* g, void* input_data) {
    if (!g || !input_data) return REMOVE_HG;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Cancel, return to main menu
        return CHOOSE_MOVE;
    }
    
    // After focusing a card, return to main menu
    return CHOOSE_MOVE;
}

// ========== Position System Helper Functions ==========

// Convert linear coordinates to 1D grid position (1-9)
int coordinates_to_position(uint8_t x, uint8_t y) {
    return x + 1; // Linear grid: x=0 is position 1, x=1 is position 2, etc.
}

// Note: position_to_coordinates and calculate_distance removed as unused

// Check if a position is valid (within bounds)
bool is_valid_position(uint8_t x, uint8_t y) {
    return (x <= 8 && y == 0); // Linear grid: x=0-8, y always 0 for 1v1 mode
}

// ========== CHOOSE_MOVING_DIR State Implementation ==========

bool validate_choose_moving_dir(game* g, void* input_data) {
    if (!g || !input_data) return false;
    
    int8_t* direction = (int8_t*)input_data;
    // Valid directions: 0 (left) or 1 (right)
    if (*direction != 0 && *direction != 1) return false;
    
    // Check if the move would result in collision with opponent
    player* current_player = &g->players[g->now_turn_player_id];
    player* opponent = &g->players[1 - g->now_turn_player_id];
    
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    
    // Calculate final position after movement
    for (int i = 0; i < g->nowMOV; i++) {
        if (*direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
            } else {
                break; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
            } else {
                break; // Can't move further right
            }
        }
    }
    
    // Check if final position would collide with opponent
    if (opponent->locate[0] == new_x && opponent->locate[1] == new_y) {
        log_engine("Move direction %d blocked: target position (%d,%d) occupied by opponent", 
                   *direction, new_x, new_y);
        return false;
    }
    
    return true;
}

void process_choose_moving_dir_action(game* g, void* input_data) {
    if (!g || !input_data) return;
    
    int8_t* direction = (int8_t*)input_data;
    player* current_player = &g->players[g->now_turn_player_id];
    
    log_engine("Processing CHOOSE_MOVING_DIR action: direction %d, MOV: %d", *direction, g->nowMOV);
    
    // Calculate new position based on direction and movement points
    uint8_t current_x = current_player->locate[0];
    uint8_t current_y = current_player->locate[1];
    uint8_t new_x = current_x;
    uint8_t new_y = current_y;
    int moves_made = 0;
    
    // Move based on direction and available movement points
    for (int i = 0; i < g->nowMOV; i++) {
        if (*direction == 0) { // Left
            if (new_x > 0) {
                new_x--;
                moves_made++;
            } else {
                log_engine("Can't move further left from position (%d,%d)", new_x, new_y);
                break; // Can't move further left
            }
        } else { // Right
            if (new_x < 8) { // Linear grid: x can be 0-8
                new_x++;
                moves_made++;
            } else {
                log_engine("Can't move further right from position (%d,%d)", new_x, new_y);
                break; // Can't move further right
            }
        }
    }
    
    // Update position (validation already confirmed this is safe)
    current_player->locate[0] = new_x;
    current_player->locate[1] = new_y;
    
    int old_pos = coordinates_to_position(current_x, current_y);
    int new_pos = coordinates_to_position(new_x, new_y);
    
    if (moves_made > 0) {
        log_engine("Player %d moved from position %d (%d,%d) to position %d (%d,%d), used %d/%d MOV", 
                  g->now_turn_player_id, old_pos, current_x, current_y, new_pos, new_x, new_y, moves_made, g->nowMOV);
    } else {
        log_engine("Player %d couldn't move from position %d (%d,%d) - blocked by boundary", 
                  g->now_turn_player_id, old_pos, current_x, current_y);
    }
    
    // Reset movement points after using them
    g->nowMOV = 0;
}

enum state get_next_state_choose_moving_dir(game* g, void* input_data) {
    if (!g || !input_data) return CHOOSE_MOVING_DIR;
    
    // After processing movement, return to main menu
    return CHOOSE_MOVE;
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

