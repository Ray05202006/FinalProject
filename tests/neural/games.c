// Games of the neural bot against what it did when its network was made, and against
// somebody who plays anything at all. web/tests/golden.mjs plays the first ones again.
//
// usage: neural_test check | record

#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "tf/bot.h"

enum { MAX_VALUES = 600, GAMES = 60, MAX_TURNS = 1000, LINE_SIZE = 128 };
static const char GOLDEN[] = "tests/golden/neural.txt";

// Shared by the processes that play the games. A line stays empty when a game fails.
static struct {
    char golden[GAMES][LINE_SIZE];
    bool won[GAMES];
} * results;

static uint32_t next_random(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

// Every kind of table in turn, with different characters.
static void start(game* g, int number) {
    int left[TF_CHARACTER_COUNT];
    uint64_t random = (uint64_t)number * 7919;
    tf_setup setup = {.player_count = number % 2 ? 4 : 2,
                      .relics = number / 2 % 3 > 0,
                      .custom_relics = number / 2 % 3 > 1,
                      .seed = (uint64_t)number + 1};
    for (int c = 0; c < TF_CHARACTER_COUNT; c++) left[c] = c;
    for (int pid = 0; pid < setup.player_count; pid++) {
        int pick = pid + (int)next_random(&random, (uint32_t)(TF_CHARACTER_COUNT - pid));
        setup.character[pid] = (uint8_t)left[pick];
        left[pick] = left[pid];
    }
    tf_new_game(g, &setup);
}

// The bot against itself. Every value has to be legal, and the game has to stay as it is
// while the bot thinks.
static void play_itself(int number) {
    static game g, before;
    uint64_t random = (uint64_t)number, hash = 14695981039346656037ULL;
    int decisions = 0;
    start(&g, number);
    while (!tf_is_over(&g) && g.turn_number < MAX_TURNS) {
        next_random(&random, 2);
        before = g;
        int32_t value = tf_bot_choose(&g, TF_BOT_NEURAL, random);
        if (memcmp(&g, &before, sizeof(g)) != 0 || !tf_apply(&g, value)) {
            fprintf(stderr, "game %d: the bot changes the game or chooses %d in %s\n", number, value, tf_state_name(tf_state(&g)));
            return;
        }
        hash = (hash ^ (uint32_t)value) * 1099511628211ULL;
        decisions++;
    }
    snprintf(results->golden[number], LINE_SIZE, "game %d winner=%d turns=%d decisions=%d hash=%016llx\n", number, g.winner,
             g.turn_number, decisions, (unsigned long long)hash);
}

// Also when it can no longer lose, the bot has to bring its games to an end.
static void play_chance(int number) {
    static game g;
    int32_t values[MAX_VALUES];
    uint64_t random = (uint64_t)number;
    start(&g, number);
    while (!tf_is_over(&g) && g.turn_number < MAX_TURNS) {
        int count = tf_legal_values(&g, values, MAX_VALUES);
        uint32_t any = next_random(&random, (uint32_t)count);
        tf_apply(&g, g.players[tf_actor(&g)].team == 0 ? tf_bot_choose(&g, TF_BOT_NEURAL, random) : values[any]);
    }
    results->won[number] = g.winner == 0;
}

// One process for each processor, and each takes its share of the games.
static bool play_all(void) {
    int jobs = (int)sysconf(_SC_NPROCESSORS_ONLN), status;
    bool fine = true;
    if (jobs < 1) jobs = 1;
    for (int job = 0; job < jobs; job++) {
        if (fork() != 0) continue;
        for (int number = job; number < GAMES; number += jobs) {
            play_itself(number);
            play_chance(number);
        }
        _exit(0);
    }
    while (wait(&status) > 0) fine &= status == 0;
    return fine;
}

int main(int argc, char** argv) {
    bool record = argc > 1 && strcmp(argv[1], "record") == 0;
    char expected[LINE_SIZE];
    int failures = 0, lost = 0;
    results = mmap(NULL, sizeof(*results), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (results == MAP_FAILED || !play_all()) return 2;
    FILE* golden = fopen(GOLDEN, record ? "w" : "r");
    if (!golden) return perror(GOLDEN), 2;
    for (int number = 0; number < GAMES; number++) {
        const char* actual = results->golden[number];
        if (record) fputs(actual, golden);
        else if (!fgets(expected, sizeof(expected), golden) || strcmp(expected, actual) != 0) {
            failures++;
            fprintf(stderr, "golden mismatch in game %d: %s", number, actual);
        }
        if (!results->won[number] && ++lost) fprintf(stderr, "game %d is not won against chance\n", number);
    }
    fclose(golden);
    printf("%d games of the neural bot against itself, %d differ; %d against chance, %d not won\n", GAMES, failures, GAMES, lost);
    return failures + lost > 0;
}
