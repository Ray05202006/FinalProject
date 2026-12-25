#include "engine/rules.h"

#include <stdio.h>

enum {
    KI_THROUGH_THE_BODY = CARD_MULAN_META_ATTACK,
    MASTER_OF_FATE = CARD_MULAN_META_DEFENSE,
    STRAIGHT_AHEAD = CARD_MULAN_META_MOVE,
    CALM_BEFORE_THE_STORM = CARD_MULAN_META_LAST,
    KI_TO_THE_SKY = CARD_MULAN_ULTIMATE_1,
    FACE_THE_CHAOS = CARD_MULAN_ULTIMATE_2,
    THUNDER_STRIKE = CARD_MULAN_ULTIMATE_3,
};

static void gain_ki(game* g, int me, int amount) {
    uint8_t* ki = &g->players[me].mulan.ki;
    *ki = (uint8_t)tf_min(TF_MAX_KI, *ki + amount);
}

static void turn_start(game* g, int me) { gain_ki(g, me, tf_metas(&g->players[me], CALM_BEFORE_THE_STORM)); }

static void before_use(game* g, int me) {
    const player* p = &g->players[me];
    bool attack = g->use.kind != TF_USE_ULTIMATE && g->use.slot == TF_ATTACK;
    bool move = g->use.kind == TF_USE_ACTION && g->use.slot == TF_MOVE;
    if ((attack && tf_metas(p, KI_THROUGH_THE_BODY)) || (move && tf_metas(p, STRAIGHT_AHEAD)))
        tf_then(g, TF_SPEND_KI, me, 0, 0, 0);
}

static void skill(game* g, int me, const tf_use* use) {
    switch (use->slot) {
        case TF_ATTACK:
            tf_then(g, TF_SWITCH_SIDE, me, 0, 0, 0);
            tf_then(g, TF_DISCARD_AT_EDGE, me, 0, 0, 0);
            tf_strike(g, me, 1, use->level + use->o + use->bonus);
            break;
        case TF_DEFENSE:
            tf_gain_defense(g, me, use->o);
            g->players[me].mulan.extra_draw = (uint8_t)(g->players[me].mulan.extra_draw + use->level);
            break;
        default:
            tf_then(g, TF_DO_PUSH_BACK, me, use->o, 0, 0);
            tf_then(g, TF_STEP_BESIDE, me, 0, 0, 0);
            tf_then(g, TF_DISCARD_AT_EDGE, me, 0, 0, 0);
            tf_strike(g, me, 1, use->level);
            break;
    }
}

static void before_draw(game* g, int me) {
    player* p = &g->players[me];
    if (p->mulan.extra_draw > 0) tf_then(g, TF_KI_DRAW, me, p->mulan.extra_draw, 0, 0);
    p->mulan.extra_draw = 0;
}

static int extra_draw(const game* g, int me) { return g->players[me].mulan.soaring ? 4 : 0; }

static void after_draw(game* g, int me) {
    g->players[me].mulan.soaring = false;
    if (tf_metas(&g->players[me], MASTER_OF_FATE)) tf_then(g, TF_REDRAW, me, 0, 0, 0);
}

static void ultimate(game* g, int me, tf_card card) {
    player* p = &g->players[me];
    if (card == KI_TO_THE_SKY) {
        p->mulan.soaring = true;
    } else if (card == FACE_THE_CHAOS) {
        tf_then(g, TF_STEP_BESIDE, me, 0, 0, 0);
        gain_ki(g, me, 3);
    } else {
        tf_strike(g, me, 1, p->mulan.ki);
        p->mulan.ki = 0;
    }
}

// Only in the enemy's turn, but against damage of 0 as well.
static void answer_damage(game* g, int me) {
    if (g->turn_player != me) tf_then(g, TF_KI_GUARD, me, 0, 0, 0);
}

static void status(const game* g, int me, char* out, size_t cap) {
    snprintf(out, cap, "氣 TOKEN %d", g->players[me].mulan.ki);
}

const character_ops tf_mulan = {
    .name = "花木蘭",
    .life = 34,
    .defense = 3,
    .ultimate_gate = 17,
    .turn_start = turn_start,
    .before_use = before_use,
    .skill = skill,
    .before_draw = before_draw,
    .extra_draw = extra_draw,
    .after_draw = after_draw,
    .ultimate = ultimate,
    .answer_damage = answer_damage,
    .status = status,
};

// ---------------------------------------------------------------- decisions

bool tf_legal_discard_at_edge(const game* g, tf_step step, int32_t value) {
    int enemy = tf_enemy(g, step.player);
    return value == 0 || (tf_at_edge(g, enemy) && g->players[enemy].hand.size > 0);
}
void tf_choose_discard_at_edge(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int enemy = tf_enemy(g, step.player);
    tf_discard_hand_card(g, enemy, (int)tf_random(g, g->players[enemy].hand.size));
}

bool tf_legal_spend_ki(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].mulan.ki;
}
void tf_choose_spend_ki(game* g, tf_step step, int32_t value) {
    g->players[step.player].mulan.ki = (uint8_t)(g->players[step.player].mulan.ki - value);
    g->use.bonus = (int16_t)(g->use.bonus + value);
}

// a: most cards that ki may buy
bool tf_legal_ki_draw(const game* g, tf_step step, int32_t value) {
    return value <= step.a && value <= g->players[step.player].mulan.ki;
}
void tf_choose_ki_draw(game* g, tf_step step, int32_t value) {
    g->players[step.player].mulan.ki = (uint8_t)(g->players[step.player].mulan.ki - value);
    tf_then(g, TF_DO_DRAW, step.player, value, 0, 0);
}

static int other_side(const game* g, int me) { return tf_toward(g, tf_enemy(g, me), me); }

bool tf_legal_switch_side(const game* g, tf_step step, int32_t value) {
    int enemy = tf_enemy(g, step.player);
    return value == 0 || tf_can_stand_beside(g, enemy, step.player, other_side(g, step.player));
}
void tf_choose_switch_side(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_place(g, tf_enemy(g, step.player), g->players[step.player].cell + other_side(g, step.player));
}

bool tf_legal_redraw(const game* g, tf_step step, int32_t value) { return value <= g->players[step.player].hand.size; }
void tf_choose_redraw(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_discard_hand_card(g, step.player, value - 1);
    tf_draw(g, step.player, 1);
}

bool tf_legal_ki_guard(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (value == 0) return true;
    if (value > p->hand.size) return false;
    int type = tf_info(p->hand.at[value - 1])->type;
    return type == TF_CARD_DEFENSE || type == TF_CARD_GENERAL;
}
void tf_choose_ki_guard(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int level = tf_info(g->players[step.player].hand.at[value - 1])->level;
    tf_discard_hand_card(g, step.player, value - 1);
    g->incoming = (int16_t)(g->incoming - level);
    gain_ki(g, step.player, level);
}
