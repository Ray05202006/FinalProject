#include "dump.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char* out;
    size_t cap, length;
} writer;

static void put(writer* w, const char* format, ...) __attribute__((format(printf, 2, 3)));
static void put(writer* w, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int n = vsnprintf(w->out + w->length, w->cap - w->length, format, args);
    va_end(args);
    if (n > 0 && w->length + (size_t)n < w->cap) w->length += (size_t)n;
}

static void put_pile(writer* w, const char* name, const tf_pile* pile) {
    if (pile->size == 0) return;
    put(w, " %s=", name);
    for (int i = 0; i < pile->size; i++) put(w, i ? ",%d" : "%d", pile->at[i]);
}

static void put_player(writer* w, const game* g, int pid) {
    const player* p = &g->players[pid];
    char status[256];
    if (g->player_count > 2) put(w, "  lane=%d", p->lane);
    put(w, "  p%d %s life=%d/%d def=%d/%d energy=%d cell=%d", pid, tf_character_name(p->character), p->life,
        p->max_life, p->defense, p->max_defense, p->energy, p->cell);
    tf_character_status(g, pid, status, sizeof(status));
    if (status[0]) put(w, " (%s)", status);
    put(w, "\n   ");
    put_pile(w, "hand", &p->hand);
    put_pile(w, "deck", &p->deck);
    put_pile(w, "discard", &p->discard);
    put_pile(w, "play", &p->play);
    for (int i = 0; i < p->lasting_count; i++)
        put(w, " lasting=%d,%d,%d", p->lasting[i].card, p->lasting[i].paid, p->lasting[i].o);
    put_pile(w, "meta", &p->metamorphosis);
    put_pile(w, "ultimates", &p->ultimates);
    put(w, " skills=%d,%d,%d\n", p->skills[0].size, p->skills[1].size, p->skills[2].size);
}

size_t dump_game(const game* g, char* out, size_t cap) {
    writer w = {out, cap, 0};
    out[0] = '\0';
    put(&w, "turn=%d player=%d supply=", g->turn_number, g->turn_player);
    for (int card = 1; card <= TF_BASIC_CARDS; card++) put(&w, card > 1 ? ",%d" : "%d", g->supply[card]);
    put_pile(&w, "removed", &g->removed);
    put_pile(&w, "revealed", &g->revealed);
    put_pile(&w, "shown", &g->shown);
    if (g->relics) {
        put(&w, " relics=");
        for (int cell = 0; cell < g->cells; cell++) put(&w, cell ? ",%d" : "%d", g->relic[cell]);
        put_pile(&w, "relicdeck", &g->relic_deck);
        put_pile(&w, "relicdiscard", &g->relic_discard);
    }
    put(&w, " rng=%016llx\n", (unsigned long long)g->rng);
    for (int pid = 0; pid < g->player_count; pid++) put_player(&w, g, pid);
    return w.length;
}

// ---------------------------------------------------------------- invariants

static void count_pile(const tf_pile* pile, int count[TF_CARD_COUNT]) {
    for (int i = 0; i < pile->size; i++) count[pile->at[i]]++;
}

void count_cards(const game* g, int count[TF_CARD_COUNT]) {
    memset(count, 0, sizeof(int) * TF_CARD_COUNT);
    for (int card = 1; card <= TF_BASIC_CARDS; card++) count[card] += g->supply[card];
    count_pile(&g->removed, count);
    count_pile(&g->revealed, count);
    count_pile(&g->relic_deck, count);
    count_pile(&g->relic_discard, count);
    for (int cell = 0; cell < g->cells; cell++) count[g->relic[cell]]++;
    for (int pid = 0; pid < g->player_count; pid++) {
        const player* p = &g->players[pid];
        const tf_pile* piles[] = {&p->hand,          &p->deck,      &p->discard,   &p->play,      &p->snow_white.poison,
                                  &p->metamorphosis, &p->ultimates, &p->skills[0], &p->skills[1], &p->skills[2]};
        for (size_t i = 0; i < sizeof(piles) / sizeof(piles[0]); i++) count_pile(piles[i], count);
        for (int i = 0; i < p->lasting_count; i++) {
            count[p->lasting[i].card]++;
            count[p->lasting[i].paid]++;
        }
        for (int slot = 0; slot < TF_CACHES; slot++) count[p->red_hood.cache[slot]]++;
        count[CARD_MATCH] += p->match_girl.matches;
    }
    count[TF_NO_CARD] = 0;
}

static bool must_meet(const game* g) {
    int living = 0;
    for (int pid = 0; pid < g->player_count; pid++) living += g->players[pid].life > 0;
    int actor = tf_actor(g);
    return living == 2 && !tf_same_lane(g, actor, tf_enemy(g, actor));
}

const char* broken_invariant(const game* g, const int initial[TF_CARD_COUNT]) {
    static char text[160];
    int count[TF_CARD_COUNT];
    count_cards(g, count);
    for (int card = 1; card < TF_CARD_COUNT; card++) {
        if (count[card] == initial[card]) continue;
        snprintf(text, sizeof(text), "%d copies of card %d, started with %d", count[card], card, initial[card]);
        return text;
    }
    for (int pid = 0; pid < g->player_count; pid++) {
        const player* p = &g->players[pid];
        const char* wrong = p->life > p->max_life             ? "life above its maximum"
                            : p->defense > p->max_defense     ? "defense above its maximum"
                            : p->energy > TF_MAX_ENERGY       ? "energy above its maximum"
                            : p->cell >= g->cells             ? "a player off the board"
                            : p->mulan.ki > TF_MAX_KI         ? "too much ki"
                            : p->dorothy.combo > TF_MAX_COMBO ? "too many combo tokens"
                                                              : NULL;
        if (wrong) return wrong;
        for (int other = 0; other < pid; other++)
            if (p->life > 0 && g->players[other].life > 0 && p->lane == g->players[other].lane &&
                p->cell == g->players[other].cell)
                return "two players on one cell";
        const player* partner = &g->players[(pid + 2) % g->player_count];
        if (partner != p && p->life > 0 && partner->life > 0 && p->lane == partner->lane) return "partners in one lane";
    }
    if (!tf_is_over(g) && tf_state(g) == TF_MENU) {
        if (g->step_count != 1) return "steps left over behind the menu";
        if (g->revealed.size > 0) return "revealed cards left over";
        if (g->players[tf_enemy(g, tf_actor(g))].life == 0) return "facing a defeated player";
        if (must_meet(g)) return "the last two players are in different lanes";
        if (tf_actor(g) != g->turn_player) return "the menu belongs to the wrong player";
    }
    return NULL;
}
