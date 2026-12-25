// Plays complete headless games, bot against bot, and compares every step with
// the golden results. See tests/README.md.

#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "engine_port.h"

enum {
    FUZZ_SEEDS = 3,
    AI_SEEDS = 1,
    MAX_TURNS = 1500,
    MAX_STEPS_PER_TURN = 400,
    GAME_TIMEOUT_SECONDS = 60,
    LINE_SIZE = 320,
    DUMP_SIZE = 32768,
    MAX_GAMES = 4096,
};

typedef enum { POLICY_FUZZ, POLICY_AI } policy;
static const char* const POLICY_NAMES[] = {"fuzz", "ai"};

typedef struct {
    policy who;
    int character[2];
    int seed;
} game_id;

typedef enum { FAULT_NONE, FAULT_CRASH, FAULT_ILLEGAL, FAULT_ENDLESS, FAULT_STUCK, FAULT_INVARIANT, FAULT_RESULT } fault;
static const char* const FAULT_NAMES[] = {"none", "crash", "illegal", "endless", "stuck", "invariant", "result"};

static const char* golden_dir = "tests/golden";
static fault injected = FAULT_NONE;

// ---------------------------------------------------------------- bot

static uint64_t bot_state;

static uint32_t bot_random(uint32_t bound) {
    bot_state = bot_state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((bot_state >> 33) * bound) >> 31);
}

// Every input this state accepts, in ascending order. Card ids are the largest
// values that any state takes.
static int legal_values(int32_t* out, int cap) {
    int n = 0;
    for (int32_t value = -80; value <= 176 && n < cap; value++)
        if (port_is_legal(value)) out[n++] = value;
    return n;
}

// Weights favour actions that move a game forward; every action stays reachable.
static int menu_weight(int32_t action) {
    static const int WEIGHT[11] = {1, 30, 10, 15, 25, 5, 12, 6, 1, 4, 10};
    return action >= 0 && action < 11 ? WEIGHT[action] : 1;
}

static int32_t fuzz_choice(const int32_t* legal, int n) {
    if (!port_is_menu()) return legal[bot_random((uint32_t)n)];
    int total = 0;
    for (int i = 0; i < n; i++) total += menu_weight(legal[i]);
    int pick = (int)bot_random((uint32_t)total);
    for (int i = 0; i < n; i++) {
        pick -= menu_weight(legal[i]);
        if (pick < 0) return legal[i];
    }
    return legal[n - 1];
}

// ---------------------------------------------------------------- one game

static uint64_t hash_text(uint64_t hash, const char* text) {
    for (; *text; text++) hash = (hash ^ (unsigned char)*text) * 1099511628211ULL;
    return hash;
}

static void describe(const game_id* id, char* out, size_t cap) {
    snprintf(out, cap, "%s %d %d %d", POLICY_NAMES[id->who], id->character[0], id->character[1], id->seed);
}

static void play(const game_id* id, FILE* trace, char* line) {
    static char dump[DUMP_SIZE];
    char key[64], numbers[64];
    int32_t legal[512];
    int winner = -1, turns = 1, steps = 0, steps_in_turn = 0;
    uint64_t hash = 14695981039346656037ULL;
    int fault_step = 40;

    describe(id, key, sizeof(key));
    port_new_game(id->character[0], id->character[1], (uint64_t)id->seed);
    bot_state = (uint64_t)id->seed * 1000003ULL + (uint64_t)(id->character[0] * 10 + id->character[1]);
    port_dump(dump, sizeof(dump));
    if (trace) fprintf(trace, "game %d %d %d\n# %s", id->character[0], id->character[1], id->seed, dump);

    while (!port_is_over(&winner)) {
        int state = port_state();
        int player = port_turn_player();
        if (injected == FAULT_CRASH && steps == fault_step) abort();
        const char* breach = port_broken_invariant();
        if (injected == FAULT_INVARIANT && steps == fault_step) breach = "injected";
        if (breach) {
            snprintf(line, LINE_SIZE, "%s FAIL invariant: %s (turn %d, step %d, %s)", key, breach, turns, steps,
                     port_state_name(state));
            return;
        }
        int n = injected == FAULT_STUCK && steps == fault_step ? 0 : legal_values(legal, 512);
        if (n == 0) {
            snprintf(line, LINE_SIZE, "%s FAIL stuck: no legal input in %s (turn %d, step %d)", key,
                     port_state_name(state), turns, steps);
            return;
        }
        int32_t choice = id->who == POLICY_AI ? port_ai_decision() : fuzz_choice(legal, n);
        if (injected == FAULT_ILLEGAL && steps == fault_step) choice = 9999;
        if (!port_apply(choice)) {
            snprintf(line, LINE_SIZE, "%s FAIL illegal: %d in %s (turn %d, step %d)", key, choice,
                     port_state_name(state), turns, steps);
            return;
        }
        steps++;
        steps_in_turn++;
        port_dump(dump, sizeof(dump));
        for (int i = 0; i < n; i++) {
            snprintf(numbers, sizeof(numbers), "%d,", legal[i]);
            hash = hash_text(hash, numbers);
        }
        snprintf(numbers, sizeof(numbers), ":%d>", choice);
        hash = hash_text(hash_text(hash, numbers), dump);
        if (trace) fprintf(trace, "%s %d\n", port_state_name(state), choice);
        if (port_turn_player() != player) {
            turns++;
            steps_in_turn = 0;
            if (trace) fprintf(trace, "# %s", dump);
        }
        if (turns > MAX_TURNS || steps_in_turn > MAX_STEPS_PER_TURN || (injected == FAULT_ENDLESS && steps > fault_step)) {
            snprintf(line, LINE_SIZE, "%s FAIL endless: life %d and %d after %d turns and %d steps (%s)", key,
                     port_life(0), port_life(1), turns, steps, port_state_name(port_state()));
            return;
        }
    }
    const char* breach = port_broken_invariant();
    if (breach) {
        snprintf(line, LINE_SIZE, "%s FAIL invariant: %s (final state)", key, breach);
        return;
    }
    if (injected == FAULT_RESULT) hash ^= 1;
    if (trace) fprintf(trace, "# %s", dump);
    snprintf(line, LINE_SIZE, "%s winner=%d turns=%d steps=%d hash=%016llx", key, winner, turns, steps,
             (unsigned long long)hash);
}

// The engine writes to stdout; only results may reach the terminal.
static void silence_stdout(void) {
    int null = open("/dev/null", O_WRONLY);
    dup2(null, STDOUT_FILENO);
    close(null);
}

// Each game runs in its own process, so a crash or a hang costs one game and
// is reported like every other failure.
static void play_all(const game_id* games, int count, char (*lines)[LINE_SIZE]) {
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
                silence_stdout();
                alarm(GAME_TIMEOUT_SECONDS);
                play(&games[next], NULL, lines[next]);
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
            snprintf(lines[i], LINE_SIZE, "%s FAIL %s", key,
                     code == SIGALRM ? "timeout" : code ? strsignal(code) : "sanitizer error");
        }
    }
}

// ---------------------------------------------------------------- golden files

static int all_games(game_id* out) {
    int n = 0;
    for (int who = POLICY_FUZZ; who <= POLICY_AI; who++)
        for (int a = 0; a < PORT_CHARACTER_COUNT; a++)
            for (int b = 0; b < PORT_CHARACTER_COUNT; b++)
                for (int seed = 1; seed <= (who == POLICY_FUZZ ? FUZZ_SEEDS : AI_SEEDS); seed++)
                    out[n++] = (game_id){(policy)who, {a, b}, seed};
    return n;
}

static bool is_failure(const char* line) { return strstr(line, " FAIL ") != NULL; }

static FILE* open_golden(const char* name, const char* mode) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", golden_dir, name);
    return fopen(path, mode);
}

// Every character once in each seat, readable step by step and replayable.
static game_id trace_game(int character) {
    return (game_id){POLICY_FUZZ, {character, (character + 3) % PORT_CHARACTER_COUNT}, 1};
}

static char* render_trace(const game_id* id) {
    char* text = NULL;
    size_t size = 0;
    int channel[2];
    if (pipe(channel) != 0) exit(2);
    fflush(NULL);
    pid_t child = fork();
    if (child == 0) {
        char line[LINE_SIZE];
        close(channel[0]);
        silence_stdout();
        FILE* trace = fdopen(channel[1], "w");
        play(id, trace, line);
        fprintf(trace, "result %s\n", line);
        fclose(trace);
        _exit(0);
    }
    close(channel[1]);
    FILE* memory = open_memstream(&text, &size);
    char buffer[4096];
    ssize_t got;
    while ((got = read(channel[0], buffer, sizeof(buffer))) > 0) fwrite(buffer, 1, (size_t)got, memory);
    fclose(memory);
    close(channel[0]);
    waitpid(child, NULL, 0);
    return text;
}

static char* read_golden(const char* name) {
    char* text = NULL;
    size_t size = 0;
    FILE* file = open_golden(name, "r");
    FILE* memory = open_memstream(&text, &size);
    if (file) {
        int c;
        while ((c = fgetc(file)) != EOF) fputc(c, memory);
        fclose(file);
    }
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

static int run_suite(bool record) {
    static game_id games[MAX_GAMES];
    int count = all_games(games), failures = 0, problems = 0;
    char(*lines)[LINE_SIZE] =
        mmap(NULL, sizeof(*lines) * MAX_GAMES, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (lines == MAP_FAILED) return 2;
    play_all(games, count, lines);

    FILE* golden = open_golden("games.txt", record ? "w" : "r");
    if (!golden) {
        perror("games.txt");
        return 2;
    }
    long turns = 0, steps = 0;
    for (int i = 0; i < count; i++) {
        int game_turns, game_steps;
        const char* numbers = strstr(lines[i], "turns=");
        if (numbers && sscanf(numbers, "turns=%d steps=%d", &game_turns, &game_steps) == 2) {
            turns += game_turns;
            steps += game_steps;
        }
        if (is_failure(lines[i])) failures++;
        if (record) {
            fprintf(golden, "%s\n", lines[i]);
            continue;
        }
        char expected[LINE_SIZE + 2];
        if (!fgets(expected, sizeof(expected), golden)) expected[0] = '\0';
        expected[strcspn(expected, "\n")] = '\0';
        if (strcmp(expected, lines[i]) != 0) {
            if (problems++ < 10) fprintf(stderr, "golden mismatch\n  expected %s\n  actual   %s\n", expected, lines[i]);
        }
    }
    fclose(golden);

    for (int character = 0; character < PORT_CHARACTER_COUNT; character++) {
        char name[64];
        game_id id = trace_game(character);
        snprintf(name, sizeof(name), "trace_%d.txt", character);
        char* actual = render_trace(&id);
        if (record) {
            FILE* file = open_golden(name, "w");
            fputs(actual, file);
            fclose(file);
        } else {
            char* expected = read_golden(name);
            if (strcmp(expected, actual) != 0) {
                problems++;
                report_first_difference(name, expected, actual);
            }
            free(expected);
        }
        free(actual);
    }
    printf("%d games: %d finished, %d failed, %ld turns, %ld steps", count, count - failures, failures, turns, steps);
    printf(record ? ", golden files recorded\n" : ", %d golden mismatches\n", problems);
    return problems > 0 ? 1 : 0;
}

static int replay(const char* path) {
    char row[DUMP_SIZE], state[64];
    int character0, character1, seed, value, steps = 0;
    FILE* file = fopen(path, "r");
    if (!file || !fgets(row, sizeof(row), file) || sscanf(row, "game %d %d %d", &character0, &character1, &seed) != 3) {
        fprintf(stderr, "%s is not a trace\n", path);
        return 2;
    }
    port_new_game(character0, character1, (uint64_t)seed);
    while (fgets(row, sizeof(row), file)) {
        if (sscanf(row, "%63[A-Z_] %d", state, &value) != 2) continue;
        if (strcmp(state, port_state_name(port_state())) != 0 || !port_apply(value)) {
            fprintf(stderr, "step %d: %s %d rejected in %s\n", steps, state, value, port_state_name(port_state()));
            fclose(file);
            return 1;
        }
        steps++;
    }
    fclose(file);
    port_dump(row, sizeof(row));
    fprintf(stderr, "%d steps replayed\n%s", steps, row);
    return 0;
}

static int single_game(char** argv) {
    game_id id = {strcmp(argv[0], "ai") == 0 ? POLICY_AI : POLICY_FUZZ, {atoi(argv[1]), atoi(argv[2])}, atoi(argv[3])};
    char line[LINE_SIZE];
    FILE* trace = fdopen(dup(STDOUT_FILENO), "w");
    silence_stdout();
    play(&id, trace, line);
    fprintf(trace, "result %s\n", line);
    fclose(trace);
    return is_failure(line);
}

static int usage(void) {
    fprintf(stderr,
            "playtest [--golden DIR] [--inject FAULT] check | record | game fuzz|ai CHAR CHAR SEED | replay FILE\n"
            "FAULT: crash illegal endless stuck invariant result\n");
    return 2;
}

int main(int argc, char** argv) {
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
    if (strcmp(argv[i], "game") == 0 && i + 4 < argc) return single_game(argv + i + 1);
    return usage();
}
