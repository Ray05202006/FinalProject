#include "ai.h"

enum { MAX_VALUES = 600, MAX_PLAN_STEPS = 150, WIN = 1000000 };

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

// Weights are kept four to a number, 16 bits for each. Bit n of a tf_set belongs to
// place n, and so does the weight n of a decision that has a set.
enum { PLACES = 16, FIRST_CARD = 1 - TF_SET_FIRST };
#define FOUR(a, b, c, d) ((uint64_t)(a) | (uint64_t)(b) << 16 | (uint64_t)(c) << 32 | (uint64_t)(d) << 48)
#define EACH FOUR(1, 1, 1, 1)
static int weight_at(const uint64_t* weights, int place) { return (int)(weights[place / 4] >> place % 4 * 16 & 0xFFFF); }

static void weigh_menu(const game* g, int me, uint64_t weights[PLACES / 4]) {
    // By whether the defense is full, whether the enemy stands beside, and the energy.
    static const uint8_t DEFEND[2] = {10, 3}, MOVE[2] = {30, 2}, SKILL[2] = {12, 40}, BUY[5] = {1, 1, 6, 6, 20};
    const player* p = &g->players[me];
    int enemy = tf_enemy(g, me), distance = tf_distance(g, me, enemy), energy = p->energy < 4 ? p->energy : 4;
    bool meets = tf_same_lane(g, me, enemy), near = distance <= 1, beside = meets & near;
    weights[0] = 0;
    weights[1] = FOUR(30, DEFEND[p->defense >= p->max_defense], MOVE[beside], SKILL[beside]);
    weights[2] = FOUR(25, BUY[energy], 3, 10);
    weights[3] = FOUR(3, 1, 15, meets ? 1 : 12);
}

static int buy_weight(int32_t supply, int cost) {
    if (supply == 0) return 0;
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
            uint64_t menu[PLACES / 4];
            weigh_menu(g, me, menu);
            WEIGH(weight_at(menu, value - TF_SET_FIRST))
        }
        case TF_BUY: WEIGH(buy_weight(value, tf_supply_cost(g, me, value)))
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

// The values of a set, or all legal ones when it is empty. Returns how many there are.
static int list_values(const game* g, tf_set legal, int32_t values[MAX_VALUES]) {
    int count = 0;
    if (legal == 0) return tf_legal_values(g, values, MAX_VALUES);
    for (tf_set left = legal; left; left &= left - 1) values[count++] = __builtin_ctzll(left) + TF_SET_FIRST;
    return count;
}

static int32_t choose_from_list(const game* g, tf_set legal, bool learned, uint64_t* state) {
    int32_t values[MAX_VALUES];
    int weights[MAX_VALUES], count = list_values(g, legal, values);
    if (count == 1) return values[0];
    int total = learned ? tf_neural_weigh(g, values, count, weights) : weigh(g, tf_actor(g), values, count, weights);
    return values[total == 0 ? count - 1 : tf_draw_weighted(state, weights, total)];
}

// Each of four hand cards from the index on: its level times a factor.
static inline uint64_t weigh_levels(const tf_card* card, unsigned factor) {
    return FOUR(tf_level(card[0]), tf_level(card[1]), tf_level(card[2]), tf_level(card[3])) * factor;
}

static void weigh_places(const game* g, int me, uint64_t weights[PLACES / 4], int parts) {
    const player* p = &g->players[me];
    int state = tf_state(g);
    unsigned zero = 0, other = 1, factor = 4;  // for the value 0, any other one, and each level of a card
    switch (state) {
        case TF_MENU: weigh_menu(g, me, weights); return;
        case TF_BUY: {
            uint8_t costs[TF_SUPPLIES];
            tf_supply_costs(g, me, costs);
            for (int i = 0; i < PLACES / 4; i++) weights[i] = 0;
            for (int i = 0; i < TF_SUPPLIES; i++)
                weights[i / 4] |= (uint64_t)buy_weight(i + TF_SUPPLY_FIRST, costs[i]) << i % 4 * 16;
            return;
        }
        case TF_MOVE_DIRECTION: {
            bool right = g->players[tf_enemy(g, me)].cell > p->cell;
            weights[0] = FOUR(0, 0, right ? 1 : 10, 0);
            weights[1] = FOUR(right ? 10 : 1, 0, 0, 0);
            weights[2] = weights[3] = 0;
            return;
        }
        case TF_PLAY_BASIC:
        case TF_PAY_BASIC: break;
        case TF_CHOOSE_SKILL: factor = 3; break;
        default: zero = 1; other = 3; factor = 0; break;
    }
    _Static_assert(FIRST_CARD == 4, "the hand begins with the second number");
    weights[0] = FOUR(other, other, other, zero);
    for (int i = 1; i < parts; i++) weights[i] = other * EACH + weigh_levels(&p->hand.at[4 * i - FIRST_CARD], factor);
}

// The same for a decision that has a set, without a single jump that depends on the
// cards.
static int32_t choose_from_set(const game* g, tf_set legal, uint64_t* state) {
    // All 16 bits of the places whose bit is set.
#define WHERE(set) ((((set) & 1) | ((set) & 2) << 15 | ((set) & 4) << 30 | ((set) & 8) << 45) * 0xFFFF)
    static const uint64_t CHOSEN[16] = {WHERE(0ULL), WHERE(1ULL), WHERE(2ULL), WHERE(3ULL), WHERE(4ULL), WHERE(5ULL),
                                        WHERE(6ULL), WHERE(7ULL), WHERE(8ULL), WHERE(9ULL), WHERE(10ULL), WHERE(11ULL),
                                        WHERE(12ULL), WHERE(13ULL), WHERE(14ULL), WHERE(15ULL)};
#undef WHERE
    uint64_t weights[PLACES / 4], sums[PLACES / 4], total = 0, below = 0;
    if ((legal & (legal - 1)) == 0) return __builtin_ctzll(legal) + TF_SET_FIRST;
    // Hands of more than eight cards are rare.
    int parts = legal >> 12 ? 4 : 3;
    weigh_places(g, tf_actor(g), weights, parts);
    // The product adds to every weight the ones before it.
    for (int i = 0; i < parts; i++) {
        sums[i] = ((weights[i] & CHOSEN[legal >> 4 * i & 15]) + total) * EACH;
        total = sums[i] >> 48;
    }
    if (total == 0) return 63 - __builtin_clzll(legal) + TF_SET_FIRST;
    // Counts the sums that are not above the number drawn. All of them are below 1 << 15.
    uint64_t pick = tf_draw_number(state, (uint32_t)total) * EACH | EACH << 15;
    for (int i = 0; i < parts; i++) below += (pick - sums[i]) >> 15 & EACH;
    return (int32_t)(below * EACH >> 48) + TF_SET_FIRST;
}

// These look at more than the level of a card.
static bool weighs_worth(int state) {
    return state == TF_TRIM || state == TF_SELL || state == TF_RETELL || state == TF_SEEK || state == TF_DISCARD;
}

// legal: the set of the decision, or an empty one when it is not known yet
static int32_t choose_by_rule(const game* g, tf_set legal, uint64_t* state) {
    if (legal == 0) legal = tf_legal_set(g);
    if (legal != 0 && legal >> PLACES == 0 && !weighs_worth(tf_state(g))) return choose_from_set(g, legal, state);
    return choose_from_list(g, legal, false, state);
}

// How the neural bot goes on in a turn. A few decisions it still makes by rules of thumb.
static int32_t choose_by_habit(const game* g, tf_set legal, uint64_t* state) {
    if (legal == 0) legal = tf_legal_set(g);
    int decision = tf_state(g);
    switch (decision) {
        case TF_MENU: return tf_neural_menu(g, legal, state);
        case TF_BUY: return tf_neural_buy(g, legal, state);
        case TF_MULLIGAN:
        case TF_PLAY_BASIC:
        case TF_PAY_BASIC: return choose_by_rule(g, legal, state);
        default: return weighs_worth(decision) ? choose_by_rule(g, legal, state) : choose_from_list(g, legal, true, state);
    }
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

// To the neural bot the chance to win matters, and the score only a little. When the win
// is as good as certain, the network sees no difference between the options any more, and
// only the score still wants the game to end.
static int neural_score(const game* g, int me) {
    enum { SCORE_SHARE = 40 };  // of TF_CERTAIN, for each point
    return tf_neural_chance(g, me) + SCORE_SHARE * score(g, me);
}

// Plays the rest of the turn the way the bot usually goes on and scores the result. A
// value that ends the turn is judged by the turn that follows.
static int score_after(game* plan, int me, int32_t value, bool neural, uint64_t seed) {
    tf_set legal = tf_advance(plan, value);
    int turn = plan->turn_number;
    for (int i = 0; i < MAX_PLAN_STEPS && !tf_is_over(plan) && plan->turn_number == turn; i++)
        legal = tf_advance(plan, neural ? choose_by_habit(plan, legal, &seed) : choose_by_rule(plan, legal, &seed));
    return neural ? neural_score(plan, me) : score(plan, me);
}

// Tries each value and adds what comes of it to the scores. What stays hidden is
// the same for all of them.
static void try_all(const game* g, int me, const int32_t* values, int count, bool neural, uint64_t seed, long* scores) {
    game start, plan;
    tf_plan(&start, g, me, seed);
    for (int i = 0; i < count - 1; i++) {
        tf_copy(&plan, &start);
        scores[i] += score_after(&plan, me, values[i], neural, seed);
    }
    scores[count - 1] += score_after(&start, me, values[count - 1], neural, seed);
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
static int handicap(const game* g, int32_t value, bool neural) {
    return tf_state(g) != TF_MENU || value != 7 ? 0 : neural ? 197 : 15;
}

static int32_t choose_by_plan(const game* g, int me, int32_t* values, int count, tf_bot_level level, uint64_t seed) {
    int tries = level == TF_BOT_NORMAL ? 2 : 12;
    bool neural = level == TF_BOT_NEURAL;
    long scores[MAX_VALUES];
    int options = 0, best = 0;
    for (int i = 0; i < count; i++) {
        if (is_way_back(g, values[i])) continue;
        // The first of several values with the same result wins, whatever the others score.
        if (i > 0 && tf_same_outcome(g, values[i - 1], values[i])) continue;
        scores[options] = -(long)handicap(g, values[i], neural) * tries;
        values[options++] = values[i];
    }
    if (options <= 1) return values[0];
    for (int attempt = 0; attempt < tries; attempt++)
        try_all(g, me, values, options, neural, seed + (uint64_t)attempt * 7919 + g->turn_number, scores);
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
    return choose_by_plan(g, me, values, count, level, seed);
}
