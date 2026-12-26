#include <stdlib.h>
#include <string.h>

#include "rules.h"

int tf_count_many(const tf_pile* pile, tf_card card) {
    int count = 0;
    for (int i = 0; i < pile->size; i++) count += pile->at[i] == card;
    return count;
}

void tf_copy_pile(tf_pile* copy, const tf_pile* pile) {
    enum { FIRST = 32 - offsetof(tf_pile, at) };  // nearly every pile fits into the first 32 bytes
    memcpy(copy, pile, 32);
    if (pile->size > FIRST) memcpy(&copy->at[FIRST], &pile->at[FIRST], (size_t)(pile->size - FIRST));
}

// ---------------------------------------------------------------- shuffling

// The shuffle settles one place after the other, beginning with the top. So the
// top cards of a loose pile are known before anything has to be done for the rest.
static inline void settle_down_to(tf_pile* pile, int loose) {
    uint64_t rng = pile->rng;
    for (int i = pile->loose - 1; i >= loose && i > 0; i--) {
        int j = (int)tf_next_random(&rng, (uint32_t)i + 1);
        tf_card card = pile->at[i];
        pile->at[i] = pile->at[j];
        pile->at[j] = card;
    }
    pile->rng = rng;
    pile->loose = (uint16_t)(loose > 1 ? loose : 0);
}

void tf_settle_top(tf_pile* pile, int cards) {
    int loose = pile->size - cards;
    if (loose < pile->loose) settle_down_to(pile, loose);
}

void tf_settle(tf_pile* pile) {
    if (pile->loose > 0) settle_down_to(pile, 0);
}

void tf_shuffle(game* g, tf_pile* pile) {
    tf_settle(pile);
    if (pile->size < 2) return;
    pile->loose = pile->size;
    pile->rng = g->rng;
    tf_skip_random(g, pile->size - 1);
    if (!g->is_plan) tf_settle(pile);
}

// An empty pile takes over the cards of another one, shuffled.
void tf_reshuffle(game* g, tf_pile* pile, tf_pile* from) {
    pile->size = from->size;
    memcpy(pile->at, from->at, from->size);
    from->size = 0;
    tf_shuffle(g, pile);
}

// ---------------------------------------------------------------- the piles of a player

void tf_draw(game* g, int pid, int count) {
    player* p = &g->players[pid];
    int drawn = 0;
    while (drawn < count && tf_ready_deck(g, pid)) {
        int cards = tf_min(count - drawn, p->deck.size), size = p->hand.size;
        if (size + cards > TF_PILE_CAPACITY) abort();
        tf_settle_top(&p->deck, cards);
        for (int i = 0; i < cards; i++) p->hand.at[size + i] = p->deck.at[p->deck.size - 1 - i];
        p->deck.size = (uint16_t)(p->deck.size - cards);
        p->hand.size = (uint16_t)(size + cards);
        drawn += cards;
    }
    if (drawn > 0) tf_log(g, "玩家 %d 抽 %d 張牌", pid + 1, drawn);
}

static TF_RARE void note_discard(game* g, int pid, tf_card card, bool from_hand) {
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->enemy_discarded)
            tf_ops(g, other)->enemy_discarded(g, other, pid, card, from_hand);
}

static inline void put_in_discard(game* g, int pid, tf_card card, bool from_hand) {
    tf_push(&g->players[pid].discard, card);
    if (tf_is_type(card, TF_REACTIVE_TYPES)) note_discard(g, pid, card, from_hand);
}

void tf_to_discard(game* g, int pid, tf_card card) { put_in_discard(g, pid, card, false); }

void tf_discard_hand_card(game* g, int pid, int index) {
    tf_card card = tf_take(&g->players[pid].hand, index);
    tf_log(g, "玩家 %d 棄掉 %s", pid + 1, tf_info(card)->name);
    put_in_discard(g, pid, card, true);
}

static void discard_all(game* g, int pid, tf_pile* pile, bool from_hand) {
    if (pile->size == 0) return;
    bool answered = false;
    TF_EACH_OPPONENT(g, other, pid) answered |= tf_ops(g, other)->enemy_discarded != NULL;
    if (!answered || !(tf_kinds_in(pile) & TF_REACTIVE_TYPES)) {
        tf_move_all(&g->players[pid].discard, pile);
        return;
    }
    while (pile->size > 0) put_in_discard(g, pid, tf_take(pile, 0), from_hand);
}

void tf_discard_hand(game* g, int pid) { discard_all(g, pid, &g->players[pid].hand, true); }
void tf_discard_play(game* g, int pid) { discard_all(g, pid, &g->players[pid].play, false); }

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
    tf_settle(pile);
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

tf_card tf_take_card_at(player* p, int32_t value) {
    return value > 0 ? tf_take(&p->hand, value - 1) : tf_take(&p->discard, -value - 1);
}
