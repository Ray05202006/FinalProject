#include "rules.h"

bool tf_is_supply(int supply) { return supply >= TF_SUPPLY_FIRST && supply <= TF_SUPPLY_LAST && supply != 0; }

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
    int cost = tf_info(tf_supply_top(g, pid, supply))->cost;
    for (int other = 0; other < g->player_count; other++)
        if (g->players[other].team != g->players[pid].team && tf_ops(g, other)->buy_surcharge)
            cost += tf_ops(g, other)->buy_surcharge(g, other, supply);
    return cost;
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
    while (pile->size > 0 && tf_info(pile->at[pile->size - 1])->type == TF_CARD_METAMORPHOSIS)
        tf_unlock(g, pid, tf_take_top(pile));
    return card;
}

int tf_supply_of(const game* g, int pid, tf_card card) {
    if (card >= 1 && card <= TF_BASIC_CARDS) return card;
    if (tf_is_skill(card) && tf_info(card)->owner == g->players[pid].character) return -(int)tf_skill_slot(card) - 1;
    return 0;
}
