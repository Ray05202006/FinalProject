#ifndef TUI_H
#define TUI_H

#include "../../API/architecture.h" // Include game structures
#include <ncurses.h>
#include "../Interface/interface.h" // For receive/send_data functions
#include "getinput.h" // New unified input system

// --- TUI Constants ---
#define TIMEOUT_DURATION_MS 3000  // 3 second timeout for user input
#define RESET_TIMEOUT_MS 100      // Default timeout for main loop
#define GRAVEYARD_INPUT_TIMEOUT_MS 5000  // 5 second timeout for graveyard input

// --- Selection state structures ---
typedef enum {
    BOX_OPPONENT_SKILLS = 0,
    BOX_OPPONENT_HAND,
    BOX_OPPONENT_DECK,
    BOX_OPPONENT_GRAVEYARD,
    BOX_OPPONENT_PLAY_AREA,
    BOX_OPPONENT_METAMORPHOSIS,
    BOX_BASIC_DECK,
    BOX_POSITION_GRID,
    BOX_PLAYER_PLAY_AREA,
    BOX_PLAYER_METAMORPHOSIS,
    BOX_PLAYER_SKILLS,
    BOX_PLAYER_ATTACK_SKILLS,
    BOX_PLAYER_DEFENSE_SKILLS,
    BOX_PLAYER_MOVE_SKILLS,
    BOX_PLAYER_HAND,
    BOX_PLAYER_DECK,
    BOX_PLAYER_GRAVEYARD,
    BOX_COUNT
} selected_box_t;

// Navigation mode enumeration
typedef enum {
    NAVIGATION_MODE = 1,
    SELECT_KIND_SKILL_MODE,
    SELECT_CARD_MODE
} navigation_mode_t;

// Skill type enumeration
typedef enum {
    SKILL_ATK,
    SKILL_DEF,
    SKILL_MOV
} skill_type_t;

typedef struct {
    selected_box_t selected_box;
    int selected_card_index;
    navigation_mode_t current_mode;    // Changed from bool navigation_mode
    // New fields for Enter confirmation mode
    selected_box_t highlighted_box;    // Box currently highlighted by navigation
    int highlighted_card_index;        // Card currently highlighted by navigation
    bool details_confirmed;            // Whether current selection shows details
    // Pagination support
    int current_page;
    int cards_per_page;
    // New field for skill type selection
    skill_type_t selected_skill_type;  // Currently selected skill type
    // Flag to prevent auto-enter after ESC
    bool just_sent_stop_action;       // Prevents immediate re-entry after ESC
} selection_state_t;


// --- Core TUI functions ---
// Initialize the TUI system
void init_tui();
// Run the main TUI loop
void run_tui();
// Simple AI simulation function  
void simulate_ai_turn(game* game_state);
// Cleanup and close the TUI
void close_tui();

// --- Display functions ---
// Draw a box with given coordinates and dimensions
void draw_box(int x, int y, int width, int height);
// Draw a highlighted box for selected areas
void draw_highlighted_box(int x, int y, int width, int height, bool is_selected);

// --- Helper functions for reducing code duplication ---
// Common display initialization (clears screen, checks null pointer, draws title)
bool init_display_common(game *current_game_state);
// Get character names array (shared constant)
const char** get_character_names();
// Calculate main layout dimensions and positions
typedef struct {
    int main_width;
    int main_height; 
    int start_x;
    int start_y;
    int inner_x;
    int inner_y;
} layout_info_t;

// Detail area layout structure
typedef struct {
    int detail_start_x;
    int detail_start_y;
    int detail_width;
    int detail_height;
    int content_x;
    int content_y;
} detail_area_t;

void calculate_main_layout(layout_info_t *layout, bool is_selection_mode);
// Calculate detail area position and dimensions
void calculate_detail_area(detail_area_t *detail, int desired_height);
// Clear and draw detail area border with title
void draw_detail_area(const detail_area_t *detail, const char *title);
// Display the current game state with selection highlighting
void display_game_state_with_selection(game *current_game_state, selection_state_t *selection);
// Display the current game state
void display_game_state(game *current_game_state);
// Display help screen
void display_help_screen(game *current_game_state);
// Display card details in the bottom area
void display_card_details(game *current_game_state, selection_state_t *selection);
// Display state-specific prompts for user guidance
void display_state_prompts(game *current_game_state);
// Helper function to get state name as string
const char* get_state_name(enum state status);

// ========== ENHANCED INPUT PROCESSING FUNCTIONS ==========
// Process validated state input with comprehensive error handling
bool process_validated_state_input(int key, game* game_state);
// Enhanced input processing that tries validation first
bool process_enhanced_input(int key, game* game_state, selection_state_t* selection);
// Display error/success messages
void display_error_message(const char* message);
void display_error_with_suggestion(const char* error_msg, const char* suggestion);
void display_success_message(const char* message);

// ========== STATE PROMPT FUNCTIONS ==========
// Get comprehensive state prompt with detailed instructions
const char* get_state_prompt(enum state status, game* g);
// Get state-specific valid input ranges and examples
const char* get_state_input_hint(enum state status, game* g);

// --- Input handling functions ---
// Process player input based on game state
void process_player_input(int key, game *current_game_state);
// Process game state specific input (core game logic)
void process_game_state_input(int key, game *current_game_state);
// Process navigation input (arrow keys)
void process_navigation_input(int key, selection_state_t *selection, game *current_game_state);
// Process navigation mode input
void process_navigation_mode_input(int key, selection_state_t *selection, game *current_game_state);
// Process select kind skill mode input
void process_select_kind_skill_mode_input(int key, selection_state_t *selection, game *current_game_state);
// Process select card mode input
void process_select_card_mode_input(int key, selection_state_t *selection, game *current_game_state);
// Initialize selection state
void init_selection_state(selection_state_t *selection);

// --- Card selection functions ---
// Display card selection details in the bottom area
void display_card_selection_details(game *current_game_state, selection_state_t *card_selection);

// --- Game setup functions ---
// Choose game mode
int choose_game_mode();
// Choose character
int choose_character();
// Display character selection results
void display_character_selection(int player_char, int ai_char);

void init_tui_logging();
void close_tui_logging();
void log_tui(const char* format, ...);

// --- AI functions ---
void ai_make_decision(game* game_state);
void simulate_ai_turn(game* game_state);

#endif // TUI_H
