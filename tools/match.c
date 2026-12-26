// Plays two bots against each other and says how often the first one wins and how long
// each of them thinks.
//
// usage: match A B [GAMES] [FIRST_SEED] [TABLE]
//
// A and B are easy, normal, hard or neural. TABLE is duel, relics, custom, teams,
// teams-relics or teams-custom. Each deal is played twice with the seats exchanged, and
// duels go through all pairs of characters.

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "tf/bot.h"

enum { MAX_TURNS = 1000, MAX_THREADS = 64, MODES = 3 };

typedef struct {
    double seconds[2], sum, squares;  // of the part of the two games of a deal that A wins
    long decisions[2], endless;
} result;

static const char* const LEVELS[TF_BOT_LEVELS] = {"easy", "normal", "hard", "neural"};
static const char* const TABLES[MODES * 2] = {"duel", "relics", "custom", "teams", "teams-relics", "teams-custom"};
static int bots[2], table, deals = 1000;
static uint64_t first_seed = 1;
static atomic_int next_deal;

static double seconds(void) {
    struct timespec now;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now);
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}

static uint32_t next_random(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

static tf_setup deal_table(int deal, uint64_t random) {
    tf_setup setup = {.player_count = table < MODES ? 2 : 4,
                      .relics = table % MODES > 0,
                      .custom_relics = table % MODES > 1,
                      .seed = first_seed + (uint64_t)deal,
                      .character = {(uint8_t)(deal % TF_CHARACTER_COUNT), (uint8_t)(deal / TF_CHARACTER_COUNT % TF_CHARACTER_COUNT)}};
    uint8_t left[TF_CHARACTER_COUNT];
    for (int c = 0; c < TF_CHARACTER_COUNT; c++) left[c] = (uint8_t)c;
    for (int pid = 0; pid < TF_MAX_PLAYERS && setup.player_count > 2; pid++) {
        uint32_t pick = (uint32_t)pid + next_random(&random, (uint32_t)(TF_CHARACTER_COUNT - pid));
        setup.character[pid] = left[pick];
        left[pick] = left[pid];
    }
    return setup;
}

// Returns what A has won, when A plays for this team. A game without an end is half a win.
static double play(game* g, const tf_setup* setup, uint64_t random, int team, result* out) {
    if (!tf_new_game(g, setup)) abort();
    while (!tf_is_over(g) && g->turn_number < MAX_TURNS) {
        int who = g->players[tf_actor(g)].team ^ team;
        next_random(&random, 2);
        double before = seconds();
        int32_t value = tf_bot_choose(g, (tf_bot_level)bots[who], random);
        out->seconds[who] += seconds() - before;
        out->decisions[who]++;
        if (!tf_apply(g, value)) abort();
    }
    if (tf_is_over(g)) return g->winner == team;
    out->endless++;
    return 0.5;
}

static void* play_deals(void* context) {
    static _Thread_local game g;
    result* out = context;
    for (int deal; (deal = atomic_fetch_add(&next_deal, 1)) < deals;) {
        uint64_t random = (first_seed + (uint64_t)deal) * 0x9E3779B97F4A7C15ULL;
        tf_setup setup = deal_table(deal, random);
        double won = (play(&g, &setup, random, 0, out) + play(&g, &setup, random, 1, out)) / 2;
        out->sum += won;
        out->squares += won * won;
    }
    return NULL;
}

static int find(const char* name, const char* const* names, int count) {
    int i = 0;
    while (i < count && strcmp(name, names[i]) != 0) i++;
    return i;
}

int main(int argc, char** argv) {
    static pthread_t threads[MAX_THREADS];
    static result results[MAX_THREADS], all;
    if (argc > 3) deals = atoi(argv[3]) / 2;
    if (argc > 4) first_seed = strtoull(argv[4], NULL, 10);
    if (argc > 5) table = find(argv[5], TABLES, MODES * 2);
    for (int who = 0; who < 2; who++) bots[who] = argc > 2 ? find(argv[who + 1], LEVELS, TF_BOT_LEVELS) : TF_BOT_LEVELS;
    if (bots[0] == TF_BOT_LEVELS || bots[1] == TF_BOT_LEVELS || table == MODES * 2 || deals < 2) {
        fprintf(stderr, "match A B [GAMES] [FIRST_SEED] [TABLE]\n"
                        "A, B: easy normal hard neural\n"
                        "TABLE: duel relics custom teams teams-relics teams-custom\n");
        return 2;
    }
    long jobs = sysconf(_SC_NPROCESSORS_ONLN);
    jobs = jobs < 1 ? 1 : jobs > MAX_THREADS ? MAX_THREADS : jobs;
    for (int i = 0; i < jobs; i++)
        if (pthread_create(&threads[i], NULL, play_deals, &results[i]) != 0) abort();
    for (int i = 0; i < jobs; i++) {
        pthread_join(threads[i], NULL);
        for (int who = 0; who < 2; who++) {
            all.seconds[who] += results[i].seconds[who];
            all.decisions[who] += results[i].decisions[who];
        }
        all.sum += results[i].sum;
        all.squares += results[i].squares;
        all.endless += results[i].endless;
    }
    double mean = all.sum / deals, error = 1.96 * sqrt((all.squares / deals - mean * mean) / (deals - 1));
    printf("%s wins %.1f%% (%.1f to %.1f) of %d games against %s, %ld without an end\n", argv[1], 100 * mean, 100 * (mean - error),
           100 * (mean + error), 2 * deals, argv[2], all.endless);
    for (int who = 0; who < 2; who++)
        printf("%s: %.1f microseconds for a decision\n", argv[who + 1], 1e6 * all.seconds[who] / (double)all.decisions[who]);
    return 0;
}
