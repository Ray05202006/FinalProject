#include "rules.h"

// Matches fit everywhere, unless somebody forbids it.
bool tf_match_fits(const game* g, tf_card match, enum tf_slot slot) {
    for (int other = 0; other < g->player_count; other++)
        if (g->players[other].life > 0 && tf_ops(g, other)->blocks_basic &&
            tf_ops(g, other)->blocks_basic(g, other, match, slot)) return false;
    return true;
}

int tf_unusual_level(const game* g, int pid, tf_card card, enum tf_slot slot) {
    const character_ops* ops = tf_ops(g, pid);
    if (tf_is_type(card, TF_TYPE(TF_CARD_MATCH)) && tf_match_fits(g, card, slot)) return tf_level(card);
    return ops->basic_level ? ops->basic_level(g, pid, card, slot) : -1;
}

int tf_changed_value(const game* g, int pid, int level, enum tf_slot slot) {
    return tf_max(0, level + tf_ops(g, pid)->basic_bonus(g, pid, slot));
}

// Matches work like a general card, but nobody gains energy from playing them.
int tf_basic_energy(const game* g, int pid, tf_card card, enum tf_slot slot) {
    return tf_is_type(card, TF_TYPE(TF_CARD_MATCH)) ? 0 : tf_max(0, tf_basic_level(g, pid, card, slot));
}

static TF_RARE bool has_unusual_basic(const game* g, int pid, enum tf_slot slot) {
    const tf_pile* hand = &g->players[pid].hand;
    for (int i = 0; i < hand->size; i++)
        if (tf_unusual_level(g, pid, hand->at[i], slot) >= 0) return true;
    return false;
}

bool tf_has_basic(const game* g, int pid, enum tf_slot slot) {
    const tf_pile* hand = &g->players[pid].hand;
    uint32_t usual = tf_slot_types(slot), held = 0;
    for (int i = 0; i < hand->size; i++) {
        held |= tf_card_traits[hand->at[i]];
        if (held & usual) return true;
    }
    return (held & tf_unusual_types(g, pid)) && has_unusual_basic(g, pid, slot);
}

// More value never makes the range shorter, so one number says it all.
static int least_payment(const game* g, int pid, tf_card skill, int skill_index) {
    const character_ops* ops = tf_ops(g, pid);
    const tf_card_info* info = tf_info(skill);
    if (info->range == TF_ANY_RANGE) return 0;
    int enemy = tf_enemy(g, pid);
    if (!tf_same_lane(g, pid, enemy)) return TF_OUT_OF_REACH;
    int missing = tf_distance(g, pid, enemy) - info->range;
    if (missing > 0 && ops->extra_range) missing -= ops->extra_range(g, pid, skill, skill_index);
    return missing <= 0 ? 0 : info->range_grows ? missing : TF_OUT_OF_REACH;
}

int tf_least_payment(const game* g, int pid, int skill_index) {
    return least_payment(g, pid, g->players[pid].hand.at[skill_index], skill_index);
}

bool tf_can_pay_basic(const game* g, int pid, int skill_index) {
    const tf_pile* hand = &g->players[pid].hand;
    int least = tf_least_payment(g, pid, skill_index);
    if (least == TF_OUT_OF_REACH) return false;
    enum tf_slot slot = tf_skill_slot(hand->at[skill_index]);
    for (int i = 0; i < hand->size; i++)
        if (i != skill_index && tf_basic_value(g, pid, hand->at[i], slot) >= least) return true;
    for (int level = 1; level <= 3; level++)
        if (level >= least && tf_can_bleed(g, pid, level)) return true;
    return false;
}

bool tf_can_pay(const game* g, int pid, int skill_index) {
    return tf_can_pay_basic(g, pid, skill_index) ||
           (tf_can_skip_basic(g, pid) && tf_skill_reaches(g, pid, skill_index, 0));
}

// Most skills need no more than a card of their slot, whatever it is worth.
static bool is_usable(const game* g, int pid, int index, uint32_t held) {
    tf_card card = g->players[pid].hand.at[index];
    if (!tf_belongs_to(card, g->players[pid].character)) return false;
    int least = tf_least_payment(g, pid, index);
    if (least == TF_OUT_OF_REACH) return false;
    return (least == 0 && (held & tf_slot_types(tf_skill_slot(card)))) || tf_can_pay(g, pid, index);
}

tf_set tf_usable_skills(const game* g, int pid, uint32_t held) {
    const character_ops* ops = tf_ops(g, pid);
    const tf_pile* hand = &g->players[pid].hand;
    tf_set found = 0;
    if (!(held & TF_SKILL_TYPES) || (ops->skills_are_basics && ops->skills_are_basics(g, pid))) return 0;
    uint64_t skills = tf_places_of(hand, TF_SKILL_TYPES) & ((1ULL << TF_SET_CARDS) - 1);
    for (; skills; skills &= skills - 1) {
        int i = __builtin_ctzll(skills);
        found |= tf_set_of(is_usable(g, pid, i, held), i + 1);
    }
    return found;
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
    if (use->kind == TF_USE_SKILL) return use->o >= least_payment(g, pid, use->card, -1);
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
        default:
            if (use->o + use->bonus > 0) tf_then(g, TF_MOVE_DIRECTION, pid, use->o + use->bonus, 0, 0);
            break;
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
void tf_choose_apply_effect(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    tf_log(g, "玩家 %d 發動 %s", step.player + 1, tf_info((tf_card)step.a)->name);
    tf_ops(g, step.player)->apply(g, step.player, (tf_card)step.a, step.b);
}

void tf_run_use_done(game* g, tf_step step) {
    if (tf_ops(g, step.player)->after_use) tf_ops(g, step.player)->after_use(g, step.player);
    g->previous = g->use;
}
