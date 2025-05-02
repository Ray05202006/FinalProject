#include "buff.h"

void apply_defense_buff(player* p, int amount) {
    p->defense += amount;
    if (p->defense > p->maxdefense) p->defense = p->maxdefense;
}

void apply_energy_buff(player* p, int amount) {
    p->energy += amount;
}

void apply_attack_buff(player* p, int amount) {
    // Stub: attack buff can be stored in temporary metadata if available
    // For now, increase energy as proxy for attack readiness
    p->energy += amount;
}