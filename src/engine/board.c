#include <stdlib.h>

#include "rules.h"

bool tf_is_cell(int cell) { return cell >= 0 && cell < TF_CELLS; }

int tf_occupant(const game* g, int lane, int cell) {
    for (int pid = 0; pid < g->player_count; pid++)
        if (g->players[pid].life > 0 && g->players[pid].lane == lane && g->players[pid].cell == cell) return pid;
    return -1;
}

// An enemy in the same lane if there is one.
int tf_enemy(const game* g, int pid) {
    int found = -1;
    for (int other = 0; other < g->player_count; other++) {
        const player* p = &g->players[other];
        if (p->team == g->players[pid].team) continue;
        if (found < 0 || (p->life > 0 && p->lane == g->players[pid].lane)) found = other;
    }
    return found;
}

int tf_distance(const game* g, int a, int b) { return abs(g->players[a].cell - g->players[b].cell); }
int tf_toward(const game* g, int from, int to) { return g->players[to].cell > g->players[from].cell ? 1 : -1; }

bool tf_in_range(const game* g, int pid, int range) {
    int enemy = tf_enemy(g, pid);
    return g->players[enemy].lane == g->players[pid].lane && tf_distance(g, pid, enemy) <= range;
}

void tf_place(game* g, int pid, int cell) {
    player* p = &g->players[pid];
    if (!tf_is_cell(cell) || p->cell == cell) return;
    p->cell = (uint8_t)cell;
    tf_log(g, "玩家 %d 移動到第 %d 格", pid + 1, cell + 1);
    for (int other = 0; other < g->player_count; other++)
        if (tf_ops(g, other)->arrived) tf_ops(g, other)->arrived(g, other, pid);
}

void tf_move(game* g, int pid, int cell, tf_move_reason reason) {
    int enemy = tf_enemy(g, pid), from = g->players[pid].cell, between = g->players[enemy].cell;
    bool passed = g->players[enemy].lane == g->players[pid].lane &&
                  ((from < between && between < cell) || (cell < between && between < from));
    tf_place(g, pid, cell);
    if (!passed || reason == TF_FORCED) return;
    if (tf_ops(g, pid)->passed) tf_ops(g, pid)->passed(g, pid, pid, reason);
    if (tf_ops(g, enemy)->passed) tf_ops(g, enemy)->passed(g, enemy, pid, reason);
}

bool tf_can_move_by(const game* g, int pid, int distance) {
    const player* p = &g->players[pid];
    int cell = p->cell + distance;
    if (!tf_is_cell(cell)) return false;
    int occupant = tf_occupant(g, p->lane, cell);
    return occupant < 0 || occupant == pid;
}

// Cells behind the enemy, seen from pid.
int tf_room_behind(const game* g, int pid, int enemy) {
    int cell = g->players[enemy].cell;
    return tf_toward(g, pid, enemy) > 0 ? TF_CELLS - 1 - cell : cell;
}

void tf_knock_back(game* g, int pid, int cells) {
    int enemy = tf_enemy(g, pid);
    cells = tf_min(cells, tf_room_behind(g, pid, enemy));
    tf_move(g, enemy, g->players[enemy].cell + tf_toward(g, pid, enemy) * cells, TF_FORCED);
}

bool tf_at_edge(const game* g, int pid) {
    return g->players[pid].cell == 0 || g->players[pid].cell == TF_CELLS - 1;
}

bool tf_can_stand_beside(const game* g, int pid, int other, int side) {
    int cell = g->players[other].cell + side;
    if (!tf_is_cell(cell)) return false;
    int occupant = tf_occupant(g, g->players[other].lane, cell);
    return occupant < 0 || occupant == pid;
}
