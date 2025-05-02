#include "debuff.h"
#include "buff.h"  // for clearVector, pushbackVector if needed
#include "../../core/game_engine.h"

void apply_defense_debuff(player* p, int amount) {
    if (amount <= 0) return;
    if (p->defense <= amount) {
        p->defense = 0;
    } else {
        p->defense -= amount;
    }
}

void apply_energy_debuff(player* p, int amount) {
    if (amount <= 0) return;
    if (p->energy <= amount) {
        p->energy = 0;
    } else {
        p->energy -= amount;
    }
}

void apply_poison_debuff(GameState* gameState, player* target, int poisonLevel, int count) {
    if (count <= 0) return;
    // Use existing Snow White mechanism
    handleSnowWhitePoisoning(gameState, target, poisonLevel, count);
}