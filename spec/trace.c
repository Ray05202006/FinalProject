// Writes down what the C engine does to positions, life and defense, so that
// Compare.lean can do the same with the specification. See README.md.
//
// The linker puts the functions called __wrap_... here in the place of those of the
// engine (see WRAPPED in the Makefile). They call the real one and write a line
// with the step and the state that came out. Everything is read by name, so this
// file does not depend on how a game is laid out in memory.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine/rules.h"
#include "tf/bot.h"

#define EACH(pid, g) for (int pid = 0; pid < (g)->player_count; pid++)

// ---------------------------------------------------------------- what is written

typedef struct {
    int team, lane, cell, foe, life, max_life, defense, max_defense, gate, ultimate_taken, untouchable;
} person;

typedef struct {
    int count, cells, winner, last_fallen;
    person players[TF_MAX_PLAYERS];
} scene;

static const game* watched;  // the game that is written down; bots try things out on others
static scene last;           // as the reader knows it
static int depth;            // steps in progress, of which only the outermost is written down
static int arriving = -1;    // whose effect is taking life from somebody who has arrived
static struct {
    bool open;
    int source, target, amount;
} announced;                 // damage that is still being answered

// What characters were told and what they took from others, as text.
static char told[4096], tolls[1024];
static int told_count, toll_count;

static character_ops watched_ops[TF_CHARACTER_COUNT];

static scene look(const game* g) {
    scene s;
    memset(&s, 0, sizeof(s));
    s.count = g->player_count;
    s.cells = g->cells;
    s.winner = g->winner;
    s.last_fallen = g->last_fallen;
    EACH(pid, g) {
        const player* p = &g->players[pid];
        const character_ops* ops = tf_ops(g, pid);
        s.players[pid] = (person){p->team,        p->lane,          p->cell, p->foe, p->life, p->max_life, p->defense,
                                  p->max_defense, p->ultimate_gate, p->ultimate_taken,
                                  ops->untouchable && ops->untouchable(g, pid)};
    }
    return s;
}

static void write_scene(const scene* s) {
    printf(" = %d %d %d %d", s->count, s->cells, s->winner, s->last_fallen);
    for (int pid = 0; pid < s->count; pid++) {
        const person* p = &s->players[pid];
        printf(" %d %d %d %d %d %d %d %d %d %d %d", p->team, p->lane, p->cell, p->foe, p->life, p->max_life, p->defense,
               p->max_defense, p->gate, p->ultimate_taken, p->untouchable);
    }
}

// A step together with the state after it.
static void write_result(const game* g, const char* step, int a, int b, int c, int d) {
    last = look(g);
    printf("%s %d %d %d %d %d%s", step, a, b, c, d, toll_count, tolls);
    write_scene(&last);
    printf(" %d%s\n", told_count, told);
}

// Characters set new limits and become untouchable without a step of the engine. Any
// other change between two steps breaks the rules, and the reader will notice.
static void catch_up(const game* g) {
    scene now = look(g);
    if (memcmp(&now, &last, sizeof(now)) == 0) return;
    EACH(pid, g) {
        const person *old = &last.players[pid], *new = &now.players[pid];
        if (old->max_life != new->max_life || old->max_defense != new->max_defense)
            printf("setLimits %d %d %d 0 0\n", pid, new->max_life, new->max_defense);
        if (old->untouchable != new->untouchable) printf("setUntouchable %d %d 0 0 0\n", pid, new->untouchable);
    }
    last = now;
    printf("between 0 0 0 0 0");
    write_scene(&now);
    printf(" 0\n");
}

static bool begins(const game* g) {
    if (g != watched || depth > 0) return false;
    catch_up(g);
    told[0] = tolls[0] = '\0';
    told_count = toll_count = 0;
    return true;
}

// ---------------------------------------------------------------- the steps

// Runs the real function and writes the step if it is the outermost one.
#define STEP(call, name, a, b, c, d)                  \
    do {                                              \
        bool outermost = begins(g);                   \
        depth += g == watched;                        \
        call;                                         \
        depth -= g == watched;                        \
        if (outermost) write_result(g, name, a, b, c, d); \
    } while (0)

int __real_tf_lose_life(game* g, int pid, int amount);
int __wrap_tf_lose_life(game* g, int pid, int amount);
int __wrap_tf_lose_life(game* g, int pid, int amount) {
    int lost;
    if (g == watched && arriving >= 0) {
        size_t length = strlen(tolls);
        snprintf(tolls + length, sizeof(tolls) - length, " %d %d %d", arriving, pid, amount);
        toll_count++;
    }
    STEP(lost = __real_tf_lose_life(g, pid, amount), "loseLife", pid, amount, lost, 0);
    return lost;
}

void __real_tf_heal(game* g, int pid, int amount);
void __wrap_tf_heal(game* g, int pid, int amount);
void __wrap_tf_heal(game* g, int pid, int amount) {
    STEP(__real_tf_heal(g, pid, amount), "heal", pid, amount, 0, 0);
}

void __real_tf_gain_defense(game* g, int pid, int amount);
void __wrap_tf_gain_defense(game* g, int pid, int amount);
void __wrap_tf_gain_defense(game* g, int pid, int amount) {
    STEP(__real_tf_gain_defense(g, pid, amount), "gainDefense", pid, amount, 0, 0);
}

void __real_tf_run_damage(game* g, tf_step step);
void __wrap_tf_run_damage(game* g, tf_step step);
void __wrap_tf_run_damage(game* g, tf_step step) {
    __real_tf_run_damage(g, step);
    if (g != watched) return;
    announced.open = true;
    announced.source = step.a;
    announced.target = step.player;
    announced.amount = step.b;
}

// What is missing from the damage that was announced has been taken off by the target.
void __real_tf_run_take_damage(game* g, tf_step step);
void __wrap_tf_run_take_damage(game* g, tf_step step);
void __wrap_tf_run_take_damage(game* g, tf_step step) {
    bool matches = announced.open && announced.source == step.a && announced.target == step.player;
    int reduction = announced.amount - g->incoming;
    if (g == watched) announced.open = false;
    STEP(__real_tf_run_take_damage(g, step), matches && reduction >= 0 ? "takeDamage" : "unexpectedDamage", step.a,
         step.player, announced.amount, reduction);
}

// The clean-up also discards cards, which may take life. Those are steps before this one.
void __real_tf_run_clean_up(game* g, tf_step step);
void __wrap_tf_run_clean_up(game* g, tf_step step);
void __wrap_tf_run_clean_up(game* g, tf_step step) {
    if (g == watched) catch_up(g);
    __real_tf_run_clean_up(g, step);
    if (g != watched) return;
    told[0] = tolls[0] = '\0';
    told_count = toll_count = 0;
    write_result(g, "cleanUp", step.player, 0, 0, 0);
}

void __real_tf_place(game* g, int pid, int cell);
void __wrap_tf_place(game* g, int pid, int cell);
void __wrap_tf_place(game* g, int pid, int cell) { STEP(__real_tf_place(g, pid, cell), "place", pid, cell, 0, 0); }

void __real_tf_move(game* g, int pid, int cell, tf_move_reason reason);
void __wrap_tf_move(game* g, int pid, int cell, tf_move_reason reason);
void __wrap_tf_move(game* g, int pid, int cell, tf_move_reason reason) {
    STEP(__real_tf_move(g, pid, cell, reason), reason == TF_FORCED ? "place" : reason == TF_BY_SKILL ? "glide" : "unexpectedMove",
         pid, cell, 0, 0);
}

void __real_tf_choose_move_direction(game* g, tf_step step, int32_t value);
void __wrap_tf_choose_move_direction(game* g, tf_step step, int32_t value);
void __wrap_tf_choose_move_direction(game* g, tf_step step, int32_t value) {
    STEP(__real_tf_choose_move_direction(g, step, value), "move", step.player, value, step.a, 0);
}

void __real_tf_knock_back(game* g, int pid, int cells);
void __wrap_tf_knock_back(game* g, int pid, int cells);
void __wrap_tf_knock_back(game* g, int pid, int cells) {
    STEP(__real_tf_knock_back(g, pid, cells), "knockBack", pid, cells, 0, 0);
}

void __real_tf_switch_lane(game* g, int team);
void __wrap_tf_switch_lane(game* g, int team);
void __wrap_tf_switch_lane(game* g, int team) { STEP(__real_tf_switch_lane(g, team), "switchLane", team, 0, 0, 0); }

void __real_tf_run_regroup(game* g, tf_step step);
void __wrap_tf_run_regroup(game* g, tf_step step);
void __wrap_tf_run_regroup(game* g, tf_step step) {
    STEP(__real_tf_run_regroup(g, step), "regroup", step.player, 0, 0, 0);
}

void __real_tf_face(game* g);
void __wrap_tf_face(game* g);
void __wrap_tf_face(game* g) { STEP(__real_tf_face(g), "face", 0, 0, 0, 0); }

// ---------------------------------------------------------------- what characters are told

// The engine finds the characters here. The effects that belong to movement and damage
// are written down and then passed on, also for characters that have none.
const character_ops* __wrap_tf_characters[TF_CHARACTER_COUNT];
extern const character_ops* const __real_tf_characters[TF_CHARACTER_COUNT];

static void hear(const game* g, const char* kind, int a, int b, int c) {
    if (g != watched) return;
    size_t length = strlen(told);
    snprintf(told + length, sizeof(told) - length, " %s %d %d %d", kind, a, b, c);
    told_count++;
}

#define REAL(g, me) __real_tf_characters[(g)->players[me].character]

static void hear_arrived(game* g, int me, int who) {
    hear(g, "1", me, who, 0);
    int before = arriving;
    if (g == watched) arriving = me;
    if (REAL(g, me)->arrived) REAL(g, me)->arrived(g, me, who);
    arriving = before;
}

static void hear_passed(game* g, int me, int mover, tf_move_reason reason) {
    hear(g, "2", me, mover, reason == TF_BY_ACTION);
    if (REAL(g, me)->passed) REAL(g, me)->passed(g, me, mover, reason);
}

static void hear_hurt(game* g, int me, int source, int lost) {
    hear(g, "3", me, source, lost);
    if (REAL(g, me)->hurt) REAL(g, me)->hurt(g, me, source, lost);
}

static void hear_defeated(game* g, int me) {
    hear(g, "4", me, 0, 0);
    if (REAL(g, me)->defeated) REAL(g, me)->defeated(g, me);
}

static void hear_enemy_defeated(game* g, int me, int enemy) {
    hear(g, "5", me, enemy, 0);
    if (REAL(g, me)->enemy_defeated) REAL(g, me)->enemy_defeated(g, me, enemy);
}

static void listen_to_characters(void) {
    for (int c = 0; c < TF_CHARACTER_COUNT; c++) {
        watched_ops[c] = *__real_tf_characters[c];
        watched_ops[c].arrived = hear_arrived;
        watched_ops[c].passed = hear_passed;
        watched_ops[c].hurt = hear_hurt;
        watched_ops[c].defeated = hear_defeated;
        watched_ops[c].enemy_defeated = hear_enemy_defeated;
        __wrap_tf_characters[c] = &watched_ops[c];
    }
}

// ---------------------------------------------------------------- complete games

enum { MAX_TURNS = 400, MAX_VALUES = 600, FUZZ = 3, FOCUS = 0, END_TURN = 10 };

static uint32_t next_random(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

static tf_setup random_setup(uint64_t* random, int players) {
    tf_setup setup = {.player_count = (uint8_t)players, .seed = *random};
    for (int pid = 0; pid < players; pid++) {
        bool used;
        do {
            setup.character[pid] = (uint8_t)next_random(random, TF_CHARACTER_COUNT);
            used = false;
            for (int other = 0; other < pid; other++) used |= setup.character[other] == setup.character[pid];
        } while (used);
    }
    return setup;
}

static void write_setup(const char* what, const tf_setup* setup, long number) {
    printf("# %s %ld: characters", what, number);
    for (int pid = 0; pid < setup->player_count; pid++) printf(" %d", setup->character[pid]);
    printf(", relics %d %d\n", setup->relics, setup->custom_relics);
}

// Everything from the first state on, which the reader derives by itself.
static void watch(const game* g) {
    watched = g;
    announced.open = false;
    printf("newGame %d 0 0 0 0", g->player_count);
    last = look(g);
    write_scene(&last);
    printf(" 0\n");
}

static void play(long number) {
    static game g, plan;
    int32_t legal[MAX_VALUES];
    uint64_t random = (uint64_t)number * 1000003 + 17;
    int who = (int)(number % 4), players = number / 4 % 2 ? 4 : 2, relics = (int)(number / 8 % 3);
    tf_setup setup = random_setup(&random, players);
    setup.relics = relics > 0;
    setup.custom_relics = relics > 1;
    write_setup("game", &setup, number);
    if (!tf_new_game(&g, &setup)) abort();
    watch(&g);
    while (!tf_is_over(&g) && g.turn_number <= MAX_TURNS) {
        if (tf_state(&g) == TF_MENU) {
            catch_up(&g);
            printf("menu %d 0 0 0 0\n", tf_actor(&g));
        }
        int count = tf_legal_values(&g, legal, MAX_VALUES);
        if (count == 0) abort();
        // Random play keeps on acting for a while, because it would never win by ending turns.
        int32_t choice = legal[next_random(&random, (uint32_t)count)];
        for (int again = 0; again < 4 && tf_state(&g) == TF_MENU && (choice == FOCUS || choice == END_TURN); again++)
            choice = legal[next_random(&random, (uint32_t)count)];
        if (who != FUZZ) {
            plan = g;
            choice = tf_bot_choose(&plan, (tf_bot_level)who, random);
        }
        if (!tf_apply(&g, choice)) abort();
    }
    catch_up(&g);
    printf(tf_is_over(&g) ? "over 0 0 0 0 0\n" : "# not finished\n");
    watched = NULL;
}

// ---------------------------------------------------------------- arranged states

static int between(uint64_t* random, int low, int high) {
    return low + (int)next_random(random, (uint32_t)(high - low + 1));
}

// Hands the state to the reader and has the rules about it answered.
static void show(game* g) {
    __real_tf_face(g);
    g->step_count = 0;
    watched = g;
    announced.open = false;
    last = look(g);
    printf("given 0 0 0 0 0");
    write_scene(&last);
    printf(" 0\n");
}

static void ask(const game* g) {
    printf("ask 0 0 0 0 0 ");
    EACH(pid, g) {
        for (int distance = -g->cells; distance <= g->cells; distance++) putchar('0' + tf_can_move_by(g, pid, distance));
        for (int range = 0; range < g->cells; range++) putchar('0' + tf_in_range(g, pid, range));
        EACH(other, g) {
            if (other == pid) continue;
            putchar('0' + tf_can_stand_beside(g, pid, other, -1));
            putchar('0' + tf_can_stand_beside(g, pid, other, 1));
        }
        putchar('0' + tf_can_switch_lane(g, pid));
    }
    putchar('0' + tf_must_regroup(g));
    putchar('\n');
}

// Any state that the rules allow, with the effects that take part in movement and damage.
static void arrange(game* g, uint64_t* random) {
    bool someone[2] = {false, false};
    g->last_fallen = -1;
    EACH(pid, g) {
        player* p = &g->players[pid];
        bool alive = g->player_count == 2 || (pid >= 2 && !someone[pid % 2]) || between(random, 0, 3) > 0;
        someone[pid % 2] |= alive;
        if (between(random, 0, 4) == 0) p->max_life = 18;
        p->max_defense = (uint8_t)(p->max_defense + between(random, 0, 3));
        p->life = (uint8_t)(!alive ? 0 : between(random, 0, 2) ? between(random, 1, p->max_life) : between(random, 1, 4));
        p->defense = (uint8_t)between(random, 0, p->max_defense);
        p->ultimate_taken = p->life <= p->ultimate_gate || between(random, 0, 1);
        if (!alive) g->last_fallen = (int8_t)pid;
        p->kaguya.untouchable = p->character == TF_KAGUYA && between(random, 0, 1);
        if (p->character != TF_MERMAID) continue;
        p->mermaid.tentacle_count = (uint8_t)between(random, 0, TF_MAX_TENTACLES);
        for (int i = 0; i < p->mermaid.tentacle_count; i++)
            p->mermaid.tentacle[i] = (uint8_t)between(random, 0, g->cells - 1);
        p->mermaid.carried = (uint8_t)between(random, 0, 2);
        tf_push(&p->metamorphosis, CARD_MERMAID_ULTIMATE_3);
    }
    if (g->player_count > 2)
        for (int team = 0; team < 2; team++) {
            int lane = between(random, 0, 1);
            g->players[team].lane = (uint8_t)lane;
            g->players[team + 2].lane = (uint8_t)(1 - lane);
        }
    EACH(pid, g) {
        player* p = &g->players[pid];
        bool taken;
        do {
            p->cell = (uint8_t)between(random, 0, g->cells - 1);
            taken = false;
            for (int other = 0; other < pid; other++)
                taken |= p->life > 0 && g->players[other].life > 0 && tf_same_lane(g, pid, other) &&
                         g->players[other].cell == p->cell;
        } while (taken);
    }
}

static void damage(game* g, uint64_t* random, int source, int target) {
    __wrap_tf_run_damage(g, (tf_step){TF_DO_DAMAGE, (int8_t)target, (int16_t)source, (int16_t)between(random, 0, 12), 0});
    if (tf_opposes(g, source, target))
        g->incoming = (int16_t)(g->incoming - between(random, 0, 1) * between(random, 0, 6));
    __wrap_tf_run_take_damage(g, (tf_step){TF_DO_TAKE_DAMAGE, (int8_t)target, (int16_t)source, 0, 0});
}

static void do_something(game* g, uint64_t* random) {
    int pid = between(random, 0, g->player_count - 1), amount = between(random, 0, 1) ? between(random, 0, 45) : between(random, 0, 5);
    int distance = between(random, -g->cells, g->cells), alive = g->players[pid].life > 0;
    tf_step step = {.player = (int8_t)pid, .a = (int16_t)abs(distance)};
    switch (between(random, 0, 10)) {
        case 0: tf_lose_life(g, pid, amount - 2); break;
        case 1: tf_heal(g, pid, amount); break;
        case 2: tf_gain_defense(g, pid, amount); break;
        case 3: damage(g, random, between(random, 0, g->player_count - 1), pid); break;
        case 4: if (alive) damage(g, random, pid, tf_enemy(g, pid)); break;
        case 5: if (alive) __wrap_tf_choose_move_direction(g, step, between(random, 0, 1) ? 1 : -1); break;
        case 6:
            if (tf_can_move_by(g, pid, distance)) tf_move(g, pid, g->players[pid].cell + distance, TF_BY_SKILL);
            break;
        case 7:
            if (tf_can_move_by(g, pid, distance)) tf_place(g, pid, g->players[pid].cell + distance);
            else if (!tf_is_cell(g, g->players[pid].cell + distance)) tf_place(g, pid, g->players[pid].cell + distance);
            break;
        case 8: if (alive && tf_same_lane(g, pid, tf_enemy(g, pid))) tf_knock_back(g, pid, abs(distance)); break;
        case 9: if (alive && tf_can_switch_lane(g, pid)) tf_switch_lane(g, g->players[pid].team); break;
        default: tf_run_clean_up(g, step); break;
    }
    if (g->winner >= 0) return;
    g->step_count = 0;
    tf_face(g);
    if (!tf_must_regroup(g)) return;
    int goes = 0;
    while (g->players[goes].life == 0 || g->players[goes].team != g->players[g->last_fallen].team) goes++;
    tf_run_regroup(g, (tf_step){.kind = TF_DO_REGROUP, .player = (int8_t)goes});
}

static void try_arranged(long number) {
    static game g;
    uint64_t random = (uint64_t)number * 7919 + 5;
    tf_setup setup = random_setup(&random, number % 4 ? 4 : 2);
    write_setup("arranged state", &setup, number);
    if (!tf_new_game(&g, &setup)) abort();
    arrange(&g, &random);
    show(&g);
    ask(&g);
    for (int i = 0; i < 12 && g.winner < 0; i++) do_something(&g, &random);
    watched = NULL;
}

// A duel has so few placements that every move from every one of them can be tried.
static void try_every_placement(void) {
    static game start, g;
    tf_setup setup = {.player_count = 2, .character = {TF_DOROTHY, TF_LITTLE_RED_HOOD}};
    write_setup("every placement", &setup, 0);
    if (!tf_new_game(&start, &setup)) abort();
    for (int place = 0; place < start.cells * start.cells; place++) {
        start.players[0].cell = (uint8_t)(place / start.cells);
        start.players[1].cell = (uint8_t)(place % start.cells);
        if (start.players[0].cell == start.players[1].cell) continue;
        g = start;
        show(&g);
        ask(&g);
        for (int distance = 0; distance <= start.cells + 1; distance++)
            for (int way = 0; way < 3; way++) {
                g = start;
                show(&g);
                if (way == 2) tf_knock_back(&g, 0, distance);
                else __wrap_tf_choose_move_direction(&g, (tf_step){.player = 0, .a = (int16_t)distance}, way ? 1 : -1);
            }
    }
    watched = NULL;
}

int main(int argc, char** argv) {
    if (argc != 5) {
        fprintf(stderr, "trace FIRST_GAME GAMES FIRST_STATE STATES\n");
        return 2;
    }
    long numbers[4];
    for (int i = 0; i < 4; i++) numbers[i] = strtol(argv[i + 1], NULL, 10);
    listen_to_characters();
    if (numbers[0] == 0) try_every_placement();
    for (long i = 0; i < numbers[1]; i++) play(numbers[0] + i);
    for (long i = 0; i < numbers[3]; i++) try_arranged(numbers[2] + i);
    printf("end 0 0 0 0 0\n");
    return ferror(stdout) || fflush(stdout) ? 1 : 0;
}
