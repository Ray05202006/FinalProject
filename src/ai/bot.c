#include "tf/bot.h"

#include <stdlib.h>

enum { MAX_VALUES = 600, MAX_PLAN_STEPS = 150, WIN = 1000000 };

static uint32_t draw_number(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

// ---------------------------------------------------------------- rules of thumb

// By kind of card, see TF_KIND.
#define BY_LEVEL(type, zero, one, two, three)                                      \
    [TF_KIND(type, 0)] = zero, [TF_KIND(type, 1)] = one, [TF_KIND(type, 2)] = two, \
    [TF_KIND(type, 3)] = three
static const int8_t WORTH[TF_KIND_COUNT] = {
    BY_LEVEL(TF_CARD_ATTACK, 0, 2, 5, 10),        BY_LEVEL(TF_CARD_DEFENSE, 0, 1, 4, 9),
    BY_LEVEL(TF_CARD_MOVE, 0, 1, 4, 9),           BY_LEVEL(TF_CARD_GENERAL, 0, 3, 0, 0),
    BY_LEVEL(TF_CARD_SKILL_ATTACK, 0, 2, 8, 18),  BY_LEVEL(TF_CARD_SKILL_DEFENSE, 0, 2, 8, 18),
    BY_LEVEL(TF_CARD_SKILL_MOVE, 0, 2, 8, 18),    BY_LEVEL(TF_CARD_ULTIMATE, 14, 0, 0, 0),
    BY_LEVEL(TF_CARD_POISON, 0, -3, -7, -11),     BY_LEVEL(TF_CARD_MATCH, -4, -4, 0, 0),
};

static int card_worth(tf_card card) { return WORTH[tf_kind(card)]; }

static void weigh_menu(const game* g, int me, int weights[13]) {
    static const uint8_t USUAL[13] = {0, 30, 3, 30, 12, 25, 1, 3, 10, 3, 1, 15, 12};
    const player* p = &g->players[me];
    int enemy = tf_enemy(g, me);
    for (int value = 0; value < 13; value++) weights[value] = USUAL[value];
    if (p->defense < p->max_defense) weights[2] = 10;
    if (p->energy >= 2) weights[6] = p->energy >= 4 ? 20 : 6;
    if (!tf_same_lane(g, me, enemy)) return;
    weights[12] = 1;
    if (tf_distance(g, me, enemy) > 1) return;
    weights[3] = 2;
    weights[4] = 40;
}

static int buy_weight(const game* g, int me, int32_t supply) {
    if (supply == 0) return 0;
    int cost = tf_supply_cost(g, me, supply);
    int kind = supply == -1 || (supply >= 1 && supply <= 3) ? 3 : supply == -2 || (supply >= 4 && supply <= 6) ? 1 : 2;
    return 1 + cost * cost * kind * (supply < 0 ? 2 : 1);
}

// How much each value appeals, and the sum of that.
static int weigh(const game* g, int me, const int32_t* values, int count, int* weights) {
    const player* p = &g->players[me];
    const player* enemy = &g->players[tf_enemy(g, me)];
    int total = 0;
#define WEIGH(weight)                          \
    for (int i = 0; i < count; i++) {          \
        int32_t value = values[i];             \
        total += weights[i] = (int)(weight);   \
    }                                          \
    return total;
    switch (tf_state(g)) {
        case TF_MENU: {
            int menu[13];
            weigh_menu(g, me, menu);
            WEIGH(menu[value])
        }
        case TF_BUY: WEIGH(buy_weight(g, me, value))
        case TF_PLAY_BASIC:
        case TF_PAY_BASIC: WEIGH(value == 0 ? 0 : value < 0 ? 1 : 1 + 4 * tf_level(p->hand.at[value - 1]))
        case TF_CHOOSE_SKILL: WEIGH(value == 0 ? 0 : 1 + 3 * tf_level(p->hand.at[value - 1]))
        case TF_MOVE_DIRECTION: WEIGH((value > 0) == (enemy->cell > p->cell) ? 10 : 1)
        case TF_TRIM:
        case TF_SELL: WEIGH(value == 0 ? 2 : card_worth(tf_value_card(g, value)) <= 2 ? 6 : 0)
        case TF_RETELL:
        case TF_SEEK: WEIGH(value == 0 ? 1 : 1 + (card_worth(tf_value_card(g, value)) > 2 ? 8 : 0))
        case TF_DISCARD: WEIGH(5 - tf_level(p->hand.at[value - 1]))
        default: WEIGH(value == 0 ? 1 : 3)
    }
#undef WEIGH
}

// The opening hands differ only in how many skill cards they hold, and planning
// one turn ahead does not show what that is worth.
static bool is_poor_hand(const player* p) {
    for (int i = 0; i < p->hand.size; i++)
        if (tf_info(p->hand.at[i])->type >= TF_CARD_SKILL_ATTACK) return false;
    return true;
}

static int32_t choose_from_list(const game* g, const int32_t* values, int count, uint64_t* state) {
    int weights[MAX_VALUES];
    if (count == 1) return values[0];
    int total = weigh(g, tf_actor(g), values, count, weights);
    if (total == 0) return values[count - 1];
    int pick = (int)draw_number(state, (uint32_t)total);
    for (int i = 0; i < count; i++) {
        pick -= weights[i];
        if (pick < 0) return values[i];
    }
    return values[count - 1];
}

// The same for the decisions that have a set, without a single jump that depends on
// the cards. Bit n of the set belongs to place n.
enum { PLACES = 16, FIRST_CARD = 1 - TF_SET_FIRST };

static void weigh_places(const game* g, int me, int weights[PLACES]) {
    const player* p = &g->players[me];
    int state = tf_state(g);
    if (state == TF_MENU) {
        weigh_menu(g, me, weights - TF_SET_FIRST);
        return;
    }
    if (state == TF_BUY) {
        for (int supply = TF_SUPPLY_FIRST; supply <= TF_SUPPLY_LAST; supply++)
            weights[supply - TF_SET_FIRST] = buy_weight(g, me, supply);
        return;
    }
    bool pays = state == TF_PLAY_BASIC || state == TF_PAY_BASIC, plain = !pays && state != TF_CHOOSE_SKILL;
    int each = plain ? 3 : 1, by_level = plain ? 0 : pays ? 4 : 3;
    for (int i = 0; i < -TF_SET_FIRST; i++) weights[i] = 1;
    weights[-TF_SET_FIRST] = plain;
    for (int i = 0; i < PLACES - FIRST_CARD; i++) weights[FIRST_CARD + i] = each + by_level * tf_level(p->hand.at[i]);
}

static int32_t choose_from_set(const game* g, tf_set legal, uint64_t* state) {
    int weights[PLACES] = {0}, sums[PLACES], total = 0, place = 0;
    if ((legal & (legal - 1)) == 0) return __builtin_ctzll(legal) + TF_SET_FIRST;
    weigh_places(g, tf_actor(g), weights);
    for (int i = 0; i < PLACES; i++) sums[i] = total += weights[i] & -(int)(legal >> i & 1);
    if (total == 0) return 63 - __builtin_clzll(legal) + TF_SET_FIRST;
    int pick = (int)draw_number(state, (uint32_t)total);
    for (int i = 0; i < PLACES; i++) place += sums[i] <= pick;
    return place + TF_SET_FIRST;
}

// legal: the set of the decision, or an empty one when it is not known yet
static int32_t choose_by_rule(const game* g, tf_set legal, uint64_t* state) {
    if (legal == 0) legal = tf_legal_set(g);
    if (legal != 0 && legal >> PLACES == 0) return choose_from_set(g, legal, state);
    int32_t values[MAX_VALUES];
    return choose_from_list(g, values, tf_legal_values(g, values, MAX_VALUES), state);
}

// ---------------------------------------------------------------- planning

static int pile_worth(const tf_pile* pile) {
    int worth = 0;
    for (int i = 0; i < pile->size; i++) worth += card_worth(pile->at[i]);
    return worth;
}

// A few strong cards are worth more than the same strength spread over many, so
// the worth of a deck is an average.
static int player_worth(const player* p) {
    int cards = p->hand.size + p->deck.size + p->discard.size + p->play.size;
    int strength = pile_worth(&p->hand) + pile_worth(&p->deck) + pile_worth(&p->discard) + pile_worth(&p->play);
    int tokens = p->mulan.ki + p->dorothy.combo + p->sleeping_beauty.tokens / 2 + p->mermaid.tentacle_count;
    return p->life * 12 + p->defense * 5 + p->metamorphosis.size * 12 + tokens * 5 + strength * 40 / (cards + 6);
}

static int score(const game* g, int me) {
    int team = g->players[me].team, total = 0;
    if (tf_is_over(g)) return g->winner == team ? WIN : -WIN;
    for (int pid = 0; pid < g->player_count; pid++)
        total += g->players[pid].team == team ? player_worth(&g->players[pid]) : -player_worth(&g->players[pid]);
    int distance = tf_distance(g, me, tf_enemy(g, me));
    return total - (distance > 2 ? distance * 2 : 0);
}

// Plays the rest of the turn by rules of thumb and scores the result. A value that
// ends the turn is judged by the turn that follows.
static int score_after(game* plan, int me, int32_t value, uint64_t seed) {
    tf_set legal = tf_advance(plan, value);
    int turn = plan->turn_number;
    for (int i = 0; i < MAX_PLAN_STEPS && !tf_is_over(plan) && plan->turn_number == turn; i++)
        legal = tf_advance(plan, choose_by_rule(plan, legal, &seed));
    return score(plan, me);
}

// Tries each value and adds what comes of it to the scores. What stays hidden is
// the same for all of them.
static void try_all(const game* g, int me, const int32_t* values, int count, uint64_t seed, long* scores) {
    game start, plan;
    tf_plan(&start, g, me, seed);
    for (int i = 0; i < count; i++) {
        tf_copy(&plan, &start);
        scores[i] += score_after(&plan, me, values[i], seed);
    }
}

// Backing out of a decision leads back to the menu, where the bot would only
// choose the same again.
static bool is_way_back(const game* g, int32_t value) {
    if (value != 0) return false;
    switch (tf_state(g)) {
        case TF_FOCUS:
        case TF_CHOOSE_SKILL:
        case TF_PAY_BASIC:
        case TF_CHOOSE_ULTIMATE:
        case TF_BUY:
        case TF_USE_POISON:
        case TF_USE_METAMORPHOSIS:
        case TF_USE_RELIC:
        case TF_SWITCH_LANE:
        case TF_TENTACLE_FUEL: return true;
        case TF_PLAY_BASIC: return g->steps[g->step_count - 1].a == 0;
        default: return false;
    }
}

// Metamorphosis cards can be used again and again, so using one has to be
// clearly better than going on without.
static int handicap(const game* g, int32_t value) { return tf_state(g) == TF_MENU && value == 7 ? 15 : 0; }

static int32_t choose_by_plan(const game* g, int me, int32_t* values, int count, int tries, uint64_t seed) {
    long scores[MAX_VALUES];
    int options = 0, best = 0;
    for (int i = 0; i < count; i++) {
        if (is_way_back(g, values[i])) continue;
        // The first of several values with the same result wins, whatever the others score.
        if (i > 0 && tf_same_outcome(g, values[i - 1], values[i])) continue;
        scores[options] = -(long)handicap(g, values[i]) * tries;
        values[options++] = values[i];
    }
    if (options <= 1) return values[0];
    for (int attempt = 0; attempt < tries; attempt++)
        try_all(g, me, values, options, seed + (uint64_t)attempt * 7919 + g->turn_number, scores);
    for (int i = 1; i < options; i++)
        if (scores[i] > scores[best]) best = i;
    return values[best];
}

int32_t tf_bot_choose(const game* g, tf_bot_level level, uint64_t seed) {
    uint64_t state = seed ^ g->rng;
    if (tf_is_over(g)) return 0;
    if (level == TF_BOT_EASY && tf_state(g) != TF_MULLIGAN) return choose_by_rule(g, 0, &state);
    int32_t values[MAX_VALUES];
    int count = tf_legal_values(g, values, MAX_VALUES), me = tf_actor(g);
    if (count <= 1) return count == 1 ? values[0] : 0;
    if (tf_state(g) == TF_MULLIGAN) return is_poor_hand(&g->players[me]);
    return choose_by_plan(g, me, values, count, level == TF_BOT_HARD ? 12 : 2, seed);
}
