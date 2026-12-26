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
        if (tf_ops(g, other)->buy_surcharge)
            cost += tf_ops(g, other)->buy_surcharge(g, other, pid, supply);
    return cost;
}

static bool can_afford(const game* g, int pid, int supply) {
    return tf_supply_cost(g, pid, supply) <= g->players[pid].energy;
}

bool tf_can_buy(const game* g, int pid, int supply) {
    return tf_supply_left(g, pid, supply) > 0 && can_afford(g, pid, supply);
}

int tf_list_supplies(const game* g, int pid, int32_t* out, int cap) {
    const player* p = &g->players[pid];
    int count = 0;
    bool surcharge = false;
    TF_EACH_OPPONENT(g, other, pid) surcharge |= tf_ops(g, other)->buy_surcharge != NULL;
    // A surcharge only makes a price higher, so it is asked for last.
    for (int slot = TF_SLOT_COUNT - 1; slot >= 0 && count < cap; slot--) {
        const tf_pile* pile = &p->skills[slot];
        if (pile->size > 0 && tf_cost(pile->at[pile->size - 1]) <= p->energy &&
            (!surcharge || can_afford(g, pid, -slot - 1)))
            out[count++] = -slot - 1;
    }
    uint32_t basics = tf_basics_for[tf_min(p->energy, TF_ENOUGH_ENERGY)];
    for (; basics && count < cap; basics &= basics - 1) {
        int card = __builtin_ctz(basics);
        if (g->supply[card] > 0 && (!surcharge || can_afford(g, pid, card))) out[count++] = card;
    }
    return count;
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
    if (number == 0 || number > TF_SUPPLY_LAST) return false;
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
