#include "engine/rules.h"

#include <stdio.h>

enum {
    OFF_WITH_HER_HEAD = CARD_ALICE_META_ATTACK,
    WONDERLAND = CARD_ALICE_META_DEFENSE,
    ALL_MAD_HERE = CARD_ALICE_META_MOVE,
    LET_THE_SHOW_BEGIN = CARD_ALICE_META_LAST,
    ENDLESS_PARTY = CARD_ALICE_ULTIMATE_1,
    WONDERFUL_DAY = CARD_ALICE_ULTIMATE_2,
    GAME_UNDER_CONTROL = CARD_ALICE_ULTIMATE_3,
    HAND_AFTER_PARTY = 4,
    PARTIES_IN_A_ROW = 3,
};

static bool is(const game* g, int me, enum tf_identity identity) { return g->players[me].alice.identity == identity; }

static void turn_start(game* g, int me) {
    g->players[me].alice.wonderful_day = false;
    tf_then(g, TF_CHOOSE_IDENTITY, me, 0, 0, 0);
}

static int basic_bonus(const game* g, int me, enum tf_slot slot) {
    static const int8_t BONUS[][TF_SLOT_COUNT] = {
        [TF_NO_IDENTITY] = {0, 0, 0},
        [TF_RED_QUEEN] = {1, 0, -1},
        [TF_MAD_HATTER] = {-1, 1, 0},
        [TF_CHESHIRE_CAT] = {0, -1, 1},
    };
    const player* p = &g->players[me];
    return BONUS[p->alice.identity][slot] + (p->alice.wonderful_day ? 1 : 0);
}

static void skill(game* g, int me, const tf_use* use) {
    switch (use->slot) {
        case TF_ATTACK:
            g->shown.size = 0;
            // Cards that are not shown add nothing to the damage when o is 0.
            if (!tf_leaves_out(g, 3, use->o == 0)) tf_then(g, TF_SHOW_CARD, tf_enemy(g, me), 2 + use->level, 0, 0);
            tf_then(g, TF_DO_ALICE_STRIKE, me, 0, 0, 0);
            break;
        case TF_DEFENSE:
            tf_gain_defense(g, me, use->level);
            g->players[me].alice.wonderland_used = false;
            tf_then(g, TF_REMOVE_BASIC, me, use->o, use->level, 0);
            if (!is(g, me, TF_MAD_HATTER)) tf_then(g, TF_BECOME, me, TF_MAD_HATTER, 0, 0);
            break;
        default:
            tf_then(g, TF_GLIDE, me, use->level + use->o, use->level, 0);
            if (!is(g, me, TF_CHESHIRE_CAT)) tf_then(g, TF_BECOME, me, TF_CHESHIRE_CAT, 0, 0);
            break;
    }
}

static void passed(game* g, int me, int mover, tf_move_reason reason) {
    (void)mover;
    if (reason == TF_BY_ACTION && tf_metas(&g->players[me], ALL_MAD_HERE)) tf_offer(g, me, ALL_MAD_HERE, 0);
}

static bool can_apply(const game* g, int me, tf_card card, int x) {
    (void)x;
    if (card == OFF_WITH_HER_HEAD) return is(g, me, TF_RED_QUEEN);
    if (card == WONDERLAND) return is(g, me, TF_MAD_HATTER) && !g->players[me].alice.wonderland_used;
    return is(g, me, TF_CHESHIRE_CAT);
}

static void apply(game* g, int me, tf_card card, int x) {
    (void)x;
    player* p = &g->players[me];
    if (card == ALL_MAD_HERE) {
        tf_draw(g, me, 1);
        return;
    }
    if (card == WONDERLAND) p->alice.wonderland_used = true;
    tf_push(&p->hand, tf_take_top(&p->discard));
}

static bool can_use_ultimate(const game* g, int me, tf_card card) {
    const player* p = &g->players[me];
    return card != ENDLESS_PARTY || (!p->alice.party && p->alice.parties_in_a_row < PARTIES_IN_A_ROW);
}

static void ultimate(game* g, int me, tf_card card) {
    player* p = &g->players[me];
    if (card == ENDLESS_PARTY) {
        p->alice.party = true;
        p->alice.parties_in_a_row++;
    } else if (card == WONDERFUL_DAY) {
        p->alice.wonderful_day = true;
    } else {
        tf_then(g, TF_SEND_CARD, me, 5, 0, 0);
        tf_strike(g, me, 3, 3);
    }
}

static int extra_draw(const game* g, int me) { return tf_metas(&g->players[me], LET_THE_SHOW_BEGIN); }

static void after_draw(game* g, int me) {
    const player* p = &g->players[me];
    if (p->alice.party && p->hand.size > HAND_AFTER_PARTY)
        tf_then(g, TF_DISCARD, me, p->hand.size - HAND_AFTER_PARTY, 0, 0);
}

static bool takes_another_turn(game* g, int me) {
    player* p = &g->players[me];
    bool party = p->alice.party;
    p->alice.party = false;
    if (!party) p->alice.parties_in_a_row = 0;
    return party;
}

static void status(const game* g, int me, char* out, size_t cap) {
    static const char* const NAMES[] = {"未選擇", "紅心皇后", "瘋帽子", "柴郡貓"};
    snprintf(out, cap, "身份：%s", NAMES[g->players[me].alice.identity]);
}

const character_ops tf_alice = {
    .name = "愛麗絲",
    .life = 32,
    .defense = 6,
    .ultimate_gate = 16,
    .turn_start = turn_start,
    .basic_bonus = basic_bonus,
    .skill = skill,
    .passed = passed,
    .can_apply = can_apply,
    .apply = apply,
    .can_use_ultimate = can_use_ultimate,
    .ultimate = ultimate,
    .extra_draw = extra_draw,
    .after_draw = after_draw,
    .takes_another_turn = takes_another_turn,
    .status = status,
};

// The number of cards shown decides about the damage, which still comes last.
void tf_run_alice_strike(game* g, tf_step step) {
    int me = step.player, level = g->use.level, missing = 2 + level - g->shown.size;
    tf_then(g, TF_COPY_SHOWN, me, 0, 0, 0);
    if (!is(g, me, TF_RED_QUEEN)) tf_then(g, TF_BECOME, me, TF_RED_QUEEN, 0, 0);
    tf_strike(g, me, level, level + missing * g->use.o);
}

// ---------------------------------------------------------------- decisions

// Every turn starts with a different identity.
bool tf_legal_choose_identity(const game* g, tf_step step, int32_t value) {
    return value != g->players[step.player].alice.identity;
}
void tf_choose_choose_identity(game* g, tf_step step, int32_t value) {
    g->players[step.player].alice.identity = (uint8_t)value;
}

// a: enum tf_identity
bool tf_legal_become(const game* g, tf_step step, int32_t value) {
    (void)g;
    (void)step;
    (void)value;
    return true;
}
void tf_choose_become(game* g, tf_step step, int32_t value) {
    if (value) g->players[step.player].alice.identity = (uint8_t)step.a;
}

// The enemy shows cards from left to right, so that no card is shown twice.
// a: cards that may still be shown, b: last card shown
bool tf_legal_show_card(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (value > step.b && value <= p->hand.size && tf_is_basic_for(g, step.player, p->hand.at[value - 1]));
}
void tf_choose_show_card(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_push(&g->shown, g->players[step.player].hand.at[value - 1]);
    if (step.a > 1) tf_then(g, TF_SHOW_CARD, step.player, step.a - 1, value, 0);
}

// A new card goes to the discard pile, unless the metamorphosis card brings it
// into the hand.
static void gain(game* g, int me, tf_card card, tf_card metamorphosis) {
    g->supply[card]--;
    tf_log(g, "愛麗絲獲得 %s", tf_info(card)->name);
    tf_to_discard(g, me, card);
    if (tf_metas(&g->players[me], metamorphosis)) tf_offer(g, me, metamorphosis, 0);
}

bool tf_legal_copy_shown(const game* g, tf_step step, int32_t value) {
    (void)step;
    if (value == 0) return true;
    if (value > g->shown.size) return false;
    tf_card card = g->shown.at[value - 1];
    return tf_is_basic(card) && g->supply[card] > 0;
}
void tf_choose_copy_shown(game* g, tf_step step, int32_t value) {
    int me = step.player;
    if (value > 0) gain(g, me, g->shown.at[value - 1], OFF_WITH_HER_HEAD);
    g->shown.size = 0;
}

static void gain_basics(game* g, int me, int level, int count) {
    if (count > 0) tf_then(g, TF_GAIN_BASIC, me, level, count, 0);
}

// All cards go first, then the new ones come.
// a: highest level of the cards in return, b: cards that may still go, c: cards that went
bool tf_legal_remove_basic(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_is_basic(tf_card_at(&g->players[step.player], value));
}
void tf_choose_remove_basic(game* g, tf_step step, int32_t value) {
    if (value == 0) {
        gain_basics(g, step.player, step.a, step.c);
        return;
    }
    tf_card card = tf_take_card_at(&g->players[step.player], value);
    tf_log(g, "愛麗絲移除 %s", tf_info(card)->name);
    tf_remove_card(g, card);
    if (step.b > 1) tf_then(g, TF_REMOVE_BASIC, step.player, step.a, step.b - 1, step.c + 1);
    else gain_basics(g, step.player, step.a, step.c + 1);
}

// Without any card left at these levels there is no value, and nothing comes.
// a: highest level, b: cards still to come
bool tf_legal_gain_basic(const game* g, tf_step step, int32_t value) {
    return value > 0 && g->supply[value] > 0 && tf_level((tf_card)value) <= step.a;
}
void tf_choose_gain_basic(game* g, tf_step step, int32_t value) {
    gain(g, step.player, (tf_card)value, WONDERLAND);
    gain_basics(g, step.player, step.a, step.b - 1);
}

// a: cards that may still be sent
bool tf_legal_send_card(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_is_basic(tf_card_at(&g->players[step.player], value));
}
void tf_choose_send_card(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_pile* deck = &g->players[tf_enemy(g, step.player)].deck;
    tf_push(deck, tf_take_card_at(&g->players[step.player], value));
    tf_shuffle(g, deck);
    if (step.a > 1) tf_then(g, TF_SEND_CARD, step.player, step.a - 1, 0, 0);
}
