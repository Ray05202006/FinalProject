#include "engine/rules.h"

#include <stdio.h>
#include <stdlib.h>

enum {
    STORM_ECLIPSE = CARD_MERMAID_META_ATTACK,
    MYSTIC_RESONANCE = CARD_MERMAID_META_DEFENSE,
    DAUGHTER_OF_THE_SEA = CARD_MERMAID_META_MOVE,
    DARK_TIDE = CARD_MERMAID_META_LAST,
    REVIVAL = CARD_MERMAID_ULTIMATE_1,
    ANCIENT_AWAKENING = CARD_MERMAID_ULTIMATE_2,
    PURIFYING_TIDE = CARD_MERMAID_ULTIMATE_3,
    LIFE_AFTER_REVIVAL = 18,
};

// Tentacles may share a cell with each other and with any player.
static int tentacles_at(const game* g, int me, int cell) {
    const player* p = &g->players[me];
    int count = 0;
    for (int i = 0; i < p->mermaid.tentacle_count; i++) count += p->mermaid.tentacle[i] == cell;
    return count;
}

// Her tentacles are always in the same lane as she is.
static bool on_tentacle(const game* g, int me, int who) {
    return tf_same_lane(g, me, who) && tentacles_at(g, me, g->players[who].cell) > 0;
}

static void put_tentacle(game* g, int me, int index, int cell) {
    player* p = &g->players[me];
    bool moved = p->mermaid.tentacle[index] != cell || index >= p->mermaid.tentacle_count;
    p->mermaid.tentacle[index] = (uint8_t)cell;
    if (index >= p->mermaid.tentacle_count) p->mermaid.tentacle_count++;
    tf_log(g, "一個觸手位於第 %d 格", cell + 1);
    int enemy = tf_enemy(g, me);
    if (moved && tf_same_lane(g, me, enemy) && g->players[enemy].cell == cell && tf_metas(p, PURIFYING_TIDE)) tf_lose_life(g, enemy, 1);
}

static void set_up(game* g, int me) { put_tentacle(g, me, 0, g->players[me].cell); }

static void skill(game* g, int me, const tf_use* use) {
    int enemy = tf_enemy(g, me);
    switch (use->slot) {
        case TF_ATTACK:
            tf_strike(g, me, use->level, use->level + use->o + (on_tentacle(g, me, enemy) ? use->level : 0));
            if (on_tentacle(g, me, me)) tf_gain_energy(g, me, use->level);
            break;
        case TF_DEFENSE:
            if (on_tentacle(g, me, enemy)) tf_damage(g, me, enemy, use->o);
            tf_then(g, TF_RIDE_TENTACLE, me, use->level, 0, 0);
            break;
        default:
            if (use->o > 0) tf_then(g, TF_PICK_TENTACLE, me, use->o, 0, 0);
            tf_then(g, TF_DO_TIDE, me, use->level, 0, 0);
            break;
    }
}

static void after_use(game* g, int me) {
    int cells = g->use.o / 2;
    if (g->use.kind == TF_USE_ACTION && g->use.slot == TF_MOVE && cells > 0 &&
        tf_metas(&g->players[me], DAUGHTER_OF_THE_SEA))
        tf_then(g, TF_PICK_TENTACLE, me, cells, 1, 0);
}

static bool attacks_anywhere(const game* g, int me) {
    return tf_metas(&g->players[me], STORM_ECLIPSE) && on_tentacle(g, me, tf_enemy(g, me));
}

static bool awakened(const game* g, int me) { return tf_metas(&g->players[me], ANCIENT_AWAKENING) > 0; }

static int basic_level(const game* g, int me, tf_card card, enum tf_slot slot) {
    bool fits = awakened(g, me) && tf_is_skill(card) && tf_skill_slot(card) == slot && tf_info(card)->owner == TF_MERMAID;
    return fits ? tf_info(card)->level : -1;
}

static bool reaches_relic(const game* g, int me, int cell) {
    return tf_metas(&g->players[me], MYSTIC_RESONANCE) && on_tentacle(g, me, me) && tentacles_at(g, me, cell) > 0;
}

static int reduce_damage(const game* g, int me) {
    const player* p = &g->players[me];
    return (tf_metas(p, MYSTIC_RESONANCE) && on_tentacle(g, me, me) ? 1 : 0) + p->mermaid.carried;
}

static void arrived(game* g, int me, int who) {
    if (tf_metas(&g->players[me], PURIFYING_TIDE))
        tf_lose_life(g, who, tentacles_at(g, me, g->players[who].cell));
}

static bool unlock(game* g, int me, tf_card card) {
    player* p = &g->players[me];
    if (card != DARK_TIDE) return false;
    if (awakened(g, me)) p->mermaid.carried++;
    else tf_then(g, TF_PLACE_TENTACLE, me, 0, 0, 0);
    return true;
}

// Her ultimates stay on the table like metamorphosis cards.
static bool take_ultimate(game* g, int me, tf_card card) {
    player* p = &g->players[me];
    tf_push(&p->metamorphosis, card);
    if (card == REVIVAL) {
        p->max_life = LIFE_AFTER_REVIVAL;
        p->life = (uint8_t)tf_min(p->life, p->max_life);
    } else if (card == ANCIENT_AWAKENING) {
        p->mermaid.carried = p->mermaid.tentacle_count;
        p->mermaid.tentacle_count = 0;
    }
    return true;
}

static void turn_end(game* g, int me) {
    if (tf_metas(&g->players[me], REVIVAL)) tf_heal(g, me, 2);
    if (awakened(g, me)) tf_lose_life(g, me, 1);
}

static void defeated(game* g, int me) { g->players[me].mermaid.tentacle_count = 0; }

static bool is_fuel(tf_card card) {
    return tf_info(card)->type == TF_CARD_MOVE || tf_info(card)->type == TF_CARD_GENERAL;
}

static bool can_act(const game* g, int me) {
    const player* p = &g->players[me];
    if (p->mermaid.tentacle_count == 0) return false;
    for (int i = 0; i < p->hand.size; i++)
        if (is_fuel(p->hand.at[i])) return true;
    return false;
}

static void act(game* g, int me) { tf_then(g, TF_TENTACLE_FUEL, me, 0, 0, 0); }

static void status(const game* g, int me, char* out, size_t cap) {
    const player* p = &g->players[me];
    int length = snprintf(out, cap, "觸手：");
    for (int i = 0; i < p->mermaid.tentacle_count; i++)
        length += snprintf(out + length, cap - (size_t)length, "%d ", p->mermaid.tentacle[i] + 1);
    if (p->mermaid.carried) snprintf(out + length, cap - (size_t)length, "角色卡上 %d", p->mermaid.carried);
}

const character_ops tf_mermaid = {
    .name = "美人魚",
    .life = 36,
    .defense = 3,
    .ultimate_gate = 18,
    .set_up = set_up,
    .skill = skill,
    .after_use = after_use,
    .attacks_anywhere = attacks_anywhere,
    .basic_level = basic_level,
    .skills_are_basics = awakened,
    .reaches_relic = reaches_relic,
    .reduce_damage = reduce_damage,
    .arrived = arrived,
    .unlock = unlock,
    .take_ultimate = take_ultimate,
    .turn_end = turn_end,
    .can_act = can_act,
    .act = act,
    .act_name = "移動觸手",
    .defeated = defeated,
    .status = status,
};

// a: level of the skill
void tf_run_tide(game* g, tf_step step) {
    int me = step.player, enemy = tf_enemy(g, me);
    if (on_tentacle(g, me, me)) tf_draw(g, me, step.a);
    if (on_tentacle(g, me, enemy) && step.a > 1) tf_then(g, TF_DISCARD, enemy, step.a - 1, 0, 0);
}

// ---------------------------------------------------------------- decisions

bool tf_legal_place_tentacle(const game* g, tf_step step, int32_t value) {
    return value <= g->cells && g->players[step.player].mermaid.tentacle_count < TF_MAX_TENTACLES;
}
void tf_choose_place_tentacle(game* g, tf_step step, int32_t value) {
    put_tentacle(g, step.player, g->players[step.player].mermaid.tentacle_count, value - 1);
}

// a: defense gained
bool tf_legal_ride_tentacle(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (value == 0) return true;
    return value <= p->mermaid.tentacle_count &&
           tf_can_move_by(g, step.player, p->mermaid.tentacle[value - 1] - p->cell);
}
void tf_choose_ride_tentacle(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_place(g, step.player, g->players[step.player].mermaid.tentacle[value - 1]);
    tf_gain_defense(g, step.player, step.a);
}

// a: farthest distance, b: 1 when she may leave it
bool tf_legal_pick_tentacle(const game* g, tf_step step, int32_t value) {
    if (value == 0) return step.b != 0;
    return value <= g->players[step.player].mermaid.tentacle_count;
}
void tf_choose_pick_tentacle(game* g, tf_step step, int32_t value) {
    if (value > 0) tf_then(g, TF_MOVE_TENTACLE, step.player, step.a, value - 1, 0);
}

// a: farthest distance, b: which tentacle
bool tf_legal_move_tentacle(const game* g, tf_step step, int32_t value) {
    return value != 0 && abs(value) <= step.a &&
           tf_is_cell(g, g->players[step.player].mermaid.tentacle[step.b] + value);
}
void tf_choose_move_tentacle(game* g, tf_step step, int32_t value) {
    put_tentacle(g, step.player, step.b, g->players[step.player].mermaid.tentacle[step.b] + value);
}

bool tf_legal_tentacle_fuel(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (value <= p->hand.size && is_fuel(p->hand.at[value - 1]));
}
void tf_choose_tentacle_fuel(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int cells = tf_info(g->players[step.player].hand.at[value - 1])->level;
    tf_discard_hand_card(g, step.player, value - 1);
    tf_then(g, TF_PICK_TENTACLE, step.player, cells, 0, 0);
}
