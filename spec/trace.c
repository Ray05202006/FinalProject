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

enum { MAX_TURNS = 400, MAX_VALUES = 600, FUZZ = 3, FOCUS = 0, END_TURN = 10 };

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

// Plays until the game is over, or for so many turns, and writes every decision.
static void play(game* g, int who, uint64_t random, int turns) {
    static game plan;
    int32_t legal[MAX_VALUES];
    int last = g->turn_number + turns;
    while (!tf_is_over(g) && g->turn_number <= last) {
        int count = tf_legal_values(g, legal, MAX_VALUES);
        if (count == 0) abort();
        printf("asks %s %d", tf_state_name((int)tf_state(g)), tf_actor(g));
        for (int i = 0; i < count; i++) printf(" %d", legal[i]);
        printf("\ntable");
        write_table(g);
        // Random play keeps on acting for a while, because it would never win by ending turns.
        int32_t choice = legal[next_random(&random, (uint32_t)count)];
        for (int again = 0; again < 4 && tf_state(g) == TF_MENU && (choice == FOCUS || choice == END_TURN); again++)
            choice = legal[next_random(&random, (uint32_t)count)];
        if (who != FUZZ) {
            plan = *g;
            choice = tf_bot_choose(&plan, (tf_bot_level)who, random);
        }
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
    int who = (int)(number / 10 % 4), players = number / 40 % 2 ? 4 : 2, relics = (int)(number / 80 % 3);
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
