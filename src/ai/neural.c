// The parts of the neural bot that are learned. One small network says how likely a team
// wins, another one and a few tables say how a turn usually goes on. The search that uses
// them is the one of the hard bot, in bot.c. See docs/neural.md.
//
// Everything is counted in whole numbers, so the same game gives the same answer on
// every machine.

#include <stdlib.h>
#include <string.h>

#include "ai.h"

// ---------------------------------------------------------------- the numbers

enum { UNITS = 32, DEEP_UNITS = 16, DISTANCES = 32, OPTIONS = 16 };

// The cards that a player can have: basic cards, poison, a match and the character's own.
enum { OWN_CARDS = 12, LOCAL_CARDS = TF_BASIC_CARDS + 4 + OWN_CARDS };

// Whatever can be true for a player has a row of weights in the first network, once for
// each character. The first rows are for the cards, by the place where a card is.
enum { IN_HAND, IN_DECK, IN_DISCARD, IN_USE, IN_CACHE, PLACES };
enum {
    ROW_METAMORPHOSIS = LOCAL_CARDS * PLACES,
    ROW_LIFE = ROW_METAMORPHOSIS + 6,
    ROW_DEFENSE = ROW_LIFE + 48,
    ROW_TOKENS = ROW_DEFENSE + 8,
    ROW_ULTIMATE_TAKEN = ROW_TOKENS + 24,
    ROW_STATE = ROW_ULTIMATE_TAKEN + 2,  // two states that only this character has
    ROW_TENTACLE = ROW_STATE + 2,
    ROW_SKILLS = ROW_STATE + 14,
    ROW_BEHIND = ROW_SKILLS + 8 * TF_SLOT_COUNT,
    ROW_CHARACTER = ROW_BEHIND + 12,
    ROWS,
};

// The same for the second network, about the player who decides.
enum {
    CHOICE_CLOSE = 0,                     // beside the opponent, energy, full defense
    CHOICE_BEFORE = CHOICE_CLOSE + 16,    // the action or skill before
    CHOICE_ENERGY = CHOICE_BEFORE + 48,
    CHOICE_DISTANCE = CHOICE_ENERGY + 13, // in the same lane and in the other one
    CHOICE_HAND = CHOICE_DISTANCE + 22,
    CHOICE_LEGAL = CHOICE_HAND + LOCAL_CARDS,
    CHOICE_SKILLS = CHOICE_LEGAL + OPTIONS,
    CHOICE_ROWS = CHOICE_SKILLS + 8 * TF_SLOT_COUNT,
    RELIC_ROWS = 21,                      // nothing, or one of the relics
};

// What follows the units of all players in the first network.
#define HEAD(players)                                                   \
    struct {                                                            \
        int32_t first[DISTANCES][DEEP_UNITS];                           \
        int16_t second[(players) * UNITS / 2][DEEP_UNITS][2];           \
        int16_t last[DEEP_UNITS];                                       \
        int32_t bias, unused[3];                                        \
    }

// src/data/neural_network.bin. Weights in single bytes are 128 too high.
typedef struct {
    uint8_t rows[TF_CHARACTER_COUNT][ROWS][UNITS];
    int16_t bias[UNITS];
    HEAD(2) duel;
    HEAD(4) teams;
    uint16_t chance[336];  // to win, for each 16th from -10 to 10
    uint8_t choice[TF_CHARACTER_COUNT][CHOICE_ROWS][2][OPTIONS];  // for the menu and for buying
    uint8_t relic[RELIC_ROWS][2][OPTIONS];
    uint8_t skill[TF_CHARACTER_COUNT][2][16];  // by whether the opponent stands beside
    uint8_t value[TF_DECISION_COUNT][8];
    uint8_t toward[TF_CHARACTER_COUNT][2];
} network;

// The build writes the bytes of the file as a list of numbers.
static const union {
    uint8_t bytes[sizeof(network)];
    network net;
} DATA = {{
#include "neural_network.inc"
}};
_Static_assert(sizeof(network) == 151572, "the file has to fit the layout");
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "the file has the lowest byte of a number first");
#define NET (&DATA.net)

// ---------------------------------------------------------------- sums of rows

// Sums are kept four to a number, 16 bits for each, so that eight weights are added with
// two additions. Nobody can have so many cards that a sum outgrows its place.
#define EVERY_OTHER 0x00FF00FF00FF00FFULL

static inline void add_row(uint64_t* sums, const uint8_t* row, int width) {
    for (int i = 0; i < width / 8; i++) {
        uint64_t weights;
        memcpy(&weights, &row[8 * i], sizeof(weights));
        sums[2 * i] += weights & EVERY_OTHER;
        sums[2 * i + 1] += weights >> 8 & EVERY_OTHER;
    }
}

// The even places are in one number and the odd ones in the next.
static inline int sum_at(const uint64_t* sums, int i) { return (int)(sums[i / 8 * 2 + i % 2] >> i % 8 / 2 * 16 & 0xFFFF); }

static inline int at_most(int value, int most) { return value < most ? value : most; }
static inline int between(int value, int least, int most) { return value < least ? least : at_most(value, most); }

// Nobody ever has a card of another character, so all of them share their numbers.
static inline int local_card(tf_card card) {
    if (card < CARD_LITTLE_RED_HOOD_ATTACK_1) return card - CARD_ATTACK_1;
    if (card < CARD_POISON_1) return TF_BASIC_CARDS + 4 + (card - CARD_LITTLE_RED_HOOD_ATTACK_1) % OWN_CARDS;
    return TF_BASIC_CARDS + card - CARD_POISON_1;
}

static inline const player* opponent(const game* g, const player* p) { return &g->players[p->foe]; }
static inline int gap(const player* a, const player* b) { return abs(a->cell - b->cell); }
static inline bool stands_beside(const player* p, const player* enemy) { return p->lane == enemy->lane && gap(p, enemy) <= 1; }

// ---------------------------------------------------------------- the chance to win

typedef struct {
    const uint8_t (*rows)[UNITS];  // of the character
    uint64_t sums[UNITS / 4];
    int count;
} first_layer;

static inline void add(first_layer* layer, int row) {
    add_row(layer->sums, layer->rows[row], UNITS);
    layer->count++;
}

static inline void add_card(first_layer* layer, tf_card card, int place) {
    if (card != TF_NO_CARD) add(layer, place * LOCAL_CARDS + local_card(card));
}

// The order of the cards does not matter, so a loose deck is as good as any.
static inline void add_pile(first_layer* layer, const tf_pile* pile, int place) {
    for (int i = 0; i < pile->size; i++) add_card(layer, pile->at[i], place);
}

// What only one character has. Returns how many tokens there are.
static int add_character(first_layer* layer, const player* p, const player* enemy) {
    bool first = false, second = false;
    int tokens = 0;
    switch (p->character) {
        case TF_LITTLE_RED_HOOD:
            for (int i = 0; i < TF_CACHES; i++) add_card(layer, p->red_hood.cache[i], IN_CACHE);
            break;
        case TF_SNOW_WHITE: tokens = p->snow_white.poison.size; break;
        case TF_SLEEPING_BEAUTY:
            tokens = p->sleeping_beauty.tokens;
            first = p->sleeping_beauty.awake;
            second = p->sleeping_beauty.daydream > 0;
            break;
        case TF_ALICE:
            tokens = p->alice.identity;
            first = p->alice.wonderful_day;
            second = p->alice.party;
            break;
        case TF_MULAN:
            tokens = p->mulan.ki;
            first = p->mulan.soaring;
            break;
        case TF_KAGUYA: first = p->kaguya.untouchable; break;
        case TF_MERMAID:
            tokens = p->mermaid.tentacle_count + 5 * p->mermaid.carried;
            for (int i = 0; i < p->mermaid.tentacle_count; i++)
                add(layer, ROW_TENTACLE + at_most(abs(p->mermaid.tentacle[i] - enemy->cell), 5));
            break;
        case TF_MATCH_GIRL: tokens = p->match_girl.matches; break;
        case TF_DOROTHY: tokens = p->dorothy.combo; break;
        case TF_SCHEHERAZADE: {
            int red = 0;
            for (int i = 0; i < p->scheherazade.token_count; i++) red += p->scheherazade.token_red[i];
            tokens = p->scheherazade.token_count + 7 * at_most(red, 2);
            first = p->scheherazade.opened;
            break;
        }
        default: break;
    }
    if (first) add(layer, ROW_STATE);
    if (second) add(layer, ROW_STATE + 1);
    return tokens;
}

static void add_player(first_layer* layer, const game* g, const player* p) {
    const player* enemy = opponent(g, p);
    int first_metamorphosis = tf_cards_of[p->character].first_meta[TF_ATTACK];
    add(layer, ROW_CHARACTER);
    add(layer, ROW_LIFE + at_most(p->life, 47));
    if (p->life == 0) return;
    add_pile(layer, &p->hand, IN_HAND);
    add_pile(layer, &p->deck, IN_DECK);
    add_pile(layer, &p->discard, IN_DISCARD);
    add_pile(layer, &p->play, IN_DISCARD);
    for (int i = 0; i < p->lasting_count; i++) {
        add_card(layer, p->lasting[i].card, IN_USE);
        add_card(layer, p->lasting[i].paid, IN_USE);
    }
    for (int i = 0; i < p->metamorphosis.size; i++) {
        int number = p->metamorphosis.at[i] - first_metamorphosis;
        // An ultimate of the mermaid can lie here too.
        if (number >= 0 && number < ROW_LIFE - ROW_METAMORPHOSIS) add(layer, ROW_METAMORPHOSIS + number);
    }
    add(layer, ROW_DEFENSE + at_most(p->defense, 7));
    if (p->ultimate_taken) add(layer, ROW_ULTIMATE_TAKEN);
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++) add(layer, ROW_SKILLS + 8 * slot + at_most(p->skills[slot].size, 7));
    add(layer, ROW_BEHIND + at_most(enemy->cell > p->cell ? p->cell : g->cells - 1 - p->cell, 11));
    int tokens = add_character(layer, p, enemy);
    add(layer, ROW_TOKENS + at_most(tokens, 23));
}

// The sums of the second layer are kept two to a number, 32 bits for each. To stay above 0
// they begin without `first`, and each weight counts as 1 << 15 more than it is.
typedef struct {
    uint64_t sums[DEEP_UNITS / 2];
    int units;  // all of them together, and so how many times 1 << 15 is too much
} second_layer;

// Adds what the units of one player are worth, two units at a time. They go from 0 to 128.
static void add_units(second_layer* deep, const first_layer* layer, const int16_t (*weights)[DEEP_UNITS][2]) {
    const uint64_t signs = 0x8000800080008000ULL, first_of_two = 0x0000FFFF0000FFFFULL;
    int excess = 128 * layer->count;
    for (int unit = 0; unit < UNITS; unit += 2) {
        int one = between(NET->bias[unit] + sum_at(layer->sums, unit) - excess, 0, 128);
        int other = between(NET->bias[unit + 1] + sum_at(layer->sums, unit + 1) - excess, 0, 128);
        deep->units += one + other;
        if (one + other == 0) continue;
        for (int i = 0; i < DEEP_UNITS / 2; i++) {
            uint64_t four;
            memcpy(&four, weights[unit / 2][2 * i], sizeof(four));
            four ^= signs;
            deep->sums[i] += (four & first_of_two) * (uint64_t)one + (four >> 16 & first_of_two) * (uint64_t)other;
        }
    }
}

int32_t tf_neural_chance(const game* g, int pid) {
    const player *mover = &g->players[g->turn_player], *enemy = opponent(g, mover);
    int team = g->players[pid].team;
    if (tf_is_over(g)) return g->winner == team ? TF_CERTAIN : 0;

    // The player to move, the opponent, and the partners of both.
    bool duel = g->player_count == 2;
    int order[TF_MAX_PLAYERS] = {g->turn_player, mover->foe, g->turn_player ^ 2, mover->foe ^ 2};
    int distance = at_most(gap(mover, enemy), DISTANCES / 2 - 1) + (mover->lane == enemy->lane ? 0 : DISTANCES / 2);
    const int16_t(*weights)[DEEP_UNITS][2] = duel ? NET->duel.second : NET->teams.second;
    const int16_t* last = duel ? NET->duel.last : NET->teams.last;
    const int32_t* first = duel ? NET->duel.first[distance] : NET->teams.first[distance];
    second_layer deep = {.units = 0};
    for (int seat = 0; seat < g->player_count; seat++) {
        const player* p = &g->players[order[seat]];
        first_layer layer = {.rows = NET->rows[p->character]};
        add_player(&layer, g, p);
        add_units(&deep, &layer, &weights[seat * UNITS / 2]);
    }
    int sum = duel ? NET->duel.bias : NET->teams.bias;
    for (int i = 0; i < DEEP_UNITS; i++) {
        int total = (int)(uint32_t)(deep.sums[i / 2] >> i % 2 * 32) - (deep.units << 15) + first[i];
        sum += between(total >> 9, 0, 1024) * last[i];
    }

    // The sum becomes a chance, between two numbers of the table.
    int place = between((sum >> 12) + (10 << 10), 0, (20 << 10) - 1);
    int low = NET->chance[place >> 6], high = NET->chance[(place >> 6) + 1];
    int chance = low + ((high - low) * (place & 63) >> 6);
    return mover->team == team ? chance : TF_CERTAIN - chance;
}

// ---------------------------------------------------------------- the rest of a turn

enum { FOR_MENU, FOR_BUYING };
enum { MENU_FOCUS = 0, MENU_END_TURN = 10 };

// Draws one of the options, bit n for option n, for the player whose turn it is. The
// unwanted ones are only taken when there is hardly anything else to do.
static int draw_option(const game* g, int purpose, uint32_t options, uint32_t unwanted, uint64_t* state) {
    enum { MOST_CARDS = 64, UNWANTED_WEIGHT = 20 };  // the likeliest option weighs 4095
    if ((options & (options - 1)) == 0) return __builtin_ctz(options);
    const player *p = &g->players[g->turn_player], *enemy = opponent(g, p);
    const uint8_t(*rows)[2][OPTIONS] = NET->choice[p->character];
    uint64_t sums[OPTIONS / 4] = {0};
#define ADD(row) add_row(sums, rows[row][purpose], OPTIONS)
    int energy = at_most(p->energy, 12), relic = g->relic[p->cell];
    const tf_use* before = &g->previous;
    ADD(CHOICE_CLOSE + 8 * stands_beside(p, enemy) + 2 * at_most(energy / 2, 3) + (p->defense >= p->max_defense));
    ADD(CHOICE_BEFORE + (before->kind == TF_USE_NONE ? 12 : 16 * at_most(before->kind, 2) + 4 * before->slot + at_most(before->level, 3)));
    ADD(CHOICE_ENERGY + energy);
    ADD(CHOICE_DISTANCE + gap(p, enemy) + (p->lane == enemy->lane ? 0 : TF_MAX_CELLS));
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++) ADD(CHOICE_SKILLS + 8 * slot + at_most(p->skills[slot].size, 7));
    for (int i = 0; i < p->hand.size && i < MOST_CARDS; i++) ADD(CHOICE_HAND + local_card(p->hand.at[i]));
    for (uint32_t left = options; left; left &= left - 1) ADD(CHOICE_LEGAL + __builtin_ctz(left));
    add_row(sums, NET->relic[relic == TF_NO_CARD ? 0 : relic - CARD_RELIC_ENERGY + 1][purpose], OPTIONS);
#undef ADD

    int best = 0, total = 0, weights[OPTIONS] = {0};
    for (uint32_t left = options & ~unwanted; left; left &= left - 1) {
        int sum = sum_at(sums, __builtin_ctz(left));
        if (sum > best) best = sum;
    }
    for (uint32_t left = options; left; left &= left - 1) {
        int option = __builtin_ctz(left);
        // Nearly e to the power of the difference, in 16ths: (1 + x / 256) to the power of 16.
        uint32_t weight = (uint32_t)(256 + between(sum_at(sums, option) - best, -255, 0)) * 256 - 1;
        for (int i = 0; i < 4; i++) weight = weight * weight >> 16;
        total += weights[option] = unwanted >> option & 1 ? UNWANTED_WEIGHT : (int)(weight >> 4);
    }
    return tf_draw_weighted(state, weights, total);
}

// The bot tries out what a turn can still bring, so it does not like to end it.
int32_t tf_neural_menu(const game* g, tf_set legal, uint64_t* state) {
    return draw_option(g, FOR_MENU, (uint32_t)(legal >> -TF_SET_FIRST), 1U << MENU_FOCUS | 1U << MENU_END_TURN, state);
}

// The options are the supplies, beginning with the skills. A skill that costs more than 3
// is an option of its own.
int32_t tf_neural_buy(const game* g, tf_set legal, uint64_t* state) {
    static const int8_t EXPENSIVE[TF_SLOT_COUNT] = {14, 15, 3};
    _Static_assert((int)TF_SET_FIRST == (int)TF_SUPPLY_FIRST, "bit n of the set is supply n");
    uint32_t options = (uint32_t)legal & ~(1U << -TF_SUPPLY_FIRST);  // without buying nothing
    if (options == 0) return 0;
    uint8_t costs[TF_SUPPLIES];
    tf_supply_costs(g, g->turn_player, costs);
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++)
        if (options >> slot & 1 && costs[slot] > 3) options ^= 1U << slot | 1U << EXPENSIVE[slot];
    int option = draw_option(g, FOR_BUYING, options, 0, state);
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++)
        if (option == EXPENSIVE[slot]) option = slot;
    return option + TF_SUPPLY_FIRST;
}

int tf_neural_weigh(const game* g, const int32_t* values, int count, int* weights) {
    const player *p = &g->players[tf_actor(g)], *enemy = opponent(g, p);
    int decision = tf_state(g), total = 0;
    const uint8_t* skill = NET->skill[p->character][stands_beside(p, enemy)];
    for (int i = 0; i < count; i++) {
        int32_t value = values[i];
        if (decision == TF_CHOOSE_SKILL) {
            weights[i] = value == 0 ? 0 : skill[(p->hand.at[value - 1] - CARD_LITTLE_RED_HOOD_ATTACK_1) % OWN_CARDS];
        } else if (decision == TF_MOVE_DIRECTION) {
            weights[i] = NET->toward[p->character][(value > 0) == (enemy->cell > p->cell)];
        } else {
            // 0 to 4 or more, then -1 and anything below.
            weights[i] = NET->value[decision][value >= 0 ? at_most(value, 4) : value == -1 ? 5 : 6];
        }
        total += weights[i];
    }
    return total;
}
