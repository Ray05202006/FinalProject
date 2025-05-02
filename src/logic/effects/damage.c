#include "damage.h"
#include "../../core/game_engine.h"

void apply_damage(GameState* gameState, player* target, int damage) {
    if (damage <= 0) return;
    int actual = damage;
    // Apply defense
    if (target->defense > 0) {
        if (target->defense >= actual) {
            target->defense -= actual;
            actual = 0;
        } else {
            actual -= target->defense;
            target->defense = 0;
        }
    }
    // Apply remaining to life
    if (actual > 0) {
        reducePlayerLife(target, actual);
        handleDamageSpecialEffects(gameState, target, actual);
    }
}