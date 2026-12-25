#include "../rules.h"

enum { HAND_SIZE = 6 };

void tf_run_opening_hand(game* g, tf_step step) {
    tf_shuffle(g, &g->players[step.player].deck);
    tf_draw(g, step.player, step.a);
}

// Whoever draws again has to keep the second hand.
bool tf_legal_mulligan(const game* g, tf_step step, int32_t value) {
    (void)g;
    (void)step;
    (void)value;
    return true;
}
void tf_choose_mulligan(game* g, tf_step step, int32_t value) {
    if (value == 0) return;
    player* p = &g->players[step.player];
    int cards = p->hand.size;
    while (p->hand.size > 0) tf_push(&p->deck, tf_take_top(&p->hand));
    tf_shuffle(g, &p->deck);
    tf_log(g, "玩家 %d 重抽起手牌", step.player + 1);
    tf_draw(g, step.player, cards);
}

// What lasts from the last turn works before the clean-up takes the defense away.
void tf_run_start_turn(game* g, tf_step step) {
    int pid = step.player;
    player* p = &g->players[pid];
    const character_ops* ops = tf_ops(g, pid);
    g->turn_player = (int8_t)pid;
    g->turn_number++;
    g->acted = g->relic_used = false;
    g->use = g->previous = (tf_use){.kind = TF_USE_NONE, .player = (int8_t)pid};
    tf_log(g, "── 第 %d 回合：玩家 %d（%s）──", g->turn_number, pid + 1, ops->name);
    if (ops->lasting)
        for (int i = 0; i < p->lasting_count; i++) ops->lasting(g, pid, p->lasting[i]);
    if (ops->turn_start) ops->turn_start(g, pid);
    tf_then(g, TF_DO_CLEAN_UP, pid, 0, 0, 0);
    tf_then(g, TF_MENU, pid, 0, 0, 0);
}

static void clear_play(game* g, int pid) {
    player* p = &g->players[pid];
    while (p->play.size > 0) tf_to_discard(g, pid, tf_take(&p->play, 0));
}

void tf_run_clean_up(game* g, tf_step step) {
    int pid = step.player;
    player* p = &g->players[pid];
    clear_play(g, pid);
    while (p->lasting_count > 0) {
        tf_lasting ended = p->lasting[--p->lasting_count];
        tf_to_discard(g, pid, ended.card);
        if (ended.paid) tf_to_discard(g, pid, ended.paid);
    }
    if (tf_ops(g, pid)->clean_up) tf_ops(g, pid)->clean_up(g, pid);
    p->defense = 0;
}

void tf_run_end_turn(game* g, tf_step step) {
    int pid = step.player;
    g->players[pid].energy = 0;
    tf_discard_hand(g, pid);
    clear_play(g, pid);
    if (tf_ops(g, pid)->before_draw) tf_ops(g, pid)->before_draw(g, pid);
    for (int other = 0; other < g->player_count; other++)
        if (tf_opposes(g, other, pid) && tf_ops(g, other)->enemy_before_draw)
            tf_ops(g, other)->enemy_before_draw(g, other, pid);
    tf_then(g, TF_DO_DRAW_PHASE, pid, 0, 0, 0);
    tf_then(g, TF_DO_AFTER_DRAW, pid, 0, 0, 0);
    tf_then(g, TF_DO_NEXT_TURN, pid, 0, 0, 0);
}

void tf_run_draw_phase(game* g, tf_step step) {
    const character_ops* ops = tf_ops(g, step.player);
    tf_draw(g, step.player, HAND_SIZE + (ops->extra_draw ? ops->extra_draw(g, step.player) : 0));
}

void tf_run_after_draw(game* g, tf_step step) {
    const character_ops* ops = tf_ops(g, step.player);
    if (ops->after_draw) ops->after_draw(g, step.player);
    if (ops->turn_end) ops->turn_end(g, step.player);
}

// The turn of a defeated player goes to a team mate.
static int player_for_seat(const game* g, int seat) {
    int pid = g->turn_order[seat];
    if (g->players[pid].life > 0) return pid;
    for (int other = 0; other < g->player_count; other++)
        if (g->players[other].team == g->players[pid].team && g->players[other].life > 0) return other;
    return pid;
}

void tf_run_next_turn(game* g, tf_step step) {
    const character_ops* ops = tf_ops(g, step.player);
    tf_refill_relics(g);
    if (g->players[step.player].life > 0 && ops->takes_another_turn && ops->takes_another_turn(g, step.player)) {
        tf_then(g, TF_DO_START_TURN, step.player, 0, 0, 0);
        return;
    }
    g->turn_index = (uint8_t)((g->turn_index + 1) % g->player_count);
    tf_then(g, TF_DO_START_TURN, player_for_seat(g, g->turn_index), 0, 0, 0);
}

void tf_run_draw(game* g, tf_step step) { tf_draw(g, step.player, step.a); }
