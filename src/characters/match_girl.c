#include "engine/rules.h"

#include <stdio.h>

enum {
    PAINFUL_RITUAL = CARD_MATCH_GIRL_META_ATTACK,
    INDULGENT_DESIRE = CARD_MATCH_GIRL_META_DEFENSE,
    DEVILS_GAZE = CARD_MATCH_GIRL_META_MOVE,
    HELLFIRE = CARD_MATCH_GIRL_ULTIMATE_1,
    COMING_DOOM = CARD_MATCH_GIRL_ULTIMATE_2,
    CURSE_OF_GREED = CARD_MATCH_GIRL_ULTIMATE_3,
    MATCHES = 12,
    ENERGY_FOR_DAMAGE = 3,
};

static const tf_card PRANKS[TF_SLOT_COUNT] = {CARD_MATCH_GIRL_META_LAST_ATTACK, CARD_MATCH_GIRL_META_LAST_DEFENSE,
                                              CARD_MATCH_GIRL_META_LAST_MOVE};

static void set_up(game* g, int me) { g->players[me].match_girl.matches = MATCHES; }
static void turn_start(game* g, int me) { g->players[me].match_girl.planted = false; }

// Takes matches back from the enemy's discard pile; returns how many.
static int take_back(game* g, int me, int count) {
    tf_pile* discard = &g->players[tf_enemy(g, me)].discard;
    int taken = 0;
    for (int i = discard->size - 1; i >= 0 && taken < count; i--) {
        if (discard->at[i] != CARD_MATCH) continue;
        tf_take(discard, i);
        taken++;
    }
    g->players[me].match_girl.matches = (uint8_t)(g->players[me].match_girl.matches + taken);
    return taken;
}

static void plant(game* g, int me, int count) {
    player* p = &g->players[me];
    for (int i = 0; i < count && p->match_girl.matches > 0; i++) {
        p->match_girl.matches--;
        tf_push(&g->players[tf_enemy(g, me)].deck, CARD_MATCH);
    }
}

static void before_use(game* g, int me) {
    if (g->use.kind == TF_USE_ULTIMATE || g->use.slot != TF_ATTACK) return;
    if (tf_metas(&g->players[me], PAINFUL_RITUAL)) tf_offer(g, me, PAINFUL_RITUAL, 0);
    if (g->use.kind == TF_USE_SKILL) tf_then(g, TF_BOOST, me, 0, 0, 0);
}

static void skill(game* g, int me, const tf_use* use) {
    switch (use->slot) {
        case TF_ATTACK: tf_strike(g, me, 1, use->level + use->o + use->bonus); break;
        case TF_DEFENSE:
            tf_gain_defense(g, me, 1);
            tf_then(g, TF_TRADE_LIFE, me, use->level, 0, 0);
            if (tf_metas(&g->players[me], INDULGENT_DESIRE)) tf_offer(g, me, INDULGENT_DESIRE, 0);
            break;
        default:
            tf_then(g, TF_RECYCLE_MATCHES, me, use->o, use->level, 0);
            tf_strike(g, me, use->level, use->level);
            break;
    }
}

static void hurt(game* g, int me, int source, int lost) {
    (void)lost;
    if (source == me || !tf_metas(&g->players[me], DEVILS_GAZE)) return;
    tf_offer(g, me, DEVILS_GAZE, 0);
    tf_then(g, TF_DRIFT, me, 0, 0, 0);
}

// All three effects take one match back; two of them give something for it.
static bool can_apply(const game* g, int me, tf_card card, int x) {
    (void)card;
    (void)x;
    return tf_count(&g->players[tf_enemy(g, me)].discard, CARD_MATCH) > 0;
}
static void apply(game* g, int me, tf_card card, int x) {
    (void)x;
    take_back(g, me, 1);
    if (card == PAINFUL_RITUAL) g->use.bonus = (int16_t)(g->use.bonus + 2);
    if (card == INDULGENT_DESIRE) tf_draw(g, me, 1);
}

static bool can_act(const game* g, int me) {
    const player* p = &g->players[me];
    return !p->match_girl.planted && p->match_girl.matches > 0 && tf_in_range(g, me, 1);
}

static void act(game* g, int me) {
    g->players[me].match_girl.planted = true;
    tf_log(g, "火柴女孩將火柴放到對手牌庫頂");
    plant(g, me, 1);
}

static void ultimate(game* g, int me, tf_card card) {
    int enemy = tf_enemy(g, me);
    if (card == HELLFIRE) {
        tf_strike(g, me, 1, (g->players[me].energy + 1) / 2);
    } else if (card == CURSE_OF_GREED) {
        tf_then(g, TF_CURSE, me, 0, 0, 0);
    } else {
        int before = tf_count(&g->players[enemy].discard, CARD_MATCH);
        tf_mill(g, enemy, 6);
        tf_strike(g, me, 3, tf_count(&g->players[enemy].discard, CARD_MATCH) - before);
    }
}

// The enemy using or discarding a match gives her energy, more with each prank.
static void enemy_used(game* g, int me, int enemy, tf_card card) {
    (void)enemy;
    const player* p = &g->players[me];
    if (card != CARD_MATCH) return;
    tf_gain_energy(g, me, 1 + tf_metas(p, PRANKS[TF_ATTACK]) + tf_metas(p, PRANKS[TF_DEFENSE]) + tf_metas(p, PRANKS[TF_MOVE]));
}

static void enemy_discarded(game* g, int me, int enemy, tf_card card, bool from_hand) {
    if (from_hand) enemy_used(g, me, enemy, card);
}

static bool blocks_basic(const game* g, int me, tf_card card, enum tf_slot slot) {
    return card == CARD_MATCH && tf_metas(&g->players[me], PRANKS[slot]);
}

// Her matches leave the game together with her.
static void defeated(game* g, int me) {
    for (int pid = 0; pid < g->player_count; pid++)
        g->players[me].match_girl.matches =
            (uint8_t)(g->players[me].match_girl.matches + tf_confiscate(g, pid, CARD_MATCH));
}

static void enemy_defeated(game* g, int me, int enemy) {
    g->players[me].match_girl.matches =
        (uint8_t)(g->players[me].match_girl.matches + tf_confiscate(g, enemy, CARD_MATCH));
}

static void status(const game* g, int me, char* out, size_t cap) {
    snprintf(out, cap, "火柴牌庫 %d 張", g->players[me].match_girl.matches);
}

const character_ops tf_match_girl = {
    .name = "火柴女孩",
    .life = 36,
    .defense = 6,
    .ultimate_gate = 18,
    .set_up = set_up,
    .turn_start = turn_start,
    .before_use = before_use,
    .skill = skill,
    .hurt = hurt,
    .can_apply = can_apply,
    .apply = apply,
    .can_act = can_act,
    .act = act,
    .act_name = "放置火柴",
    .ultimate = ultimate,
    .enemy_used = enemy_used,
    .enemy_discarded = enemy_discarded,
    .blocks_basic = blocks_basic,
    .defeated = defeated,
    .enemy_defeated = enemy_defeated,
    .status = status,
};

// ---------------------------------------------------------------- decisions

bool tf_legal_boost(const game* g, tf_step step, int32_t value) {
    return value * ENERGY_FOR_DAMAGE <= g->players[step.player].energy;
}
void tf_choose_boost(game* g, tf_step step, int32_t value) {
    player* p = &g->players[step.player];
    p->energy = (uint8_t)(p->energy - value * ENERGY_FOR_DAMAGE);
    g->use.bonus = (int16_t)(g->use.bonus + value);
}

// a: most life that the skill trades
bool tf_legal_trade_life(const game* g, tf_step step, int32_t value) {
    return value <= step.a && value < g->players[step.player].life;
}
void tf_choose_trade_life(game* g, tf_step step, int32_t value) {
    tf_lose_life(g, step.player, value);
    tf_then(g, TF_DO_DRAW, step.player, value, 0, 0);
}

// a: most matches, b: level of the skill
bool tf_legal_recycle_matches(const game* g, tf_step step, int32_t value) {
    return value <= step.a && value <= tf_count(&g->players[tf_enemy(g, step.player)].discard, CARD_MATCH);
}
void tf_choose_recycle_matches(game* g, tf_step step, int32_t value) {
    int taken = take_back(g, step.player, value);
    tf_gain_energy(g, step.player, taken * step.b);
    tf_heal(g, step.player, taken * (step.b - 1));
}

bool tf_legal_drift(const game* g, tf_step step, int32_t value) { return tf_can_move_by(g, step.player, value); }
void tf_choose_drift(game* g, tf_step step, int32_t value) {
    tf_move(g, step.player, g->players[step.player].cell + value, TF_FORCED);
}

bool tf_legal_curse(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].match_girl.matches;
}
void tf_choose_curse(game* g, tf_step step, int32_t value) { plant(g, step.player, value); }
