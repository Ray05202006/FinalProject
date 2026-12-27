#include "engine/rules.h"

#include <stdio.h>

enum {
    OVERLOAD_BURN = CARD_LITTLE_RED_HOOD_META_ATTACK,
    HOOD_SYSTEM = CARD_LITTLE_RED_HOOD_META_DEFENSE,
    MUTANT_SENSE = CARD_LITTLE_RED_HOOD_META_MOVE,
    ONBOARD_CACHE = CARD_LITTLE_RED_HOOD_META_LAST,
    WOLF_DEVOURS = CARD_LITTLE_RED_HOOD_ULTIMATE_1,
    SYSTEM_INVASION = CARD_LITTLE_RED_HOOD_ULTIMATE_2,
    RAIN_OF_REVENGE = CARD_LITTLE_RED_HOOD_ULTIMATE_3,
};

static void turn_start(game* g, int me) {
    for (int slot = 0; slot < TF_CACHES; slot++) g->players[me].red_hood.filled[slot] = false;
}

static int extra_range(const game* g, int me, tf_card skill, int skill_index) {
    const player* p = &g->players[me];
    int most = 0;
    if (tf_skill_slot(skill) == TF_DEFENSE || !tf_metas(p, MUTANT_SENSE)) return 0;
    for (int i = 0; i < p->hand.size; i++)
        if (i != skill_index && tf_is_skill(p->hand.at[i])) most = tf_max(most, tf_level(p->hand.at[i]));
    return most;
}

// A skill card in the discard pile can be worth more than one in the hand, which is discarded at
// the end of the turn anyway: a relic may bring it back into the deck. That takes a second one.
static bool gains_by_discarding(const game* g, int me) {
    const player* p = &g->players[me];
    int skills = tf_has(&p->hand, WOLF_DEVOURS) ? 2 : 0;
    for (int i = 0; i < p->hand.size; i++) skills += tf_is_skill(p->hand.at[i]);
    for (int slot = 0; slot < TF_CACHES; slot++) skills += tf_is_skill(p->red_hood.cache[slot]) && !p->red_hood.filled[slot];
    return skills > 1 && tf_may_recycle(g, me);
}

static void before_use(game* g, int me) {
    const player* p = &g->players[me];
    if (g->use.kind != TF_USE_SKILL || g->use.slot == TF_DEFENSE) return;
    // The range first, because without it the skill may not reach the enemy at all.
    bool in_range = tf_in_range(g, me, tf_info(g->use.card)->range);
    if (tf_metas(p, MUTANT_SENSE) && !tf_leaves_out(g, 3, in_range && !gains_by_discarding(g, me)))
        tf_then(g, TF_SENSE, me, 0, 0, 0);
    if (tf_metas(p, OVERLOAD_BURN)) tf_then(g, TF_OVERLOAD, me, 0, 0, 0);
}

static void skill(game* g, int me, const tf_use* use) {
    switch (use->slot) {
        case TF_ATTACK: tf_strike(g, me, use->level + use->range_bonus, use->level + use->o + use->bonus); break;
        case TF_DEFENSE:
            tf_strike(g, me, use->level, use->level);
            tf_gain_defense(g, me, use->o);
            tf_make_lasting(g, me);
            break;
        default:
            tf_then(g, TF_KNOCK_BACK, me, use->o, 0, 0);
            tf_strike(g, me, use->level + use->range_bonus, use->level + use->bonus);
            break;
    }
}

// The shields strike back at the start of the next turn if any defense is left.
static void lasting(game* g, int me, tf_lasting effect) {
    int level = tf_level(effect.card);
    if (g->players[me].defense > 0) tf_strike(g, me, level, level * 2);
}

static bool can_use_ultimate(const game* g, int me, tf_card card) {
    if (card != SYSTEM_INVASION) return true;
    bool defense_skill = g->previous.kind == TF_USE_SKILL && g->previous.slot == TF_DEFENSE;
    return !defense_skill && tf_can_repeat(g, me, &g->previous);
}

static void ultimate(game* g, int me, tf_card card) {
    if (card == WOLF_DEVOURS) {
        tf_then(g, TF_DEVOUR, me, 2, 0, 0);
    } else if (card == SYSTEM_INVASION) {
        g->use = g->previous;
        tf_repeat_use(g, me);
    } else {
        tf_then(g, TF_KNOCK_BACK, me, 3, 0, 0);
        tf_then(g, TF_DISCARD, tf_enemy(g, me), 3, 0, 0);
        tf_strike(g, me, 3, 3);
    }
}

// Damage that is 0 already cannot get any less.
static void answer_damage(game* g, int me) {
    if (!tf_leaves_out(g, 2, g->incoming <= 0) && tf_metas(&g->players[me], HOOD_SYSTEM)) tf_then(g, TF_HOOD, me, 0, 0, 0);
}

// Each copy of the cache has a slot of its own.
static int cache_slot(const player* p, int index) {
    int slot = 0;
    for (int i = 0; i < index; i++) slot += p->metamorphosis.at[i] == ONBOARD_CACHE;
    return slot;
}

static bool can_use_metamorphosis(const game* g, int me, int index) {
    const player* p = &g->players[me];
    if (p->metamorphosis.at[index] != ONBOARD_CACHE) return false;
    // Taking back a card stored this turn would change nothing.
    int slot = cache_slot(p, index);
    return p->red_hood.cache[slot] != TF_NO_CARD ? !p->red_hood.filled[slot] : p->hand.size > 0;
}

static void use_metamorphosis(game* g, int me, int index) {
    player* p = &g->players[me];
    tf_card* cache = &p->red_hood.cache[cache_slot(p, index)];
    if (*cache != TF_NO_CARD) {
        tf_push(&p->hand, *cache);
        *cache = TF_NO_CARD;
        return;
    }
    tf_then(g, TF_STORE_CARD, me, cache_slot(p, index), 0, 0);
}

static int give_up(game* g, int me, tf_card card) {
    tf_card* cache = g->players[me].red_hood.cache;
    int taken = 0;
    for (int slot = 0; slot < TF_CACHES; slot++) {
        if (cache[slot] != card) continue;
        cache[slot] = TF_NO_CARD;
        taken++;
    }
    return taken;
}

static void status(const game* g, int me, char* out, size_t cap) {
    const tf_card* cache = g->players[me].red_hood.cache;
    snprintf(out, cap, "板載緩存：%s %s %s", cache[0] ? tf_info(cache[0])->name : "空",
             cache[1] ? tf_info(cache[1])->name : "空", cache[2] ? tf_info(cache[2])->name : "空");
}

const character_ops tf_red_hood = {
    .name = "小紅帽",
    .life = 30,
    .defense = 6,
    .ultimate_gate = 15,
    .turn_start = turn_start,
    .extra_range = extra_range,
    .before_use = before_use,
    .skill = skill,
    .lasting = lasting,
    .can_use_ultimate = can_use_ultimate,
    .ultimate = ultimate,
    .answer_damage = answer_damage,
    .can_use_metamorphosis = can_use_metamorphosis,
    .use_metamorphosis = use_metamorphosis,
    .give_up = give_up,
    .status = status,
};

// ---------------------------------------------------------------- decisions

static bool is_skill_in_hand(const player* p, int32_t value) {
    return value == 0 || (value <= p->hand.size && tf_is_skill(p->hand.at[value - 1]));
}

// Discards a skill card and returns its level.
static int discard_skill(game* g, int me, int32_t value) {
    if (value == 0) return 0;
    int level = tf_info(g->players[me].hand.at[value - 1])->level;
    tf_discard_hand_card(g, me, value - 1);
    return level;
}

TF_LEGAL_HAND_CARD(overload, TF_SKILL_TYPES)
void tf_choose_overload(game* g, tf_step step, int32_t value) {
    g->use.bonus = (int16_t)(g->use.bonus + discard_skill(g, step.player, value));
}

// The enemy has to be in range in the end.
bool tf_legal_sense(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (!is_skill_in_hand(p, value)) return false;
    int extra = value ? tf_level(p->hand.at[value - 1]) : 0;
    return tf_in_range(g, step.player, tf_info(g->use.card)->range + extra);
}
void tf_choose_sense(game* g, tf_step step, int32_t value) {
    g->use.range_bonus = (int16_t)(g->use.range_bonus + discard_skill(g, step.player, value));
}

TF_LEGAL_HAND_CARD(hood, TF_SKILL_TYPES)
void tf_choose_hood(game* g, tf_step step, int32_t value) {
    g->incoming = (int16_t)(g->incoming - discard_skill(g, step.player, value));
}

// a: cache slot
bool tf_legal_store_card(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].hand.size;
}
void tf_choose_store_card(game* g, tf_step step, int32_t value) {
    player* p = &g->players[step.player];
    p->red_hood.filled[step.a] = true;
    p->red_hood.cache[step.a] = tf_take(&p->hand, value - 1);
}

// a: cards still to take
bool tf_legal_devour(const game* g, tf_step step, int32_t value) {
    return g->players[step.player].skills[value - 1].size > 0;
}
void tf_choose_devour(game* g, tf_step step, int32_t value) {
    tf_push(&g->players[step.player].hand, tf_take_skill(g, step.player, (enum tf_slot)(value - 1)));
    if (step.a > 1) tf_then(g, TF_DEVOUR, step.player, step.a - 1, 0, 0);
}
