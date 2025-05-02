#include "skills.h"
#include "../../../src/core/game_engine.h"
#include "../../../src/logic/effects/damage.h"
#include "../../../src/logic/effects/buff.h"
#include "../../../src/logic/effects/healing.h"
#include "../../../src/logic/effects/debuff.h"
#include "../skill_info.h"

void handle_skill(GameState* gameState) {
    int skillIdx = select_skill_card(gameState);
    if (skillIdx < 0) {
        gameState->status = CHOOSE_MOVE;
        return;
    }
    SkillInfo info = getSkillInfo(skillIdx);
    int basicIdx = select_basic_card(gameState, info.requirementType);
    if (basicIdx < 0) {
        gameState->status = CHOOSE_MOVE;
        return;
    }
    int effectValue = calculate_skill_effect_value(basicIdx);
    execute_skill_effect(gameState, skillIdx, effectValue);
    addCardToPlayArea(gameState, skillIdx);
    addCardToPlayArea(gameState, basicIdx);
    gameState->status = CHOOSE_MOVE;
}

int select_skill_card(GameState* gameState) {
    // stub: always cancel
    return -1;
}

int select_basic_card(GameState* gameState, int requirementType) {
    // stub: always cancel
    return -1;
}

int calculate_skill_effect_value(int basicCardId) {
    // stub: simple mapping
    return basicCardId % 10;
}

void execute_skill_effect(GameState* gameState, int skillId, int effectValue) {
    SkillInfo info = getSkillInfo(skillId);
    player* target;
    switch (info.effectType) {
        case CARD_ATTACK:
            target = getTargetPlayer(gameState);
            apply_damage(gameState, target, effectValue);
            break;
        case CARD_DEFENSE:
            target = getCurrentPlayer(gameState);
            apply_defense_buff(target, effectValue);
            break;
        case CARD_MOVEMENT:
            // movement skill gives energy
            target = getCurrentPlayer(gameState);
            apply_energy_buff(target, effectValue);
            break;
        case CARD_SKILL:
            // generic skill: heal self
            target = getCurrentPlayer(gameState);
            apply_healing(target, effectValue);
            break;
        default:
            // unknown effect, do nothing
            break;
    }
}
