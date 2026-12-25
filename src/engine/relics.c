#include "rules.h"

// Cards beside the cells that a player triggers by discarding a skill card.
// X, the strength of every effect, is the level of that skill card.

void tf_refill_relics(game* g) {
    if (!g->relics) return;
    for (int cell = 0; cell < g->cells; cell++) {
        if (g->relic[cell] != TF_NO_CARD) continue;
        if (g->relic_deck.size == 0) {
            g->relic_deck = g->relic_discard;
            g->relic_discard.size = 0;
            tf_shuffle(g, &g->relic_deck);
        }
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

bool tf_can_use_relic(const game* g, int pid) {
    const character_ops* ops = tf_ops(g, pid);
    if (!g->relics || g->relic_used || !tf_has_skill_card(&g->players[pid])) return false;
    return reaches(g, pid, g->players[pid].cell) && !(ops->skills_are_basics && ops->skills_are_basics(g, pid));
}

static void trigger(game* g, int pid, tf_card relic, int x) {
    int enemy = tf_enemy(g, pid);
    switch (relic) {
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

// ---------------------------------------------------------------- decisions

bool tf_legal_pick_relic(const game* g, tf_step step, int32_t value) {
    return value <= g->cells && reaches(g, step.player, value - 1);
}
void tf_choose_pick_relic(game* g, tf_step step, int32_t value) {
    tf_then(g, TF_USE_RELIC, step.player, value - 1, 0, 0);
}

// a: cell of the relic
bool tf_legal_use_relic(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    return value == 0 || (value <= p->hand.size && tf_is_skill(p->hand.at[value - 1]));
}
void tf_choose_use_relic(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int pid = step.player, x = tf_info(g->players[pid].hand.at[value - 1])->level;
    tf_card relic = g->relic[step.a];
    g->relic[step.a] = TF_NO_CARD;
    g->relic_used = true;
    tf_push(&g->relic_discard, relic);
    tf_log(g, "玩家 %d 觸發遺跡 %s，X 是 %d", pid + 1, tf_info(relic)->name, x);
    tf_did_something_else(g);
    tf_discard_hand_card(g, pid, value - 1);
    trigger(g, pid, relic, x);
}

// a: highest level
bool tf_legal_relic_remove(const game* g, tf_step step, int32_t value) {
    tf_card card = tf_card_at(&g->players[step.player], value);
    return value == 0 || (card != TF_NO_CARD && tf_info(card)->level <= step.a);
}
void tf_choose_relic_remove(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_card card = tf_take_card_at(&g->players[step.player], value);
    tf_log(g, "玩家 %d 移除 %s", step.player + 1, tf_info(card)->name);
    tf_remove_card(g, card);
}

// a: highest level
bool tf_legal_relic_recall(const game* g, tf_step step, int32_t value) {
    const tf_pile* discard = &g->players[step.player].discard;
    if (value == 0) return true;
    return value <= discard->size && tf_is_basic(discard->at[value - 1]) &&
           tf_info(discard->at[value - 1])->level <= step.a;
}
void tf_choose_relic_recall(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    player* p = &g->players[step.player];
    tf_push(&p->hand, tf_take(&p->discard, value - 1));
}
