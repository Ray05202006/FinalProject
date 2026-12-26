#include <string.h>

#include "rules.h"
#include "tf/bot.h"

// What bots use to plan has to agree with the plain functions: the sets with tf_is_legal,
// and a plan with a copy whose decks are shuffled at once.

enum { GAMES = 40, MAX_VALUES = 600, MAX_STEPS = 400, FARTHEST = 300 };

static uint32_t draw_number(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

static void start(game* new_game, int number) {
    tf_setup setup = {.player_count = number % 4 == 3 ? 4 : 2, .relics = number % 2, .seed = (uint64_t)number};
    for (int pid = 0; pid < setup.player_count; pid++)
        setup.character[pid] = (uint8_t)((number + pid * (1 + number % 3)) % TF_CHARACTER_COUNT);
    CHECK(tf_new_game(new_game, &setup));
}

static bool same_pile(const tf_pile* a, const tf_pile* b) {
    return a->size == b->size && memcmp(a->at, b->at, a->size) == 0;
}

// Everything that shows in a game. Of the decks only the size, because a plan has not
// put them in order yet.
static bool same_game(const game* a, const game* b) {
    if (tf_is_over(a) != tf_is_over(b) || a->winner != b->winner || a->turn_number != b->turn_number) return false;
    if (tf_state(a) != tf_state(b) || tf_actor(a) != tf_actor(b) || a->step_count != b->step_count) return false;
    for (int pid = 0; pid < a->player_count; pid++) {
        const player *p = &a->players[pid], *q = &b->players[pid];
        if (p->life != q->life || p->defense != q->defense || p->energy != q->energy || p->cell != q->cell) return false;
        if (p->deck.size != q->deck.size || !same_pile(&p->hand, &q->hand) || !same_pile(&p->discard, &q->discard) ||
            !same_pile(&p->play, &q->play) || !same_pile(&p->metamorphosis, &q->metamorphosis)) return false;
    }
    return true;
}

static bool lists_exactly_what_is_legal(const game* current) {
    int32_t values[MAX_VALUES];
    int count = tf_legal_values(current, values, MAX_VALUES), found = 0;
    for (int32_t value = -FARTHEST; value <= FARTHEST; value++) {
        if (!tf_is_legal(current, value)) continue;
        if (found >= count || values[found++] != value) return false;
    }
    return found == count;
}

static bool equal_cards_have_one_outcome(const game* current) {
    int32_t values[MAX_VALUES];
    int count = tf_legal_values(current, values, MAX_VALUES);
    for (int i = 1; i < count; i++) {
        if (!tf_same_outcome(current, values[i - 1], values[i])) continue;
        game one = *current, other = *current;
        if (!tf_apply(&one, values[i - 1]) || !tf_apply(&other, values[i]) || !same_game(&one, &other)) return false;
    }
    return true;
}

// Plays the same random values on both.
static bool plans_like_a_hidden_copy(const game* current, uint64_t seed) {
    int32_t values[MAX_VALUES];
    game plan, copy = *current, again;
    tf_plan(&plan, current, tf_actor(current), seed);
    tf_hide(&copy, tf_actor(current), seed);
    for (int i = 0; i < 60 && !tf_is_over(&copy); i++) {
        int count = tf_legal_values(&copy, values, MAX_VALUES);
        int32_t value = values[draw_number(&seed, (uint32_t)count)];
        tf_copy(&again, &plan);
        tf_set next = tf_advance(&again, value);
        if (next != 0 && next != tf_legal_set(&again)) return false;
        if (!tf_apply(&copy, value) || !same_game(&again, &copy)) return false;
        tf_copy(&plan, &again);
    }
    return true;
}

void test_plans(void) {
    static game current;
    bool lists = true, outcomes = true, plans = true;
    for (int number = 0; number < GAMES; number++) {
        uint64_t seed = (uint64_t)number;
        start(&current, number);
        for (int i = 0; i < MAX_STEPS && !tf_is_over(&current); i++) {
            lists &= lists_exactly_what_is_legal(&current);
            outcomes &= equal_cards_have_one_outcome(&current);
            if (i % 8 == 0) plans &= plans_like_a_hidden_copy(&current, seed + (uint64_t)i);
            draw_number(&seed, 2);
            tf_apply(&current, tf_bot_choose(&current, TF_BOT_EASY, seed));
        }
    }
    CHECK(lists);
    CHECK(outcomes);
    CHECK(plans);
}
