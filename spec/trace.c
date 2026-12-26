// Plays games with the C engine and writes down every decision: the whole table, who
// decides, every value that is offered, and the value that is chosen. Compare.lean
// plays the same games with the specification. See README.md.
//
// Everything is read by name through the public interface, so this file does not
// depend on how a game is laid out in memory.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tf/bot.h"
#include "tf/engine.h"

// The entries of the menu that the players below ask for by name.
enum { FOCUS = 0, SKILL = 4, ULTIMATE = 5, BUY = 6, END_TURN = 10 };

enum { MAX_TURNS = 400, MAX_VALUES = 600, SMALL_DECK = 6 };

// Who plays: the three bots, and three players that go where bots do not. FUZZ decides at
// random. EAGER uses every skill and effect that it can, and an ultimate last of all. THIN
// removes cards until few are left, buys none, and then plays the same few cards turn after turn.
enum { FUZZ = 3, EAGER, THIN, WHO_COUNT };

// ---------------------------------------------------------------- the table as text

static void number(int n) { printf("%d,", n); }

static void pile(const char* name, const tf_pile* p) {
    printf(" %s=", name);
    for (int i = 0; i < p->size; i++) number(p->at[i]);
}

static int by_number(const void* a, const void* b) { return *(const tf_card*)a - *(const tf_card*)b; }

static void write_player(const game* g, int pid) {
    const player* p = &g->players[pid];
    printf(" player=%d,%d,%d,%d,%d,", p->character, p->team, p->lane, p->cell, p->foe);
    printf(" life=%d,%d, defense=%d,%d, gate=%d,%d,", p->life, p->max_life, p->defense, p->max_defense, p->ultimate_gate,
           p->ultimate_taken);
    printf(" energy=%d, ki=%d, combo=%d,", p->energy, p->mulan.ki, p->dorothy.combo);
    pile("hand", &p->hand);
    pile("deck", &p->deck);
    pile("discard", &p->discard);
    pile("play", &p->play);
    printf(" lasting=");
    for (int i = 0; i < p->lasting_count; i++) {
        if (p->lasting[i].paid) number(p->lasting[i].paid);
        number(p->lasting[i].card);
    }
    printf(" effects=");
    for (int i = 0; i < p->lasting_count; i++) printf("%d,%d,", p->lasting[i].card, p->lasting[i].o);
    pile("morphs", &p->metamorphosis);
    pile("attack", &p->skills[TF_ATTACK]);
    pile("defense", &p->skills[TF_DEFENSE]);
    pile("move", &p->skills[TF_MOVE]);
    pile("ultimates", &p->ultimates);
    printf(" box=");
    for (int i = 0; i < p->snow_white.poison.size; i++) number(p->snow_white.poison.at[i]);
    for (int i = 0; i < p->match_girl.matches; i++) number(CARD_MATCH);
    printf(" cache=%d,%d,%d,", p->red_hood.cache[0], p->red_hood.cache[1], p->red_hood.cache[2]);
    printf(" stored=%d,%d,%d,", p->red_hood.filled[0], p->red_hood.filled[1], p->red_hood.filled[2]);
    printf(" beauty=%d,%d,%d,%d,%d,", p->sleeping_beauty.tokens, p->sleeping_beauty.awake, p->sleeping_beauty.daydream,
           p->sleeping_beauty.bled, p->sleeping_beauty.gifted);
    printf(" bursts=");
    for (int i = 0; i < p->sleeping_beauty.burst_count; i++)
        printf("%d,%d,", p->sleeping_beauty.burst[i].times, p->sleeping_beauty.burst[i].rise);
    printf(" alice=%d,%d,%d,%d,%d,", p->alice.identity, p->alice.wonderful_day, p->alice.party, p->alice.parties_in_a_row,
           p->alice.wonderland_used);
    printf(" mulan=%d,%d,", p->mulan.extra_draw, p->mulan.soaring);
    printf(" kaguya=%d,%d,%d,", p->kaguya.untouchable, p->kaguya.judged, p->kaguya.instinct_used);
    printf(" tentacles=");
    for (int i = 0; i < p->mermaid.tentacle_count; i++) number(p->mermaid.tentacle[i]);
    printf(" carried=%d, planted=%d, opened=%d,", p->mermaid.carried, p->match_girl.planted, p->scheherazade.opened);
    printf(" tokens=");
    for (int i = 0; i < p->scheherazade.token_count; i++)
        printf("%d,%d,%d,", p->scheherazade.token_at[i], p->scheherazade.token_red[i], p->scheherazade.token_left[i]);
}

static void write_table(const game* g) {
    printf(" game=%d,%d,%d,%d,", g->player_count > 2, g->cells, g->turn_order[0], g->turn_index);
    printf(" turn=%d,%d,%d,%d,", g->turn_player, g->turn_number, g->acted, g->relic_used);
    printf(" winner=%d, fallen=%d, supply=", g->winner, g->last_fallen);
    for (int card = 1; card <= TF_BASIC_CARDS; card++) number(g->supply[card]);
    // Nobody ever takes a card from there, so the order means nothing.
    tf_pile removed = g->removed;
    qsort(removed.at, removed.size, sizeof(removed.at[0]), by_number);
    pile("removed", &removed);
    pile("revealed", &g->revealed);
    pile("shown", &g->shown);
    printf(" relics=%d,", g->relics);
    for (int cell = 0; cell < g->cells; cell++) number(g->relic[cell]);
    pile("relicDeck", &g->relic_deck);
    pile("relicDiscard", &g->relic_discard);
    printf(" luck=%llu,", (unsigned long long)g->rng);
    for (int pid = 0; pid < g->player_count; pid++) write_player(g, pid);
}

// ---------------------------------------------------------------- playing

static uint32_t next_random(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

// How many cards of the enemy an ultimate finds that asks for a supply, more or less, and
// whether a red token makes them count twice.
static int worth_erasing(const game* g, int pid, int32_t supply) {
    const player* p = &g->players[pid];
    const tf_pile* discard = &g->players[p->foe].discard;
    tf_card top = tf_enemy_supply_top(g, pid, supply);
    int worth = 0;
    for (int i = 0; i < discard->size; i++) worth += top != TF_NO_CARD && discard->at[i] == top;
    for (int i = 0; i < p->scheherazade.token_count; i++)
        if (p->scheherazade.token_at[i] == supply && p->scheherazade.token_red[i]) return 2 * worth + 1;
    return worth;
}

// What a player looks for in a decision. A value that it wants more comes first, and
// among equals luck decides.
static int eager_wants(const game* g, int32_t value) {
    switch (tf_state(g)) {
        case TF_MENU: return value == SKILL ? 3 : value == ULTIMATE ? 1 : value == FOCUS || value == END_TURN ? 0 : 2;
        case TF_BUY: return value < 0 ? 2 : value > 0;
        case TF_HAND_OUT_POISON: return value;
        case TF_ERASE_SUPPLY: return worth_erasing(g, tf_actor(g), value);
        default: return value != 0;
    }
}

static int thin_wants(const game* g, int32_t value) {
    const player* p = &g->players[tf_actor(g)];
    switch (tf_state(g)) {
        case TF_MENU:
            if (p->hand.size + p->deck.size + p->discard.size <= SMALL_DECK)
                return value == BUY ? 0 : eager_wants(g, value);
            return value == FOCUS ? 2 : value == END_TURN;
        case TF_FOCUS:
        case TF_DISCARD: return value != 0 && tf_info(tf_value_card(g, value))->type != TF_CARD_ULTIMATE;
        default: return eager_wants(g, value);
    }
}

static int32_t pick(const game* g, const int32_t* legal, int count, int who, uint64_t* random) {
    static game plan;
    if (who < FUZZ) {
        plan = *g;
        return tf_bot_choose(&plan, (tf_bot_level)who, *random);
    }
    int32_t choice = legal[next_random(random, (uint32_t)count)];
    if (who == FUZZ) {
        // It keeps on acting for a while, because it would never win by ending turns.
        for (int again = 0; again < 4 && tf_state(g) == TF_MENU && (choice == FOCUS || choice == END_TURN); again++)
            choice = legal[next_random(random, (uint32_t)count)];
        return choice;
    }
    int (*wants)(const game*, int32_t) = who == EAGER ? eager_wants : thin_wants;
    for (int i = 0, from = (int)next_random(random, (uint32_t)count); i < count; i++) {
        int32_t other = legal[(from + i) % count];
        if (wants(g, other) > wants(g, choice)) choice = other;
    }
    return choice;
}

// Plays until the game is over, or for so many turns, and writes every decision.
static void play(game* g, int who, uint64_t random, int turns) {
    int32_t legal[MAX_VALUES];
    int last = g->turn_number + turns;
    while (!tf_is_over(g) && g->turn_number <= last) {
        int count = tf_legal_values(g, legal, MAX_VALUES);
        if (count == 0) abort();
        printf("asks %s %d", tf_state_name((int)tf_state(g)), tf_actor(g));
        for (int i = 0; i < count; i++) printf(" %d", legal[i]);
        printf("\ntable");
        write_table(g);
        next_random(&random, 1);
        // Somebody has to attack the players with small decks.
        int32_t choice = pick(g, legal, count, who == THIN && tf_actor(g) % 2 ? EAGER : who, &random);
        printf("\nchosen %d\n", choice);
        if (!tf_apply(g, choice)) abort();
    }
    printf(tf_is_over(g) ? "over\ntable" : "stopped\ntable");
    write_table(g);
    printf("\n");
}

// ---------------------------------------------------------------- games

static tf_setup make_setup(uint64_t* random, long number, int players, int relics) {
    tf_setup setup = {.player_count = (uint8_t)players, .seed = *random, .relics = relics > 0, .custom_relics = relics > 1};
    // The first player goes through all characters, the others are drawn.
    setup.character[0] = (uint8_t)(number % TF_CHARACTER_COUNT);
    for (int pid = 1; pid < players; pid++) {
        bool used;
        do {
            setup.character[pid] = (uint8_t)next_random(random, TF_CHARACTER_COUNT);
            used = false;
            for (int other = 0; other < pid && players > 2; other++) used |= setup.character[other] == setup.character[pid];
        } while (used);
    }
    return setup;
}

static void start(game* g, const tf_setup* setup, const char* what, long number) {
    printf("# %s %ld: characters", what, number);
    for (int pid = 0; pid < setup->player_count; pid++) printf(" %d", setup->character[pid]);
    printf(", relics %d %d\nnew %d %d %d %llu", setup->relics, setup->custom_relics, setup->player_count > 2, setup->relics,
           setup->custom_relics, (unsigned long long)setup->seed);
    for (int pid = 0; pid < setup->player_count; pid++) printf(" %d", setup->character[pid]);
    printf("\n");
    if (!tf_new_game(g, setup)) abort();
}

static void play_game(long number) {
    static game g;
    uint64_t random = (uint64_t)number * 1000003 + 17;
    int who = (int)(number / 10 % WHO_COUNT), players = number / 60 % 2 ? 4 : 2, relics = (int)(number / 120 % 3);
    tf_setup setup = make_setup(&random, number, players, relics);
    start(&g, &setup, "game", number);
    play(&g, who, random, MAX_TURNS);
}

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "trace FIRST_GAME GAMES\n");
        return 2;
    }
    long numbers[2];
    for (int i = 0; i < 2; i++) numbers[i] = strtol(argv[i + 1], NULL, 10);
    for (int card = 1; card < TF_CARD_COUNT; card++) {
        const tf_card_info* info = tf_info((tf_card)card);
        printf("card %d %d %d %d %d %d %d\n", card, info->level, info->cost, info->owner == TF_NO_CHARACTER ? -1 : info->owner,
               info->range == TF_ANY_RANGE ? -1 : info->range, info->range_grows, info->copies);
    }
    for (int kind = 0; kind < TF_DECISION_COUNT; kind++) printf("decision %s\n", tf_state_name(kind));
    for (long i = 0; i < numbers[1]; i++) play_game(numbers[0] + i);
    printf("end\n");
    return ferror(stdout) || fflush(stdout) ? 1 : 0;
}
