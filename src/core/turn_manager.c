#include "turn_manager.h"
#include "game_state.h"
#include "../core/game_engine.h"
#include "../logic/actions/attack.h"
#include "../logic/actions/defense.h"
#include "../logic/actions/movement.h"
#include "../logic/actions/focus.h"
#include "../logic/actions/buy_card.h"
#include "../ai/decision_maker.h"
#include "../ui/ui_manager.h"

// Deprecated: Turn Manager functionality removed.
// All phase execution is now handled by game_engine.

static TurnPhase g_current_phase;
static const TurnRules default_rules = {
    .energy_gain_per_turn = 1,
    .max_hand_size = 10,
    .draw_per_turn = 1,
    .max_actions_per_turn = 3
};

bool initialize_turn_manager(void) {
    g_current_phase = PHASE_BEGINNING;
    return true;
}

void shutdown_turn_manager(void) {
    // no resources to free
}

const TurnRules* get_turn_rules(void) {
    return &default_rules;
}

void begin_turn(GameState* state) {
    g_current_phase = PHASE_BEGINNING;
    // Gain energy at turn start
    state->players[state->now_turn_player_id].energy += default_rules.energy_gain_per_turn;
}

void process_phase(GameState* state) {
    switch (g_current_phase) {
        case PHASE_BEGINNING:
            handle_beginning_phase(state);
            g_current_phase = PHASE_DRAW;
            break;
        case PHASE_DRAW:
            handle_draw_phase(state);
            g_current_phase = PHASE_ACTION;
            break;
        case PHASE_ACTION:
            handle_action_phase(state);
            if (is_turn_ended(state)) {
                g_current_phase = PHASE_END;
            }
            break;
        case PHASE_END:
            handle_end_phase(state);
            break;
    }
}

void end_turn(GameState* state) {
    g_current_phase = PHASE_BEGINNING;
    state->now_turn_player_id = getNextPlayer(state);
}

bool can_perform_action(const GameState* state) {
    return get_actions_remaining(state) > 0;
}

bool perform_action(GameState* state) {
    // Placeholder: decrement actions if tracked
    return true;
}

void skip_action(GameState* state) {
    g_current_phase = PHASE_END;
}

bool is_turn_ended(const GameState* state) {
    return g_current_phase == PHASE_END;
}

int32_t get_actions_remaining(const GameState* state) {
    return default_rules.max_actions_per_turn;
}

// Phase handlers call into logic modules
void handle_beginning_phase(GameState* state) {
    // resolve beginning effects, e.g., buffs/debuffs
    // ...existing code...
}

void handle_draw_phase(GameState* state) {
    // draw cards per turn rules
    for (int i = 0; i < default_rules.draw_per_turn; i++) {
        drawCards(&state->players[state->now_turn_player_id], 1);
    }
}

void handle_action_phase(GameState* state) {
    int choice;
    if (isAIPlayer(state->now_turn_player_id)) {
        choice = chooseAIMove(state);
    } else {
        // For human player, input handler updates state->status to choice
        processInput(state);
        choice = state->status;
    }
    switch (choice) {
        case 0: // focus
            handle_focus(state);
            break;
        case 1: // attack
            handle_attack(state);
            break;
        case 2: // defense
            handle_defense(state);
            break;
        case 3: // movement
            handle_movement(state);
            break;
        case 6: // buy card
            handle_buy_card(state);
            break;
        case 10: // end turn
            skip_action(state);
            break;
        default:
            // unsupported action, skip
            skip_action(state);
            break;
    }
}

void handle_end_phase(GameState* state) {
    player* p = &state->players[state->now_turn_player_id];
    // Reset energy
    p->energy = 0;
    // Discard all hand cards
    discardAllHandCards(p);
    // Resolve end-of-turn effects
    resolveEndingEffects(state);
    // Draw six cards
    for (int i = 0; i < 6; ++i) {
        drawCards(p, 1);
    }
    // Replenish relics if mode is enabled
    if (state->relicMode) {
        replenishRelics(state);
    }
}