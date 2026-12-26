#include "engine/rules.h"

#include <stdio.h>

enum {
    HAND_OF_FATE = CARD_SCHEHERAZADE_META_ATTACK,
    REWRITTEN_DESIRE = CARD_SCHEHERAZADE_META_DEFENSE,
    REBUILT_THOUGHT = CARD_SCHEHERAZADE_META_MOVE,
    TALE_WEAVER = CARD_SCHEHERAZADE_META_LAST,
    SYSTEM_DELETE = CARD_SCHEHERAZADE_ULTIMATE_1,
    CANNOT_ESCAPE = CARD_SCHEHERAZADE_ULTIMATE_2,
    OPENING_TOKENS = 3,
};

// Where a token may go, apart from the supply that it lies on.
enum { ANYWHERE, WITHOUT_TOKENS, WITHOUT_TOKENS_BEFORE };

// Tokens lie on supplies as tf_enemy_supply numbers them.
static int tokens_on(const game* g, int me, int supply) {
    const player* p = &g->players[me];
    int count = 0;
    for (int i = 0; i < p->scheherazade.token_count; i++) count += p->scheherazade.token_at[i] == supply;
    return supply == 0 ? 0 : count;
}

static int supply_of(const game* g, int owner, tf_card card) {
    return tf_enemy_supply(owner, tf_supply_of(g, owner, card));
}

// A token of the given colour on the supply, or -1.
static int find_token(const game* g, int me, int supply, bool red) {
    const player* p = &g->players[me];
    for (int i = 0; i < p->scheherazade.token_count; i++)
        if (p->scheherazade.token_at[i] == supply && p->scheherazade.token_red[i] == red) return i;
    return -1;
}

static void add_token(game* g, int me, int where) {
    player* p = &g->players[me];
    if (p->scheherazade.token_count == TF_MAX_DESTINY) return;
    int token = p->scheherazade.token_count++;
    p->scheherazade.token_at[token] = 0;
    p->scheherazade.token_red[token] = false;
    tf_then(g, TF_PLACE_TOKEN, me, token, where, 0);
}

static void turn_start(game* g, int me) {
    player* p = &g->players[me];
    if (!p->scheherazade.opened) {
        p->scheherazade.opened = true;
        for (int i = 0; i < OPENING_TOKENS; i++) add_token(g, me, WITHOUT_TOKENS);
        return;
    }
    int red = 0;
    for (int i = 0; i < p->scheherazade.token_count; i++) {
        red += p->scheherazade.token_red[i];
        p->scheherazade.token_red[i] = false;
        p->scheherazade.token_left[i] = p->scheherazade.token_at[i];
        tf_then(g, TF_PLACE_TOKEN, me, i, WITHOUT_TOKENS_BEFORE, 0);
    }
    if (tf_same_lane(g, me, tf_enemy(g, me))) tf_lose_life(g, tf_enemy(g, me), red);
}

// Lifts cards from the enemy's deck so that they can be looked at.
static void reveal(game* g, int me, int count) {
    int enemy = tf_enemy(g, me);
    for (int i = 0; i < count && tf_ready_deck(g, enemy); i++) {
        tf_push(&g->revealed, tf_take_top(&g->players[enemy].deck));
        tf_log(g, "展示對手的 %s", tf_info(g->revealed.at[g->revealed.size - 1])->name);
    }
}

static void skill(game* g, int me, const tf_use* use) {
    int enemy = tf_enemy(g, me);
    player* p = &g->players[me];
    switch (use->slot) {
        case TF_ATTACK:
            tf_then(g, TF_FLIP_TOKEN, me, use->level, 0, 0);
            tf_strike(g, me, use->level, use->level + use->o);
            break;
        case TF_DEFENSE:
            tf_gain_defense(g, me, use->o);
            tf_then(g, TF_MOVE_TOKEN, me, use->level, 0, 0);
            tf_make_lasting(g, me);
            break;
        default:
            reveal(g, me, use->o);
            for (int i = 0; i < g->revealed.size; i++) {
                int token = find_token(g, me, supply_of(g, enemy, g->revealed.at[i]), false);
                if (token >= 0) p->scheherazade.token_red[token] = true;
            }
            tf_then(g, TF_KEEP_REVEALED, me, enemy, 0, 0);
            tf_strike(g, me, use->level, use->level);
            break;
    }
}

static void after_use(game* g, int me) {
    if (g->use.kind == TF_USE_ACTION && g->use.slot == TF_ATTACK && g->use.dealt >= 3 &&
        tf_metas(&g->players[me], HAND_OF_FATE))
        tf_then(g, TF_FLIP_TOKEN, me, 1, 0, 0);
}

static void ultimate(game* g, int me, tf_card card) {
    if (card == SYSTEM_DELETE || card == CANNOT_ESCAPE) {
        tf_then(g, TF_ERASE_SUPPLY, me, card, 0, 0);
        tf_then(g, TF_DO_STRIKE, me, 3, 3, 0);
    } else {
        tf_then(g, TF_FLIP_TOKEN, me, 3, 1, 0);
        tf_then(g, TF_DO_STRIKE, me, 3, 0, 0);
    }
}

static void enemy_before_draw(game* g, int me, int enemy) {
    if (!tf_metas(&g->players[me], REBUILT_THOUGHT) || !tf_same_lane(g, me, enemy)) return;
    reveal(g, me, 2);
    while (g->revealed.size > 0) {
        tf_card card = tf_take_top(&g->revealed);
        int tokens = tokens_on(g, me, supply_of(g, enemy, card));
        if (tokens > 0) {
            tf_lose_life(g, enemy, tokens);
            tf_to_discard(g, enemy, card);
        } else {
            tf_push(&g->players[enemy].deck, card);
        }
    }
}

// While one of her nets lasts, every token on a supply makes it more expensive.
static bool has_net(const player* p) {
    for (int i = 0; i < p->lasting_count; i++)
        if (tf_is_type(p->lasting[i].card, TF_TYPE(TF_CARD_SKILL_DEFENSE))) return true;
    return false;
}

static tf_set surcharged(const game* g, int me, int enemy) {
    const player* p = &g->players[me];
    tf_set found = 0;
    if (!has_net(p)) return 0;
    for (int supply = TF_SUPPLY_FIRST; supply <= TF_SUPPLY_LAST; supply++)
        found |= tf_set_of(tokens_on(g, me, tf_enemy_supply(enemy, supply)) > 0, supply);
    return found;
}

static int surcharge(const game* g, int me, int enemy, int supply) {
    return has_net(&g->players[me]) ? tokens_on(g, me, tf_enemy_supply(enemy, supply)) : 0;
}

static void enemy_bought(game* g, int me, int enemy, int supply) {
    player* p = &g->players[me];
    int number = tf_enemy_supply(enemy, supply);
    if (tf_metas(p, REWRITTEN_DESIRE)) tf_lose_life(g, enemy, tokens_on(g, me, number));
    int token = find_token(g, me, number, true);
    if (token >= 0) p->scheherazade.token_red[token] = false;
}

static bool unlock(game* g, int me, tf_card card) {
    if (card != TALE_WEAVER) return false;
    add_token(g, me, ANYWHERE);
    return true;
}

static void status(const game* g, int me, char* out, size_t cap) {
    const player* p = &g->players[me];
    int length = snprintf(out, cap, "命運：");
    for (int i = 0; i < p->scheherazade.token_count && p->scheherazade.token_at[i]; i++) {
        char supply[64];
        tf_enemy_supply_name(g, me, p->scheherazade.token_at[i], supply, sizeof(supply));
        length += snprintf(out + length, cap - (size_t)length, "%s%s ", supply, p->scheherazade.token_red[i] ? "（紅）" : "（藍）");
    }
}

const character_ops tf_scheherazade = {
    .name = "山魯佐德",
    .life = 36,
    .defense = 6,
    .ultimate_gate = 18,
    .turn_start = turn_start,
    .skill = skill,
    .after_use = after_use,
    .ultimate = ultimate,
    .enemy_before_draw = enemy_before_draw,
    .surcharged = surcharged,
    .surcharge = surcharge,
    .enemy_bought = enemy_bought,
    .unlock = unlock,
    .status = status,
};

// ---------------------------------------------------------------- decisions

// a: token, b: where it may go
bool tf_legal_place_token(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (!tf_is_enemy_supply(g, step.player, value) || value == p->scheherazade.token_at[step.a]) return false;
    if (step.b == WITHOUT_TOKENS) return tokens_on(g, step.player, value) == 0;
    if (step.b == WITHOUT_TOKENS_BEFORE)
        for (int i = 0; i < p->scheherazade.token_count; i++)
            if (p->scheherazade.token_left[i] == value) return false;
    return true;
}
// Partners' supplies have numbers for which a set has no room.
tf_set tf_legal_set_place_token(const game* g, tf_step step) {
    const player* p = &g->players[step.player];
    tf_set all = 0, taken = tf_set_of(true, 0), left = 0;
    if (g->player_count > 2) return 0;
    for (int supply = TF_SUPPLY_FIRST; supply <= TF_SUPPLY_LAST; supply++) all |= tf_set_of(true, supply);
    for (int i = 0; i < p->scheherazade.token_count; i++) {
        taken |= tf_set_of(true, p->scheherazade.token_at[i]);
        left |= tf_set_of(true, p->scheherazade.token_left[i]);
    }
    if (step.b == WITHOUT_TOKENS) return all & ~taken;
    return all & ~tf_set_of(true, 0) & ~tf_set_of(true, p->scheherazade.token_at[step.a]) &
           ~(step.b == WITHOUT_TOKENS_BEFORE ? left : 0);
}
void tf_choose_place_token(game* g, tf_step step, int32_t value) {
    g->players[step.player].scheherazade.token_at[step.a] = (int8_t)value;
}

// a: tokens that may still be flipped, b: 1 when each one adds to the damage
bool tf_legal_flip_token(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (value <= p->scheherazade.token_count && !p->scheherazade.token_red[value - 1]);
}
void tf_choose_flip_token(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    g->players[step.player].scheherazade.token_red[value - 1] = true;
    g->use.bonus = (int16_t)(g->use.bonus + step.b);
    if (step.a > 1) tf_then(g, TF_FLIP_TOKEN, step.player, step.a - 1, step.b, 0);
}

// a: tokens that may still be moved
bool tf_legal_move_token(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].scheherazade.token_count;
}
void tf_choose_move_token(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_then(g, TF_PLACE_TOKEN, step.player, value - 1, ANYWHERE, 0);
    if (step.a > 1) tf_then(g, TF_MOVE_TOKEN, step.player, step.a - 1, 0, 0);
}

// a: the ultimate that asks
bool tf_legal_erase_supply(const game* g, tf_step step, int32_t value) {
    return tokens_on(g, step.player, value) > 0;
}
void tf_choose_erase_supply(game* g, tf_step step, int32_t value) {
    int me = step.player, enemy = tf_enemy(g, me), found = 0;
    player* target = &g->players[enemy];
    if (step.a == CANNOT_ESCAPE) {
        for (int i = 0; i < target->discard.size; i++) found += supply_of(g, enemy, target->discard.at[i]) == value;
        g->use.bonus = (int16_t)(g->use.bonus + found * (find_token(g, me, value, true) >= 0 ? 2 : 1));
        return;
    }
    tf_settle(&target->deck);
    for (int i = target->deck.size - 1; i >= 0; i--) {
        if (supply_of(g, enemy, target->deck.at[i]) != value) continue;
        tf_to_discard(g, enemy, tf_take(&target->deck, i));
        found++;
    }
    tf_shuffle(g, &target->deck);
    g->use.bonus = (int16_t)(g->use.bonus + found);
}
