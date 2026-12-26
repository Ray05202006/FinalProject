#include <string.h>

#include "rules.h"

bool tf_is_skill(tf_card card) {
    int type = tf_info(card)->type;
    return type >= TF_CARD_SKILL_ATTACK && type <= TF_CARD_SKILL_MOVE;
}

bool tf_is_basic(tf_card card) { return card >= 1 && card <= TF_BASIC_CARDS; }

enum tf_slot tf_skill_slot(tf_card skill) { return (enum tf_slot)(tf_info(skill)->type - TF_CARD_SKILL_ATTACK); }

bool tf_fits(const game* g, tf_card card, enum tf_slot slot) {
    int type = tf_info(card)->type;
    if (type != TF_CARD_MATCH) return type == TF_CARD_ATTACK + (int)slot || type == TF_CARD_GENERAL;
    for (int other = 0; other < g->player_count; other++)
        if (g->players[other].life > 0 && tf_ops(g, other)->blocks_basic &&
            tf_ops(g, other)->blocks_basic(g, other, card, slot)) return false;
    return true;
}

bool tf_hand_fits(const game* g, int pid, int32_t value, enum tf_slot slot) {
    const player* p = &g->players[pid];
    return value >= 1 && value <= p->hand.size && tf_fits(g, p->hand.at[value - 1], slot);
}

static int basic_level(const game* g, int pid, tf_card card, enum tf_slot slot) {
    const character_ops* ops = tf_ops(g, pid);
    if (tf_fits(g, card, slot)) return tf_info(card)->level;
    return ops->basic_level ? ops->basic_level(g, pid, card, slot) : -1;
}

// Matches work like a general card, but nobody gains energy from playing them.
int tf_basic_energy(const game* g, int pid, tf_card card, enum tf_slot slot) {
    return tf_info(card)->type == TF_CARD_MATCH ? 0 : tf_max(0, basic_level(g, pid, card, slot));
}

int tf_basic_value(const game* g, int pid, tf_card card, enum tf_slot slot) {
    const character_ops* ops = tf_ops(g, pid);
    int level = basic_level(g, pid, card, slot);
    if (level <= 0) return level;
    return tf_max(0, level + (ops->basic_bonus ? ops->basic_bonus(g, pid, slot) : 0));
}

// Some characters come to use their skill cards as basic cards.
bool tf_is_basic_for(const game* g, int pid, tf_card card) {
    const character_ops* ops = tf_ops(g, pid);
    return tf_is_basic(card) || (tf_is_skill(card) && tf_info(card)->owner == g->players[pid].character &&
                                 ops->skills_are_basics && ops->skills_are_basics(g, pid));
}

bool tf_has_basic(const game* g, int pid, enum tf_slot slot) {
    const player* p = &g->players[pid];
    for (int i = 0; i < p->hand.size; i++)
        if (tf_basic_value(g, pid, p->hand.at[i], slot) >= 0) return true;
    return false;
}

bool tf_can_bleed(const game* g, int pid, int level) {
    return tf_ops(g, pid)->can_bleed && tf_ops(g, pid)->can_bleed(g, pid, level);
}

bool tf_can_skip_basic(const game* g, int pid) {
    return tf_ops(g, pid)->can_skip_basic && tf_ops(g, pid)->can_skip_basic(g, pid);
}

static bool reaches(const game* g, int pid, tf_card skill, int skill_index, int o) {
    const character_ops* ops = tf_ops(g, pid);
    const tf_card_info* info = tf_info(skill);
    if (info->range == TF_ANY_RANGE) return true;
    int extra = ops->extra_range ? ops->extra_range(g, pid, skill, skill_index) : 0;
    return tf_in_range(g, pid, info->range + (info->range_grows ? o : 0) + extra);
}

bool tf_skill_reaches(const game* g, int pid, int skill_index, int o) {
    return reaches(g, pid, g->players[pid].hand.at[skill_index], skill_index, o);
}

bool tf_can_pay_basic(const game* g, int pid, int skill_index) {
    const player* p = &g->players[pid];
    enum tf_slot slot = tf_skill_slot(p->hand.at[skill_index]);
    for (int i = 0; i < p->hand.size; i++) {
        int o = i == skill_index ? -1 : tf_basic_value(g, pid, p->hand.at[i], slot);
        if (o >= 0 && tf_skill_reaches(g, pid, skill_index, o)) return true;
    }
    for (int level = 1; level <= 3; level++)
        if (tf_can_bleed(g, pid, level) && tf_skill_reaches(g, pid, skill_index, level)) return true;
    return false;
}

bool tf_can_pay(const game* g, int pid, int skill_index) {
    return tf_can_pay_basic(g, pid, skill_index) ||
           (tf_can_skip_basic(g, pid) && tf_skill_reaches(g, pid, skill_index, 0));
}

static void note_use(game* g, int pid, tf_card card) {
    for (int other = 0; other < g->player_count; other++)
        if (tf_opposes(g, other, pid) && tf_ops(g, other)->enemy_used)
            tf_ops(g, other)->enemy_used(g, other, pid, card);
}

void tf_play_from_hand(game* g, int pid, int index) {
    player* p = &g->players[pid];
    tf_card card = tf_take(&p->hand, index);
    tf_push(&p->play, card);
    note_use(g, pid, card);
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
                      .level = tf_info(skill)->level,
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
    if (use->kind == TF_USE_SKILL) return reaches(g, pid, use->card, -1, use->o);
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
