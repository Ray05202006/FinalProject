#include <stdlib.h>

#include "rules.h"

bool tf_is_cell(const game* g, int cell) { return cell >= 0 && cell < g->cells; }

int tf_occupant(const game* g, int lane, int cell) {
    for (int pid = 0; pid < g->player_count; pid++)
        if (g->players[pid].life > 0 && g->players[pid].lane == lane && g->players[pid].cell == cell) return pid;
    return -1;
}

int tf_enemy(const game* g, int pid) { return g->players[pid].foe; }
bool tf_same_lane(const game* g, int a, int b) { return g->players[a].lane == g->players[b].lane; }

bool tf_opposes(const game* g, int other, int pid) {
    return g->players[other].team != g->players[pid].team && g->players[other].life > 0;
}

void tf_face(game* g) {
    if (g->player_count == 2) return;  // always the other one
    g->faced = (uint8_t)tf_alive(g);
    for (int pid = 0; pid < g->player_count; pid++) {
        int found = -1;
        for (int other = 0; other < g->player_count; other++)
            if (tf_opposes(g, other, pid) && (found < 0 || tf_same_lane(g, other, pid))) found = other;
        if (found >= 0) g->players[pid].foe = (int8_t)found;
    }
}

int tf_distance(const game* g, int a, int b) { return abs(g->players[a].cell - g->players[b].cell); }
int tf_toward(const game* g, int from, int to) { return g->players[to].cell > g->players[from].cell ? 1 : -1; }

bool tf_in_range(const game* g, int pid, int range) {
    int enemy = tf_enemy(g, pid);
    bool meets = tf_same_lane(g, pid, enemy), near = tf_distance(g, pid, enemy) <= range;
    return meets & near;
}

static void arrive(game* g, int pid) {
    TF_EACH_OPPONENT(g, other, pid)
        if (tf_ops(g, other)->arrived && tf_same_lane(g, other, pid))
            tf_ops(g, other)->arrived(g, other, pid);
}

void tf_place(game* g, int pid, int cell) {
    player* p = &g->players[pid];
    if (!tf_is_cell(g, cell) || p->cell == cell) return;
    p->cell = (uint8_t)cell;
    tf_log(g, "玩家 %d 移動到第 %d 格", pid + 1, cell + 1);
    arrive(g, pid);
}

void tf_move(game* g, int pid, int cell, tf_move_reason reason) {
    int enemy = tf_enemy(g, pid), from = g->players[pid].cell, between = g->players[enemy].cell;
    bool passed = tf_same_lane(g, pid, enemy) &&
                  ((from < between && between < cell) || (cell < between && between < from));
    tf_place(g, pid, cell);
    if (!passed || reason == TF_FORCED) return;
    if (tf_ops(g, pid)->passed) tf_ops(g, pid)->passed(g, pid, pid, reason);
    if (tf_ops(g, enemy)->passed) tf_ops(g, enemy)->passed(g, enemy, pid, reason);
}

bool tf_can_move_by(const game* g, int pid, int distance) {
    const player* p = &g->players[pid];
    int cell = p->cell + distance;
    if (!tf_is_cell(g, cell)) return false;
    int occupant = tf_occupant(g, p->lane, cell);
    return occupant < 0 || occupant == pid;
}

// A move goes the full distance and past an enemy, but stops at the edge of the
// board, or one cell early instead of on top of someone.
int tf_landing(const game* g, int pid, int side, int distance) {
    const player* p = &g->players[pid];
    int cell = tf_max(0, tf_min(g->cells - 1, p->cell + side * distance));
    while (cell != p->cell && tf_occupant(g, p->lane, cell) >= 0) cell -= side;
    return cell;
}

// Cells behind the enemy, seen from pid.
int tf_room_behind(const game* g, int pid, int enemy) {
    int cell = g->players[enemy].cell;
    return tf_toward(g, pid, enemy) > 0 ? g->cells - 1 - cell : cell;
}

void tf_knock_back(game* g, int pid, int cells) {
    int enemy = tf_enemy(g, pid);
    cells = tf_min(cells, tf_room_behind(g, pid, enemy));
    tf_move(g, enemy, g->players[enemy].cell + tf_toward(g, pid, enemy) * cells, TF_FORCED);
}

bool tf_at_edge(const game* g, int pid) {
    return g->players[pid].cell == 0 || g->players[pid].cell == g->cells - 1;
}

bool tf_can_stand_beside(const game* g, int pid, int other, int side) {
    int cell = g->players[other].cell + side;
    if (!tf_same_lane(g, pid, other)) return false;
    if (!tf_is_cell(g, cell)) return false;
    int occupant = tf_occupant(g, g->players[other].lane, cell);
    return occupant < 0 || occupant == pid;
}

// ---------------------------------------------------------------- two lanes

static int living(const game* g, int team) {
    int count = 0;
    for (int pid = 0; pid < g->player_count; pid++) count += g->players[pid].team == team && g->players[pid].life > 0;
    return count;
}

// Partners change places, so both of them need a free cell on the other side.
bool tf_can_switch_lane(const game* g, int pid) {
    int team = g->players[pid].team;
    if (g->player_count <= 2 || (living(g, team) == 1 && living(g, 1 - team) == 1)) return false;
    for (int mate = 0; mate < g->player_count; mate++) {
        const player* p = &g->players[mate];
        if (p->team != team || p->life == 0) continue;
        int occupant = tf_occupant(g, 1 - p->lane, p->cell);
        if (occupant >= 0 && g->players[occupant].team != team) return false;
    }
    return true;
}

// Everyone meets somebody new, which counts as arriving for both sides.
static void meet(game* g) {
    tf_face(g);
    for (int pid = 0; pid < g->player_count; pid++)
        if (g->players[pid].life > 0) arrive(g, pid);
}

void tf_switch_lane(game* g, int team) {
    for (int pid = 0; pid < g->player_count; pid++) {
        player* p = &g->players[pid];
        if (p->team != team) continue;
        p->lane = (uint8_t)(1 - p->lane);
        if (p->life > 0) tf_log(g, "玩家 %d 換到第 %d 軌道", pid + 1, p->lane + 1);
    }
    meet(g);
}

int tf_starting_cell(const game* g, int team) { return g->cells / 2 + (team == 0 ? -1 : 1); }

bool tf_must_regroup(const game* g) {
    if (g->last_fallen < 0 || living(g, 0) != 1 || living(g, 1) != 1) return false;
    int team = g->players[g->last_fallen].team;
    for (int pid = 0; pid < g->player_count; pid++)
        if (g->players[pid].life > 0 && g->players[pid].team == team) return !tf_same_lane(g, pid, tf_enemy(g, pid));
    return false;
}

// The one who has just lost a partner goes to the other lane.
void tf_run_regroup(game* g, tf_step step) {
    int me = step.player, enemy = tf_enemy(g, me);
    player* p = &g->players[me];
    p->lane = g->players[enemy].lane;
    if (p->cell == g->players[enemy].cell) {
        int near = tf_starting_cell(g, 0), far = tf_starting_cell(g, 1), cell = p->cell;
        p->cell = (uint8_t)(abs(near - cell) > abs(far - cell) ? near : far);
        if (abs(near - cell) == abs(far - cell)) p->cell = (uint8_t)tf_starting_cell(g, p->team);
    }
    tf_log(g, "玩家 %d 換到第 %d 軌道的第 %d 格", me + 1, p->lane + 1, p->cell + 1);
    meet(g);
}
