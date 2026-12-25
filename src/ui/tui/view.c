#include "view.h"

#include <ncurses.h>
#include <stdarg.h>
#include <string.h>

#include "screen.h"

enum { WIDE = 70, MAX_CELL_WIDTH = 8, RELIC_WIDTH = 4, OPTION_ROWS = 5 };

static const char* seat_name(const view* v, int pid) {
    if (pid == v->viewer) return "你";
    return v->g->players[pid].team == v->g->players[v->viewer].team ? "隊友" : "對手";
}

static int seat_color(const view* v, int pid) {
    if (pid == v->viewer) return COLOR_GOOD;
    return v->g->players[pid].team == v->g->players[v->viewer].team ? COLOR_TITLE : COLOR_LIFE;
}

static int put_meter(area a, int row, int column, int color, const char* name, int value, int max) {
    enum { LENGTH = 10 };
    char bar[LENGTH * 4 + 1] = "";
    int filled = max > 0 ? (value * LENGTH + max - 1) / max : 0;
    for (int i = 0; i < LENGTH; i++) strcat(bar, i < filled ? "█" : "░");
    column = put_text(a, row, column, COLOR_TEXT, "%s ", name);
    column = put_text(a, row, column, color, "%s", bar);
    return put_text(a, row, column, STYLE_BOLD, " %d/%d   ", value, max);
}

// Draws nothing below the area; returns how many rows all the cards need.
static int draw_hand(area a, int row, const player* p) {
    int first = row, column = put_text(a, row, 0, COLOR_TEXT, "手牌 ");
    for (int i = 0; i < p->hand.size; i++) {
        const tf_card_info* card = tf_info(p->hand.at[i]);
        if (column + text_width(card->name) + 3 > a.width) {
            row++;
            column = 5;
        }
        int color = card->owner != TF_NO_CHARACTER ? COLOR_MAGIC : COLOR_TEXT;
        column = put_text(a, row, column, STYLE_DIM, "%d", i + 1);
        column = put_text(a, row, column, color, "%s ", card->name);
    }
    return row - first + 1;
}

static void draw_player(const view* v, int pid, area where) {
    const player* p = &v->g->players[pid];
    char title[128], status[256];
    bool turn = v->g->turn_player == pid;
    snprintf(title, sizeof(title), "%s（玩家 %d）：%s%s", seat_name(v, pid), pid + 1,
             tf_character_name(p->character), turn ? "（回合中）" : "");
    area a = put_frame(where, turn ? COLOR_GOOD : COLOR_TEXT, title);
    if (p->life == 0) {
        put_text(a, 0, 0, STYLE_DIM, "已被擊敗");
        return;
    }

    int column;
    if (where.width >= WIDE) {
        column = put_meter(a, 0, 0, COLOR_LIFE, "生命", p->life, p->max_life);
        column = put_meter(a, 0, column, COLOR_SHIELD, "防禦", p->defense, p->max_defense);
    } else {
        column = put_text(a, 0, 0, COLOR_LIFE | STYLE_BOLD, "生命 %d/%d  ", p->life, p->max_life);
        column = put_text(a, 0, column, COLOR_SHIELD | STYLE_BOLD, "防禦 %d/%d  ", p->defense, p->max_defense);
    }
    put_text(a, 0, column, COLOR_ENERGY | STYLE_BOLD, "能量 %d", p->energy);

    column = put_text(a, 1, 0, COLOR_TEXT, "牌庫 %d  棄牌 %d  ", p->deck.size, p->discard.size);
    if (pid != v->viewer) column = put_text(a, 1, column, COLOR_TEXT, "手牌 %d  ", p->hand.size);
    column = put_text(a, 1, column, COLOR_TEXT, "蛻變 %d  ", p->metamorphosis.size);
    if (p->lasting_count > 0) column = put_text(a, 1, column, COLOR_MAGIC, "持續效果 %d  ", p->lasting_count);
    if (!p->ultimate_taken) put_text(a, 1, column, STYLE_DIM, "必殺閥值 %d", p->ultimate_gate);

    tf_character_status(v->g, pid, status, sizeof(status));
    put_text(a, 2, 0, COLOR_MAGIC, "%s", status);
    if (pid == v->viewer) draw_hand(a, status[0] ? 3 : 2, p);
}

// Rows of the frame that show the player at the keyboard with the whole hand.
static int own_rows(const view* v, int width) {
    char status[256];
    const player* p = &v->g->players[v->viewer];
    tf_character_status(v->g, v->viewer, status, sizeof(status));
    return 4 + (status[0] ? 1 : 0) + draw_hand((area){0, 0, 0, width - 4}, 0, p);
}

static int tentacles_at(const game* g, int lane, int cell) {
    int count = 0;
    for (int pid = 0; pid < g->player_count; pid++) {
        const player* p = &g->players[pid];
        for (int i = 0; i < p->mermaid.tentacle_count && p->lane == lane; i++) count += p->mermaid.tentacle[i] == cell;
    }
    return count;
}

static void draw_lane(const view* v, area a, int row, int lane, int left, int width) {
    if (v->g->player_count > 2) put_text(a, row, 0, STYLE_DIM, "軌%d", lane + 1);
    for (int cell = 0; cell < v->g->cells; cell++) {
        int column = left + cell * width, tentacles = tentacles_at(v->g, lane, cell);
        for (int pid = 0; pid < v->g->player_count; pid++) {
            const player* p = &v->g->players[pid];
            if (p->life == 0 || p->lane != lane || p->cell != cell) continue;
            column = put_text(a, row, column, seat_color(v, pid) | STYLE_BOLD | STYLE_REVERSE, "%s", seat_name(v, pid));
        }
        if (tentacles > 0) put_text(a, row, column, COLOR_SHIELD, "觸%d", tentacles);
    }
}

static int board_rows(const game* g) { return 3 + (g->player_count > 2 ? 2 : 1) + (g->relics ? 1 : 0); }

static void draw_board(const view* v, area where) {
    const game* g = v->g;
    area a = put_frame(where, COLOR_TEXT, "場地");
    int width = a.width / g->cells < MAX_CELL_WIDTH ? a.width / g->cells : MAX_CELL_WIDTH;
    int left = (a.width - width * g->cells) / 2, row = 0;
    for (int cell = 0; cell < g->cells; cell++) put_text(a, row, left + cell * width, STYLE_DIM, "[%d]", cell + 1);
    draw_lane(v, a, ++row, 0, left, width);
    if (g->relics) {
        row++;
        for (int cell = 0; cell < g->cells; cell++) {
            // The first two characters tell the relics apart; a star marks our own.
            area relic = {a.row, a.column, a.height, left + cell * width + RELIC_WIDTH};
            bool own = g->players[v->viewer].cell == cell;
            const tf_card_info* info = tf_info(g->relic[cell]);
            put_text(relic, row, left + cell * width, COLOR_MAGIC | (own ? STYLE_BOLD : 0), "%s",
                     g->relic[cell] ? info->name : "--");
            if (info->type == TF_CARD_CUSTOM_RELIC) put_text(a, row, left + cell * width + RELIC_WIDTH, STYLE_DIM, "*");
        }
    }
    if (g->player_count > 2) draw_lane(v, a, ++row, 1, left, width);
}

static void draw_options(const view* v, area where) {
    if (v->count == 0) {
        area a = put_frame(where, COLOR_TEXT, "");
        if (tf_is_over(v->g)) put_text(a, 0, 0, STYLE_DIM, "遊戲結束，按任意鍵離開");
        else put_text(a, 0, 0, STYLE_DIM, "%s（玩家 %d）思考中……", seat_name(v, tf_actor(v->g)), tf_actor(v->g) + 1);
        return;
    }
    area a = put_frame(where, COLOR_TITLE, tf_prompt(v->g));
    int first = first_visible(v->selected, v->count, a.height);
    for (int i = first; i < v->count && i < first + a.height; i++) {
        char text[256];
        tf_describe(v->g, v->values[i], text, sizeof(text));
        put_text(a, i - first, 0, i == v->selected ? STYLE_REVERSE : COLOR_TEXT, " %s ", text);
    }
    if (first > 0) put_text(a, 0, a.width - 2, STYLE_DIM, "▲");
    if (first + a.height < v->count) put_text(a, a.height - 1, a.width - 2, STYLE_DIM, "▼");
}

static void draw_events(const view* v, area where) {
    tf_card card = v->count > 0 ? tf_value_card(v->g, v->values[v->selected]) : TF_NO_CARD;
    if (card != TF_NO_CARD && tf_info(card)->text[0]) {
        // The card comes first; the events only get the rows that it leaves.
        int height = paragraph_rows(tf_info(card)->text, where.width - 4) + 2;
        if (where.height - height < 3) height = where.height;
        area a = put_frame((area){where.row, where.column, height, where.width}, COLOR_MAGIC, tf_info(card)->name);
        put_paragraph(a, 0, COLOR_TEXT, tf_info(card)->text);
        where.row += height;
        where.height -= height;
        if (where.height == 0) return;
    }
    area a = put_frame(where, COLOR_TEXT, "紀錄");
    int first = v->log->count - a.height;
    if (first < 0) first = 0;
    for (int i = first; i < v->log->count; i++) {
        const char* text = journal_row(v->log, i);
        put_text(a, i - first, 0, strstr(text, "回合：") ? COLOR_TITLE : COLOR_TEXT, "%s", text);
    }
}

// The partner sits beside the player, the opponents share the row above.
static void draw_players(const view* v, area where, bool own_team, int own_width) {
    int column = where.column;
    int team = v->g->players[v->viewer].team, seats = v->g->player_count / 2, seat = 0;
    for (int i = 0; i < v->g->player_count; i++) {
        int pid = (v->viewer + i) % v->g->player_count;
        if ((v->g->players[pid].team == team) != own_team) continue;
        int width = ++seat == seats ? where.column + where.width - column : own_width;
        draw_player(v, pid, (area){where.row, column, where.height, width});
        column += width;
    }
}

void draw_game(const view* v) {
    if (!screen_large_enough()) return;
    erase();
    area all = screen_area();
    bool teams = v->g->player_count > 2;
    int half = all.width / 2, own_width = teams ? all.width * 9 / 16 : all.width, enemy_rows = 5;
    int top = enemy_rows + board_rows(v->g), own = own_rows(v, own_width);
    if (own > all.height - 1 - OPTION_ROWS - top) own = all.height - 1 - OPTION_ROWS - top;
    draw_players(v, (area){0, 0, enemy_rows, all.width}, false, half);
    draw_board(v, (area){enemy_rows, 0, board_rows(v->g), all.width});
    draw_players(v, (area){top, 0, own, all.width}, true, own_width);
    top += own;
    int rows = all.height - top - 1;
    draw_options(v, (area){top, 0, rows, half});
    draw_events(v, (area){top, half, rows, all.width - half});
    put_text(all, all.height - 1, 1, STYLE_DIM, "上下選擇  Enter 確定  Esc 返回  p 查看牌堆  h 說明  q 離開");
    refresh();
}

// ---------------------------------------------------------------- other pages

void show_help(void) {
    static const list_item PAGES[] = {
        {"操作",
         "上下鍵選擇，Enter 或空白鍵確定，Esc 返回上一步（只在可以返回時有用）。\n"
         "p 查看雙方的棄牌、蛻變牌、供應牌庫。\nq 離開遊戲。\n\n"
         "畫面只會列出目前合法的選擇。"},
        {"目標", "把對手的生命降到 0。\n\n生命第一次降到必殺閥值或更低時，可以拿一張必殺牌到手上。"},
        {"回合",
         "回合開始時防禦歸零。接著可以用任意順序做任意次行動，最後結束回合：能量歸零，棄掉手牌，抽 6 張牌。\n\n"
         "回合的第一件事也可以選擇專注：移除一張手牌或棄牌，然後直接結束回合。"},
        {"攻擊、防禦、移動",
         "打出同類的基本牌，等級總和就是效果的強度，並得到同樣多的能量。通用牌可以當成任何一種，等級 1。\n\n"
         "攻擊的射程是 1 格。移動可以越過對手，但不能停在同一格。"},
        {"技能", "打出一張技能牌，再搭配一張同類的基本牌。基本牌的等級會影響效果，但不會得到能量。"},
        {"2v2",
         "你和隊友對抗兩個對手，兩條軌道各有一對對手。打不到另一條軌道的對手，也看不到隊友的手牌。\n\n"
         "轉換軌道：棄一張移動牌或通用牌，你和隊友一起換到另一條軌道的同一格。目的地有對手時不能換。\n\n"
         "隊友被擊敗後，由你代替隊友進行回合。雙方都只剩一人時，會移到同一條軌道。"},
        {"遺跡",
         "每一格旁邊有一張遺跡牌，兩條軌道共用。每回合一次，棄一張技能牌來觸發你所在位置的遺跡，"
         "技能牌的等級就是效果裡的 X。用掉的遺跡在回合結束時補上。\n\n"
         "按 p 可以查看場上每張遺跡的效果。場地上有星號的是自訂的遺跡牌，不是原版的。"},
        {"購買",
         "用能量從供應牌庫買牌，買來的牌進入棄牌堆。技能牌庫中間和最底下藏有蛻變牌，"
         "翻到時就會解鎖，並持續有效。"},
    };
    choose_from_list("說明", "上下選擇  Enter 或 Esc 返回遊戲", PAGES, sizeof(PAGES) / sizeof(PAGES[0]));
}

typedef struct {
    list_item items[512];
    char labels[512][64];
    int count;
} pile_page;

static void add_row(pile_page* page, const char* detail, const char* format, ...) __attribute__((format(printf, 3, 4)));
static void add_row(pile_page* page, const char* detail, const char* format, ...) {
    if (page->count >= 512) return;
    va_list args;
    va_start(args, format);
    vsnprintf(page->labels[page->count], sizeof(page->labels[0]), format, args);
    va_end(args);
    page->items[page->count] = (list_item){page->labels[page->count], detail};
    page->count++;
}

static void add_pile(pile_page* page, const char* owner, const char* name, const tf_pile* pile) {
    add_row(page, "", "%s的%s（%d）", owner, name, pile->size);
    for (int i = pile->size - 1; i >= 0; i--) add_row(page, tf_info(pile->at[i])->text, "  %s", tf_info(pile->at[i])->name);
}

static void add_supplies(pile_page* page, const game* g, int viewer) {
    add_row(page, "", "供應牌庫");
    for (int supply = TF_SUPPLY_FIRST; supply <= TF_SUPPLY_LAST; supply++) {
        if (supply == 0) continue;
        tf_card top = tf_supply_top(g, viewer, supply);
        add_row(page, top ? tf_info(top)->text : "", "  %s：剩 %d 張", tf_supply_name(supply),
                tf_supply_left(g, viewer, supply));
    }
}

void show_piles(const view* v) {
    static pile_page page;
    const game* g = v->g;
    page.count = 0;
    if (g->relics) add_row(&page, "", "場上的遺跡");
    for (int cell = 0; g->relics && cell < g->cells; cell++)
        if (g->relic[cell]) add_row(&page, tf_info(g->relic[cell])->text, "  第 %d 格：%s", cell + 1, tf_info(g->relic[cell])->name);
    for (int i = 0; i < g->player_count; i++) {
        int pid = (v->viewer + i) % g->player_count;
        const player* p = &g->players[pid];
        char owner[64];
        snprintf(owner, sizeof(owner), pid == v->viewer ? "%s" : "%s（玩家 %d）", seat_name(v, pid), pid + 1);
        add_pile(&page, owner, "蛻變牌", &p->metamorphosis);
        add_pile(&page, owner, "棄牌堆", &p->discard);
        if (pid == v->viewer) add_pile(&page, owner, "必殺牌", &p->ultimates);
    }
    add_supplies(&page, g, v->viewer);
    choose_from_list("牌堆", "上下選擇  Enter 或 Esc 返回遊戲", page.items, page.count);
}
