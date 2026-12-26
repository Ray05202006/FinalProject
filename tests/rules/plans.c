#include <stddef.h>
#include <string.h>

#include "rules.h"
#include "tf/bot.h"

// What bots use to plan has to agree with the plain functions: the sets with tf_is_legal,
// and a plan with a copy whose decks are shuffled at once. All of it has to hold for
// hands that are larger than a set as well.

enum { GAMES = 40, MAX_VALUES = 600, MAX_STEPS = 400, FARTHEST = 300 };
enum { MOST_CARDS = 255 };  // the highest value of a decision about hand cards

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

// The lowest cards of a loose deck are not in order yet, but they have to be the same ones.
static bool same_deck(const tf_pile* a, const tf_pile* b) {
    int loose = a->loose > b->loose ? a->loose : b->loose, more[256] = {0};
    if (a->size != b->size || memcmp(a->at + loose, b->at + loose, (size_t)(a->size - loose)) != 0) return false;
    for (int i = 0; i < loose; i++) {
        more[a->at[i]]++;
        more[b->at[i]]--;
    }
    for (int card = 0; card < 256; card++)
        if (more[card] != 0) return false;
    return true;
}

static bool same_player(const player* a, const player* b) {
    // The numbers and the state of the character lie in front of the lasting cards.
    if (memcmp(a, b, offsetof(player, lasting)) != 0) return false;
    if (memcmp(a->lasting, b->lasting, a->lasting_count * sizeof(a->lasting[0])) != 0) return false;
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++)
        if (!same_pile(&a->skills[slot], &b->skills[slot])) return false;
    return same_deck(&a->deck, &b->deck) && same_pile(&a->hand, &b->hand) && same_pile(&a->discard, &b->discard) &&
           same_pile(&a->play, &b->play) && same_pile(&a->metamorphosis, &b->metamorphosis) &&
           same_pile(&a->ultimates, &b->ultimates) && same_pile(&a->snow_white.poison, &b->snow_white.poison);
}

// The whole state, except that only one of them may be a plan.
static bool same_game(const game* one, const game* other) {
    static game a, b;
    a = *one;
    b = *other;
    a.is_plan = b.is_plan = false;
    // Everything but the steps, the piles and the players lies in front of the steps.
    if (memcmp(&a, &b, offsetof(game, steps)) != 0) return false;
    if (memcmp(a.steps, b.steps, a.step_count * sizeof(a.steps[0])) != 0) return false;
    for (int pid = 0; pid < a.player_count; pid++)
        if (!same_player(&a.players[pid], &b.players[pid])) return false;
    return same_pile(&a.revealed, &b.revealed) && same_pile(&a.shown, &b.shown) && same_pile(&a.removed, &b.removed) &&
           same_deck(&a.relic_deck, &b.relic_deck) && same_pile(&a.relic_discard, &b.relic_discard);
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

// The current decision allows 0 and this value, and nothing else.
static bool leaves_only(enum tf_step_kind expected, int32_t value) {
    int32_t values[MAX_VALUES];
    return tf_state(&g) == expected && lists_exactly_what_is_legal(&g) && tf_legal_values(&g, values, MAX_VALUES) == 2 &&
           values[0] == 0 && values[1] == value;
}

// One skill and one card that pays for it, among many that are of no use.
static bool finds_both(int character, int cards, int skill, int basic) {
    scene(character, character == TF_ALICE ? TF_MULAN : TF_ALICE);
    for (int i = 0; i < cards; i++) give(0, CARD_DEFENSE_1);
    ME->hand.at[skill] = tf_supply_top(&g, 0, -1);
    ME->hand.at[basic] = CARD_ATTACK_3;
    game before = g;
    bool found = lists_exactly_what_is_legal(&g) && tf_apply(&g, 1) && leaves_only(TF_PLAY_BASIC, basic + 1);
    g = before;
    found = found && tf_apply(&g, 4) && leaves_only(TF_CHOOSE_SKILL, skill + 1);
    found = found && tf_apply(&g, skill + 1) && leaves_only(TF_PAY_BASIC, basic + 1);
    if (character != TF_DOROTHY) return found;
    // Right after another skill she may also go on without the basic card.
    g = before;
    g.previous.kind = TF_USE_SKILL;
    return found && tf_apply(&g, 4) && tf_apply(&g, skill + 1) && leaves_only(TF_COMBO, 1);
}

static void hands_may_be_of_any_size(void) {
    for (int character = 0; character < TF_CHARACTER_COUNT; character++) {
        bool found = true;
        for (int cards = 2; cards <= MOST_CARDS; cards += cards >= 56 && cards < 72 ? 1 : 7) {
            int last = cards - 1;
            found &= finds_both(character, cards, 0, last) && finds_both(character, cards, last, 0);
            if (cards > 2) found &= finds_both(character, cards, last - 1, last) && finds_both(character, cards, last, last - 1);
        }
        CHECK(found);
    }
}

void test_plans(void) {
    hands_may_be_of_any_size();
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
