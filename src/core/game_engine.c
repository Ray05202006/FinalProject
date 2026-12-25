#include "game_engine.h"
#include "energy_system.h"
#include "rng.h"
#include "../util/card.h"
#include "../util/card_data.h"
#include "../character/redHood_functions.h"
#include "../character/character_manager.h"
#include "../character/alice_functions.h"
#include "../character/sleepingBeauty_functions.h"
#include "../character/mulan_functions.h"
#include "../character/kaguya_functions.h"
#include "persistent_effects.h"
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>


// Static instance of the game state
static game current_game_state;

// State machine handlers array
static state_handler state_handlers[USE_METAMORPHOSIS + 1];

// Logging system
static FILE* engine_log_file = NULL;
static bool engine_log_enabled = true;

// Position system helper functions (forward declarations)
int coordinates_to_position(uint8_t x, uint8_t y);
bool is_valid_position(uint8_t x, uint8_t y);

// Combat system helper functions (forward declarations)
bool is_target_in_range(game* g, int target_player_id);
int calculate_final_damage(int attack_value, int defense_value);
void apply_damage_to_player(game* g, uint8_t target_player_id, int damage);

// State machine initialization (forward declaration)
void init_state_machine(state_handler* state_handlers);

// Note: init_client and destroy_client are implemented in Interface/interface.c

// ========== Logging System Implementation ==========

void init_engine_logging() {
    if (!engine_log_enabled) return;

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

void set_engine_log_enabled(bool enabled) {
    engine_log_enabled = enabled;
}

void log_engine(const char* format, ...) {
    if (!engine_log_enabled) return;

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
    
    // 隨機分配先後攻 (0 or 1)
    current_game_state.now_turn_player_id = rng_below(2);
    
    log_engine("Random turn order assigned - Player %d goes first", current_game_state.now_turn_player_id);

    initialize_character(&current_game_state.players[0], player0_character);
    initialize_character(&current_game_state.players[1], player1_character);
    for(uint8_t i = 0; i < 4; i++) {
        complete_character_initialization(i, &current_game_state.players[i].character); 
    }
    
    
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
    setup_basicBuyDeck(&current_game_state);

    // Setup starting decks for both players with different hand sizes based on turn order
    // First player (先攻) gets 4 cards, second player (後攻) gets 6 cards
    int player0_hand_size = (current_game_state.now_turn_player_id == 0) ? 4 : 6;
    int player1_hand_size = (current_game_state.now_turn_player_id == 1) ? 4 : 6;
    
    log_engine("Player 0 initial hand size: %d cards", player0_hand_size);
    log_engine("Player 1 initial hand size: %d cards", player1_hand_size);
    
    setup_character_deck(&current_game_state.players[0], player0_hand_size);
    setup_character_deck(&current_game_state.players[1], player1_hand_size);
    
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
    init_state_machine(state_handlers);

    current_game_state.status = CHOOSE_MOVE; // Initial game state

    // Initialize game variables
    current_game_state.nowATK = 0;
    current_game_state.nowDEF = 0;
    current_game_state.nowMOV = 0;
    current_game_state.nowUsingCardID = 0;
    current_game_state.totalDamage = 0;
    // Remove first_action_of_turn reference - not in architecture

    // Clear relics array
    memset(current_game_state.relic, 0, sizeof(current_game_state.relic));

    log_engine("Game initialized: Player 0 (%d) vs Player 1 (%d)", 
           player0_character, player1_character);
    process_action_phase(&current_game_state); // Start the action phase
    log_engine("Game setup complete. Players ready to start.");
    for(int i = 1; i <= current_game_state.players[0].hand.SIZE; i++) { // 1-based: iterate from 1 to SIZE
        log_engine("Player 0 Hand Card %d: ID %d", i, current_game_state.players[0].hand.array[i]);
    }
    for(int i = 1; i <= current_game_state.players[1].hand.SIZE; i++) { // 1-based: iterate from 1 to SIZE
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


// Helper function to simulate engine providing state to client
void engine_provide_state_to_client_api(game *target_game_state_buffer) {
    if (target_game_state_buffer) {
        memcpy(target_game_state_buffer, &current_game_state, sizeof(game));
    }
}

// Whether the current state would accept this input, without applying it
bool is_state_input_legal(void* input_data) {
    game* g = &current_game_state;
    state_handler* handler = &state_handlers[g->status];
    return handler->validate_input && handler->validate_input(g, input_data);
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
    
    // 🔥 被動效果回合開始重置（在所有其他初始化之前）
    if (current_player->character == 0) { // Little Red Hood
        redHood_turn_start_reset(g, g->now_turn_player_id);
    } else if (current_player->character == 3) { // Alice
        alice_reset_passive_states(current_player);
    } else if (current_player->character == 5) { // Kaguya
        kaguya_turn_start_check(g, g->now_turn_player_id);
    }
    // TODO: 其他角色的被動效果重置可以在這裡添加
    
    // Initialize energy system for this turn
    energy_turn_start(g, g->now_turn_player_id);
    
    // Reset turn variables
    g->nowATK = 0;
    g->nowDEF = 0;
    g->nowMOV = 0;
    g->nowUsingCardID = 0;
    g->totalDamage = 0;
    // Remove first_action_of_turn reference - not in architecture
    
    // 處理持續效果觸發（在角色特定效果之前）
    process_turn_start_persistent_effects(g, g->now_turn_player_id);
    
    // Character-specific turn start effects
    switch(current_player->character) {
        case 0: // Red Hood
            // Initialize action tracking for system invasion
            redHood_init_action_tracking(g->now_turn_player_id);
            // Initialize cache mapping if not already done
            if (redHood_find_cache_slot_for_metamorphosis(g->now_turn_player_id, 0) == -1) {
                redHood_init_cache_mapping(g->now_turn_player_id);
            }
            // Initialize hood system
            redHood_init_hood_system(g->now_turn_player_id);
            break;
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
    
    // 使用新的場區清理系統替換暴力清理
    cleanup_play_area(g, g->now_turn_player_id, CLEANUP_PHASE);
    
    // Reset defense to 0
    current_player->defense = 0;
    
    // 🔥 清理臨時被動效果狀態
    if (current_player->character == 0) { // Little Red Hood
        // 清理當前回合的加成效果（如過載燃燒、變異感應的加成）
        redHood_reset_turn_passive_effects(g->now_turn_player_id);
    }
    // TODO: 其他角色的臨時效果清理可以在這裡添加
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
    player* opponent = &g->players[1 - g->now_turn_player_id];
    log_engine("Processing end phase for player %d", g->now_turn_player_id);
    
    // Process energy system turn end (resets energy to 0)
    energy_turn_end(g, g->now_turn_player_id);
    
    // Discard all hand cards (使用安全的棄牌堆新增)
    for (int i = 1; i <= current_player->hand.SIZE; i++) { // 1-based: iterate from 1 to SIZE
        int card_id = current_player->hand.array[i];
        add_to_graveyard_with_poison_check(g, current_player, opponent, card_id);
    }
    current_player->hand.SIZE = 0;
    
    // 使用新的場區清理系統
    cleanup_play_area(g, g->now_turn_player_id, END_PHASE);
    
    // Check and execute Alice passive effects before drawing
    alice_check_and_execute_passives(g, g->now_turn_player_id);
    
    // Check and execute Kaguya turn end effects
    if (current_player->character == 5) { // Kaguya
        kaguya_turn_end_check(g, g->now_turn_player_id);
    }
    
    // Draw 6 cards
    draw_cards(current_player, 6);
    log_engine("Player %d drew 6 cards, new hand size: %d", 
               g->now_turn_player_id, current_player->hand.SIZE);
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

// Apply damage to target player (with passive effect integration)
void apply_damage_to_player(game* g, uint8_t target_player_id, int damage) {
    if (!g || target_player_id >= 2 || damage <= 0) return;
    
    player* target = &g->players[target_player_id];
    
    // 🔥 整合小紅帽兜帽系統被動檢查
    if (target->character == 0) { // Little Red Hood
        // 確定攻擊者ID（簡化假設為當前玩家的對手）
        uint8_t attacker_id = 1 - target_player_id;
        
        // 使用智能傷害處理函數檢查被動效果
        int result = redHood_apply_damage_with_passive_check(g, target_player_id, damage, attacker_id);
        
        if (result == -1) {
            // 兜帽系統觸發，需要狀態轉換讓玩家選擇
            log_engine("[DAMAGE] Hood System triggered for P%d, damage %d pending player input", 
                       target_player_id, damage);
            // TODO: 在完整實作中，這裡應該設置遊戲狀態轉換到DROP_CARD
            // 暫時跳過直接傷害處理，等待兜帽系統處理完成
            return;
        } else if (result >= 0) {
            // 有其他被動效果減免，使用減免後的傷害值
            damage = result;
            log_engine("[DAMAGE] Passive effects applied, final damage: %d", damage);
        }
    }
    
    // 🔥 整合花木蘭防禦反擊系統被動檢查
    if (target->character == 4) { // Mulan
        // 使用智能傷害處理函數檢查防禦反擊機制
        int result = mulan_apply_damage_with_defensive_counter_check(g, target_player_id, damage);
        
        if (result == -1) {
            // 防禦反擊系統觸發，需要狀態轉換讓玩家選擇
            log_engine("[DAMAGE] Mulan Defensive Counter triggered for P%d, damage %d pending player input", 
                       target_player_id, damage);
            // 設置遊戲狀態轉換到GET_KI讓玩家選擇是否使用防禦反擊
            g->status = GET_KI;
            // 切換當前回合玩家到受傷的花木蘭以便進行選擇
            g->now_turn_player_id = target_player_id;
            return;
        } else if (result >= 0) {
            // 有其他被動效果減免，使用減免後的傷害值
            damage = result;
            log_engine("[DAMAGE] Mulan passive effects applied, final damage: %d", damage);
        }
    }
    
    // 🔥 整合輝夜姬注定審判反擊系統檢查
    if (target->character == 5) { // Kaguya
        player_extensions* ext = &g_player_extensions[target_player_id];
        
        // 檢查是否有注定審判效果啟用
        if (ext->kaguya_effects.destined_judgment_active) {
            // 檢查是否有可用的反擊卡片
            if (kaguya_check_counter_attack_condition(g, target_player_id)) {
                log_engine("[DAMAGE] Kaguya Destined Judgment counter available for P%d, damage %d pending player input",
                           target_player_id, damage);
                
                // 設置遊戲狀態轉換到 CHOOSE_CARD_BACK 讓玩家選擇反擊卡片
                g->status = CHOOSE_CARD_BACK;
                g->now_turn_player_id = target_player_id;
                
                // 暫存傷害值等待反擊處理完成
                g->totalDamage += damage; // 先記錄傷害但不實際應用
                return;
            }
        }
    }
    
    // 正常的傷害應用邏輯
    target->life -= damage;
    
    if (target->life < 0) {
        target->life = 0;
    }
    
    // 更新總傷害值
    g->totalDamage += damage;
    
    log_engine("Applied %d damage to player %d, remaining life: %d, total damage this turn: %d", 
               damage, target_player_id, target->life, g->totalDamage);
    
    // 🔥 檢查睡美人血祭之禮被動觸發
    uint8_t attacker_id = g->now_turn_player_id;
    player* attacker = &g->players[attacker_id];
    
    if (attacker->character == 2) { // Sleeping Beauty
        // 檢查是否達到血祭之禮觸發條件
        bool should_trigger_blood_sacrifice = false;
        
        // 檢查是否有血祭之禮蛻變牌（ID 144）
        bool has_blood_sacrifice = false;
        for (int i = 1; i <= attacker->metamorphosis.SIZE; i++) {
            if (attacker->metamorphosis.array[i] == 144) {
                has_blood_sacrifice = true;
                break;
            }
        }
        
        // 檢查傷害閾值和回合限制
        if (has_blood_sacrifice && !attacker->sleepingBeauty.usedmeta2) {
            if (g->totalDamage >= 2 && g->totalDamage < 4) {
                should_trigger_blood_sacrifice = true;
                log_engine("Blood sacrifice Lv1 triggered (damage >= 2)");
            } else if (g->totalDamage >= 4 && g->totalDamage < 6) {
                should_trigger_blood_sacrifice = true;
                log_engine("Blood sacrifice Lv2 triggered (damage >= 4)");
            } else if (g->totalDamage >= 6) {
                should_trigger_blood_sacrifice = true;
                log_engine("Blood sacrifice Lv3 triggered (damage >= 6)");
            }
        }
        
        // 如果需要觸發血祭之禮，設置遊戲狀態轉換
        if (should_trigger_blood_sacrifice) {
            // 標記血祭之禮已使用（每回合限一次）
            attacker->sleepingBeauty.usedmeta2 = 1;
            
            // TODO: 設置狀態轉換到RECYCLE_CARD
            // 在完整實作中，這裡應該暫停當前流程，讓玩家選擇要回收的攻擊牌
            log_engine("Blood sacrifice passive triggered - player should choose attack card to recycle");
        }
    }
}

// ========== Card History Helper Implementation ==========

/**
 * 獲取玩家前一張使用的卡牌ID
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 前一張卡牌的ID，如果沒有前一張卡牌則返回0
 */
int32_t get_previous_card_id(game* g, uint8_t player_id) {
    if (!g || player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    // 從 usecards 向量獲取最後一張使用的卡牌
    if (p->usecards.SIZE > 0) {
        int32_t previous_card = p->usecards.array[p->usecards.SIZE - 1];
        log_engine("Previous card ID for player %d: %d", player_id, previous_card);
        return previous_card;
    }
    
    log_engine("No previous card found for player %d", player_id);
    return 0; // 沒有前一張卡牌
}

