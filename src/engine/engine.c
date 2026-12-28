#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules.h"

typedef struct {
    const char* name;
    const char* prompt;
    uint8_t choice;
    int16_t low, high;
} step_definition;

#define DEFINE_DECISION(NAME, name, choice, low, high, prompt) \
    [TF_##NAME] = {#NAME, prompt, TF_CHOICE_##choice, low, high},
#define DEFINE_AUTOMATIC(NAME, name) [TF_DO_##NAME] = {#NAME, "", 0, 0, 0},

static const step_definition STEPS[TF_STEP_COUNT] = {TF_DECISIONS(DEFINE_DECISION) TF_AUTOMATIC(DEFINE_AUTOMATIC)};

void tf_write_log(game* g, const char* format, ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g->listener->write(g->listener->context, text);
}

static inline tf_step current_step(const game* g) {
    tf_packed_step top;
    memcpy(&top.whole, &g->steps[g->step_count - 1], sizeof(top.whole));
    return top.step;
}

// ---------------------------------------------------------------- the functions of a step

// Every step goes through these, so they become part of their callers.
#define DISPATCH static inline __attribute__((always_inline))

DISPATCH bool is_legal(const game* g, tf_step step, int32_t value) {
    switch (step.kind) {
#define LEGAL(NAME, name, choice, low, high, prompt) \
    case TF_##NAME: return value >= (low) && value <= (high) && tf_legal_##name(g, step, value);
        TF_DECISIONS(LEGAL)
        default: return false;
    }
}

DISPATCH void choose(game* g, tf_step step, int32_t value) {
    switch (step.kind) {
#define CHOOSE(NAME, name, choice, low, high, prompt) \
    case TF_##NAME: tf_choose_##name(g, step, value); break;
        TF_DECISIONS(CHOOSE)
        default: break;
    }
}

DISPATCH void run(game* g, tf_step step) {
    switch (step.kind) {
#define RUN(NAME, name) \
    case TF_DO_##NAME: tf_run_##name(g, step); break;
        TF_AUTOMATIC(RUN)
        default: break;
    }
}

// Values that stand for a card or a cell are only worth asking about when there
// is one with that number.
static inline int highest(const game* g, int pid, enum tf_choice choice, int high) {
    const player* p = &g->players[pid];
    switch (choice) {
        case TF_CHOICE_CARD:
        case TF_CHOICE_BASIC: return tf_min(high, p->hand.size);
        case TF_CHOICE_ENEMY_DISCARD: return tf_min(high, g->players[tf_enemy(g, pid)].discard.size);
        case TF_CHOICE_OWN_DISCARD: return tf_min(high, p->discard.size);
        case TF_CHOICE_ULTIMATE: return tf_min(high, p->ultimates.size);
        case TF_CHOICE_METAMORPHOSIS: return tf_min(high, p->metamorphosis.size);
        case TF_CHOICE_SHOWN: return tf_min(high, g->shown.size);
        case TF_CHOICE_REVEALED: return tf_min(high, g->revealed.size);
        case TF_CHOICE_RELIC:
        case TF_CHOICE_CELL: return tf_min(high, g->cells);
        default: return high;
    }
}

static inline int lowest(const game* g, int pid, enum tf_choice choice, int low) {
    return choice == TF_CHOICE_CARD ? tf_max(low, -g->players[pid].discard.size) : low;
}

static int list_one_by_one(const game* g, tf_step step, int32_t* out, int cap) {
    int count = 0;
    switch (step.kind) {
#define LIST(NAME, name, choice, low, high, prompt)                                               \
    case TF_##NAME: {                                                                             \
        int32_t value = lowest(g, step.player, TF_CHOICE_##choice, low);                          \
        for (int last = highest(g, step.player, TF_CHOICE_##choice, high); value <= last && count < cap; value++) \
            if (tf_legal_##name(g, step, value)) out[count++] = value;                            \
        return count;                                                                             \
    }
        TF_DECISIONS(LIST)
        default: return 0;
    }
}

// All legal values, or an empty set when they have to be asked for one by one.
DISPATCH tf_set legal_set(const game* g, tf_step step) {
    if (g->players[step.player].hand.size > TF_SET_CARDS) return 0;
    switch (step.kind) {
#define FIND_SET(NAME, name) \
    case TF_##NAME: return tf_legal_set_##name(g, step);
        TF_SET_DECISIONS(FIND_SET)
        default: return 0;
    }
}

// The same for the other decisions, by asking for every value. Empty as well when the
// values do not find room in a set.
static tf_set ask_for_set(const game* g, tf_step step) {
    tf_set legal = 0;
    switch (step.kind) {
#define ASK_FOR_SET(NAME, name, choice, low, high, prompt)                                       \
    case TF_##NAME: {                                                                            \
        int32_t first = lowest(g, step.player, TF_CHOICE_##choice, low);                         \
        int32_t last = highest(g, step.player, TF_CHOICE_##choice, high);                        \
        if (first < TF_SET_FIRST || last > TF_SET_CARDS) return 0;                               \
        for (int32_t value = first; value <= last; value++)                                      \
            legal |= tf_set_of(tf_legal_##name(g, step, value), value);                          \
        return legal;                                                                            \
    }
        TF_DECISIONS(ASK_FOR_SET)
        default: return 0;
    }
}

static int list_legal(const game* g, tf_step step, int32_t* out, int cap) {
    tf_set legal = legal_set(g, step);
    if (!legal) legal = ask_for_set(g, step);
    if (!legal) return list_one_by_one(g, step, out, cap);
    int count = 0;
    // Eight at a time, although there may be fewer, so that one round is nearly always enough.
    for (; legal && count + 8 <= cap; ) {
        int32_t* next = &out[count];
        for (int i = 0; i < 8; i++) {
            next[i] = __builtin_ctzll(legal | 1ULL << 63) + TF_SET_FIRST;
            count += legal != 0;
            legal &= legal - 1;
        }
    }
    for (; legal && count < cap; legal &= legal - 1) out[count++] = __builtin_ctzll(legal) + TF_SET_FIRST;
    return count;
}

// Handlers schedule steps in the order in which they should run, while the
// stack runs the last one first.
DISPATCH void reverse_from(game* g, int first) {
    uint64_t low, high;
    for (int last = g->step_count - 1; first < last; first++, last--) {
        memcpy(&low, &g->steps[first], sizeof(low));
        memcpy(&high, &g->steps[last], sizeof(high));
        memcpy(&g->steps[first], &high, sizeof(high));
        memcpy(&g->steps[last], &low, sizeof(low));
    }
}

DISPATCH void decide(game* g, tf_step step, int32_t value) {
    int first = --g->step_count;
    choose(g, step, value);
    reverse_from(g, first);
}

static bool ends_a_card(int kind) {
    return kind == TF_MENU || kind == TF_DO_END_TURN || kind == TF_DO_NEXT_TURN || kind == TF_DO_START_TURN;
}

// A defeated player neither decides nor does anything any more. Cards that this
// player was looking at go back where they came from.
static TF_RARE void skip_step(game* g) {
    tf_step step = g->steps[--g->step_count];
    if (step.kind != TF_KEEP_REVEALED && step.kind != TF_STACK_REVEALED) return;
    while (g->revealed.size > 0) tf_push(&g->players[step.a].deck, tf_take_top(&g->revealed));
}

// Where the last two players do not meet, one of them has to change lanes first.
static TF_RARE bool regroups(game* g) {
    tf_face(g);
    if (!tf_must_regroup(g)) return false;
    int fallen = g->players[g->last_fallen].team, pid = 0;
    while (g->players[pid].team != fallen || g->players[pid].life == 0) pid++;
    tf_then(g, TF_DO_REGROUP, pid, 0, 0, 0);
    return true;
}

// Once somebody is defeated and the game goes on, some steps are left out and others
// come first. Returns whether that has changed which step is next.
static inline bool replaces_step(game* g, tf_step step) {
    if (g->players[step.player].life == 0 && step.kind != TF_DO_NEXT_TURN) {
        skip_step(g);
        return true;
    }
    return ends_a_card(step.kind) && g->faced != tf_alive(g) && regroups(g);
}

// Decisions that leave a choice wherever they are scheduled, so that nobody has to look
// for a second legal value: moves go both ways, and the others are only offered when
// something can be done, next to the way back. The menu always waits, because only its
// player may end a turn.
static inline bool always_waits(tf_step step) {
    switch (step.kind) {
        case TF_MENU:
        case TF_FOCUS:
        case TF_MOVE_DIRECTION:
        case TF_CHOOSE_SKILL:
        case TF_PAY_BASIC:
        case TF_CHOOSE_ULTIMATE:
        case TF_BUY:
        case TF_USE_POISON:
        case TF_USE_METAMORPHOSIS:
        case TF_SWITCH_LANE:
        case TF_USE_RELIC:
        case TF_TENTACLE_FUEL: return true;
        case TF_PLAY_BASIC: return step.a == 0;
        default: return false;
    }
}

// Runs automatic steps, and decisions that leave no choice, until a player has
// to decide.
// Returns the legal values of the decision where they are known already.
DISPATCH tf_set settle(game* g) {
    while (g->winner < 0) {
        // Nothing is left when the player whose turn it was is defeated.
        if (g->step_count == 0) tf_then(g, TF_DO_NEXT_TURN, g->turn_player, 0, 0, 0);
        tf_step step = current_step(g);
        if (g->player_count > 2 && replaces_step(g, step)) continue;
        if (step.kind >= TF_DECISION_COUNT) {
            int first = --g->step_count;
            run(g, step);
            reverse_from(g, first);
            continue;
        }
        if (always_waits(step)) return 0;
        tf_set legal = legal_set(g, step);
        if (!legal) legal = ask_for_set(g, step);
        if (legal & (legal - 1)) return legal;
        int32_t values[2];
        int count = legal ? 1 : list_one_by_one(g, step, values, 2);
        if (count > 1) return 0;
        if (legal) values[0] = __builtin_ctzll(legal) + TF_SET_FIRST;
        if (count == 1) decide(g, step, values[0]);
        else g->step_count--;
    }
    g->step_count = 0;
    return 0;
}

static void deal(game* g, int pid) {
    player* p = &g->players[pid];
    const tf_character_cards* cards = &tf_cards_of[p->character];
    // From the bottom: the last metamorphosis card, level 3, the first
    // metamorphosis card, level 2. Level 1 starts in the deck.
    for (int slot = 0; slot < TF_SLOT_COUNT; slot++) {
        tf_pile* supply = &p->skills[slot];
        tf_push(supply, cards->last_meta[slot]);
        for (int i = 0; i < 3; i++) tf_push(supply, cards->skill[slot][2]);
        tf_push(supply, cards->first_meta[slot]);
        for (int i = 0; i < 2; i++) tf_push(supply, cards->skill[slot][1]);

        tf_card basic = (tf_card)(CARD_ATTACK_1 + slot * 3);
        tf_push(&p->deck, cards->skill[slot][0]);
        for (int i = 0; i < 3; i++) tf_push(&p->deck, basic);
        g->supply[basic] = (uint8_t)(g->supply[basic] - 3);
    }
    for (int i = 0; i < 3; i++) tf_push(&p->ultimates, cards->ultimate[i]);
}

bool tf_new_game(game* g, const tf_setup* setup) {
    if (setup->rules > TF_RULES) return false;
    if (setup->player_count != 2 && setup->player_count != 4) return false;
    for (int pid = 0; pid < setup->player_count; pid++) {
        if (setup->character[pid] >= TF_CHARACTER_COUNT) return false;
        for (int other = 0; other < pid && setup->player_count > 2; other++)
            if (setup->character[other] == setup->character[pid]) return false;
    }

    int cells = setup->player_count == 2 ? 9 : 11;
    if (setup->relics && tf_relic_count(setup->custom_relics) < cells) return false;

    memset(g, 0, sizeof(*g));
    g->rng = setup->seed;
    g->listener = setup->listener;
    g->rules = setup->rules ? setup->rules : TF_RULES;
    g->player_count = setup->player_count;
    g->cells = (uint8_t)cells;
    g->winner = g->last_fallen = -1;
    for (int card = 1; card <= TF_BASIC_CARDS; card++) g->supply[card] = g->player_count == 2 ? 12 : 18;
    int first = (int)tf_random(g, g->player_count);
    for (int seat = 0; seat < g->player_count; seat++) g->turn_order[seat] = (int8_t)((first + seat) % g->player_count);
    g->turn_player = g->turn_order[0];

    for (int pid = 0; pid < g->player_count; pid++) {
        const character_ops* ops = tf_characters[setup->character[pid]];
        player* p = &g->players[pid];
        p->character = setup->character[pid];
        p->team = (uint8_t)(pid % 2);
        p->lane = (uint8_t)(pid / 2);
        p->cell = (uint8_t)tf_starting_cell(g, p->team);
        p->foe = (int8_t)(pid ^ 1);
        p->life = p->max_life = ops->life;
        p->max_defense = ops->defense;
        p->ultimate_gate = ops->ultimate_gate;
    }
    tf_face(g);
    for (int pid = 0; pid < g->player_count; pid++) {
        g->match_blockers += tf_ops(g, pid)->blocks_matches != NULL;
        g->price_raisers += tf_ops(g, pid)->surcharged != NULL;
    }
    for (int pid = 0; pid < g->player_count; pid++) deal(g, pid);
    for (int pid = 0; pid < g->player_count; pid++)
        if (tf_ops(g, pid)->set_up) tf_ops(g, pid)->set_up(g, pid);
    if (setup->relics) tf_deal_relics(g, setup->custom_relics);
    for (int seat = 0; seat < g->player_count; seat++)
        tf_then(g, TF_DO_OPENING_HAND, g->turn_order[seat], seat == 0 ? 4 : 6, 0, 0);
    for (int seat = 0; seat < g->player_count; seat++) tf_then(g, TF_MULLIGAN, g->turn_order[seat], 0, 0, 0);
    tf_then(g, TF_DO_START_TURN, g->turn_player, 0, 0, 0);
    reverse_from(g, 0);
    settle(g);
    return true;
}

bool tf_is_over(const game* g) { return g->winner >= 0; }
enum tf_step_kind tf_state(const game* g) { return tf_is_over(g) ? TF_MENU : (enum tf_step_kind)current_step(g).kind; }
int tf_actor(const game* g) { return tf_is_over(g) ? g->turn_player : current_step(g).player; }

bool tf_is_legal(const game* g, int32_t value) { return !tf_is_over(g) && is_legal(g, current_step(g), value); }

int tf_legal_values(const game* g, int32_t* out, int cap) {
    return tf_is_over(g) ? 0 : list_legal(g, current_step(g), out, cap);
}

static tf_set apply(game* g, tf_step step, int32_t value) {
    decide(g, step, value);
    return settle(g);
}

bool tf_apply(game* g, int32_t value) {
    if (tf_is_over(g)) return false;
    tf_step step = current_step(g);
    if (!is_legal(g, step, value)) return false;
    apply(g, step, value);
    return true;
}

tf_set tf_advance(game* g, int32_t value) { return apply(g, current_step(g), value); }

tf_set tf_legal_set(const game* g) {
    if (tf_is_over(g)) return 0;
    tf_set legal = legal_set(g, current_step(g));
    return legal ? legal : ask_for_set(g, current_step(g));
}

const char* tf_state_name(int state) { return state >= 0 && state < TF_STEP_COUNT ? STEPS[state].name : "UNKNOWN"; }
const char* tf_prompt(const game* g) { return tf_is_over(g) ? "" : STEPS[current_step(g).kind].prompt; }

// ---------------------------------------------------------------- descriptions

static const char* const MENU_NAMES[] = {"專注", "攻擊", "防禦", "移動", "使用技能", "使用必殺",
                                         "購買", "蛻變牌", "角色行動", "棄掉中毒牌", "結束回合", "遺跡", "轉換軌道"};
static const char* const IDENTITY_NAMES[] = {"", "紅心皇后", "瘋帽子", "柴郡貓"};

const char* tf_supply_name(int supply) {
    static const char* const SKILLS[] = {"攻擊技能", "防禦技能", "移動技能"};
    return supply < 0 ? SKILLS[-supply - 1] : tf_info((tf_card)supply)->name;
}

tf_card tf_value_card(const game* g, int32_t value) {
    if (value == 0 || tf_is_over(g)) return TF_NO_CARD;
    tf_step step = current_step(g);
    const player* p = &g->players[step.player];
    const player* enemy = &g->players[tf_enemy(g, step.player)];
    int index = (value < 0 ? -value : value) - 1;
    if (step.kind == TF_APPLY_EFFECT) return (tf_card)step.a;
    if (step.kind == TF_MENU) return value == 11 ? g->relic[p->cell] : TF_NO_CARD;
    switch (STEPS[step.kind].choice) {
        case TF_CHOICE_CARD: return tf_card_at(p, value);
        case TF_CHOICE_CARD_KIND: return (tf_card)value;
        case TF_CHOICE_RELIC: return g->relic[index];
        case TF_CHOICE_BASIC: return value < 0 ? TF_NO_CARD : p->hand.at[index];
        case TF_CHOICE_ENEMY_DISCARD: return enemy->discard.at[index];
        case TF_CHOICE_OWN_DISCARD: return p->discard.at[index];
        case TF_CHOICE_ULTIMATE: return p->ultimates.at[index];
        case TF_CHOICE_METAMORPHOSIS: return p->metamorphosis.at[index];
        case TF_CHOICE_SHOWN: return g->shown.at[index];
        case TF_CHOICE_REVEALED: return g->revealed.at[index];
        case TF_CHOICE_POISON: return p->snow_white.poison.at[p->snow_white.poison.size - 1 - index];
        case TF_CHOICE_SUPPLY: return tf_supply_top(g, step.player, value);
        case TF_CHOICE_ENEMY_SUPPLY: return tf_enemy_supply_top(g, step.player, value);
        case TF_CHOICE_SKILL_SUPPLY: return tf_supply_top(g, step.player, -value);
        default: return TF_NO_CARD;
    }
}

// The two decisions that are left out remember where in the hand the card lies.
bool tf_same_outcome(const game* g, int32_t a, int32_t b) {
    int kind = tf_state(g), choice = STEPS[kind].choice;
    if (a == 0 || b != a + 1 || kind == TF_CHOOSE_SKILL || kind == TF_SHOW_CARD) return false;
    if (choice != TF_CHOICE_CARD && choice != TF_CHOICE_BASIC && choice != TF_CHOICE_OWN_DISCARD &&
        choice != TF_CHOICE_ENEMY_DISCARD) return false;
    return a > 0 ? tf_value_card(g, a) == tf_value_card(g, b) : choice == TF_CHOICE_CARD && b < 0 && tf_value_card(g, a) == tf_value_card(g, b);
}

static void describe_supply(const game* g, int pid, int supply, char* out, size_t cap) {
    tf_card top = tf_supply_top(g, pid, supply);
    int length = snprintf(out, cap, "%s", tf_supply_name(supply));
    if (supply < 0 && top) length += snprintf(out + length, cap - (size_t)length, "：%s", tf_info(top)->name);
    if (tf_state(g) == TF_BUY && (size_t)length < cap)
        snprintf(out + length, cap - (size_t)length, "（%d 能量，剩 %d 張）", tf_supply_cost(g, pid, supply),
                 tf_supply_left(g, pid, supply));
}

void tf_describe(const game* g, int32_t value, char* out, size_t cap) {
    tf_step step = current_step(g);
    const player* p = &g->players[step.player];
    int choice = STEPS[step.kind].choice, index = (value < 0 ? -value : value) - 1;
    const char* act_name = tf_ops(g, step.player)->act_name;
    if (choice == TF_CHOICE_MENU) {
        snprintf(out, cap, "%s", value == 8 && act_name ? act_name : MENU_NAMES[value]);
    } else if (choice == TF_CHOICE_YES_NO) {
        snprintf(out, cap, "%s", value ? "是" : "否");
    } else if (choice == TF_CHOICE_EFFECT) {
        snprintf(out, cap, "%s：%s", tf_info((tf_card)step.a)->name, value ? "發動" : "不發動");
    } else if (choice == TF_CHOICE_AMOUNT) {
        snprintf(out, cap, "%d", value);
    } else if (choice == TF_CHOICE_DISTANCE && value != 0) {
        snprintf(out, cap, "向%s %d 格", value < 0 ? "左" : "右", index + 1);
    } else if (choice == TF_CHOICE_SIDE && value != 0) {
        snprintf(out, cap, "%s", value < 0 ? "左" : "右");
    } else if (choice == TF_CHOICE_CELL) {
        snprintf(out, cap, "第 %d 格", value);
    } else if (choice == TF_CHOICE_RELIC) {
        snprintf(out, cap, "第 %d 格：%s", value, tf_info(g->relic[index])->name);
    } else if (choice == TF_CHOICE_IDENTITY) {
        snprintf(out, cap, "%s", IDENTITY_NAMES[value]);
    } else if (value == 0) {
        snprintf(out, cap, "不選／結束");
    } else if (choice == TF_CHOICE_SUPPLY || choice == TF_CHOICE_SKILL_SUPPLY) {
        describe_supply(g, step.player, choice == TF_CHOICE_SKILL_SUPPLY ? -value : value, out, cap);
    } else if (choice == TF_CHOICE_BASIC && value < 0) {
        snprintf(out, cap, "失去 %d 點生命，視為 LV%d", -value * 2, -value);
    } else if (choice == TF_CHOICE_TENTACLE) {
        snprintf(out, cap, "第 %d 格的觸手", p->mermaid.tentacle[index] + 1);
    } else if (choice == TF_CHOICE_TOKEN) {
        char supply[64];
        tf_enemy_supply_name(g, step.player, p->scheherazade.token_at[index], supply, sizeof(supply));
        snprintf(out, cap, "%s上的%s色命運", supply, p->scheherazade.token_red[index] ? "紅" : "藍");
    } else if (choice == TF_CHOICE_ENEMY_SUPPLY) {
        tf_enemy_supply_name(g, step.player, value, out, cap);
    } else {
        snprintf(out, cap, "%s%s", choice == TF_CHOICE_CARD && value < 0 ? "棄牌堆 " : "",
                 tf_info(tf_value_card(g, value))->name);
    }
}

const char* tf_character_name(int character) { return tf_characters[character]->name; }

void tf_character_status(const game* g, int pid, char* out, size_t cap) {
    out[0] = '\0';
    if (tf_ops(g, pid)->status) tf_ops(g, pid)->status(g, pid, out, cap);
}

// ---------------------------------------------------------------- hiding

static void hide(game* g, int viewer, uint64_t seed) {
    g->rng = seed;
    g->listener = NULL;
    for (int pid = 0; pid < g->player_count; pid++) {
        player* p = &g->players[pid];
        if (pid != viewer) {
            int hand = p->hand.size;
            while (p->hand.size > 0) tf_push(&p->deck, tf_take_top(&p->hand));
            tf_shuffle(g, &p->deck);
            while (p->hand.size < hand) tf_push(&p->hand, tf_take_top(&p->deck));
        } else {
            tf_shuffle(g, &p->deck);
        }
    }
    tf_shuffle(g, &g->relic_deck);
}

void tf_hide(game* g, int viewer, uint64_t seed) { hide(g, viewer, seed); }

void tf_copy(game* copy, const game* g) {
    memcpy(copy, g, offsetof(game, steps));
    memcpy(copy->steps, g->steps, g->step_count * sizeof(g->steps[0]));
    tf_copy_pile(&copy->revealed, &g->revealed);
    tf_copy_pile(&copy->shown, &g->shown);
    tf_copy_pile(&copy->removed, &g->removed);
    tf_copy_pile(&copy->relic_deck, &g->relic_deck);
    tf_copy_pile(&copy->relic_discard, &g->relic_discard);
    for (int pid = 0; pid < g->player_count; pid++) {
        const player* from = &g->players[pid];
        player* to = &copy->players[pid];
        memcpy(to, from, offsetof(player, lasting));
        memcpy(to->lasting, from->lasting, from->lasting_count * sizeof(from->lasting[0]));
        tf_copy_pile(&to->hand, &from->hand);
        tf_copy_pile(&to->deck, &from->deck);
        tf_copy_pile(&to->discard, &from->discard);
        tf_copy_pile(&to->play, &from->play);
        tf_copy_pile(&to->metamorphosis, &from->metamorphosis);
        for (int slot = 0; slot < TF_SLOT_COUNT; slot++) tf_copy_pile(&to->skills[slot], &from->skills[slot]);
        tf_copy_pile(&to->ultimates, &from->ultimates);
        tf_copy_pile(&to->snow_white.poison, &from->snow_white.poison);
    }
}

void tf_plan(game* plan, const game* g, int viewer, uint64_t seed) {
    tf_copy(plan, g);
    plan->is_plan = true;
    hide(plan, viewer, seed);
}
