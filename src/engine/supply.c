#include <stdio.h>

#include "rules.h"

static const tf_pile* skill_supply(const game* g, int pid, int supply) { return &g->players[pid].skills[-supply - 1]; }

int tf_supply_left(const game* g, int pid, int supply) {
    return supply > 0 ? g->supply[supply] : skill_supply(g, pid, supply)->size;
}

tf_card tf_supply_top(const game* g, int pid, int supply) {
    if (tf_supply_left(g, pid, supply) == 0) return TF_NO_CARD;
    if (supply > 0) return (tf_card)supply;
    const tf_pile* pile = skill_supply(g, pid, supply);
    return pile->at[pile->size - 1];
}

int tf_supply_cost(const game* g, int pid, int supply) {
    int cost = tf_cost(tf_supply_top(g, pid, supply));
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->surcharge)
            cost += tf_ops(g, other)->surcharge(g, other, pid, supply);
    return cost;
}

void tf_supply_costs(const game* g, int pid, uint8_t costs[TF_SUPPLIES]) {
    for (int supply = 0; supply <= TF_SUPPLY_LAST; supply++) costs[supply - TF_SUPPLY_FIRST] = (uint8_t)tf_cost((tf_card)supply);
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++)
        costs[-slot - 1 - TF_SUPPLY_FIRST] = (uint8_t)tf_cost(tf_supply_top(g, pid, -slot - 1));
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->surcharged)
            for (tf_set left = tf_ops(g, other)->surcharged(g, other, pid); left; left &= left - 1) {
                int supply = __builtin_ctzll(left) + TF_SET_FIRST;
                costs[supply - TF_SUPPLY_FIRST] = (uint8_t)tf_supply_cost(g, pid, supply);
            }
}

static bool can_afford(const game* g, int pid, int supply) {
    return tf_supply_cost(g, pid, supply) <= g->players[pid].energy;
}

bool tf_can_buy(const game* g, int pid, int supply) {
    return tf_supply_left(g, pid, supply) > 0 && can_afford(g, pid, supply);
}

// Bit n for each basic card n that is left.
static uint32_t basics_left(const game* g) {
    // The first eight at once: adding 0x7F sets the highest bit of a byte unless it is
    // 0, and the product moves these bits side by side.
    const uint8_t* s = &g->supply[1];
    uint64_t eight = (uint64_t)s[0] | (uint64_t)s[1] << 8 | (uint64_t)s[2] << 16 | (uint64_t)s[3] << 24 |
                     (uint64_t)s[4] << 32 | (uint64_t)s[5] << 40 | (uint64_t)s[6] << 48 | (uint64_t)s[7] << 56;
    uint64_t some = (eight + 0x7F7F7F7F7F7F7F7FULL) >> 7 & 0x0101010101010101ULL;
    return (uint32_t)(some * 0x0102040810204080ULL >> 56) << 1 | (uint32_t)(s[8] != 0) << 9 | (uint32_t)(s[9] != 0) << 10;
}

tf_set tf_affordable(const game* g, int pid) {
    const player* p = &g->players[pid];
    int energy = tf_min(p->energy, TF_ENOUGH_ENERGY);
    if (energy == 0) return 0;  // nothing is free
    tf_set found = (tf_set)(basics_left(g) & tf_basics_for[energy]) << -TF_SET_FIRST;
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++) {
        const tf_pile* pile = &p->skills[slot];
        int size = pile->size, cost = tf_cost(pile->at[size - (size > 0)]);
        found |= tf_set_of((size > 0) & (cost <= energy), -slot - 1);
    }
    // A surcharge only makes a price higher.
    if (g->price_raisers == 0) return found;
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->surcharged)
            for (tf_set left = found & tf_ops(g, other)->surcharged(g, other, pid); left; left &= left - 1) {
                int supply = __builtin_ctzll(left) + TF_SET_FIRST;
                if (!can_afford(g, pid, supply)) found &= ~tf_set_of(true, supply);
            }
    return found;
}

bool tf_can_buy_anything(const game* g, int pid) {
    int energy = tf_min(g->players[pid].energy, TF_ENOUGH_ENERGY);
    // Some basic card is nearly always cheap enough.
    bool basic = (basics_left(g) & tf_basics_for[energy]) != 0, broke = energy == 0;
    return g->price_raisers == 0 && (basic | broke) ? basic : tf_affordable(g, pid) != 0;
}

void tf_unlock(game* g, int pid, tf_card card) {
    tf_log(g, "玩家 %d 解鎖蛻變牌 %s", pid + 1, tf_info(card)->name);
    if (tf_ops(g, pid)->unlock && tf_ops(g, pid)->unlock(g, pid, card)) {
        tf_remove_card(g, card);
        return;
    }
    tf_push(&g->players[pid].metamorphosis, card);
}

// Taking the card above a metamorphosis card reveals it.
tf_card tf_take_skill(game* g, int pid, enum tf_slot slot) {
    tf_pile* pile = &g->players[pid].skills[slot];
    tf_card card = tf_take_top(pile);
    while (pile->size > 0 && tf_is_type(pile->at[pile->size - 1], TF_TYPE(TF_CARD_METAMORPHOSIS)))
        tf_unlock(g, pid, tf_take_top(pile));
    return card;
}

int tf_supply_of(const game* g, int pid, tf_card card) {
    if (card >= 1 && card <= TF_BASIC_CARDS) return card;
    if (tf_is_skill(card) && tf_belongs_to(card, g->players[pid].character)) return -(int)tf_skill_slot(card) - 1;
    return 0;
}

// ---------------------------------------------------------------- the opponents' supplies

int tf_enemy_supply(int owner, int supply) { return supply < 0 ? supply - TF_SLOT_COUNT * (owner / 2) : supply; }

static int own_number(int number) { return number < 0 ? -((-number - 1) % TF_SLOT_COUNT) - 1 : number; }

static int supply_owner(const game* g, int pid, int number) {
    if (number > 0) return tf_enemy(g, pid);
    return (-number - 1) / TF_SLOT_COUNT * 2 + (g->players[pid].team == 0 ? 1 : 0);
}

bool tf_is_enemy_supply(const game* g, int pid, int number) {
    if (number >= 0) return number > 0 && number <= TF_SUPPLY_LAST;
    int owner = supply_owner(g, pid, number);
    return owner < g->player_count && g->players[owner].life > 0;
}

tf_card tf_enemy_supply_top(const game* g, int pid, int number) {
    return tf_supply_top(g, supply_owner(g, pid, number), own_number(number));
}

void tf_enemy_supply_name(const game* g, int pid, int number, char* out, size_t cap) {
    if (number < 0 && g->player_count > 2)
        snprintf(out, cap, "玩家 %d 的%s", supply_owner(g, pid, number) + 1, tf_supply_name(own_number(number)));
    else snprintf(out, cap, "%s", tf_supply_name(own_number(number)));
}
