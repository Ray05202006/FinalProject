#include "../rules.h"

enum menu_action {
    MENU_FOCUS,
    MENU_ATTACK,
    MENU_DEFEND,
    MENU_MOVE,
    MENU_SKILL,
    MENU_ULTIMATE,
    MENU_BUY,
    MENU_METAMORPHOSIS,
    MENU_CHARACTER,
    MENU_POISON,
    MENU_END_TURN,
    MENU_RELIC,
    MENU_SWITCH_LANE,
};

static bool hand_has(const game* g, int pid, bool (*fits)(const game* g, int pid, int index)) {
    for (int i = 0; i < g->players[pid].hand.size; i++)
        if (fits(g, pid, i)) return true;
    return false;
}

static bool in_hand(const player* p, int32_t value) { return value > 0 && value <= p->hand.size; }

static bool is_usable_skill(const game* g, int pid, int index) {
    const character_ops* ops = tf_ops(g, pid);
    tf_card card = g->players[pid].hand.at[index];
    return tf_is_skill(card) && tf_belongs_to(card, g->players[pid].character) &&
           !(ops->skills_are_basics && ops->skills_are_basics(g, pid)) && tf_can_pay(g, pid, index);
}

static bool is_usable_ultimate(const game* g, int pid, int index) {
    tf_card card = g->players[pid].hand.at[index];
    const character_ops* ops = tf_ops(g, pid);
    return tf_is_type(card, TF_TYPE(TF_CARD_ULTIMATE)) && tf_belongs_to(card, g->players[pid].character) &&
           (tf_info(card)->range == TF_ANY_RANGE || tf_in_range(g, pid, tf_info(card)->range)) &&
           (!ops->can_use_ultimate || ops->can_use_ultimate(g, pid, card));
}

static bool is_poison(const game* g, int pid, int index) {
    return tf_is_type(g->players[pid].hand.at[index], TF_TYPE(TF_CARD_POISON));
}

static bool is_step(const game* g, int pid, int index) {
    return tf_fits(g, g->players[pid].hand.at[index], TF_MOVE);
}

static bool can_use_meta(const game* g, int pid, int index) {
    const character_ops* ops = tf_ops(g, pid);
    return index < g->players[pid].metamorphosis.size && ops->can_use_metamorphosis &&
           ops->can_use_metamorphosis(g, pid, index);
}

static bool has_any(const tf_pile* pile, uint32_t types) {
    for (int i = 0; i < pile->size; i++)
        if (tf_is_type(pile->at[i], types)) return true;
    return false;
}

// Anything but an action or a skill breaks the link to the one before it.
void tf_did_something_else(game* g) {
    g->acted = true;
    g->previous.kind = TF_USE_NONE;
}

// ---------------------------------------------------------------- menu

// held: the types of the hand cards, which rule out most of the menu at once
static inline __attribute__((always_inline)) bool allows(const game* g, int pid, uint32_t held, enum menu_action action) {
    const player* p = &g->players[pid];
    const character_ops* ops = tf_ops(g, pid);
    switch (action) {
        case MENU_FOCUS:
            return !g->acted && ((held & TF_REMOVABLE_TYPES) || has_any(&p->discard, TF_REMOVABLE_TYPES));
        case MENU_ATTACK:
        case MENU_DEFEND:
        case MENU_MOVE: {
            enum tf_slot slot = (enum tf_slot)(action - MENU_ATTACK);
            return tf_action_reaches(g, pid, slot) &&
                   ((held & tf_slot_types(slot)) ||
                    ((ops->basic_level || (held & TF_TYPE(TF_CARD_MATCH))) && tf_has_basic(g, pid, slot)) ||
                    tf_can_bleed(g, pid, 1));
        }
        case MENU_SKILL: return (held & TF_SKILL_TYPES) && hand_has(g, pid, is_usable_skill);
        case MENU_ULTIMATE: return (held & TF_TYPE(TF_CARD_ULTIMATE)) && hand_has(g, pid, is_usable_ultimate);
        case MENU_BUY: {
            int32_t first;
            return tf_list_supplies(g, pid, &first, 1) > 0;
        }
        case MENU_METAMORPHOSIS:
            for (int i = 0; ops->can_use_metamorphosis && i < p->metamorphosis.size; i++)
                if (can_use_meta(g, pid, i)) return true;
            return false;
        case MENU_CHARACTER: return ops->can_act && ops->can_act(g, pid);
        case MENU_POISON: return held & TF_TYPE(TF_CARD_POISON);
        case MENU_END_TURN: return true;
        case MENU_RELIC: return (held & TF_SKILL_TYPES) && tf_can_use_relic(g, pid);
        case MENU_SWITCH_LANE: return tf_can_switch_lane(g, pid) && hand_has(g, pid, is_step);
    }
    return false;
}

bool tf_legal_menu(const game* g, tf_step step, int32_t value) {
    return allows(g, step.player, tf_types_in(&g->players[step.player].hand), (enum menu_action)value);
}

int tf_list_menu(const game* g, tf_step step, int32_t* out, int cap) {
    int pid = step.player, count = 0;
    uint32_t held = tf_types_in(&g->players[pid].hand);
    int32_t all[MENU_SWITCH_LANE + 1];
#define LIST(action)                       \
    all[count] = action;                   \
    count += allows(g, pid, held, action);
    LIST(MENU_FOCUS)
    LIST(MENU_ATTACK)
    LIST(MENU_DEFEND)
    LIST(MENU_MOVE)
    LIST(MENU_SKILL)
    LIST(MENU_ULTIMATE)
    LIST(MENU_BUY)
    LIST(MENU_METAMORPHOSIS)
    LIST(MENU_CHARACTER)
    LIST(MENU_POISON)
    LIST(MENU_END_TURN)
    LIST(MENU_RELIC)
    LIST(MENU_SWITCH_LANE)
#undef LIST
    count = tf_min(count, cap);
    for (int i = 0; i < count; i++) out[i] = all[i];
    return count;
}

void tf_choose_menu(game* g, tf_step step, int32_t value) {
    int pid = step.player;
    switch ((enum menu_action)value) {
        case MENU_FOCUS: tf_then(g, TF_FOCUS, pid, 0, 0, 0); return;
        case MENU_END_TURN: tf_then(g, TF_DO_END_TURN, pid, 0, 0, 0); return;
        case MENU_ATTACK:
        case MENU_DEFEND:
        case MENU_MOVE:
            g->use = (tf_use){.kind = TF_USE_ACTION, .player = (int8_t)pid, .slot = (uint8_t)(value - MENU_ATTACK)};
            tf_then(g, TF_PLAY_BASIC, pid, 0, 0, 0);
            break;
        case MENU_SKILL: tf_then(g, TF_CHOOSE_SKILL, pid, 0, 0, 0); break;
        case MENU_ULTIMATE: tf_then(g, TF_CHOOSE_ULTIMATE, pid, 0, 0, 0); break;
        case MENU_BUY: tf_then(g, TF_BUY, pid, 0, 0, 0); break;
        case MENU_METAMORPHOSIS: tf_then(g, TF_USE_METAMORPHOSIS, pid, 0, 0, 0); break;
        case MENU_CHARACTER:
            tf_did_something_else(g);
            tf_ops(g, pid)->act(g, pid);
            break;
        case MENU_POISON: tf_then(g, TF_USE_POISON, pid, 0, 0, 0); break;
        case MENU_RELIC: tf_then(g, TF_PICK_RELIC, pid, 0, 0, 0); break;
        case MENU_SWITCH_LANE: tf_then(g, TF_SWITCH_LANE, pid, 0, 0, 0); break;
    }
    tf_then(g, TF_MENU, pid, 0, 0, 0);
}

// Focusing takes the whole action phase.
bool tf_legal_focus(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_can_remove(&g->players[step.player], value);
}

void tf_choose_focus(game* g, tf_step step, int32_t value) {
    if (value == 0) {
        tf_then(g, TF_MENU, step.player, 0, 0, 0);
        return;
    }
    tf_card card = tf_take_card_at(&g->players[step.player], value);
    tf_log(g, "玩家 %d 專注，移除 %s", step.player + 1, tf_info(card)->name);
    tf_remove_card(g, card);
    tf_then(g, TF_DO_END_TURN, step.player, 0, 0, 0);
}

// ---------------------------------------------------------------- attack, defend, move

// a: cards played so far
bool tf_legal_play_basic(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (value == 0) return true;
    if (value < 0) return tf_can_bleed(g, step.player, -value);
    return in_hand(p, value) && tf_basic_level(g, step.player, p->hand.at[value - 1], (enum tf_slot)g->use.slot) >= 0;
}

int tf_list_play_basic(const game* g, tf_step step, int32_t* out, int cap) {
    const tf_pile* hand = &g->players[step.player].hand;
    enum tf_slot slot = (enum tf_slot)g->use.slot;
    int count = 0;
    for (int level = 3; level > 0 && tf_ops(g, step.player)->can_bleed; level--)
        if (tf_can_bleed(g, step.player, level) && count < cap) out[count++] = -level;
    if (count < cap) out[count++] = 0;
    for (int i = 0; i < hand->size && count < cap; i++)
        if (tf_basic_level(g, step.player, hand->at[i], slot) >= 0) out[count++] = i + 1;
    return count;
}

void tf_choose_play_basic(game* g, tf_step step, int32_t value) {
    int pid = step.player;
    player* p = &g->players[pid];
    enum tf_slot slot = (enum tf_slot)g->use.slot;
    if (value == 0) {
        if (step.a > 0) tf_repeat_use(g, pid);
        return;
    }
    if (value < 0) {
        tf_ops(g, pid)->bled(g, pid);
        g->use.o = (int16_t)(g->use.o - value);
        tf_lose_life(g, pid, -value * 2);
    } else {
        tf_card card = p->hand.at[value - 1];
        g->use.o = (int16_t)(g->use.o + tf_basic_value(g, pid, card, slot));
        g->use.energy = (int16_t)(g->use.energy + tf_basic_energy(g, pid, card, slot));
        if (tf_ops(g, pid)->played_basic) tf_ops(g, pid)->played_basic(g, pid, card, slot);
        tf_play_from_hand(g, pid, value - 1);
    }
    g->acted = true;
    tf_then(g, TF_PLAY_BASIC, pid, step.a + 1, 0, 0);
}

// A move goes the full distance and past an enemy, but stops at the edge of the
// board, or one cell early instead of on top of someone. a: distance
static int landing_cell(const game* g, int pid, int side, int distance) {
    const player* p = &g->players[pid];
    int cell = tf_max(0, tf_min(g->cells - 1, p->cell + side * distance));
    while (cell != p->cell && tf_occupant(g, p->lane, cell) >= 0) cell -= side;
    return cell;
}

bool tf_legal_move_direction(const game* g, tf_step step, int32_t value) {
    (void)g;
    (void)step;
    return value != 0;
}

void tf_choose_move_direction(game* g, tf_step step, int32_t value) {
    tf_move(g, step.player, landing_cell(g, step.player, value, step.a), TF_BY_ACTION);
}

// ---------------------------------------------------------------- skills and ultimates

bool tf_legal_choose_skill(const game* g, tf_step step, int32_t value) {
    return value == 0 || (in_hand(&g->players[step.player], value) && is_usable_skill(g, step.player, value - 1));
}

int tf_list_choose_skill(const game* g, tf_step step, int32_t* out, int cap) {
    const tf_pile* hand = &g->players[step.player].hand;
    int count = 0;
    if (cap > 0) out[count++] = 0;
    for (int i = 0; i < hand->size && count < cap; i++)
        if (is_usable_skill(g, step.player, i)) out[count++] = i + 1;
    return count;
}

void tf_choose_choose_skill(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    if (tf_can_skip_basic(g, step.player)) tf_ops(g, step.player)->offer_skip(g, step.player, value - 1);
    else tf_then(g, TF_PAY_BASIC, step.player, value - 1, 0, 0);
}

// a: hand index of the skill
bool tf_legal_pay_basic(const game* g, tf_step step, int32_t value) {
    const player* p = &g->players[step.player];
    if (value == 0) return true;
    if (value < 0) return tf_can_bleed(g, step.player, -value) && tf_skill_reaches(g, step.player, step.a, -value);
    if (!in_hand(p, value) || value - 1 == step.a) return false;
    int o = tf_basic_value(g, step.player, p->hand.at[value - 1], tf_skill_slot(p->hand.at[step.a]));
    return o >= 0 && tf_skill_reaches(g, step.player, step.a, o);
}

int tf_list_pay_basic(const game* g, tf_step step, int32_t* out, int cap) {
    const tf_pile* hand = &g->players[step.player].hand;
    enum tf_slot slot = tf_skill_slot(hand->at[step.a]);
    int least = tf_least_payment(g, step.player, step.a), count = 0;
    for (int level = 3; level > 0 && tf_ops(g, step.player)->can_bleed; level--)
        if (level >= least && tf_can_bleed(g, step.player, level) && count < cap) out[count++] = -level;
    if (count < cap) out[count++] = 0;
    for (int i = 0; i < hand->size && count < cap; i++)
        if (i != step.a && tf_basic_value(g, step.player, hand->at[i], slot) >= least) out[count++] = i + 1;
    return count;
}

void tf_choose_pay_basic(game* g, tf_step step, int32_t value) {
    int pid = step.player;
    const player* p = &g->players[pid];
    if (value == 0) return;
    if (value < 0) {
        tf_ops(g, pid)->bled(g, pid);
        tf_begin_skill(g, pid, step.a, -1, -value);
        tf_lose_life(g, pid, -value * 2);
        return;
    }
    int o = tf_basic_value(g, pid, p->hand.at[value - 1], tf_skill_slot(p->hand.at[step.a]));
    tf_begin_skill(g, pid, step.a, value - 1, o);
}

bool tf_legal_choose_ultimate(const game* g, tf_step step, int32_t value) {
    return value == 0 || (in_hand(&g->players[step.player], value) && is_usable_ultimate(g, step.player, value - 1));
}

void tf_choose_choose_ultimate(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int pid = step.player;
    tf_card card = g->players[pid].hand.at[value - 1];
    g->use = (tf_use){.kind = TF_USE_ULTIMATE, .player = (int8_t)pid, .card = card};
    g->acted = true;
    tf_log(g, "玩家 %d 使用必殺 %s", pid + 1, tf_info(card)->name);
    tf_play_from_hand(g, pid, value - 1);
    if (tf_ops(g, pid)->before_use) tf_ops(g, pid)->before_use(g, pid);
    tf_then(g, TF_DO_RESOLVE_ULTIMATE, pid, card, 0, 0);
}

bool tf_legal_take_ultimate(const game* g, tf_step step, int32_t value) {
    return value <= g->players[step.player].ultimates.size;
}

void tf_choose_take_ultimate(game* g, tf_step step, int32_t value) {
    player* p = &g->players[step.player];
    tf_card card = tf_take(&p->ultimates, value - 1);
    tf_log(g, "玩家 %d 取得一張必殺牌", step.player + 1);
    if (tf_ops(g, step.player)->take_ultimate && tf_ops(g, step.player)->take_ultimate(g, step.player, card)) return;
    tf_push(&p->hand, card);
}

// ---------------------------------------------------------------- the rest of the menu

bool tf_legal_buy(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_can_buy(g, step.player, value);
}

int tf_list_buy(const game* g, tf_step step, int32_t* out, int cap) {
    int count = tf_list_supplies(g, step.player, out, cap), skills = 0;
    while (skills < count && out[skills] < 0) skills++;
    if (skills == cap) return cap;
    // 0 comes after the skills and before the basic cards.
    count = tf_min(count + 1, cap);
    for (int i = count - 1; i > skills; i--) out[i] = out[i - 1];
    out[skills] = 0;
    return count;
}

void tf_choose_buy(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    int pid = step.player;
    player* p = &g->players[pid];
    p->energy = (uint8_t)(p->energy - tf_supply_cost(g, pid, value));
    tf_did_something_else(g);
    tf_card card = (tf_card)value;
    if (value > 0) {
        g->supply[value]--;
    } else {
        card = tf_take_skill(g, pid, (enum tf_slot)(-value - 1));
    }
    tf_log(g, "玩家 %d 購買 %s", pid + 1, tf_info(card)->name);
    tf_to_discard(g, pid, card);
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->enemy_bought)
            tf_ops(g, other)->enemy_bought(g, other, pid, value);
}

bool tf_legal_use_poison(const game* g, tf_step step, int32_t value) {
    return value == 0 || (in_hand(&g->players[step.player], value) && is_poison(g, step.player, value - 1));
}

void tf_choose_use_poison(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_did_something_else(g);
    tf_discard_hand_card(g, step.player, value - 1);
    tf_gain_energy(g, step.player, 1);
}

bool tf_legal_use_metamorphosis(const game* g, tf_step step, int32_t value) {
    return value == 0 || can_use_meta(g, step.player, value - 1);
}

void tf_choose_use_metamorphosis(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_did_something_else(g);
    tf_ops(g, step.player)->use_metamorphosis(g, step.player, value - 1);
}

bool tf_legal_switch_lane(const game* g, tf_step step, int32_t value) {
    return value == 0 || (in_hand(&g->players[step.player], value) && is_step(g, step.player, value - 1));
}

void tf_choose_switch_lane(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_did_something_else(g);
    tf_discard_hand_card(g, step.player, value - 1);
    if (g->players[step.player].life > 0) tf_switch_lane(g, g->players[step.player].team);
}

// ---------------------------------------------------------------- choices that several cards ask for

// a: cards still to discard
bool tf_legal_discard(const game* g, tf_step step, int32_t value) { return in_hand(&g->players[step.player], value); }

void tf_choose_discard(game* g, tf_step step, int32_t value) {
    tf_discard_hand_card(g, step.player, value - 1);
    if (step.a > 1) tf_then(g, TF_DISCARD, step.player, step.a - 1, 0, 0);
}

// a: farthest distance
bool tf_legal_knock_back(const game* g, tf_step step, int32_t value) {
    return value <= tf_min(step.a, tf_room_behind(g, step.player, tf_enemy(g, step.player)));
}

void tf_choose_knock_back(game* g, tf_step step, int32_t value) { tf_knock_back(g, step.player, value); }

bool tf_legal_step_beside(const game* g, tf_step step, int32_t value) {
    return value != 0 && tf_can_stand_beside(g, step.player, tf_enemy(g, step.player), value);
}

void tf_choose_step_beside(game* g, tf_step step, int32_t value) {
    int enemy = tf_enemy(g, step.player);
    tf_place(g, step.player, g->players[enemy].cell + value);
}

// a: farthest distance
bool tf_legal_move_enemy(const game* g, tf_step step, int32_t value) {
    int enemy = tf_enemy(g, step.player);
    return value == 0 || (value >= -step.a && value <= step.a && tf_same_lane(g, step.player, enemy) &&
                          tf_can_move_by(g, enemy, value));
}

void tf_choose_move_enemy(game* g, tf_step step, int32_t value) {
    int enemy = tf_enemy(g, step.player);
    tf_move(g, enemy, g->players[enemy].cell + value, TF_FORCED);
}

// Decides about the last revealed card. The first one lay on top of the deck, so
// going backwards puts them back in their old order. a: owner of the deck
bool tf_legal_keep_revealed(const game* g, tf_step step, int32_t value) {
    return g->revealed.size > 0 && (value || g->players[step.a].life > 0);
}

void tf_choose_keep_revealed(game* g, tf_step step, int32_t value) {
    tf_card card = tf_take_top(&g->revealed);
    if (value) {
        tf_push(&g->players[step.a].deck, card);
    } else {
        tf_log(g, "玩家 %d 的 %s 被棄掉", step.a + 1, tf_info(card)->name);
        tf_to_discard(g, step.a, card);
    }
    if (g->revealed.size > 0) tf_then(g, TF_KEEP_REVEALED, step.player, step.a, 0, 0);
}

// a: farthest distance, b: cards drawn for passing the enemy
bool tf_legal_glide(const game* g, tf_step step, int32_t value) {
    return value >= -step.a && value <= step.a && tf_can_move_by(g, step.player, value);
}
void tf_choose_glide(game* g, tf_step step, int32_t value) {
    int me = step.player, enemy = tf_enemy(g, me), side = tf_toward(g, me, enemy);
    tf_move(g, me, g->players[me].cell + value, TF_BY_SKILL);
    if (tf_same_lane(g, me, enemy) && tf_toward(g, me, enemy) != side) tf_draw(g, me, step.b);
}

// ---------------------------------------------------------------- effects that wait for earlier ones

// a: range, b: damage, to which the bonus of the use is added now
void tf_run_strike(game* g, tf_step step) { tf_strike(g, step.player, step.a, step.b + g->use.bonus); }

// a: cells
void tf_run_push_back(game* g, tf_step step) { tf_knock_back(g, step.player, step.a); }
