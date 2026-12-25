#include "engine/rules.h"

#include <stdio.h>

enum {
    BLOODLETTING = CARD_SLEEPING_BEAUTY_META_ATTACK,
    BLOOD_GIFT = CARD_SLEEPING_BEAUTY_META_DEFENSE,
    MENTAL_BARRIER = CARD_SLEEPING_BEAUTY_META_MOVE,
    FORCED_TREATMENT = CARD_SLEEPING_BEAUTY_META_LAST,
    AWAKENING = CARD_SLEEPING_BEAUTY_ULTIMATE_1,
    DAYDREAM = CARD_SLEEPING_BEAUTY_ULTIMATE_2,
    BLOODLINE = CARD_SLEEPING_BEAUTY_ULTIMATE_3,
    AWAKEN_LIMIT = 6,
    DAYDREAM_CARDS = 6,
};

static void turn_start(game* g, int me) {
    player* p = &g->players[me];
    p->sleeping_beauty.bled = p->sleeping_beauty.gifted = false;
    p->sleeping_beauty.daydream = 0;
    p->sleeping_beauty.burst_count = 0;
}

static bool can_bleed(const game* g, int me, int level) {
    const player* p = &g->players[me];
    return level <= 3 && !p->sleeping_beauty.bled && p->life > level * 2 && tf_metas(p, BLOODLETTING);
}
static void bled(game* g, int me) { g->players[me].sleeping_beauty.bled = true; }
static bool cannot_defend(const game* g, int me) { return g->players[me].sleeping_beauty.awake; }

static void before_use(game* g, int me) {
    const player* p = &g->players[me];
    if (g->use.kind == TF_USE_SKILL && g->use.slot == TF_ATTACK)
        tf_then(g, TF_HURT_SELF, me, g->use.level, 0, 0);
    if (g->use.kind == TF_USE_SKILL && g->use.slot != TF_ATTACK && p->sleeping_beauty.awake)
        tf_then(g, TF_SPEND_AWAKEN, me, 0, 0, 0);
    if (g->use.kind == TF_USE_ACTION && g->use.slot == TF_ATTACK)
        for (int i = 0; i < p->sleeping_beauty.burst_count; i++)
            if (p->sleeping_beauty.burst[i].times > 0)
                g->use.bonus = (int16_t)(g->use.bonus + p->sleeping_beauty.burst[i].rise);
}

static void skill(game* g, int me, const tf_use* use) {
    player* p = &g->players[me];
    int strength = use->o + use->awaken;
    switch (use->slot) {
        case TF_ATTACK: tf_strike(g, me, 1, use->level * use->o + use->bonus); break;
        case TF_DEFENSE:
            if (p->sleeping_beauty.burst_count == TF_MAX_BURSTS) break;
            p->sleeping_beauty.burst[p->sleeping_beauty.burst_count].times = (uint8_t)strength;
            p->sleeping_beauty.burst[p->sleeping_beauty.burst_count].rise = use->level;
            p->sleeping_beauty.burst_count++;
            break;
        default:
            if (tf_metas(p, MENTAL_BARRIER)) tf_offer(g, me, MENTAL_BARRIER, use->level);
            tf_then(g, TF_DO_PULL, me, use->o, 0, 0);
            tf_strike(g, me, use->level + 1, strength);
            break;
    }
}

static bool can_apply(const game* g, int me, tf_card card, int x) {
    (void)card;
    (void)x;
    return g->players[me].defense < g->players[me].max_defense;
}
static void apply(game* g, int me, tf_card card, int x) {
    (void)card;
    tf_gain_defense(g, me, x);
}

static void after_use(game* g, int me) {
    player* p = &g->players[me];
    if (g->use.kind == TF_USE_ACTION && g->use.slot == TF_ATTACK)
        for (int i = 0; i < p->sleeping_beauty.burst_count; i++)
            if (p->sleeping_beauty.burst[i].times > 0) p->sleeping_beauty.burst[i].times--;
    if (g->use.dealt >= 2 && !p->sleeping_beauty.gifted && tf_metas(p, BLOOD_GIFT))
        tf_then(g, TF_BLOOD_GIFT, me, tf_min(3, g->use.dealt / 2), 0, 0);
}

static void hurt(game* g, int me, int source, int lost) {
    (void)source;
    player* p = &g->players[me];
    if (!p->sleeping_beauty.awake) {
        int tokens = tf_min(AWAKEN_LIMIT, p->sleeping_beauty.tokens + lost);
        p->sleeping_beauty.tokens = (uint8_t)tf_max(p->sleeping_beauty.tokens, tokens);
        if (p->sleeping_beauty.tokens >= AWAKEN_LIMIT) {
            p->sleeping_beauty.awake = true;
            tf_log(g, "睡美人進入覺醒狀態");
        }
    }
    int cards = tf_min(p->sleeping_beauty.daydream, lost);
    p->sleeping_beauty.daydream = (uint8_t)(p->sleeping_beauty.daydream - cards);
    tf_draw(g, me, cards);
}

static void spend_tokens(game* g, int me, int count) {
    player* p = &g->players[me];
    p->sleeping_beauty.tokens = (uint8_t)(p->sleeping_beauty.tokens - count);
    if (p->sleeping_beauty.tokens == 0 && p->sleeping_beauty.awake) {
        p->sleeping_beauty.awake = false;
        tf_log(g, "睡美人進入沉睡狀態");
    }
}

static void ultimate(game* g, int me, tf_card card) {
    player* p = &g->players[me];
    if (card == AWAKENING) {
        p->sleeping_beauty.tokens = (uint8_t)(p->sleeping_beauty.tokens + 3);
        if (!p->sleeping_beauty.awake) tf_then(g, TF_WAKE_UP, me, 0, 0, 0);
    } else if (card == DAYDREAM) {
        p->sleeping_beauty.daydream = DAYDREAM_CARDS;
        tf_make_lasting(g, me);
    } else {
        tf_heal(g, me, p->sleeping_beauty.tokens);
        spend_tokens(g, me, p->sleeping_beauty.tokens);
    }
}

static bool unlock(game* g, int me, tf_card card) {
    if (card != FORCED_TREATMENT) return false;
    tf_heal(g, me, 5);
    return true;
}

static void status(const game* g, int me, char* out, size_t cap) {
    const player* p = &g->players[me];
    snprintf(out, cap, "覺醒 TOKEN %d（%s）", p->sleeping_beauty.tokens, p->sleeping_beauty.awake ? "覺醒" : "沉睡");
}

const character_ops tf_sleeping_beauty = {
    .name = "睡美人",
    .life = 42,
    .defense = 6,
    .ultimate_gate = 21,
    .turn_start = turn_start,
    .can_bleed = can_bleed,
    .bled = bled,
    .cannot_defend = cannot_defend,
    .before_use = before_use,
    .skill = skill,
    .after_use = after_use,
    .can_apply = can_apply,
    .apply = apply,
    .hurt = hurt,
    .ultimate = ultimate,
    .unlock = unlock,
    .status = status,
};

// Pulls the enemy closer, but never through her. a: cells
void tf_run_pull(game* g, tf_step step) {
    int enemy = tf_enemy(g, step.player);
    int cells = tf_min(step.a, tf_distance(g, step.player, enemy) - 1);
    tf_move(g, enemy, g->players[enemy].cell + tf_toward(g, enemy, step.player) * cells, TF_FORCED);
}

// ---------------------------------------------------------------- decisions

// a: most damage that the skill allows
bool tf_legal_hurt_self(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value <= step.a && value < p->life + p->defense;
}
void tf_choose_hurt_self(game* g, tf_step step, int32_t value) {
    g->use.bonus = (int16_t)(g->use.bonus + value);
    if (value > 0) tf_damage(g, step.player, step.player, value);
}

bool tf_legal_spend_awaken(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].sleeping_beauty.tokens;
}
void tf_choose_spend_awaken(game* g, tf_step step, int32_t value) {
    g->use.awaken = (int16_t)value;
    if (value > 0) spend_tokens(g, step.player, value);
}

// a: highest level that may come back
bool tf_legal_blood_gift(const game* g, tf_step step, int32_t value) {
    const tf_pile* discard = &g->players[step.player].discard;
    if (value == 0) return true;
    if (value > discard->size) return false;
    const tf_card_info* info = tf_info(discard->at[value - 1]);
    return info->type == TF_CARD_ATTACK && info->level <= step.a;
}
void tf_choose_blood_gift(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    player* p = &g->players[step.player];
    p->sleeping_beauty.gifted = true;
    tf_push(&p->hand, tf_take(&p->discard, value - 1));
}

bool tf_legal_wake_up(const game* g, tf_step step, int32_t value) {
    // With six tokens or more she wakes whether she wants to or not.
    return value || g->players[step.player].sleeping_beauty.tokens < AWAKEN_LIMIT;
}
void tf_choose_wake_up(game* g, tf_step step, int32_t value) {
    if (value) g->players[step.player].sleeping_beauty.awake = true;
}
