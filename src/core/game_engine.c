#include "game_engine.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../character/character_manager.h"
#include <stdarg.h>

// Static instance of the game state
static game current_game_state;

// State machine handlers array
static state_handler state_handlers[USE_METAMORPHOSIS + 1];

// Logging system
static FILE* engine_log_file = NULL;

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

    // Initialize card data system
    if (!init_card_data()) {
        log_engine("Failed to initialize card data!");
        return;
    }
    
    // Initialize basicBuyDeck
    setup_basicBuyDeck();
    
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
void check_game_end_condition() {
    for (int i = 0; i < 2; i++) {
        if (current_game_state.players[i].life <= 0) {
            log_engine("Game ended! Player %d wins!", 1 - i);
            return;
        }
    }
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
    int32_t attack_cards[3];
    int count;
    
    // Level 1-3 Attack cards
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 1, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[0][0], attack_cards[j]); // LV1 attack
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 2, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[0][1], attack_cards[j]); // LV2 attack
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 3, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[0][2], attack_cards[j]); // LV3 attack
        }
    }
    
    // Defense cards
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 1, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[1][0], attack_cards[j]); // LV1 defense
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 2, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[1][1], attack_cards[j]); // LV2 defense
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 3, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[1][2], attack_cards[j]); // LV3 defense
        }
    }
    
    // Move cards
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 1, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[2][0], attack_cards[j]); // LV1 move
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 2, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[2][1], attack_cards[j]); // LV2 move
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 3, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[2][2], attack_cards[j]); // LV3 move
        }
    }
    
    // General cards (only level 1)
    get_basic_cards_by_type_level(CARD_TYPE_GENERAL, 1, attack_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            pushbackVector(&current_game_state.basicBuyDeck[3][0], attack_cards[j]); // General
        }
    }
    
    log_engine("Basic buy deck initialized");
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

bool validate_buy_card_type(game* g, void* input_data);
void process_buy_card_type_action(game* g, void* input_data);
enum state get_next_state_buy_card_type(game* g, void* input_data);

bool validate_remove_hg(game* g, void* input_data);
void process_remove_hg_action(game* g, void* input_data);
enum state get_next_state_remove_hg(game* g, void* input_data);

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
    
    if (current > USE_METAMORPHOSIS) {
        log_engine("Invalid game state: %d", current);
        return;
    }
    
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
    
    // Reset energy to 0
    current_player->energy = 0;
    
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
        return;
    }
    
    // Get card from hand (convert to 0-based index)
    int32_t card_id = current_player->hand.array[*card_index - 1];
    
    // Add to attack value
    g->nowATK += get_card_attack_value_real(card_id);
    
    // Move card from hand to usecards
    pushbackVector(&current_player->usecards, card_id);
    
    // Remove from hand
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    log_engine("Used attack card %d, total ATK: %d", card_id, g->nowATK);
}

enum state get_next_state_use_atk(game* g, void* input_data) {
    if (!g || !input_data) return USE_ATK;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Player chose to stop, check if there are knockback effects
        // TODO: Check for knockback effects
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
    
    g->nowDEF += get_card_defense_value_real(card_id);
    current_player->defense += get_card_defense_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    log_engine("Used defense card %d, total DEF: %d", card_id, g->nowDEF);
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
    
    g->nowMOV += get_card_move_value_real(card_id);
    
    pushbackVector(&current_player->usecards, card_id);
    
    for (int i = *card_index - 1; i < current_player->hand.SIZE - 1; i++) {
        current_player->hand.array[i] = current_player->hand.array[i + 1];
    }
    current_player->hand.SIZE--;
    
    log_engine("Used move card %d, total MOV: %d", card_id, g->nowMOV);
}

enum state get_next_state_use_mov(game* g, void* input_data) {
    if (!g || !input_data) return USE_MOV;
    
    int32_t* card_index = (int32_t*)input_data;
    
    if (*card_index == 0) {
        // Check if movement direction selection is needed
        // TODO: Implement movement direction logic
        return CHOOSE_MOVE;
    }
    
    return USE_MOV;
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
            log_engine("No cards available for type %d", *card_type);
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