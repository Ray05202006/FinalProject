#include "rules.h"

// Cards beside the cells that a player triggers by discarding a skill card.
// X, the strength of every effect, is the level of that skill card.

void tf_refill_relics(game* g) {
    if (!g->relics) return;
    for (int cell = 0; cell < g->cells; cell++) {
        if (g->relic[cell] != TF_NO_CARD) continue;
        if (g->relic_deck.size == 0) tf_reshuffle(g, &g->relic_deck, &g->relic_discard);
        g->relic[cell] = tf_take_top(&g->relic_deck);
    }
}

static int copies(int card, bool custom) {
    const tf_card_info* info = tf_info((tf_card)card);
    return info->type == TF_CARD_RELIC || (info->type == TF_CARD_CUSTOM_RELIC && custom) ? info->copies : 0;
}

int tf_relic_count(bool custom_relics) {
    int count = 0;
    for (int card = 1; card < TF_CARD_COUNT; card++) count += copies(card, custom_relics);
    return count;
}

void tf_deal_relics(game* g, bool custom) {
    g->relics = true;
    for (int card = 1; card < TF_CARD_COUNT; card++)
        for (int i = 0; i < copies(card, custom); i++) tf_push(&g->relic_deck, (tf_card)card);
    tf_shuffle(g, &g->relic_deck);
    tf_refill_relics(g);
}

static bool reaches(const game* g, int pid, int cell) {
    if (g->relic[cell] == TF_NO_CARD) return false;
    const character_ops* ops = tf_ops(g, pid);
    return g->players[pid].cell == cell || (ops->reaches_relic && ops->reaches_relic(g, pid, cell));
}

static tf_card wand_basic(tf_card skill) { return (tf_card)(CARD_ATTACK_1 + tf_skill_slot(skill) * 3); }

// The wand uses the skill, which therefore has to reach the enemy.
static bool can_give(const game* g, int pid, int cell, int hand_index) {
    tf_card card = g->players[pid].hand.at[hand_index];
    if (!tf_is_skill(card)) return false;
    if (g->relic[cell] != CARD_RELIC_WAND || !tf_belongs_to(card, g->players[pid].character)) return true;
    return tf_skill_reaches(g, pid, hand_index, tf_basic_value(g, pid, wand_basic(card), tf_skill_slot(card)));
}

// held: tf_kinds_in of the hand
static bool can_trigger(const game* g, int pid, int cell, tf_kinds held) {
    if (!reaches(g, pid, cell)) return false;
    // Only the wand cares which skill it is given.
    if (g->relic[cell] != CARD_RELIC_WAND) return (held & TF_SKILL_TYPES) != 0;
    for (int i = 0; i < g->players[pid].hand.size; i++)
        if (can_give(g, pid, cell, i)) return true;
    return false;
}

static tf_set triggers(const game* g, int pid, tf_kinds held) {
    int cell = g->players[pid].cell;
    if (!tf_ops(g, pid)->reaches_relic) return tf_set_of(can_trigger(g, pid, cell, held), cell + 1);
    tf_set found = 0;
    for (cell = 0; cell < g->cells; cell++) found |= tf_set_of(can_trigger(g, pid, cell, held), cell + 1);
    return found;
}

bool tf_can_use_relic(const game* g, int pid, tf_kinds held) {
    const character_ops* ops = tf_ops(g, pid);
    if (!g->relics || g->relic_used || (ops->skills_are_basics && ops->skills_are_basics(g, pid))) return false;
    return triggers(g, pid, held) != 0;
}

// Whether a relic can still bring cards of the discard pile back into the deck in this turn,
// either by its effect or because it takes more cards than the deck has.
bool tf_may_recycle(const game* g, int pid) {
    enum { MOST_CARDS = 3 };
    bool runs_out = g->players[pid].deck.size < MOST_CARDS, found = false;
    for (int cell = 0; cell < g->cells; cell++) {
        int relic = g->relic[cell];
        bool takes_cards = relic == CARD_RELIC_TREASURES || relic == CARD_RELIC_COW || relic == CARD_RELIC_PAGES ||
                           relic == CARD_RELIC_FAIREST || relic == CARD_RELIC_SPYING;
        found |= relic == CARD_RELIC_TALES || (takes_cards && runs_out);
    }
    return found && !g->relic_used;
}

static bool is_skill_or_ultimate(tf_card card) { return tf_is_skill(card) || tf_is_type(card, TF_TYPE(TF_CARD_ULTIMATE)); }

// The wanted cards among the top ones go to the hand, the others to the discard pile.
static void show_top_cards(game* g, int pid, int count, bool (*is_wanted)(tf_card card)) {
    tf_card others[3];
    int left = 0;
    for (int i = 0; i < count && tf_ready_deck(g, pid); i++) {
        tf_card card = tf_take_top(&g->players[pid].deck);
        bool wanted = is_wanted(card);
        tf_log(g, "玩家 %d 展示 %s，%s", pid + 1, tf_info(card)->name, wanted ? "加入手牌" : "棄掉");
        if (wanted) tf_push(&g->players[pid].hand, card);
        else others[left++] = card;
    }
    for (int i = 0; i < left; i++) tf_to_discard(g, pid, others[i]);
}

static void trigger(game* g, int pid, tf_card relic, int x) {
    int enemy = tf_enemy(g, pid);
    switch (relic) {
        case CARD_RELIC_COMMAND: tf_gain_energy(g, pid, x); break;
        case CARD_RELIC_THIRST: tf_heal(g, pid, x); break;
        case CARD_RELIC_TREASURES:
            tf_draw(g, pid, x);
            if (x > 1) tf_then(g, TF_DISCARD, pid, x - 1, 0, 0);
            break;
        case CARD_RELIC_TALES: tf_then(g, TF_RETELL, pid, x, 0, 0); break;
        case CARD_RELIC_SNACK: tf_then(g, TF_TRIM, pid, x, 0, 0); break;
        case CARD_RELIC_DREAMS: tf_then(g, TF_SEEK, pid, x, 0, 0); break;
        case CARD_RELIC_FAIREST: show_top_cards(g, pid, x, is_skill_or_ultimate); break;
        case CARD_RELIC_SPYING: show_top_cards(g, pid, x, tf_is_basic); break;
        case CARD_RELIC_COW: tf_then(g, TF_SELL, pid, x, 0, 0); break;
        case CARD_RELIC_ENERGY: tf_gain_energy(g, pid, x); break;
        case CARD_RELIC_SHIELD: tf_gain_defense(g, pid, x); break;
        case CARD_RELIC_PAGES: tf_draw(g, pid, x); break;
        case CARD_RELIC_CHALICE: tf_heal(g, pid, x); break;
        case CARD_RELIC_ALTAR: tf_strike(g, pid, x, x); break;
        case CARD_RELIC_HORN:
            if (tf_in_range(g, pid, 3)) tf_then(g, TF_KNOCK_BACK, pid, x, 0, 0);
            break;
        case CARD_RELIC_CIRCLE: tf_then(g, TF_GLIDE, pid, x, 0, 0); break;
        case CARD_RELIC_THRONE:
            if (tf_in_range(g, pid, 3)) tf_mill(g, enemy, x);
            break;
        case CARD_RELIC_FLAME: tf_then(g, TF_RELIC_REMOVE, pid, x, 0, 0); break;
        case CARD_RELIC_MIRROR: tf_then(g, TF_RELIC_RECALL, pid, x, 0, 0); break;
        default: break;
    }
}

// Uses the skill card instead of discarding it, as if a basic card of level 1 went with it.
static void conjure(game* g, int pid, int hand_index) {
    tf_card skill = g->players[pid].hand.at[hand_index];
    tf_begin_skill(g, pid, hand_index, -1, tf_basic_value(g, pid, wand_basic(skill), tf_skill_slot(skill)));
}

// ---------------------------------------------------------------- decisions

bool tf_legal_pick_relic(const game* g, tf_step step, int32_t value) {
    return value <= g->cells && can_trigger(g, step.player, value - 1, tf_kinds_in(&g->players[step.player].hand));
}
tf_set tf_legal_set_pick_relic(const game* g, tf_step step) { return triggers(g, step.player, tf_kinds_in(&g->players[step.player].hand)); }
void tf_choose_pick_relic(game* g, tf_step step, int32_t value) {
    tf_then(g, TF_USE_RELIC, step.player, value - 1, 0, 0);
}

// a: cell of the relic
bool tf_legal_use_relic(const game* g, tf_step step, int32_t value) {
    return value == 0 || (value <= g->players[step.player].hand.size && can_give(g, step.player, step.a, value - 1));
}
tf_set tf_legal_set_use_relic(const game* g, tf_step step) {
    const tf_pile* hand = &g->players[step.player].hand;
    tf_set legal = tf_set_of(true, 0);
    if (g->relic[step.a] != CARD_RELIC_WAND) return legal | tf_places_of(hand, TF_SKILL_TYPES) << (1 - TF_SET_FIRST);
    for (int i = 0; i < hand->size; i++)
        legal |= tf_set_of(can_give(g, step.player, step.a, i), i + 1);
    return legal;
}
void tf_choose_use_relic(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int pid = step.player;
    const tf_card_info* skill = tf_info(g->players[pid].hand.at[value - 1]);
    tf_card relic = g->relic[step.a];
    g->relic[step.a] = TF_NO_CARD;
    g->relic_used = true;
    tf_push(&g->relic_discard, relic);
    tf_log(g, "玩家 %d 觸發遺跡 %s，X 是 %d", pid + 1, tf_info(relic)->name, skill->level);
    tf_did_something_else(g);
    if (relic == CARD_RELIC_WAND && skill->owner == g->players[pid].character) {
        conjure(g, pid, value - 1);
        return;
    }
    tf_discard_hand_card(g, pid, value - 1);
    trigger(g, pid, relic, skill->level);
}

// a: cards still to choose. The deck is shuffled after the last one.
bool tf_legal_retell(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].discard.size;
}
void tf_choose_retell(game* g, tf_step step, int32_t value) {
    player* p = &g->players[step.player];
    if (value > 0) {
        tf_card card = tf_take(&p->discard, value - 1);
        tf_log(g, "玩家 %d 將棄牌堆的 %s 放回牌庫", step.player + 1, tf_info(card)->name);
        tf_push(&p->deck, card);
    }
    if (value > 0 && step.a > 1) tf_then(g, TF_RETELL, step.player, step.a - 1, 0, 0);
    else tf_shuffle(g, &p->deck);
}

static void remove_chosen(game* g, int pid, int32_t value) {
    tf_card card = tf_take_card_at(&g->players[pid], value);
    tf_log(g, "玩家 %d 移除 %s", pid + 1, tf_info(card)->name);
    tf_remove_card(g, card);
}

// a: cards still to choose
bool tf_legal_trim(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_can_remove(&g->players[step.player], value);
}
void tf_choose_trim(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    remove_chosen(g, step.player, value);
    if (step.a > 1) tf_then(g, TF_TRIM, step.player, step.a - 1, 0, 0);
}

// The value is the card itself, because its place in the deck says nothing to
// the player. a: highest level
bool tf_legal_seek(const game* g, tf_step step, int32_t value) {
    tf_card card = (tf_card)value;
    return value == 0 || ((tf_is_basic(card) || tf_is_skill(card)) && tf_level(card) <= step.a &&
                          tf_has(&g->players[step.player].deck, card));
}
void tf_choose_seek(game* g, tf_step step, int32_t value) {
    player* p = &g->players[step.player];
    tf_settle(&p->deck);
    for (int i = 0; value > 0 && i < p->deck.size; i++) {
        if (p->deck.at[i] != value) continue;
        tf_push(&p->hand, tf_take(&p->deck, i));
        tf_log(g, "玩家 %d 從牌庫找出 %s", step.player + 1, tf_info((tf_card)value)->name);
        break;
    }
    tf_shuffle(g, &p->deck);
}

// a: cards still to choose, b: cards removed so far
bool tf_legal_sell(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_can_remove(&g->players[step.player], value);
}
void tf_choose_sell(game* g, tf_step step, int32_t value) {
    int removed = step.b + (value > 0);
    if (value > 0) remove_chosen(g, step.player, value);
    if (value > 0 && step.a > 1) tf_then(g, TF_SELL, step.player, step.a - 1, removed, 0);
    else tf_draw(g, step.player, removed);
}

// a: highest level
bool tf_legal_relic_remove(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (tf_can_remove(p, value) && tf_info(tf_card_at(p, value))->level <= step.a);
}
void tf_choose_relic_remove(game* g, tf_step step, int32_t value) {
    if (value != 0) remove_chosen(g, step.player, value);
}

// a: highest level
bool tf_legal_relic_recall(const game* g, tf_step step, int32_t value) {
    const tf_pile* discard = &g->players[step.player].discard;
    if (value == 0) return true;
    return value <= discard->size && tf_is_basic(discard->at[value - 1]) &&
           tf_level(discard->at[value - 1]) <= step.a;
}
void tf_choose_relic_recall(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    player* p = &g->players[step.player];
    tf_push(&p->hand, tf_take(&p->discard, value - 1));
}
