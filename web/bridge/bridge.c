// The functions that the web page calls. The page sees the game only as JSON, so
// it knows neither the layout of the structs nor any rule.

#include <stdio.h>
#include <string.h>

#include "json.h"
#include "tf/bot.h"

#define EXPORT(name) __attribute__((export_name(#name))) name

enum { OUTPUT_SIZE = 1 << 19, LOG_SIZE = 1 << 16, MAX_VALUES = 600, GUESSES = 3 };

// The page plays one game at a time.
static game current;
static char output[OUTPUT_SIZE];
static char events[LOG_SIZE];
static size_t events_length;

#define CHOICE_NAME(NAME, name, choice, low, high, prompt) [TF_##NAME] = #choice,
static const char* const CHOICES[TF_DECISION_COUNT] = {TF_DECISIONS(CHOICE_NAME)};

static void write_event(void* context, const char* text) {
    (void)context;
    size_t length = strlen(text);
    if (events_length + length + 2 > sizeof(events)) return;
    memcpy(events + events_length, text, length);
    events_length += length;
    events[events_length++] = '\n';
    events[events_length] = '\0';
}

static const tf_listener LISTENER = {write_event, NULL};

// ---------------------------------------------------------------- the box

// Every card and character, which stay the same in every game.
const char* EXPORT(web_catalog)(void) {
    static game sample;
    json j;
    json_start(&j, output, sizeof(output));
    json_open(&j, NULL, '{');
    json_open(&j, "cards", '[');
    for (int card = 0; card < TF_CARD_COUNT; card++) {
        const tf_card_info* info = tf_info((tf_card)card);
        json_open(&j, NULL, '{');
        json_text(&j, "name", info->name);
        json_text(&j, "text", info->text);
        json_number(&j, "type", info->type);
        json_number(&j, "level", info->level);
        json_number(&j, "cost", info->cost);
        json_number(&j, "owner", info->owner == TF_NO_CHARACTER ? -1 : info->owner);
        json_close(&j, '}');
    }
    json_close(&j, ']');
    json_open(&j, "characters", '[');
    for (int c = 0; c < TF_CHARACTER_COUNT; c++) {
        tf_new_game(&sample, &(tf_setup){.player_count = 2, .character = {(uint8_t)c, (uint8_t)c}});
        const player* p = &sample.players[0];
        json_open(&j, NULL, '{');
        json_text(&j, "name", tf_character_name(c));
        json_number(&j, "life", p->max_life);
        json_number(&j, "defense", p->max_defense);
        json_number(&j, "gate", p->ultimate_gate);
        json_close(&j, '}');
    }
    json_close(&j, ']');
    json_number(&j, "rules", TF_RULES);
    json_close(&j, '}');
    return output;
}

// ---------------------------------------------------------------- playing

// rules: those with which the game began, see TF_RULES
bool EXPORT(web_start)(int players, int a, int b, int c, int d, bool relics, bool custom, uint32_t seed, int rules) {
    events_length = 0;
    events[0] = '\0';
    return tf_new_game(&current, &(tf_setup){.player_count = (uint8_t)players,
                                             .character = {(uint8_t)a, (uint8_t)b, (uint8_t)c, (uint8_t)d},
                                             .relics = relics,
                                             .custom_relics = custom,
                                             .rules = (uint8_t)rules,
                                             .seed = seed,
                                             .listener = &LISTENER});
}

bool EXPORT(web_choose)(int32_t value) { return tf_apply(&current, value); }

int32_t EXPORT(web_advise)(int level, uint32_t seed) { return tf_bot_choose(&current, (tf_bot_level)level, seed); }

// What the engine reported since the last call, one event in each row.
const char* EXPORT(web_events)(void) {
    memcpy(output, events, events_length + 1);
    events_length = 0;
    events[0] = '\0';
    return output;
}

// ---------------------------------------------------------------- what a choice does

// What everyone can see of a player and what a choice may change at once.
typedef struct {
    int life, defense, energy, cell, lane, tentacle[TF_MAX_TENTACLES];
} visible;

typedef struct {
    int known, wins, loses;
    int answered;  // an opponent decides in the viewer's turn, which may still change the result
    visible after[TF_MAX_PLAYERS];
} forecast;

static visible look_at(const player* p) {
    visible v = {p->life, p->defense, p->energy, p->cell, p->lane, {0}};
    for (int i = 0; i < p->mermaid.tentacle_count; i++) v.tentacle[i] = p->mermaid.tentacle[i] + 1;
    return v;
}

static forecast try_once(const game* g, int32_t value, int viewer, uint64_t seed) {
    static game copy;
    forecast f = {.known = true};
    copy = *g;
    tf_hide(&copy, viewer, seed);
    if (!tf_apply(&copy, value)) return (forecast){0};
    // A basic card does nothing until the player stops adding more of them.
    if (tf_state(g) == TF_PLAY_BASIC && value != 0 && !tf_is_over(&copy) && tf_state(&copy) == TF_PLAY_BASIC)
        tf_apply(&copy, 0);
    if (tf_is_over(&copy)) {
        f.wins = copy.winner == copy.players[viewer].team;
        f.loses = !f.wins;
    } else if (copy.turn_number != g->turn_number) {
        return (forecast){0};
    } else if (g->turn_number > 0) {
        f.answered = g->turn_player == viewer && copy.players[tf_actor(&copy)].team != copy.players[viewer].team;
    }
    for (int pid = 0; pid < g->player_count; pid++) f.after[pid] = look_at(&copy.players[pid]);
    return f;
}

// Tries the value on copies in which everything the viewer cannot see lies in
// different orders. Only a result that never differs is told, so a forecast
// neither gives a hidden card away nor promises what depends on luck.
static forecast foresee(const game* g, int32_t value, int viewer) {
    forecast first = try_once(g, value, viewer, 1);
    for (int guess = 2; guess <= GUESSES && first.known; guess++) {
        forecast other = try_once(g, value, viewer, (uint64_t)guess);
        if (memcmp(&first, &other, sizeof(first)) != 0) first.known = false;
    }
    return first;
}

static void write_change(json* j, const char* key, int before, int after) {
    if (before != after) json_number(j, key, after - before);
}

static void write_forecast(json* j, const game* g, const forecast* f) {
    if (f->wins || f->loses) json_text(j, "ends", f->wins ? "win" : "loss");
    json_flag(j, "answered", f->answered);
    json_open(j, "effects", '[');
    for (int pid = 0; pid < g->player_count; pid++) {
        visible before = look_at(&g->players[pid]), after = f->after[pid];
        if (memcmp(&before, &after, sizeof(before)) == 0) continue;
        json_open(j, NULL, '{');
        json_number(j, "pid", pid);
        write_change(j, "life", before.life, after.life);
        write_change(j, "defense", before.defense, after.defense);
        write_change(j, "energy", before.energy, after.energy);
        if (before.cell != after.cell) json_number(j, "cell", after.cell);
        if (before.lane != after.lane) json_number(j, "lane", after.lane);
        for (int i = 0; i < TF_MAX_TENTACLES; i++)
            if (before.tentacle[i] != after.tentacle[i] && after.tentacle[i]) json_number(j, "tentacle", after.tentacle[i] - 1);
        json_close(j, '}');
    }
    json_close(j, ']');
}

// Whose skill supply a number of tf_enemy_supply stands for. The basic cards belong to
// everyone, which is -1.
static void write_place(json* j, const game* g, int pid, int number) {
    int owner = -1, supply = number;
    for (int other = 0; number < 0 && other < g->player_count; other++)
        for (int own = TF_SUPPLY_FIRST; own < 0; own++)
            if (g->players[other].team != g->players[pid].team && tf_enemy_supply(other, own) == number) {
                owner = other;
                supply = own;
            }
    json_number(j, "owner", owner);
    json_number(j, "supply", supply);
}

// Whether the value has done nothing yet but ask the same player what to do it with. The
// instinct of Kaguya counts as used from here on, but the page sends the answer along with it.
static bool only_asks(const game* g, const game* next) {
    if (tf_is_over(next) || tf_actor(next) != tf_actor(g) || next->turn_number != g->turn_number) return false;
    if (tf_state(next) == TF_MENU || g->revealed.size != next->revealed.size) return false;
    for (int pid = 0; pid < g->player_count; pid++) {
        const player *p = &g->players[pid], *q = &next->players[pid];
        visible before = look_at(p), after = look_at(q);
        if (memcmp(&before, &after, sizeof(before)) != 0) return false;
        if (p->hand.size != q->hand.size || p->deck.size != q->deck.size || p->discard.size != q->discard.size) return false;
    }
    return true;
}

// The card that the current decision is about, when it is not the one in use.
static tf_card subject(const game* g) {
    const tf_step* step = &g->steps[g->step_count - 1];
    switch (tf_state(g)) {
        case TF_APPLY_EFFECT: return (tf_card)step->a;
        case TF_BURY_POISON: return CARD_SNOW_WHITE_META_DEFENSE;
        case TF_PAY_BASIC: return g->players[step->player].hand.at[step->a];
        case TF_KEEP_REVEALED: return g->revealed.size > 0 ? g->revealed.at[g->revealed.size - 1] : TF_NO_CARD;
        default: return TF_NO_CARD;
    }
}

// What the player has to know besides the card: how often they may still choose and have
// already chosen, which new card an effect of Alice takes, whose deck the revealed cards
// come from, where the relic lies, or which token, tentacle or slot it is about.
static void write_details(json* j, const game* g) {
    const tf_step* step = &g->steps[g->step_count - 1];
    const tf_pile* discard = &g->players[step->player].discard;
    switch (tf_state(g)) {
        case TF_REMOVE_BASIC:
            json_number(j, "left", step->b);
            json_number(j, "done", step->c);
            break;
        case TF_SWAP_BASIC:
            json_number(j, "left", step->a);
            json_number(j, "done", step->b);
            break;
        case TF_GAIN_BASIC: json_number(j, "left", step->b); break;
        case TF_APPLY_EFFECT:
            if (step->a == CARD_ALICE_META_ATTACK || step->a == CARD_ALICE_META_DEFENSE)
                json_number(j, "gained", discard->at[discard->size - 1]);
            break;
        case TF_KEEP_REVEALED: json_number(j, "owner", step->a); break;
        case TF_USE_RELIC: json_number(j, "cell", step->a); break;
        case TF_PLACE_TOKEN: json_number(j, "token", step->a); break;
        case TF_MOVE_TENTACLE: json_number(j, "tentacle", step->b); break;
        case TF_STORE_CARD: json_number(j, "slot", step->a); break;
        default: break;
    }
}

enum { MAX_DEPTH = 3 };

// Decisions that only pick what the next one is about.
static bool leads_on(int state) {
    return state == TF_MENU || state == TF_PICK_RELIC || state == TF_PICK_TENTACLE || state == TF_MOVE_TOKEN ||
           state == TF_USE_METAMORPHOSIS;
}

// An action of the menu comes with what the engine would ask next, so that the player can
// begin with the card, and a token or tentacle can be carried straight to its new place.
// `depth` counts the actions that lead here.
static void write_options(json* j, const game* g, int depth) {
    static game following[MAX_DEPTH];
    static int32_t found[MAX_DEPTH + 1][MAX_VALUES];
    int32_t* values = found[depth];
    int count = tf_legal_values(g, values, MAX_VALUES);
    int state = tf_state(g);
    json_open(j, "options", '[');
    for (int i = 0; i < count; i++) {
        char label[256];
        forecast f = foresee(g, values[i], tf_actor(g));
        tf_describe(g, values[i], label, sizeof(label));
        json_open(j, NULL, '{');
        json_number(j, "value", values[i]);
        json_text(j, "label", label);
        json_number(j, "card", tf_value_card(g, values[i]));
        if (state == TF_PLACE_TOKEN || state == TF_ERASE_SUPPLY) write_place(j, g, tf_actor(g), values[i]);
        if ((state == TF_FLIP_TOKEN || state == TF_MOVE_TOKEN) && values[i] > 0)
            write_place(j, g, tf_actor(g), g->players[tf_actor(g)].scheherazade.token_at[values[i] - 1]);
        if (f.known) write_forecast(j, g, &f);
        if (depth < MAX_DEPTH && leads_on(state)) {
            game* next = &following[depth];
            *next = *g;
            next->listener = NULL;
            if (tf_apply(next, values[i]) && only_asks(g, next)) {
                json_open(j, "then", '{');
                json_text(j, "state", tf_state_name(tf_state(next)));
                json_text(j, "choice", CHOICES[tf_state(next)]);
                write_details(j, next);
                write_options(j, next, depth + 1);
                json_close(j, '}');
            }
        }
        json_close(j, '}');
    }
    json_close(j, ']');
}

// ---------------------------------------------------------------- the table

static void write_supplies(json* j, const char* key, const game* g, int pid, int first, int last) {
    json_open(j, key, '[');
    for (int supply = first; supply <= last; supply++) {
        json_open(j, NULL, '{');
        json_number(j, "supply", supply);
        json_text(j, "name", tf_supply_name(supply));
        json_number(j, "card", tf_supply_top(g, pid, supply));
        json_number(j, "left", tf_supply_left(g, pid, supply));
        json_number(j, "cost", tf_supply_cost(g, pid, supply));
        json_close(j, '}');
    }
    json_close(j, ']');
}

// The cards that Little Red Hood can store something on, in the order of their slots.
// `meta` is the place of such a card among the metamorphosis cards.
static void write_caches(json* j, const player* p) {
    json_open(j, "caches", '[');
    for (int i = 0, slot = 0; i < p->metamorphosis.size; i++) {
        if (p->metamorphosis.at[i] != CARD_LITTLE_RED_HOOD_META_LAST) continue;
        tf_card card = p->red_hood.cache[slot];
        json_open(j, NULL, '{');
        json_number(j, "meta", i);
        json_number(j, "card", card);
        json_flag(j, "fresh", card != TF_NO_CARD && p->red_hood.filled[slot]);
        json_close(j, '}');
        slot++;
    }
    json_close(j, ']');
}

// The instinct of Kaguya, once it is unlocked: its place among the metamorphosis cards, and
// whether she has used it in this turn.
static void write_instinct(json* j, const player* p) {
    for (int i = 0; i < p->metamorphosis.size; i++) {
        if (p->metamorphosis.at[i] != CARD_KAGUYA_META_MOVE) continue;
        json_open(j, "instinct", '{');
        json_number(j, "meta", i);
        json_flag(j, "used", p->kaguya.instinct_used);
        json_close(j, '}');
        return;
    }
}

static void write_player(json* j, const game* g, int pid, int viewer) {
    const player* p = &g->players[pid];
    char status[256] = "";
    // Her status only tells what `caches` holds.
    if (p->character != TF_LITTLE_RED_HOOD) tf_character_status(g, pid, status, sizeof(status));
    json_open(j, NULL, '{');
    json_number(j, "character", p->character);
    json_number(j, "team", p->team);
    json_number(j, "lane", p->lane);
    json_number(j, "cell", p->cell);
    json_number(j, "life", p->life);
    json_number(j, "maxLife", p->max_life);
    json_number(j, "defense", p->defense);
    json_number(j, "maxDefense", p->max_defense);
    json_number(j, "energy", p->energy);
    json_number(j, "gate", p->ultimate_gate);
    json_flag(j, "ultimateTaken", p->ultimate_taken);
    json_text(j, "status", status);
    json_number(j, "handSize", p->hand.size);
    json_number(j, "deckSize", p->deck.size);
    if (pid == viewer) {
        json_pile(j, "hand", &p->hand);
        json_pile(j, "ultimates", &p->ultimates);
    }
    json_pile(j, "discard", &p->discard);
    json_pile(j, "play", &p->play);
    json_pile(j, "metamorphosis", &p->metamorphosis);
    write_caches(j, p);
    write_instinct(j, p);
    json_open(j, "lasting", '[');
    for (int i = 0; i < p->lasting_count; i++) json_number(j, NULL, p->lasting[i].card);
    json_close(j, ']');
    json_open(j, "tentacles", '[');
    for (int i = 0; i < p->mermaid.tentacle_count; i++) json_number(j, NULL, p->mermaid.tentacle[i]);
    json_close(j, ']');
    json_open(j, "tokens", '[');
    for (int i = 0; i < p->scheherazade.token_count; i++) {
        if (p->scheherazade.token_at[i] == 0) continue;
        json_open(j, NULL, '{');
        json_number(j, "token", i);
        write_place(j, g, pid, p->scheherazade.token_at[i]);
        json_flag(j, "red", p->scheherazade.token_red[i]);
        json_close(j, '}');
    }
    json_close(j, ']');
    write_supplies(j, "skills", g, pid, TF_SUPPLY_FIRST, -1);
    json_close(j, '}');
}

static void write_decision(json* j, const game* g) {
    json_open(j, "decision", '{');
    json_text(j, "state", tf_state_name(tf_state(g)));
    json_text(j, "choice", CHOICES[tf_state(g)]);
    json_text(j, "prompt", tf_prompt(g));
    json_number(j, "subject", subject(g));
    json_flag(j, "started", tf_state(g) == TF_PLAY_BASIC && g->steps[g->step_count - 1].a > 0);
    write_details(j, g);
    write_options(j, g, 0);
    json_close(j, '}');
}

static void write_use(json* j, const game* g) {
    const tf_use* use = &g->use;
    bool running = false;
    for (int i = 0; i < g->step_count; i++) running |= g->steps[i].kind == TF_DO_USE_DONE;
    json_open(j, "use", '{');
    json_flag(j, "running", running);
    json_number(j, "kind", use->kind);
    json_number(j, "player", use->player);
    json_number(j, "slot", use->slot);
    json_number(j, "card", use->card);
    json_number(j, "o", use->o);
    json_close(j, '}');
}

// The game as the viewer may see it. The decision is part of it only when the
// viewer has to make it.
const char* EXPORT(web_view)(int viewer) {
    const game* g = &current;
    json j;
    json_start(&j, output, sizeof(output));
    json_open(&j, NULL, '{');
    json_number(&j, "turn", g->turn_number);
    json_number(&j, "turnPlayer", g->turn_player);
    json_number(&j, "actor", tf_actor(g));
    json_flag(&j, "over", tf_is_over(g));
    json_number(&j, "winner", g->winner);
    json_number(&j, "cells", g->cells);
    json_number(&j, "incoming", g->incoming);
    write_use(&j, g);
    if (g->relics) {
        json_open(&j, "relics", '[');
        for (int cell = 0; cell < g->cells; cell++) json_number(&j, NULL, g->relic[cell]);
        json_close(&j, ']');
        json_flag(&j, "relicUsed", g->relic_used);
    }
    json_pile(&j, "revealed", &g->revealed);
    json_pile(&j, "shown", &g->shown);
    write_supplies(&j, "basics", g, viewer, 1, TF_SUPPLY_LAST);
    json_open(&j, "players", '[');
    for (int pid = 0; pid < g->player_count; pid++) write_player(&j, g, pid, viewer);
    json_close(&j, ']');
    if (!tf_is_over(g) && tf_actor(g) == viewer) write_decision(&j, g);
    json_close(&j, '}');
    return output;
}
