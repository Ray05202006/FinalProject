#include "engine/rules.h"

#include <stdio.h>

enum {
    CRYSTAL_COFFIN = CARD_SNOW_WHITE_META_ATTACK,
    FALLEN_CALAMITY = CARD_SNOW_WHITE_META_DEFENSE,
    TOXIC_ECLIPSE = CARD_SNOW_WHITE_META_MOVE,
    PUREST_POISON = CARD_SNOW_WHITE_META_LAST,
    WRATH_OF_SEVEN_SNAKES = CARD_SNOW_WHITE_ULTIMATE_1,
    MIRROR_RAIN = CARD_SNOW_WHITE_ULTIMATE_2,
    BREWING_DISASTER = CARD_SNOW_WHITE_ULTIMATE_3,
};

static void set_up(game* g, int me) {
    tf_pile* poison = &g->players[me].snow_white.poison;
    for (int level = 3; level >= 1; level--)
        for (int i = 0; i < 6; i++) tf_push(poison, (tf_card)(CARD_POISON_1 + level - 1));
}

static void poison_discard(game* g, int me, int count) {
    tf_pile* poison = &g->players[me].snow_white.poison;
    for (int i = 0; i < count && poison->size > 0; i++) tf_to_discard(g, tf_enemy(g, me), tf_take_top(poison));
}

static int poison_in_discard(const game* g, int pid) {
    const tf_pile* discard = &g->players[pid].discard;
    return tf_count(discard, CARD_POISON_1) + tf_count(discard, CARD_POISON_2) + tf_count(discard, CARD_POISON_3);
}

static void skill(game* g, int me, const tf_use* use) {
    int enemy = tf_enemy(g, me);
    switch (use->slot) {
        case TF_ATTACK:
            tf_mill(g, enemy, use->level);
            tf_strike(g, me, 1, use->level + use->o);
            break;
        case TF_DEFENSE:
            tf_then(g, TF_HAND_OUT_POISON, me, use->o, 0, 0);
            tf_strike(g, me, 1, use->level);
            break;
        default:
            tf_then(g, TF_STEP_BESIDE, me, 0, 0, 0);
            tf_strike(g, me, use->level - 1 + use->o, use->level);
            break;
    }
}

static void after_use(game* g, int me) {
    if (g->use.slot == TF_ATTACK && g->use.dealt >= 2 && tf_metas(&g->players[me], CRYSTAL_COFFIN))
        tf_offer(g, me, CRYSTAL_COFFIN, 0);
}

// Both effects put one poison card into the enemy's discard pile.
static bool can_apply(const game* g, int me, tf_card card, int x) {
    (void)card;
    (void)x;
    return g->players[me].snow_white.poison.size > 0 && g->players[tf_enemy(g, me)].life > 0;
}
static void apply(game* g, int me, tf_card card, int x) {
    (void)card;
    (void)x;
    poison_discard(g, me, 1);
}

static void enemy_discarded(game* g, int me, int enemy, tf_card card, bool from_hand) {
    (void)from_hand;
    if (tf_info(card)->type != TF_CARD_POISON) return;
    tf_lose_life(g, enemy, tf_info(card)->level - 1 + tf_metas(&g->players[me], PUREST_POISON));
}

static void passed(game* g, int me, int mover, tf_move_reason reason) {
    (void)mover;
    if (reason == TF_BY_ACTION && tf_metas(&g->players[me], TOXIC_ECLIPSE)) tf_offer(g, me, TOXIC_ECLIPSE, 0);
}

static void ultimate(game* g, int me, tf_card card) {
    int enemy = tf_enemy(g, me);
    if (card == WRATH_OF_SEVEN_SNAKES) {
        tf_lose_life(g, enemy, poison_in_discard(g, enemy));
    } else if (card == MIRROR_RAIN) {
        tf_discard_hand(g, enemy);
        tf_draw(g, enemy, 4);
        tf_strike(g, me, 1, 3);
    } else {
        tf_then(g, TF_BREW, me, 3, 0, 0);
        tf_strike(g, me, 3, 3);
    }
}

static void defeated(game* g, int me) {
    (void)me;
    for (tf_card poison = CARD_POISON_1; poison <= CARD_POISON_3; poison++)
        for (int pid = 0; pid < g->player_count; pid++)
            for (int left = tf_confiscate(g, pid, poison); left > 0; left--) tf_remove_card(g, poison);
}

static void status(const game* g, int me, char* out, size_t cap) {
    snprintf(out, cap, "中毒牌庫 %d 張", g->players[me].snow_white.poison.size);
}

const character_ops tf_snow_white = {
    .name = "白雪公主",
    .life = 34,
    .defense = 6,
    .ultimate_gate = 17,
    .set_up = set_up,
    .skill = skill,
    .after_use = after_use,
    .enemy_discarded = enemy_discarded,
    .passed = passed,
    .can_apply = can_apply,
    .apply = apply,
    .ultimate = ultimate,
    .defeated = defeated,
    .status = status,
};

// ---------------------------------------------------------------- decisions

// a: most poison cards
bool tf_legal_hand_out_poison(const game* g, tf_step step, int32_t value) {
    return value <= step.a && value <= g->players[step.player].snow_white.poison.size;
}
void tf_choose_hand_out_poison(game* g, tf_step step, int32_t value) {
    if (value > 0 && tf_metas(&g->players[step.player], FALLEN_CALAMITY)) tf_then(g, TF_BURY_POISON, step.player, value, 0, 0);
    else poison_discard(g, step.player, value);
}

// a: poison cards that the skill hands out
bool tf_legal_bury_poison(const game* g, tf_step step, int32_t value) {
    (void)g;
    return value <= step.a;
}
void tf_choose_bury_poison(game* g, tf_step step, int32_t value) {
    if (value > 0) {
        tf_pile* poison = &g->players[step.player].snow_white.poison;
        tf_pile* deck = &g->players[tf_enemy(g, step.player)].deck;
        tf_push(deck, tf_take(poison, poison->size - value));
        tf_shuffle(g, deck);
    }
    poison_discard(g, step.player, step.a - (value > 0 ? 1 : 0));
}

// a: cards that may still be chosen
bool tf_legal_brew(const game* g, tf_step step, int32_t value) {
    return value <= g->players[tf_enemy(g, step.player)].discard.size;
}
void tf_choose_brew(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    player* enemy = &g->players[tf_enemy(g, step.player)];
    tf_push(&enemy->deck, tf_take(&enemy->discard, value - 1));
    tf_shuffle(g, &enemy->deck);
    if (step.a > 1) tf_then(g, TF_BREW, step.player, step.a - 1, 0, 0);
}
