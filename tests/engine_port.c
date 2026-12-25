#include "engine_port.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../API/architecture.h"
#include "../src/bot/bot.h"
#include "../src/core/game_engine.h"
#include "../src/core/rng.h"
#include "../src/tui/tui_validation.h"
#include "../src/util/card_data.h"

enum { LAST_CARD_ID = 176, BOARD_CELLS = 9, ENERGY_LIMIT = 25 };

static int initial_count[LAST_CARD_ID + 1];

static const char* const STATE_NAMES[] = {
    "CHOOSE_IDENTITY", "CHOOSE_TENTACLE_LOCATION", "CHOOSE_SPECIAL_CARD", "APPEND_DESTINY_TOKEN",
    "SET_TARGET_LOCATE_TO_NEARBY", "CHOOSE_MOVE", "BUY_CARD_TYPE", "REMOVE_HG", "DROP_H", "USE_ATK",
    "USE_DEF", "USE_MOV", "USE_POSION", "CHOOSE_MOVING_DIR", "USE_SKILL", "TRIGGER_COMBO", "USEBASIC",
    "KNOCKBACK", "MOVE_TARGET", "PUT_TARGET_POSITION", "SHUFFLE_POSION_TO_DECK", "CHOOSE_CARD_BACK",
    "SLEEP_ATK_HERTSELF", "USE_AWAKEN_TOKEN", "LOST_LIFE_FOR_USESKILL", "RECYCLE_CARD", "CHOOSECARDS",
    "TAKE_TO_HAND", "CHANGE_IDENTITY", "CHOOSE_MOVE_DIS", "SEND_CARD", "GET_KI", "SPEND_KI_FOR_ATK",
    "SPEND_KI_FOR_DRAW", "SPEND_KI_FOR_MOV", "DROP_ONE_DRAW_ONE", "PUT_TO_ANOTHER_SIDE",
    "CHOOSE_MOVE_NEARBY", "KEEP_OR_BACK", "LOST_LIFE_FOR_REMOVECARD", "KAGUYA_MOVE_TARGET",
    "MOVE_TO_TANTACLE", "CHOOSE_TANTACLE", "MOVE_TANTACLE", "DROPCARD_MOVE_TANTACLE", "SPEND_ENERGY",
    "SPEND_LIFE", "RECYCLE_MATCH", "DROP_CARD", "SPEND_COMBO", "FLIP_TOKEN_TO_RED", "CHOOSE_TOKEN",
    "TOKEN_GOAL", "GET_ULTRA", "USE_METAMORPHOSIS"};

static void count_cards(int count[LAST_CARD_ID + 1]);

void port_new_game(int character0, int character1, uint64_t seed) {
    set_engine_log_enabled(false);
    rng_seed(seed);
    setup_game((uint8_t)character0, (uint8_t)character1);

    bot_config_t config = {.difficulty = BOT_DIFFICULTY_MEDIUM};
    init_bot(&config);
    count_cards(initial_count);
}

int port_state(void) { return get_current_state(); }

const char* port_state_name(int state) {
    int known = (int)(sizeof(STATE_NAMES) / sizeof(STATE_NAMES[0]));
    return state >= 0 && state < known ? STATE_NAMES[state] : "UNKNOWN";
}

int port_turn_player(void) { return get_current_game_state()->now_turn_player_id; }
int port_life(int seat) { return get_current_game_state()->players[seat].life; }
bool port_is_menu(void) { return get_current_state() == CHOOSE_MOVE; }

bool port_is_over(int* winner) {
    const game* g = get_current_game_state();
    for (int seat = 0; seat < PORT_SEATS; seat++) {
        if (g->players[seat].life == 0) {
            *winner = 1 - seat;
            return true;
        }
    }
    return false;
}

// A real player is stopped by both checks, so legal means that both agree.
bool port_is_legal(int32_t value) {
    game* g = get_current_game_state();
    return validate_state_input(g->status, &value, g).is_valid && is_state_input_legal(&value);
}

bool port_apply(int32_t value) {
    if (!port_is_legal(value)) return false;
    process_state_input(&value);
    return true;
}

int32_t port_ai_decision(void) { return get_bot_decision(get_current_game_state()); }

// ---------------------------------------------------------------- dump

typedef struct {
    char* out;
    size_t cap, len;
} writer;

static void put(writer* w, const char* format, ...) __attribute__((format(printf, 2, 3)));
static void put(writer* w, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int n = vsnprintf(w->out + w->len, w->cap - w->len, format, args);
    va_end(args);
    if (n > 0 && w->len + (size_t)n < w->cap) w->len += (size_t)n;
}

static void put_pile(writer* w, const char* name, const vector* pile) {
    put(w, " %s=[", name);
    for (uint32_t i = 1; i <= pile->SIZE; i++) put(w, i > 1 ? ",%d" : "%d", pile->array[i]);
    put(w, "]");
}

static void put_tokens(writer* w, const player* p) {
    switch (p->character) {
        case 0:
            put(w, " saved=%d,%d,%d", p->redHood.saveCard[0], p->redHood.saveCard[1], p->redHood.saveCard[2]);
            break;
        case 1: put_pile(w, "poison", &p->snowWhite.remindPosion); break;
        case 2:
            put(w, " awaken=%u,%d rise=%d,%d meta=%d,%d", p->sleepingBeauty.AWAKEN_TOKEN, p->sleepingBeauty.AWAKEN,
                p->sleepingBeauty.atkRise, p->sleepingBeauty.atkRiseTime, p->sleepingBeauty.usedmeta1,
                p->sleepingBeauty.usedmeta2);
            break;
        case 3: put(w, " identity=%d", p->alice.identity); break;
        case 4: put(w, " ki=%u", p->mulan.KI_TOKEN); break;
        case 5: put(w, " kaguya=%d,%d", p->kaguya.useDefenseAsATK, p->kaguya.useMoveTarget); break;
        case 7: put(w, " match=%u,%u", p->matchGirl.remindMatch, p->matchGirl.pushedMatch); break;
        case 8: put(w, " combo=%u,%d", p->dorothy.COMBO_TOKEN, p->dorothy.canCombo); break;
        case 9:
            put_pile(w, "token_at", &p->scheherazade.destiny_TOKEN_locate);
            put_pile(w, "token_type", &p->scheherazade.destiny_TOKEN_type);
            break;
        default: break;
    }
}

size_t port_dump(char* out, size_t cap) {
    const game* g = get_current_game_state();
    writer w = {out, cap, 0};
    put(&w, "turn=%d state=%s atk=%d def=%d mov=%d damage=%d", g->now_turn_player_id, port_state_name(g->status),
        g->nowATK, g->nowDEF, g->nowMOV, g->totalDamage);
    put_pile(&w, "showing", &g->nowShowingCards);
    put_pile(&w, "tentacles", &g->tentacle_TOKEN_locate);
    put(&w, " supply=");
    for (int type = 0; type < 4; type++)
        for (int level = 0; level < 3; level++)
            put(&w, type + level ? ",%u" : "%u", g->basicBuyDeck[type][level].SIZE);
    for (int seat = 0; seat < PORT_SEATS; seat++) {
        const player* p = &g->players[seat];
        put(&w, "\n  p%d char=%d life=%d/%d def=%d/%d energy=%d at=%d", seat, p->character, p->life, p->maxlife,
            p->defense, p->maxdefense, p->energy, p->locate[0] + 1);
        put_tokens(&w, p);
        put_pile(&w, "hand", &p->hand);
        put_pile(&w, "deck", &p->deck);
        put_pile(&w, "play", &p->usecards);
        put_pile(&w, "discard", &p->graveyard);
        put_pile(&w, "meta", &p->metamorphosis);
        put_pile(&w, "atk", &p->attackSkill);
        put_pile(&w, "dfn", &p->defenseSkill);
        put_pile(&w, "mv", &p->moveSkill);
        put_pile(&w, "ultra", &p->specialDeck);
    }
    put(&w, "\n");
    return w.len;
}

// ---------------------------------------------------------------- invariants

typedef void (*pile_visitor)(const char* name, const vector* pile, void* context);

static void visit_piles(const game* g, pile_visitor visit, void* context) {
    for (int type = 0; type < 4; type++)
        for (int level = 0; level < 3; level++) visit("supply", &g->basicBuyDeck[type][level], context);
    visit("showing", &g->nowShowingCards, context);
    for (int seat = 0; seat < PORT_SEATS; seat++) {
        const player* p = &g->players[seat];
        visit("hand", &p->hand, context);
        visit("deck", &p->deck, context);
        visit("play", &p->usecards, context);
        visit("discard", &p->graveyard, context);
        visit("metamorphosis", &p->metamorphosis, context);
        visit("attack skills", &p->attackSkill, context);
        visit("defense skills", &p->defenseSkill, context);
        visit("move skills", &p->moveSkill, context);
        visit("ultimates", &p->specialDeck, context);
        if (p->character == 1) visit("poison", &p->snowWhite.remindPosion, context);
    }
}

static void add_pile(const char* name, const vector* pile, void* context) {
    (void)name;
    int* count = context;
    for (uint32_t i = 1; i <= pile->SIZE && i < 256; i++)
        if (pile->array[i] >= 0 && pile->array[i] <= LAST_CARD_ID) count[pile->array[i]]++;
}

static void count_cards(int count[LAST_CARD_ID + 1]) {
    const game* g = get_current_game_state();
    memset(count, 0, sizeof(int) * (LAST_CARD_ID + 1));
    visit_piles(g, add_pile, count);
    for (int seat = 0; seat < PORT_SEATS; seat++) {
        const player* p = &g->players[seat];
        if (p->character == 0)
            for (int slot = 0; slot < 3; slot++) count[p->redHood.saveCard[slot]]++;
        if (p->character == 7) count[134] += (int)p->matchGirl.remindMatch;
    }
}

static char breach[256];

static void check_pile(const char* name, const vector* pile, void* context) {
    (void)context;
    if (breach[0]) return;
    if (pile->SIZE > 255) {
        snprintf(breach, sizeof(breach), "%s holds %u cards", name, pile->SIZE);
        return;
    }
    for (uint32_t i = 1; i <= pile->SIZE; i++) {
        if (get_card_type(pile->array[i]) == CARD_TYPE_UNKNOWN) {
            snprintf(breach, sizeof(breach), "%s holds unknown card %d", name, pile->array[i]);
            return;
        }
    }
}

const char* port_broken_invariant(void) {
    const game* g = get_current_game_state();
    breach[0] = '\0';
    if (g->now_turn_player_id < 0 || g->now_turn_player_id >= PORT_SEATS)
        snprintf(breach, sizeof(breach), "turn belongs to player %d", g->now_turn_player_id);
    if (g->nowATK < 0 || g->nowDEF < 0 || g->nowMOV < 0)
        snprintf(breach, sizeof(breach), "negative totals atk=%d def=%d mov=%d", g->nowATK, g->nowDEF, g->nowMOV);
    for (int seat = 0; seat < PORT_SEATS && !breach[0]; seat++) {
        const player* p = &g->players[seat];
        if (p->life > p->maxlife)
            snprintf(breach, sizeof(breach), "p%d life %d above maximum %d", seat, p->life, p->maxlife);
        else if (p->energy > ENERGY_LIMIT)
            snprintf(breach, sizeof(breach), "p%d energy %d above %d", seat, p->energy, ENERGY_LIMIT);
        else if (p->defense > p->maxdefense)
            snprintf(breach, sizeof(breach), "p%d defense %d above maximum %d", seat, p->defense, p->maxdefense);
        else if (p->locate[0] >= BOARD_CELLS)
            snprintf(breach, sizeof(breach), "p%d stands off the board at %d", seat, p->locate[0]);
    }
    if (!breach[0] && g->players[0].locate[0] == g->players[1].locate[0])
        snprintf(breach, sizeof(breach), "both players stand on cell %d", g->players[0].locate[0] + 1);
    visit_piles(g, check_pile, NULL);
    if (!breach[0]) {
        int count[LAST_CARD_ID + 1];
        count_cards(count);
        for (int id = 1; id <= LAST_CARD_ID && !breach[0]; id++)
            if (count[id] > initial_count[id])
                snprintf(breach, sizeof(breach), "card %d was duplicated: %d copies, started with %d", id, count[id],
                         initial_count[id]);
    }
    return breach[0] ? breach : NULL;
}
