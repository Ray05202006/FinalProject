#include "engine/rules.h"

#include <stdio.h>

enum {
    KILL_COMMAND = CARD_DOROTHY_META_ATTACK,
    BEYOND_MACHINE = CARD_DOROTHY_META_DEFENSE,
    LICENSE_TO_EXECUTE = CARD_DOROTHY_META_MOVE,
    NOWHERE_TO_HIDE = CARD_DOROTHY_META_LAST,
    LION = CARD_DOROTHY_ULTIMATE_1,
    TIN_MAN = CARD_DOROTHY_ULTIMATE_2,
};

static void set_up(game* g, int me) { tf_then(g, TF_PACK_ULTIMATE, me, 0, 0, 0); }

static void gain_combo(game* g, int me, bool higher_level) {
    player* p = &g->players[me];
    int gained = 1 + tf_metas(p, NOWHERE_TO_HIDE) + (higher_level ? tf_metas(p, BEYOND_MACHINE) : 0);
    p->dorothy.combo = (uint8_t)tf_min(TF_MAX_COMBO, p->dorothy.combo + gained);
    tf_log(g, "桃樂絲完成連擊，獲得 %d 個連擊 TOKEN", gained);
}

// Right after a skill she may use another one without a basic card.
static bool can_skip_basic(const game* g, int me) {
    (void)me;
    return g->previous.kind == TF_USE_SKILL;
}
static void offer_skip(game* g, int me, int skill_index) { tf_then(g, TF_COMBO, me, skill_index, 0, 0); }

static void skill(game* g, int me, const tf_use* use) {
    int enemy = tf_enemy(g, me);
    switch (use->slot) {
        case TF_ATTACK: {
            int blocked = tf_max(0, use->o - tf_room_behind(g, me, enemy));
            if (tf_strike(g, me, 1, use->level + use->o + blocked)) tf_then(g, TF_DO_PUSH_BACK, me, use->o, 0, 0);
            break;
        }
        case TF_DEFENSE:
            tf_strike(g, me, 5 + use->level, use->o);
            tf_then(g, TF_SWAP_BASIC, me, use->level, 0, 0);
            break;
        // The damage is one more than the number of cells between the two.
        default: tf_strike(g, me, use->level + use->o, tf_distance(g, me, enemy)); break;
    }
}

static bool has_execution_card(const player* p) {
    for (int i = 0; i < p->hand.size; i++) {
        int type = tf_info(p->hand.at[i])->type;
        if (type == TF_CARD_MOVE || type == TF_CARD_GENERAL) return true;
    }
    return false;
}

static void after_use(game* g, int me) {
    const player* p = &g->players[me];
    if (g->use.kind == TF_USE_SKILL) {
        if (tf_metas(p, LICENSE_TO_EXECUTE) && has_execution_card(p)) tf_then(g, TF_EXECUTE, me, 0, 0, 0);
        return;
    }
    bool second_attack = g->use.slot == TF_ATTACK && g->previous.kind == TF_USE_ACTION && g->previous.slot == TF_ATTACK;
    if (second_attack && g->use.dealt > g->previous.dealt && tf_metas(p, KILL_COMMAND)) gain_combo(g, me, false);
}

static bool can_use_ultimate(const game* g, int me, tf_card card) {
    return g->players[me].dorothy.combo > 0 && (card != LION || tf_in_range(g, me, 1));
}

static void ultimate(game* g, int me, tf_card card) { tf_then(g, TF_SPEND_COMBO, me, card, 0, 0); }

static void status(const game* g, int me, char* out, size_t cap) {
    snprintf(out, cap, "連擊 TOKEN %d", g->players[me].dorothy.combo);
}

const character_ops tf_dorothy = {
    .name = "桃樂絲",
    .life = 40,
    .defense = 6,
    .ultimate_gate = 20,
    .set_up = set_up,
    .can_skip_basic = can_skip_basic,
    .offer_skip = offer_skip,
    .skill = skill,
    .after_use = after_use,
    .can_use_ultimate = can_use_ultimate,
    .ultimate = ultimate,
    .status = status,
};

// ---------------------------------------------------------------- decisions

bool tf_legal_pack_ultimate(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].ultimates.size;
}
void tf_choose_pack_ultimate(game* g, tf_step step, int32_t value) {
    player* p = &g->players[step.player];
    tf_push(&p->deck, tf_take(&p->ultimates, value - 1));
}

// a: hand index of the skill
bool tf_legal_combo(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value || tf_has_basic(g, step.player, tf_skill_slot(p->hand.at[step.a]), step.a);
}
void tf_choose_combo(game* g, tf_step step, int32_t value) {
    int me = step.player;
    if (!value) {
        tf_then(g, TF_PAY_BASIC, me, step.a, 0, 0);
        return;
    }
    gain_combo(g, me, tf_info(g->players[me].hand.at[step.a])->level > g->previous.level);
    tf_begin_skill(g, me, step.a, -1, 0);
}

// a: cards that may still go, b: cards already gone
bool tf_legal_swap_basic(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (value <= p->hand.size && tf_is_basic(p->hand.at[value - 1]));
}
void tf_choose_swap_basic(game* g, tf_step step, int32_t value) {
    int gone = step.b;
    if (value > 0) {
        tf_discard_hand_card(g, step.player, value - 1);
        gone++;
        if (step.a > 1) {
            tf_then(g, TF_SWAP_BASIC, step.player, step.a - 1, gone, 0);
            return;
        }
    }
    tf_draw(g, step.player, gone + 1);
}

// a: cells collected so far
bool tf_legal_execute(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (value == 0) return true;
    if (value > p->hand.size) return false;
    int type = tf_info(p->hand.at[value - 1])->type;
    return type == TF_CARD_MOVE || type == TF_CARD_GENERAL;
}
void tf_choose_execute(game* g, tf_step step, int32_t value) {
    if (value == 0) {
        if (step.a > 0) tf_then(g, TF_MOVE_ENEMY, step.player, step.a, 0, 0);
        return;
    }
    int cells = step.a + tf_info(g->players[step.player].hand.at[value - 1])->level;
    tf_discard_hand_card(g, step.player, value - 1);
    tf_then(g, TF_EXECUTE, step.player, cells, 0, 0);
}

// a: the ultimate that spends them
bool tf_legal_spend_combo(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].dorothy.combo;
}
void tf_choose_spend_combo(game* g, tf_step step, int32_t value) {
    int me = step.player;
    g->players[me].dorothy.combo = (uint8_t)(g->players[me].dorothy.combo - value);
    if (step.a == LION) {
        tf_strike(g, me, 1, value);
        tf_gain_energy(g, me, value);
    } else if (step.a == TIN_MAN) {
        tf_heal(g, me, value);
    } else {
        tf_draw(g, me, (value + 1) / 2);
    }
}
