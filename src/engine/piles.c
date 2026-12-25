#include <stdlib.h>
#include <string.h>

#include "rules.h"

// splitmix64
uint32_t tf_random(game* g, uint32_t bound) {
    uint64_t z = (g->rng += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return (uint32_t)(((z ^ (z >> 31)) >> 32) * bound >> 32);
}

void tf_push(tf_pile* pile, tf_card card) {
    if (pile->size >= TF_PILE_CAPACITY) abort();
    pile->at[pile->size++] = card;
}

tf_card tf_take(tf_pile* pile, int index) {
    if (index < 0 || index >= pile->size) abort();
    tf_card card = pile->at[index];
    memmove(&pile->at[index], &pile->at[index + 1], (size_t)(pile->size - index - 1) * sizeof(pile->at[0]));
    pile->size--;
    return card;
}

tf_card tf_take_top(tf_pile* pile) { return tf_take(pile, pile->size - 1); }

int tf_count(const tf_pile* pile, tf_card card) {
    int count = 0;
    for (int i = 0; i < pile->size; i++) count += pile->at[i] == card;
    return count;
}

void tf_shuffle(game* g, tf_pile* pile) {
    for (int i = pile->size - 1; i > 0; i--) {
        int j = (int)tf_random(g, (uint32_t)i + 1);
        tf_card card = pile->at[i];
        pile->at[i] = pile->at[j];
        pile->at[j] = card;
    }
}

tf_card tf_find_card(int character, enum tf_card_type type, int nth) {
    for (int card = 1; card < TF_CARD_COUNT; card++)
        if (tf_info((tf_card)card)->owner == character && tf_info((tf_card)card)->type == type && nth-- == 0)
            return (tf_card)card;
    return TF_NO_CARD;
}

int tf_metas(const player* p, tf_card card) { return tf_count(&p->metamorphosis, card); }

bool tf_ready_deck(game* g, int pid) {
    player* p = &g->players[pid];
    if (p->deck.size == 0) {
        p->deck = p->discard;
        p->discard.size = 0;
        tf_shuffle(g, &p->deck);
    }
    return p->deck.size > 0;
}

void tf_draw(game* g, int pid, int count) {
    player* p = &g->players[pid];
    int drawn = 0;
    for (; drawn < count && tf_ready_deck(g, pid); drawn++) tf_push(&p->hand, tf_take_top(&p->deck));
    if (drawn > 0) tf_log(g, "玩家 %d 抽 %d 張牌", pid + 1, drawn);
}

static void put_in_discard(game* g, int pid, tf_card card, bool from_hand) {
    tf_push(&g->players[pid].discard, card);
    for (int other = 0; other < g->player_count; other++)
        if (tf_opposes(g, other, pid) && tf_ops(g, other)->enemy_discarded)
            tf_ops(g, other)->enemy_discarded(g, other, pid, card, from_hand);
}

void tf_to_discard(game* g, int pid, tf_card card) { put_in_discard(g, pid, card, false); }

void tf_discard_hand_card(game* g, int pid, int index) {
    tf_card card = tf_take(&g->players[pid].hand, index);
    tf_log(g, "玩家 %d 棄掉 %s", pid + 1, tf_info(card)->name);
    put_in_discard(g, pid, card, true);
}

void tf_discard_hand(game* g, int pid) {
    player* p = &g->players[pid];
    while (p->hand.size > 0) put_in_discard(g, pid, tf_take(&p->hand, 0), true);
}

void tf_mill(game* g, int pid, int count) {
    player* p = &g->players[pid];
    for (int i = 0; i < count && p->deck.size > 0; i++) {
        tf_card card = tf_take_top(&p->deck);
        tf_log(g, "玩家 %d 的牌庫頂 %s 進入棄牌堆", pid + 1, tf_info(card)->name);
        tf_to_discard(g, pid, card);
    }
}

void tf_remove_card(game* g, tf_card card) { tf_push(&g->removed, card); }

static int take_all(tf_pile* pile, tf_card card) {
    int taken = 0;
    for (int i = pile->size - 1; i >= 0; i--) {
        if (pile->at[i] != card) continue;
        tf_take(pile, i);
        taken++;
    }
    return taken;
}

int tf_confiscate(game* g, int pid, tf_card card) {
    player* p = &g->players[pid];
    int in_deck = take_all(&p->deck, card);
    if (in_deck > 0) tf_shuffle(g, &p->deck);
    int taken = in_deck + take_all(&p->hand, card) + take_all(&p->discard, card) + take_all(&p->play, card);
    for (int i = 0; i < p->lasting_count; i++) {
        if (p->lasting[i].paid != card) continue;
        p->lasting[i].paid = TF_NO_CARD;
        taken++;
    }
    return taken + (tf_ops(g, pid)->give_up ? tf_ops(g, pid)->give_up(g, pid, card) : 0);
}

tf_card tf_card_at(const player* p, int32_t value) {
    const tf_pile* pile = value > 0 ? &p->hand : &p->discard;
    int index = (value > 0 ? value : -value) - 1;
    return index >= 0 && index < pile->size ? pile->at[index] : TF_NO_CARD;
}

bool tf_can_remove(const player* p, int32_t value) {
    int type = tf_info(tf_card_at(p, value))->type;
    return type != TF_CARD_NONE && type != TF_CARD_MATCH;
}

tf_card tf_take_card_at(player* p, int32_t value) {
    return value > 0 ? tf_take(&p->hand, value - 1) : tf_take(&p->discard, -value - 1);
}
