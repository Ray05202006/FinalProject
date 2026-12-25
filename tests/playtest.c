// Plays complete headless games, bot against bot, from the opening hand to a
// winner, and compares every step with the golden results. See tests/README.md.

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "dump.h"
#include "tf/bot.h"

enum {
    MAX_TURNS = 1500,
    MAX_STEPS_PER_TURN = 600,
    GAME_TIMEOUT_SECONDS = 60,
    LINE_SIZE = 320,
    DUMP_SIZE = 32768,
    MAX_VALUES = 600,
    MAX_GAMES = 4096,
    FAULT_STEP = 40,
    TRACES = TF_CHARACTER_COUNT + 5,
};

// The fuzzer picks any legal value, so it reaches corners that no sensible
// player visits. The bots play the way the game is meant to be played.
typedef enum { POLICY_FUZZ, POLICY_EASY, POLICY_NORMAL, POLICY_HARD, POLICY_COUNT } policy;
static const char* const POLICY_NAMES[] = {"fuzz", "easy", "normal", "hard"};
static const int SEEDS[] = {3, 2, 1, 0};
static const int RELIC_SEEDS[] = {1, 1, 0, 0};
static const int TEAM_GAMES[] = {80, 60, 20, 0};
static const int TEAM_RELIC_GAMES[] = {40, 30, 10, 0};

// The longer of two names that start alike has to come later.
typedef enum {
    MODE_DUEL,
    MODE_RELICS,
    MODE_CUSTOM_RELICS,
    MODE_TEAMS,
    MODE_TEAM_RELICS,
    MODE_TEAM_CUSTOM_RELICS,
    MODE_COUNT
} game_mode;
static const char* const MODE_NAMES[] = {"", "relics ", "relics custom ", "teams ", "teams relics ", "teams relics custom "};

typedef struct {
    policy who;
    game_mode kind;
    int character[TF_MAX_PLAYERS];
    int seed;
} game_id;

typedef enum { FAULT_NONE, FAULT_CRASH, FAULT_ILLEGAL, FAULT_ENDLESS, FAULT_STUCK, FAULT_INVARIANT, FAULT_RESULT } fault;
static const char* const FAULT_NAMES[] = {"none", "crash", "illegal", "endless", "stuck", "invariant", "result"};

// Shared by the processes that play the games.
typedef struct {
    char line[MAX_GAMES][LINE_SIZE];
    unsigned char decided[TF_DECISION_COUNT];
    unsigned char used[TF_CARD_COUNT];
} board;

static const char* golden_dir = "tests/golden";
static fault injected = FAULT_NONE;
static board* results;

// ---------------------------------------------------------------- choices

static uint32_t next_random(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

// Weights favour actions that move a game forward; every action stays reachable.
static int menu_weight(int32_t action) {
    static const int WEIGHT[] = {1, 30, 10, 15, 30, 15, 12, 8, 8, 6, 10, 10, 6};
    return WEIGHT[action];
}

static int32_t fuzz_choice(const game* g, const int32_t* legal, int count, uint64_t* state) {
    if (tf_state(g) != TF_MENU) return legal[next_random(state, (uint32_t)count)];
    int total = 0;
    for (int i = 0; i < count; i++) total += menu_weight(legal[i]);
    int pick = (int)next_random(state, (uint32_t)total);
    for (int i = 0; i < count; i++) {
        pick -= menu_weight(legal[i]);
        if (pick < 0) return legal[i];
    }
    return legal[count - 1];
}

static int32_t choose(const game_id* id, const game* g, const int32_t* legal, int count, uint64_t* state) {
    if (id->who == POLICY_FUZZ) return fuzz_choice(g, legal, count, state);
    next_random(state, 2);
    return tf_bot_choose(g, (tf_bot_level)(id->who - POLICY_EASY), *state);
}

// ---------------------------------------------------------------- one game

static uint64_t hash_text(uint64_t hash, const char* text) {
    for (; *text; text++) hash = (hash ^ (unsigned char)*text) * 1099511628211ULL;
    return hash;
}

static int players_in(game_mode kind) { return kind < MODE_TEAMS ? 2 : 4; }
static bool has_custom_relics(game_mode kind) { return kind == MODE_CUSTOM_RELICS || kind == MODE_TEAM_CUSTOM_RELICS; }
static bool has_relics(game_mode kind) { return kind != MODE_DUEL && kind != MODE_TEAMS; }

// Mode, characters and seed, as traces and the command line write them.
static void describe_table(const game_id* id, char* out, size_t cap) {
    int length = snprintf(out, cap, "%s", MODE_NAMES[id->kind]);
    for (int pid = 0; pid < players_in(id->kind); pid++)
        length += snprintf(out + length, cap - (size_t)length, "%d ", id->character[pid]);
    snprintf(out + length, cap - (size_t)length, "%d", id->seed);
}

static bool read_table(const char* text, game_id* id) {
    int kind = MODE_COUNT - 1;
    while (strncmp(text, MODE_NAMES[kind], strlen(MODE_NAMES[kind])) != 0) kind--;
    id->kind = (game_mode)kind;
    text += strlen(MODE_NAMES[kind]);
    for (int pid = 0; pid <= players_in(id->kind); pid++) {
        char* end;
        long value = strtol(text, &end, 10);
        if (end == text) return false;
        if (pid < players_in(id->kind)) id->character[pid] = (int)value;
        else id->seed = (int)value;
        text = end;
    }
    return true;
}

static void describe(const game_id* id, char* out, size_t cap) {
    int length = snprintf(out, cap, "%s ", POLICY_NAMES[id->who]);
    describe_table(id, out + length, cap - (size_t)length);
}

static void start(const game_id* id, game* g) {
    tf_setup setup = {.player_count = (uint8_t)players_in(id->kind),
                      .relics = has_relics(id->kind),
                      .custom_relics = has_custom_relics(id->kind),
                      .seed = (uint64_t)id->seed};
    for (int pid = 0; pid < setup.player_count; pid++) setup.character[pid] = (uint8_t)id->character[pid];
    if (!tf_new_game(g, &setup)) abort();
}

static void note_coverage(const game* before, const game* g) {
    results->decided[tf_state(before)] = 1;
    results->used[g->use.card] = results->used[g->use.paid] = 1;
    for (int pid = 0; pid < g->player_count; pid++) {
        const player* p = &g->players[pid];
        for (int i = 0; i < p->play.size; i++) results->used[p->play.at[i]] = 1;
        for (int i = 0; i < p->metamorphosis.size; i++) results->used[p->metamorphosis.at[i]] = 1;
    }
    for (int i = 0; i < g->relic_discard.size; i++) results->used[g->relic_discard.at[i]] = 1;
    for (int i = 0; i < g->removed.size; i++) results->used[g->removed.at[i]] = 1;
}

// Two copies of the game get the same values, the second one while an unrelated
// game runs in between. They stay equal as long as all state is in the game;
// their dumps are compared whenever a turn ends.
static const char* play_twins(game* g, game* twin, game* other, int32_t choice, char* dump) {
    static char twin_dump[DUMP_SIZE];
    int32_t value;
    int turn = g->turn_number;
    if (!tf_apply(g, choice)) return "illegal";
    if (tf_is_over(other) || tf_legal_values(other, &value, 1) == 0 || !tf_apply(other, value)) return "unrelated game";
    if (!tf_apply(twin, choice)) return "twin";
    if (g->turn_number == turn && !tf_is_over(g)) return NULL;
    dump_game(g, dump, DUMP_SIZE);
    dump_game(twin, twin_dump, DUMP_SIZE);
    return strcmp(dump, twin_dump) == 0 ? NULL : "twin";
}

static void play(const game_id* id, FILE* trace, char* line) {
    static char dump[DUMP_SIZE];
    static game g, twin, other, before;
    char key[64], table[64], numbers[64];
    int32_t legal[MAX_VALUES];
    int initial[TF_CARD_COUNT], steps = 0, steps_in_turn = 0;
    uint64_t hash = 14695981039346656037ULL;
    uint64_t random = (uint64_t)id->seed * 1000003ULL + (uint64_t)(id->character[0] * 10 + id->character[1]);

    describe(id, key, sizeof(key));
    start(id, &g);
    twin = g;
    start(&(game_id){.character = {id->character[1], id->character[0]}, .seed = 99}, &other);
    count_cards(&g, initial);
    dump_game(&g, dump, sizeof(dump));
    describe_table(id, table, sizeof(table));
    if (trace) fprintf(trace, "game %s\n# %s", table, dump);

    while (!tf_is_over(&g)) {
        int state = tf_state(&g), turn = g.turn_number;
        bool faulty = steps == FAULT_STEP;
        if (injected == FAULT_CRASH && faulty) abort();
        const char* breach = injected == FAULT_INVARIANT && faulty ? "injected" : broken_invariant(&g, initial);
        if (breach) {
            snprintf(line, LINE_SIZE, "%s FAIL invariant: %s (turn %d, step %d, %s)", key, breach, turn, steps,
                     tf_state_name(state));
            return;
        }
        int count = injected == FAULT_STUCK && faulty ? 0 : tf_legal_values(&g, legal, MAX_VALUES);
        if (count == 0) {
            snprintf(line, LINE_SIZE, "%s FAIL stuck: nothing is legal in %s (turn %d, step %d)", key,
                     tf_state_name(state), turn, steps);
            return;
        }
        int32_t choice = injected == FAULT_ILLEGAL && faulty ? 9999 : choose(id, &g, legal, count, &random);
        before = g;
        const char* problem = play_twins(&g, &twin, &other, choice, dump);
        if (problem) {
            snprintf(line, LINE_SIZE, "%s FAIL %s: %d in %s (turn %d, step %d)", key, problem, choice,
                     tf_state_name(state), turn, steps);
            return;
        }
        if (tf_is_over(&other)) start(&(game_id){.character = {id->character[1], id->character[0]}, .seed = steps}, &other);
        note_coverage(&before, &g);
        steps++;
        steps_in_turn = g.turn_number == turn ? steps_in_turn + 1 : 0;
        for (int i = 0; i < count; i++) {
            snprintf(numbers, sizeof(numbers), "%d,", legal[i]);
            hash = hash_text(hash, numbers);
        }
        snprintf(numbers, sizeof(numbers), ":%d>", choice);
        hash = hash_text(hash, numbers);
        if (g.turn_number != turn || tf_is_over(&g)) hash = hash_text(hash, dump);
        if (trace) fprintf(trace, "%s %d\n", tf_state_name(state), choice);
        if (trace && g.turn_number != turn) fprintf(trace, "# %s", dump);
        if (g.turn_number > MAX_TURNS || steps_in_turn > MAX_STEPS_PER_TURN || (injected == FAULT_ENDLESS && faulty)) {
            snprintf(line, LINE_SIZE, "%s FAIL endless: life %d and %d after %d turns and %d steps (%s)", key,
                     g.players[0].life, g.players[1].life, g.turn_number, steps, tf_state_name(tf_state(&g)));
            return;
        }
    }
    const char* breach = broken_invariant(&g, initial);
    if (breach) {
        snprintf(line, LINE_SIZE, "%s FAIL invariant: %s (final state)", key, breach);
        return;
    }
    if (injected == FAULT_RESULT) hash ^= 1;
    if (trace) fprintf(trace, "# %s", dump);
    snprintf(line, LINE_SIZE, "%s winner=%d turns=%d steps=%d hash=%016llx", key, g.winner, g.turn_number, steps,
             (unsigned long long)hash);
}

// Each game runs in its own process, so a crash or a hang costs one game and is
// reported like every other failure.
static void play_all(const game_id* games, int count) {
    int jobs = (int)sysconf(_SC_NPROCESSORS_ONLN), running = 0, next = 0;
    static pid_t owner[MAX_GAMES];
    if (jobs < 1) jobs = 1;
    fflush(NULL);
    while (next < count || running > 0) {
        while (running < jobs && next < count) {
            pid_t child = fork();
            if (child < 0) {
                perror("fork");
                exit(2);
            }
            if (child == 0) {
                alarm(GAME_TIMEOUT_SECONDS);
                play(&games[next], NULL, results->line[next]);
                _exit(0);
            }
            owner[next++] = child;
            running++;
        }
        int status;
        pid_t done = wait(&status);
        running--;
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) continue;
        for (int i = 0; i < next; i++) {
            if (owner[i] != done) continue;
            char key[64];
            describe(&games[i], key, sizeof(key));
            int code = WIFSIGNALED(status) ? WTERMSIG(status) : 0;
            snprintf(results->line[i], LINE_SIZE, "%s FAIL %s", key,
                     code == SIGALRM ? "timeout" : code ? strsignal(code) : "sanitizer error");
        }
    }
}

// ---------------------------------------------------------------- the suite

// Four different characters, drawn by the number of the game.
static game_id team_game(policy who, game_mode kind, int number) {
    game_id id = {.who = who, .kind = kind, .seed = number};
    uint64_t state = (uint64_t)number * 7919 + (uint64_t)who;
    int left[TF_CHARACTER_COUNT];
    for (int c = 0; c < TF_CHARACTER_COUNT; c++) left[c] = c;
    for (int pid = 0; pid < TF_MAX_PLAYERS; pid++) {
        int pick = pid + (int)next_random(&state, (uint32_t)(TF_CHARACTER_COUNT - pid));
        id.character[pid] = left[pick];
        left[pick] = left[pid];
    }
    return id;
}

static int all_games(game_id* out) {
    int count = 0;
    for (int who = 0; who < POLICY_COUNT; who++)
        for (int a = 0; a < TF_CHARACTER_COUNT; a++)
            for (int b = 0; b < TF_CHARACTER_COUNT; b++)
                for (int seed = 1; seed <= SEEDS[who]; seed++)
                    out[count++] = (game_id){.who = (policy)who, .character = {a, b}, .seed = seed};
    for (int who = 0; who < POLICY_COUNT; who++)
        for (int i = 1; i <= TEAM_GAMES[who]; i++) out[count++] = team_game((policy)who, MODE_TEAMS, i);
    for (int custom = 0; custom < 2; custom++) {
        for (int who = 0; who < POLICY_COUNT; who++)
            for (int pair = 0; pair < TF_CHARACTER_COUNT * TF_CHARACTER_COUNT * RELIC_SEEDS[who]; pair++)
                out[count++] = (game_id){.who = (policy)who,
                                         .kind = custom ? MODE_CUSTOM_RELICS : MODE_RELICS,
                                         .character = {pair / TF_CHARACTER_COUNT, pair % TF_CHARACTER_COUNT},
                                         .seed = 1};
        for (int who = 0; who < POLICY_COUNT; who++)
            for (int i = 1; i <= TEAM_RELIC_GAMES[who]; i++)
                out[count++] = team_game((policy)who, custom ? MODE_TEAM_CUSTOM_RELICS : MODE_TEAM_RELICS, 100 + i);
    }
    return count;
}

static bool is_failure(const char* line) { return strstr(line, " FAIL ") != NULL; }

static FILE* open_golden(const char* name, const char* mode) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", golden_dir, name);
    FILE* file = fopen(path, mode);
    if (!file) perror(path);
    return file;
}

// Readable step by step and replayable: every character once in each seat, and
// some games of four, the last ones with relics.
static game_id trace_game(int number) {
    if (number == TF_CHARACTER_COUNT + 4) return team_game(POLICY_EASY, MODE_TEAM_CUSTOM_RELICS, number);
    if (number == TF_CHARACTER_COUNT + 3) return team_game(POLICY_EASY, MODE_TEAM_RELICS, number);
    if (number >= TF_CHARACTER_COUNT) return team_game(POLICY_EASY, MODE_TEAMS, number);
    return (game_id){.who = POLICY_EASY, .character = {number, (number + 3) % TF_CHARACTER_COUNT}, .seed = 1};
}

static char* render_trace(const game_id* id) {
    char *text = NULL, line[LINE_SIZE];
    size_t size = 0;
    FILE* trace = open_memstream(&text, &size);
    play(id, trace, line);
    fprintf(trace, "result %s\n", line);
    fclose(trace);
    return text;
}

static char* read_golden(const char* name) {
    char* text = NULL;
    size_t size = 0;
    FILE* file = open_golden(name, "r");
    FILE* memory = open_memstream(&text, &size);
    for (int c; file && (c = fgetc(file)) != EOF;) fputc(c, memory);
    if (file) fclose(file);
    fclose(memory);
    return text;
}

static void report_first_difference(const char* name, const char* expected, const char* actual) {
    int row = 1;
    while (*expected && *expected == *actual) {
        if (*expected == '\n') row++;
        expected++;
        actual++;
    }
    fprintf(stderr, "%s differs from the golden file at line %d\n", name, row);
}

// Every decision and every card has to turn up in at least one game; whatever
// never does is not tested by any of this.
static int report_gaps(void) {
    int gaps = 0;
    for (int state = 0; state < TF_DECISION_COUNT; state++)
        if (!results->decided[state] && ++gaps) fprintf(stderr, "never decided: %s\n", tf_state_name(state));
    for (int card = 1; card < TF_CARD_COUNT; card++)
        if (!results->used[card] && ++gaps) fprintf(stderr, "never used: card %d %s\n", card, tf_info((tf_card)card)->name);
    return gaps;
}

static int run_suite(bool record) {
    static game_id games[MAX_GAMES];
    int count = all_games(games), failures = 0, mismatches = 0;
    play_all(games, count);

    FILE* golden = open_golden("games.txt", record ? "w" : "r");
    if (!golden) return 2;
    long turns = 0, steps = 0;
    for (int i = 0; i < count; i++) {
        const char* line = results->line[i];
        int game_turns, game_steps;
        const char* numbers = strstr(line, "turns=");
        if (numbers && sscanf(numbers, "turns=%d steps=%d", &game_turns, &game_steps) == 2) {
            turns += game_turns;
            steps += game_steps;
        }
        if (is_failure(line) && failures++ < 10) fprintf(stderr, "%s\n", line);
        if (record) {
            fprintf(golden, "%s\n", line);
            continue;
        }
        char expected[LINE_SIZE + 2];
        if (!fgets(expected, sizeof(expected), golden)) expected[0] = '\0';
        expected[strcspn(expected, "\n")] = '\0';
        if (strcmp(expected, line) != 0 && mismatches++ < 10)
            fprintf(stderr, "golden mismatch\n  expected %s\n  actual   %s\n", expected, line);
    }
    fclose(golden);

    for (int number = 0; number < TRACES && failures == 0; number++) {
        char name[64];
        game_id id = trace_game(number);
        snprintf(name, sizeof(name), "trace_%d.txt", number);
        char* actual = render_trace(&id);
        if (record) {
            FILE* file = open_golden(name, "w");
            if (!file) return 2;
            fputs(actual, file);
            fclose(file);
        } else {
            char* expected = read_golden(name);
            if (strcmp(expected, actual) != 0) {
                mismatches++;
                report_first_difference(name, expected, actual);
            }
            free(expected);
        }
        free(actual);
    }
    int gaps = report_gaps();
    printf("%d games: %d finished, %d failed, %ld turns, %ld steps, %d cards or decisions never used", count,
           count - failures, failures, turns, steps, gaps);
    printf(record ? ", golden files recorded\n" : ", %d golden mismatches\n", mismatches);
    return failures + mismatches + gaps > 0 ? 1 : 0;
}

// ---------------------------------------------------------------- tools

static int replay(const char* path) {
    static char row[DUMP_SIZE];
    static game g;
    char state[64];
    game_id id = {.who = POLICY_FUZZ};
    int value, steps = 0;
    FILE* file = fopen(path, "r");
    if (!file || !fgets(row, sizeof(row), file) ||
        strncmp(row, "game ", 5) != 0 || !read_table(row + 5, &id)) {
        fprintf(stderr, "%s is not a trace\n", path);
        return 2;
    }
    start(&id, &g);
    while (fgets(row, sizeof(row), file)) {
        if (sscanf(row, "%63[A-Z_] %d", state, &value) != 2) continue;
        if (tf_is_over(&g) || strcmp(state, tf_state_name(tf_state(&g))) != 0 || !tf_apply(&g, value)) {
            fprintf(stderr, "step %d: %s %d rejected in %s\n", steps, state, value, tf_state_name(tf_state(&g)));
            fclose(file);
            return 1;
        }
        steps++;
    }
    fclose(file);
    dump_game(&g, row, sizeof(row));
    printf("%d steps replayed\n%s", steps, row);
    return 0;
}

static int usage(void) {
    fprintf(stderr,
            "playtest [--golden DIR] [--inject FAULT] check | record | game POLICY TABLE SEED | replay FILE\n"
            "TABLE: [relics [custom]] CHAR CHAR | teams [relics [custom]] CHAR CHAR CHAR CHAR\n"
            "POLICY: fuzz easy normal hard\n"
            "FAULT: crash illegal endless stuck invariant result\n");
    return 2;
}

static int single_game(int argc, char** argv) {
    game_id id = {.who = POLICY_FUZZ};
    char table[128] = "";
    for (int i = 1; i < argc; i++) snprintf(table + strlen(table), sizeof(table) - strlen(table), "%s ", argv[i]);
    if (!read_table(table, &id)) return usage();
    for (int who = 0; who < POLICY_COUNT; who++)
        if (strcmp(argv[0], POLICY_NAMES[who]) == 0) id.who = (policy)who;
    char line[LINE_SIZE];
    play(&id, stdout, line);
    printf("result %s\n", line);
    return is_failure(line);
}

int main(int argc, char** argv) {
    results = mmap(NULL, sizeof(*results), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (results == MAP_FAILED) return 2;
    int i = 1;
    for (; i + 1 < argc && strncmp(argv[i], "--", 2) == 0; i += 2) {
        if (strcmp(argv[i], "--golden") == 0) {
            golden_dir = argv[i + 1];
        } else if (strcmp(argv[i], "--inject") == 0) {
            for (int f = FAULT_CRASH; f <= FAULT_RESULT; f++)
                if (strcmp(argv[i + 1], FAULT_NAMES[f]) == 0) injected = (fault)f;
            if (injected == FAULT_NONE) return usage();
        } else {
            return usage();
        }
    }
    if (i >= argc) return usage();
    if (strcmp(argv[i], "check") == 0) return run_suite(false);
    if (strcmp(argv[i], "record") == 0) return run_suite(true);
    if (strcmp(argv[i], "replay") == 0 && i + 1 < argc) return replay(argv[i + 1]);
    if (strcmp(argv[i], "game") == 0 && i + 1 < argc) return single_game(argc - i - 1, argv + i + 1);
    return usage();
}
