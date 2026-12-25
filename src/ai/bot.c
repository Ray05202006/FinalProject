#include "tf/bot.h"

#include <stdlib.h>

enum { MAX_VALUES = 600, MAX_PLAN_STEPS = 150, WIN = 1000000 };

static uint32_t draw_number(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

// ---------------------------------------------------------------- rules of thumb

static int card_worth(tf_card card) {
    const tf_card_info* info = tf_info(card);
    switch (info->type) {
        case TF_CARD_POISON: return 1 - 4 * info->level;
        case TF_CARD_MATCH: return -4;
        case TF_CARD_ULTIMATE: return 14;
        case TF_CARD_GENERAL: return 3;
        case TF_CARD_ATTACK: return info->level * info->level + 1;
        case TF_CARD_DEFENSE:
        case TF_CARD_MOVE: return info->level * info->level;
        default: return info->level * info->level * 2;
    }
}

static int menu_weight(const game* g, int me, int32_t value) {
    bool close = tf_same_lane(g, me, tf_enemy(g, me)) && tf_distance(g, me, tf_enemy(g, me)) <= 1;
    int energy = g->players[me].energy;
    switch (value) {
        case 0: return 0;
        case 1: return 30;
        case 2: return g->players[me].defense < g->players[me].max_defense ? 10 : 3;
        case 3: return close ? 2 : 30;
        case 4: return close ? 40 : 12;
        case 5: return 25;
        case 6: return energy >= 4 ? 20 : energy >= 2 ? 6 : 1;
        case 7: return 3;
        case 8: return 10;
        case 9: return 3;
        case 11: return 15;
        case 12: return tf_same_lane(g, me, tf_enemy(g, me)) ? 1 : 12;
        default: return 1;
    }
}

static int buy_weight(const game* g, int me, int32_t supply) {
    if (supply == 0) return 0;
    int cost = tf_supply_cost(g, me, supply);
    int kind = supply == -1 || (supply >= 1 && supply <= 3) ? 3 : supply == -2 || (supply >= 4 && supply <= 6) ? 1 : 2;
    return 1 + cost * cost * kind * (supply < 0 ? 2 : 1);
}

static int weight(const game* g, int me, int32_t value) {
    const player* p = &g->players[me];
    switch (tf_state(g)) {
        case TF_MENU: return menu_weight(g, me, value);
        case TF_BUY: return buy_weight(g, me, value);
        case TF_PLAY_BASIC:
        case TF_PAY_BASIC:
            if (value == 0) return 0;
            return value < 0 ? 1 : 1 + 4 * tf_info(p->hand.at[value - 1])->level;
        case TF_CHOOSE_SKILL: return value == 0 ? 0 : 1 + 3 * tf_info(p->hand.at[value - 1])->level;
        case TF_MOVE_DIRECTION: return (value > 0) == (g->players[tf_enemy(g, me)].cell > p->cell) ? 10 : 1;
        case TF_TRIM:
        case TF_SELL: return value == 0 ? 2 : card_worth(tf_value_card(g, value)) <= 2 ? 6 : 0;
        case TF_RETELL:
        case TF_SEEK: return value == 0 ? 1 : 1 + (card_worth(tf_value_card(g, value)) > 2 ? 8 : 0);
        case TF_DISCARD: return 5 - tf_info(p->hand.at[value - 1])->level;
        default: return value == 0 ? 1 : 3;
    }
}

// The opening hands differ only in how many skill cards they hold, and planning
// one turn ahead does not show what that is worth.
static bool is_poor_hand(const player* p) {
    for (int i = 0; i < p->hand.size; i++)
        if (tf_info(p->hand.at[i])->type >= TF_CARD_SKILL_ATTACK) return false;
    return true;
}

static int32_t choose_by_rule(const game* g, uint64_t* state) {
    int32_t values[MAX_VALUES];
    int count = tf_legal_values(g, values, MAX_VALUES), me = tf_actor(g), total = 0;
    if (count == 1) return values[0];
    for (int i = 0; i < count; i++) total += weight(g, me, values[i]);
    if (total == 0) return values[count - 1];
    int pick = (int)draw_number(state, (uint32_t)total);
    for (int i = 0; i < count; i++) {
        pick -= weight(g, me, values[i]);
        if (pick < 0) return values[i];
    }
    return values[count - 1];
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

// Plays the rest of the turn by rules of thumb and scores the result.
static int score_after(const game* g, int me, int32_t value, uint64_t seed) {
    game plan = *g;
    uint64_t state = seed;
    tf_hide(&plan, me, seed);
    if (!tf_apply(&plan, value)) return -WIN;
    int turn = plan.turn_number;
    for (int i = 0; i < MAX_PLAN_STEPS && !tf_is_over(&plan) && plan.turn_number == turn; i++)
        tf_apply(&plan, choose_by_rule(&plan, &state));
    return score(&plan, me);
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

int32_t tf_bot_choose(const game* g, tf_bot_level level, uint64_t seed) {
    uint64_t state = seed ^ g->rng;
    int32_t values[MAX_VALUES];
    int count = tf_legal_values(g, values, MAX_VALUES), me = tf_actor(g);
    if (count <= 1) return count == 1 ? values[0] : 0;
    if (tf_state(g) == TF_MULLIGAN) return is_poor_hand(&g->players[me]);
    if (level == TF_BOT_EASY) return choose_by_rule(g, &state);

    int tries = level == TF_BOT_HARD ? 12 : 2, best = -1;
    long best_score = 0;
    for (int i = 0; i < count; i++) {
        if (is_way_back(g, values[i])) continue;
        long sum = -(long)handicap(g, values[i]) * tries;
        for (int attempt = 0; attempt < tries; attempt++)
            sum += score_after(g, me, values[i], seed + (uint64_t)attempt * 7919 + g->turn_number);
        if (best < 0 || sum > best_score) {
            best = i;
            best_score = sum;
        }
    }
    return values[best < 0 ? 0 : best];
}
