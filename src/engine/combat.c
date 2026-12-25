#include "rules.h"

void tf_check_winner(game* g) {
    int alive = -1;
    for (int pid = 0; pid < g->player_count; pid++) {
        if (g->players[pid].life == 0) continue;
        if (alive >= 0 && alive != g->players[pid].team) return;
        alive = g->players[pid].team;
    }
    g->winner = (int8_t)alive;
    tf_log(g, "遊戲結束");
}

// The cards of a defeated player stay where they are and are out of the game.
static void defeat(game* g, int pid) {
    tf_check_winner(g);
    if (g->winner >= 0) return;
    g->last_fallen = (int8_t)pid;
    tf_log(g, "玩家 %d 被擊敗", pid + 1);
    if (tf_ops(g, pid)->defeated) tf_ops(g, pid)->defeated(g, pid);
    for (int other = 0; other < g->player_count; other++)
        if (tf_opposes(g, other, pid) && tf_ops(g, other)->enemy_defeated)
            tf_ops(g, other)->enemy_defeated(g, other, pid);
}

static bool is_untouchable(const game* g, int pid) {
    return tf_ops(g, pid)->untouchable && tf_ops(g, pid)->untouchable(g, pid);
}

// Losing life is not damage: neither defense nor answers to damage apply.
int tf_lose_life(game* g, int pid, int amount) {
    player* p = &g->players[pid];
    if (is_untouchable(g, pid) || amount <= 0 || p->life == 0 || g->winner >= 0) return 0;
    amount = tf_min(amount, p->life);
    p->life = (uint8_t)(p->life - amount);
    tf_log(g, "玩家 %d 失去 %d 點生命，剩 %d", pid + 1, amount, p->life);
    if (p->life == 0) {
        defeat(g, pid);
    } else if (p->life <= p->ultimate_gate && !p->ultimate_taken) {
        p->ultimate_taken = true;
        tf_then(g, TF_TAKE_ULTIMATE, pid, 0, 0, 0);
    }
    return amount;
}

void tf_heal(game* g, int pid, int amount) {
    player* p = &g->players[pid];
    amount = tf_min(amount, p->max_life - p->life);
    if (amount <= 0 || p->life == 0) return;
    p->life = (uint8_t)(p->life + amount);
    tf_log(g, "玩家 %d 恢復 %d 點生命", pid + 1, amount);
}

void tf_gain_defense(game* g, int pid, int amount) {
    player* p = &g->players[pid];
    p->defense = (uint8_t)tf_min(p->max_defense, p->defense + tf_max(0, amount));
}

void tf_gain_energy(game* g, int pid, int amount) {
    player* p = &g->players[pid];
    p->energy = (uint8_t)tf_min(TF_MAX_ENERGY, p->energy + tf_max(0, amount));
}

void tf_damage(game* g, int source, int target, int amount) {
    tf_then(g, TF_DO_DAMAGE, target, source, tf_max(0, amount), 0);
}

bool tf_strike(game* g, int pid, int range, int amount) {
    if (!tf_in_range(g, pid, range)) {
        tf_log(g, "對手不在射程 %d 內", range);
        return false;
    }
    tf_damage(g, pid, tf_enemy(g, pid), amount);
    return true;
}

// Damage from an enemy may be reduced, first by what always applies and then by
// what the target decides to do about it.
void tf_run_damage(game* g, tf_step step) {
    int target = step.player, source = step.a;
    const character_ops* ops = tf_ops(g, target);
    g->incoming = step.b;
    if (g->players[source].team != g->players[target].team) {
        if (ops->reduce_damage) g->incoming = (int16_t)(g->incoming - ops->reduce_damage(g, target));
        if (ops->answer_damage) ops->answer_damage(g, target);
    }
    tf_then(g, TF_DO_TAKE_DAMAGE, target, source, 0, 0);
}

void tf_run_take_damage(game* g, tf_step step) {
    int target = step.player, source = step.a;
    player* p = &g->players[target];
    int amount = is_untouchable(g, target) ? 0 : tf_max(0, g->incoming);
    if (g->use.player == source && source != target) g->use.dealt = (int16_t)(g->use.dealt + amount);
    int absorbed = tf_min(amount, p->defense);
    p->defense = (uint8_t)(p->defense - absorbed);
    tf_log(g, "玩家 %d 受到 %d 點傷害，防禦抵銷 %d", target + 1, amount, absorbed);
    int lost = tf_lose_life(g, target, amount - absorbed);
    if (lost > 0 && g->winner < 0 && tf_ops(g, target)->hurt) tf_ops(g, target)->hurt(g, target, source, lost);
}
