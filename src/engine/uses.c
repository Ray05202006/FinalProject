#include "rules.h"

bool tf_somebody_blocks_matches(const game* g, enum tf_slot slot) {
    for (int other = 0; other < g->player_count; other++)
        if (tf_ops(g, other)->blocks_matches && g->players[other].life > 0 && tf_ops(g, other)->blocks_matches(g, other, slot))
            return true;
    return false;
}

// More value never makes the range shorter, so one number says it all.
// distance: to the enemy, or TF_OUT_OF_REACH in the other lane
static inline int least_payment(const game* g, int pid, int distance, tf_card skill, int skill_index) {
    const character_ops* ops = tf_ops(g, pid);
    const tf_card_info* info = tf_info(skill);
    int missing = info->range == TF_ANY_RANGE ? 0 : distance - info->range;
    if (ops->extra_range && missing > 0 && distance < TF_OUT_OF_REACH) missing -= ops->extra_range(g, pid, skill, skill_index);
    int least = info->range_grows && distance < TF_OUT_OF_REACH ? missing : TF_OUT_OF_REACH;
    return missing <= 0 ? 0 : least;
}

static inline int distance_to_enemy(const game* g, int pid) {
    int enemy = tf_enemy(g, pid), distance = tf_distance(g, pid, enemy);
    return tf_same_lane(g, pid, enemy) ? distance : TF_OUT_OF_REACH;
}

int tf_least_payment(const game* g, int pid, int skill_index) {
    return least_payment(g, pid, distance_to_enemy(g, pid), g->players[pid].hand.at[skill_index], skill_index);
}

// Life may stand in for a basic card.
static TF_RARE tf_set bleeding(const game* g, int pid, int least) {
    tf_set found = 0;
    for (int level = tf_max(least, 1); level <= 3; level++) found |= tf_set_of(tf_can_bleed(g, pid, level), -level);
    return found;
}

// The kinds of cards that are worth at least `least` in the slot.
static inline tf_kinds paying_kinds(const game* g, int pid, enum tf_slot slot, int least) {
    return tf_worth(g, pid, slot, tf_basic_types(g, pid, slot, TF_TYPE(TF_CARD_MATCH)), least);
}

tf_set tf_payments(const game* g, int pid, enum tf_slot slot, int least) {
    tf_set found = tf_places_of(&g->players[pid].hand, paying_kinds(g, pid, slot, least)) << (1 - TF_SET_FIRST);
    return tf_ops(g, pid)->can_bleed ? found | bleeding(g, pid, least) : found;
}

bool tf_can_pay_basic(const game* g, int pid, int skill_index) {
    int least = tf_least_payment(g, pid, skill_index);
    if (least == TF_OUT_OF_REACH) return false;
    const tf_pile* hand = &g->players[pid].hand;
    tf_kinds kinds = paying_kinds(g, pid, tf_skill_slot(hand->at[skill_index]), least);
    for (int i = 0; i < hand->size; i++)
        if (i != skill_index && tf_is_type(hand->at[i], kinds)) return true;
    return tf_ops(g, pid)->can_bleed && bleeding(g, pid, least) != 0;
}

bool tf_can_pay(const game* g, int pid, int skill_index) {
    return tf_can_pay_basic(g, pid, skill_index) ||
           (tf_can_skip_basic(g, pid) && tf_skill_reaches(g, pid, skill_index, 0));
}

// one_is_enough: stops at the first one
static inline __attribute__((always_inline)) tf_set find_usable_skills(const game* g, int pid, tf_kinds held,
                                                                        const tf_kinds types[TF_SLOT_COUNT], bool one_is_enough) {
    const character_ops* ops = tf_ops(g, pid);
    const player* p = &g->players[pid];
    tf_set found = 0;
    if (!(held & TF_SKILL_TYPES) || (ops->skills_are_basics && ops->skills_are_basics(g, pid))) return 0;
    uint64_t skills = tf_places_of(&p->hand, TF_SKILL_TYPES) & ((1ULL << TF_SET_CARDS) - 1);
    int distance = distance_to_enemy(g, pid), skips = tf_can_skip_basic(g, pid);
    for (; skills; skills &= skills - 1) {
        int i = __builtin_ctzll(skills), least = least_payment(g, pid, distance, p->hand.at[i], i);
        // A skill cannot pay for itself, but no skill is a basic card here.
        enum tf_slot slot = tf_skill_slot(p->hand.at[i]);
        bool paid = (held & tf_worth(g, pid, slot, types[slot], least)) != 0;
        if (ops->can_bleed) paid |= bleeding(g, pid, least) != 0;
        found |= tf_set_of((paid | (skips & (least == 0))) & tf_belongs_to(p->hand.at[i], p->character), i + 1);
        if (one_is_enough && found) break;
    }
    return found;
}

tf_set tf_usable_skills(const game* g, int pid, tf_kinds held, const tf_kinds types[TF_SLOT_COUNT]) {
    return find_usable_skills(g, pid, held, types, false);
}

bool tf_can_use_a_skill(const game* g, int pid, tf_kinds held, const tf_kinds types[TF_SLOT_COUNT]) {
    return find_usable_skills(g, pid, held, types, true) != 0;
}

static TF_RARE void note_use(game* g, int pid, tf_card card) {
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->enemy_used)
            tf_ops(g, other)->enemy_used(g, other, pid, card);
}

void tf_play_from_hand(game* g, int pid, int index) {
    player* p = &g->players[pid];
    tf_card card = tf_take(&p->hand, index);
    tf_push(&p->play, card);
    if (tf_is_type(card, TF_REACTIVE_TYPES)) note_use(g, pid, card);
}

void tf_begin_skill(game* g, int pid, int skill_index, int paid_index, int o) {
    player* p = &g->players[pid];
    tf_card skill = p->hand.at[skill_index];
    tf_card paid = paid_index >= 0 ? p->hand.at[paid_index] : TF_NO_CARD;
    enum tf_slot slot = tf_skill_slot(skill);
    g->use = (tf_use){.kind = TF_USE_SKILL,
                      .player = (int8_t)pid,
                      .slot = (uint8_t)slot,
                      .card = skill,
                      .paid = paid,
                      .level = (uint8_t)tf_level(skill),
                      .o = (int16_t)o};
    g->acted = true;
    tf_log(g, "玩家 %d 使用技能 %s（%s）", pid + 1, tf_info(skill)->name, paid ? tf_info(paid)->name : "沒有基本牌");
    if (paid && tf_ops(g, pid)->played_basic) tf_ops(g, pid)->played_basic(g, pid, paid, slot);
    tf_play_from_hand(g, pid, skill_index);
    if (paid) tf_play_from_hand(g, pid, paid_index > skill_index ? paid_index - 1 : paid_index);
    tf_repeat_use(g, pid);
}

static int attack_range(const game* g, int pid) {
    const character_ops* ops = tf_ops(g, pid);
    return ops->attacks_anywhere && ops->attacks_anywhere(g, pid) ? TF_MAX_CELLS : 1;
}

bool tf_action_reaches(const game* g, int pid, enum tf_slot slot) {
    return slot != TF_ATTACK || tf_in_range(g, pid, attack_range(g, pid));
}

bool tf_can_repeat(const game* g, int pid, const tf_use* use) {
    if (use->kind == TF_USE_SKILL) return use->o >= least_payment(g, pid, distance_to_enemy(g, pid), use->card, -1);
    return use->kind == TF_USE_ACTION && tf_action_reaches(g, pid, (enum tf_slot)use->slot);
}

void tf_repeat_use(game* g, int pid) {
    g->use.dealt = g->use.awaken = g->use.range_bonus = g->use.bonus = 0;
    if (tf_ops(g, pid)->before_use) tf_ops(g, pid)->before_use(g, pid);
    tf_then(g, g->use.kind == TF_USE_SKILL ? TF_DO_RESOLVE_SKILL : TF_DO_RESOLVE_ACTION, pid, 0, 0, 0);
    tf_then(g, TF_DO_USE_DONE, pid, 0, 0, 0);
}

static void take_from_play(player* p, tf_card card) {
    for (int i = p->play.size - 1; i >= 0; i--) {
        if (p->play.at[i] != card) continue;
        tf_take(&p->play, i);
        return;
    }
}

void tf_make_lasting(game* g, int pid) {
    player* p = &g->players[pid];
    if (p->lasting_count == TF_MAX_LASTING) return;
    take_from_play(p, g->use.card);
    if (g->use.paid) take_from_play(p, g->use.paid);
    p->lasting[p->lasting_count++] = (tf_lasting){g->use.card, g->use.paid, (uint8_t)g->use.o};
}

void tf_run_resolve_action(game* g, tf_step step) {
    int pid = step.player;
    const character_ops* ops = tf_ops(g, pid);
    tf_use* use = &g->use;
    tf_gain_energy(g, pid, use->energy);
    switch ((enum tf_slot)use->slot) {
        case TF_ATTACK:
            tf_log(g, "玩家 %d 攻擊 %d", pid + 1, use->o + use->bonus);
            tf_strike(g, pid, attack_range(g, pid), use->o + use->bonus);
            break;
        case TF_DEFENSE:
            if (ops->cannot_defend && ops->cannot_defend(g, pid)) break;
            tf_log(g, "玩家 %d 防禦 %d", pid + 1, use->o);
            tf_gain_defense(g, pid, use->o);
            break;
        default: {
            int cells = use->o + use->bonus;
            if (cells <= 0) break;
            bool stuck = tf_landing(g, pid, -1, cells) == g->players[pid].cell && tf_landing(g, pid, 1, cells) == g->players[pid].cell;
            if (tf_leaves_out(g, 3, stuck)) tf_log(g, "玩家 %d 兩邊都走不動，留在原地", pid + 1);
            else tf_then(g, TF_MOVE_DIRECTION, pid, cells, 0, 0);
            break;
        }
    }
}

void tf_run_resolve_skill(game* g, tf_step step) {
    tf_use use = g->use;
    tf_ops(g, step.player)->skill(g, step.player, &use);
}

void tf_run_resolve_ultimate(game* g, tf_step step) {
    tf_ops(g, step.player)->ultimate(g, step.player, (tf_card)step.a);
    g->previous.kind = TF_USE_NONE;
}

void tf_offer(game* g, int pid, tf_card card, int x) { tf_then(g, TF_APPLY_EFFECT, pid, card, x, 0); }

// a: the card, b: x of the character's functions
bool tf_legal_apply_effect(const game* g, tf_step step, int32_t value) {
    return value == 0 || tf_ops(g, step.player)->can_apply(g, step.player, (tf_card)step.a, step.b);
}
tf_set tf_legal_set_apply_effect(const game* g, tf_step step) {
    return tf_set_of(true, 0) | tf_set_of(tf_legal_apply_effect(g, step, 1), 1);
}
void tf_choose_apply_effect(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_log(g, "玩家 %d 發動 %s", step.player + 1, tf_info((tf_card)step.a)->name);
    tf_ops(g, step.player)->apply(g, step.player, (tf_card)step.a, step.b);
}

void tf_run_use_done(game* g, tf_step step) {
    if (tf_ops(g, step.player)->after_use) tf_ops(g, step.player)->after_use(g, step.player);
    g->previous = g->use;
}
