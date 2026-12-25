#include "engine/rules.h"

#include <stdio.h>

enum {
    MOMENT_OF_PUNISHMENT = CARD_KAGUYA_META_ATTACK,
    BLOOD_MOON = CARD_KAGUYA_META_DEFENSE,
    SPIRITUAL_INSTINCT = CARD_KAGUYA_META_MOVE,
    MOONLIT_MEDITATION = CARD_KAGUYA_META_LAST,
    BAMBOO_BLADE = CARD_KAGUYA_ULTIMATE_1,
    DESTINED_JUDGMENT = CARD_KAGUYA_ULTIMATE_2,
    RESTLESS_BLOOD = CARD_KAGUYA_ULTIMATE_3,
};

static void turn_start(game* g, int me) {
    player* p = &g->players[me];
    p->kaguya.untouchable = p->kaguya.judged = p->kaguya.instinct_used = false;
}

static bool untouchable(const game* g, int me) { return g->players[me].kaguya.untouchable; }

// Once each turn a defense card counts as an attack card of its level.
static int basic_level(const game* g, int me, tf_card card, enum tf_slot slot) {
    const player* p = &g->players[me];
    bool fits = slot == TF_ATTACK && tf_info(card)->type == TF_CARD_DEFENSE && g->turn_player == me &&
                !p->kaguya.judged && tf_metas(p, MOMENT_OF_PUNISHMENT);
    return fits ? tf_info(card)->level : -1;
}

static void played_basic(game* g, int me, tf_card card, enum tf_slot slot) {
    if (slot == TF_ATTACK && tf_info(card)->type == TF_CARD_DEFENSE) g->players[me].kaguya.judged = true;
}

// Defense cards on top of the deck go to the hand; the rest wait for a decision.
static void reveal(game* g, int me, int count) {
    player* p = &g->players[me];
    for (int i = 0; i < count && tf_ready_deck(g, me); i++) {
        tf_card card = tf_take_top(&p->deck);
        tf_log(g, "輝夜姬展示 %s", tf_info(card)->name);
        tf_push(tf_info(card)->type == TF_CARD_DEFENSE ? &p->hand : &g->revealed, card);
    }
    tf_then(g, TF_STACK_REVEALED, me, me, 0, 0);
}

static void skill(game* g, int me, const tf_use* use) {
    const player* p = &g->players[me];
    switch (use->slot) {
        case TF_ATTACK: tf_strike(g, me, 1, use->level + use->o + p->defense / 3); break;
        case TF_DEFENSE:
            tf_gain_defense(g, me, use->level + use->o);
            reveal(g, me, use->level);
            break;
        default:
            tf_then(g, TF_PURGE, me, 0, 0, 0);
            tf_strike(g, me, use->o, use->level);
            tf_make_lasting(g, me);
            break;
    }
}

// All of them mean an enemy in her own lane.
static void lasting(game* g, int me, tf_lasting effect) {
    if (!tf_same_lane(g, me, tf_enemy(g, me))) return;
    int enemy = tf_enemy(g, me), level = tf_info(effect.card)->level;
    if (effect.card == DESTINED_JUDGMENT) {
        tf_lose_life(g, enemy, g->players[me].defense - g->players[enemy].defense);
    } else if (effect.card == RESTLESS_BLOOD) {
        tf_then(g, TF_PULL_BESIDE, me, 1, 0, 0);
    } else if (effect.card != BAMBOO_BLADE && tf_distance(g, me, enemy) > 4 - effect.o) {
        tf_damage(g, me, enemy, level * 2);
    }
}

static void ultimate(game* g, int me, tf_card card) {
    if (card == BAMBOO_BLADE) g->players[me].kaguya.untouchable = true;
    else if (card == DESTINED_JUDGMENT) tf_gain_defense(g, me, 6);
    else tf_then(g, TF_PULL_BESIDE, me, 0, 0, 0);
    tf_make_lasting(g, me);
}

static void clean_up(game* g, int me) {
    if (tf_metas(&g->players[me], BLOOD_MOON)) tf_draw(g, me, g->players[me].defense / 3);
}

static void turn_end(game* g, int me) {
    tf_gain_defense(g, me, tf_metas(&g->players[me], MOONLIT_MEDITATION) * 2);
}

static void hurt(game* g, int me, int source, int lost) {
    (void)lost;
    if (source != me) tf_then(g, TF_RETALIATE, me, 0, 0, 0);
}

static bool unlock(game* g, int me, tf_card card) {
    if (card != MOONLIT_MEDITATION) g->players[me].max_defense++;
    return false;
}

static bool can_use_metamorphosis(const game* g, int me, int index) {
    const player* p = &g->players[me];
    return p->metamorphosis.at[index] == SPIRITUAL_INSTINCT && !p->kaguya.instinct_used &&
           tf_same_lane(g, me, tf_enemy(g, me)) && g->players[tf_enemy(g, me)].defense < p->defense;
}

static void use_metamorphosis(game* g, int me, int index) {
    (void)index;
    g->players[me].kaguya.instinct_used = true;
    tf_then(g, TF_MOVE_ENEMY, me, 1, 0, 0);
}

static void status(const game* g, int me, char* out, size_t cap) {
    snprintf(out, cap, "%s", g->players[me].kaguya.untouchable ? "炙熱的竹刀：不會受傷" : "");
}

const character_ops tf_kaguya = {
    .name = "輝夜姬",
    .life = 32,
    .defense = 6,
    .ultimate_gate = 16,
    .turn_start = turn_start,
    .untouchable = untouchable,
    .basic_level = basic_level,
    .played_basic = played_basic,
    .skill = skill,
    .lasting = lasting,
    .ultimate = ultimate,
    .clean_up = clean_up,
    .turn_end = turn_end,
    .hurt = hurt,
    .unlock = unlock,
    .can_use_metamorphosis = can_use_metamorphosis,
    .use_metamorphosis = use_metamorphosis,
    .status = status,
};

// ---------------------------------------------------------------- decisions

// Puts one revealed card after the other back in any order. a: owner of the deck
bool tf_legal_stack_revealed(const game* g, tf_step step, int32_t value) {
    (void)step;
    return value <= g->revealed.size;
}
void tf_choose_stack_revealed(game* g, tf_step step, int32_t value) {
    if (value == 0) {
        while (g->revealed.size > 0) {
            tf_card card = tf_take(&g->revealed, 0);
            tf_log(g, "玩家 %d 的 %s 被棄掉", step.a + 1, tf_info(card)->name);
            tf_to_discard(g, step.a, card);
        }
        return;
    }
    tf_push(&g->players[step.a].deck, tf_take(&g->revealed, value - 1));
    if (g->revealed.size > 0) tf_then(g, TF_STACK_REVEALED, step.player, step.a, 0, 0);
}

bool tf_legal_purge(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (p->life > 1 && tf_can_remove(p, value));
}
void tf_choose_purge(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_card card = tf_take_card_at(&g->players[step.player], value);
    tf_log(g, "輝夜姬移除 %s", tf_info(card)->name);
    tf_remove_card(g, card);
    tf_lose_life(g, step.player, 1);
}

bool tf_legal_retaliate(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (value == 0) return true;
    if (value > p->hand.size) return false;
    int type = tf_info(p->hand.at[value - 1])->type;
    return type == TF_CARD_ATTACK || type == TF_CARD_GENERAL;
}
void tf_choose_retaliate(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int me = step.player, level = tf_info(g->players[me].hand.at[value - 1])->level;
    tf_discard_hand_card(g, me, value - 1);
    tf_damage(g, me, tf_enemy(g, me), level);
    tf_then(g, TF_DO_DRAW, me, 1, 0, 0);
}

// a: 1 when she may leave it
bool tf_legal_pull_beside(const game* g, tf_step step, int32_t value) {
    if (value == 0) return step.a != 0;
    return tf_can_stand_beside(g, tf_enemy(g, step.player), step.player, value);
}
void tf_choose_pull_beside(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int enemy = tf_enemy(g, step.player);
    tf_place(g, enemy, g->players[step.player].cell + value);
    tf_damage(g, step.player, enemy, 3);
}
