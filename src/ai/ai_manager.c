#include "ai_manager.h"
#include "decision_maker.h"
#include "../core/turn_manager.h"  // for handle action functions
#include "../logic/actions/attack.h"
#include "../logic/actions/defense.h"
#include "../logic/actions/movement.h"
#include "../logic/actions/focus.h"
#include "../logic/actions/buy_card.h"
#include "../logic/actions/skills.h"
#include "../logic/actions/special.h"

void executeAIDecision(GameState* state) {
    int choice = chooseAIMove(state);
    state->status = choice;
    switch (choice) {
        case 0:
            handle_focus(state);
            break;
        case USE_ATK:
            handle_attack(state);
            break;
        case USE_DEF:
            handle_defense(state);
            break;
        case USE_MOV:
            handle_movement(state);
            break;
        case USE_SKILL:
            handle_skill(state);
            break;
        case BUY_CARD_TYPE:
            handle_buy_card(state);
            break;
        case USE_METAMORPHOSIS:
            handle_special(state);
            break;
        case END_TURN:
            skip_action(state);
            break;
        default:
            // unsupported or focus repeat
            handle_focus(state);
            break;
    }
}