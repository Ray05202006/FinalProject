#include "view.h"

#include <ncurses.h>
#include <stdarg.h>
#include <string.h>

#include "screen.h"

enum { PLAYER_ROWS = 6, BOARD_ROWS = 4, CELL_WIDTH = 8 };

static const char* seat_name(const view* v, int pid) { return pid == v->viewer ? "你" : "對手"; }

static int put_meter(area a, int row, int column, int color, const char* name, int value, int max) {
    enum { LENGTH = 10 };
    char bar[LENGTH * 4 + 1] = "";
    int filled = max > 0 ? (value * LENGTH + max - 1) / max : 0;
    for (int i = 0; i < LENGTH; i++) strcat(bar, i < filled ? "█" : "░");
    column = put_text(a, row, column, COLOR_TEXT, "%s ", name);
    column = put_text(a, row, column, color, "%s", bar);
    return put_text(a, row, column, STYLE_BOLD, " %d/%d   ", value, max);
}

static void draw_hand(area a, int row, const player* p) {
    int column = put_text(a, row, 0, COLOR_TEXT, "手牌 ");
    for (int i = 0; i < p->hand.size; i++) {
        const tf_card_info* card = tf_info(p->hand.at[i]);
        if (column + text_width(card->name) + 4 > a.width) {
            if (++row >= a.height) return;
            column = 5;
        }
        int color = card->owner != TF_NO_CHARACTER ? COLOR_MAGIC : COLOR_TEXT;
        column = put_text(a, row, column, STYLE_DIM, "%d", i + 1);
        column = put_text(a, row, column, color, "%s ", card->name);
    }
}

static void draw_player(const view* v, int pid, area where) {
    const player* p = &v->g->players[pid];
    char title[128], status[256];
    bool turn = v->g->turn_player == pid;
    snprintf(title, sizeof(title), "%s（玩家 %d）：%s%s", seat_name(v, pid), pid + 1,
             tf_character_name(p->character), turn ? "（回合中）" : "");
    area a = put_frame(where, turn ? COLOR_GOOD : COLOR_TEXT, title);

    int column = put_meter(a, 0, 0, COLOR_LIFE, "生命", p->life, p->max_life);
    column = put_meter(a, 0, column, COLOR_SHIELD, "防禦", p->defense, p->max_defense);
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

static void draw_board(const view* v, area where) {
    area a = put_frame(where, COLOR_TEXT, "場地");
    int left = (a.width - CELL_WIDTH * v->g->cells) / 2;
    for (int cell = 0; cell < v->g->cells; cell++) {
        int column = left + cell * CELL_WIDTH, tentacles = 0;
        put_text(a, 0, column, STYLE_DIM, "[%d", cell + 1);
        for (int pid = 0; pid < v->g->player_count; pid++) {
            const player* p = &v->g->players[pid];
            for (int i = 0; i < p->mermaid.tentacle_count; i++) tentacles += p->mermaid.tentacle[i] == cell;
        }
        if (tentacles > 0) put_text(a, 0, column + 2, COLOR_SHIELD, "觸手%d", tentacles);
        put_text(a, 0, column + 7, STYLE_DIM, "]");
        for (int pid = 0; pid < v->g->player_count; pid++) {
            if (v->g->players[pid].cell != cell) continue;
            int color = pid == v->viewer ? COLOR_GOOD : COLOR_LIFE;
            put_text(a, 1, column + 1, color | STYLE_BOLD | STYLE_REVERSE, " %s ", seat_name(v, pid));
        }
    }
}

static void draw_options(const view* v, area where) {
    if (v->count == 0) {
        area a = put_frame(where, COLOR_TEXT, "");
        put_text(a, 0, 0, STYLE_DIM, tf_is_over(v->g) ? "遊戲結束，按任意鍵離開" : "對手思考中……");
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

void draw_game(const view* v) {
    if (!screen_large_enough()) return;
    erase();
    area all = screen_area();
    int enemy = tf_enemy(v->g, v->viewer), half = all.width / 2;
    draw_player(v, enemy, (area){0, 0, PLAYER_ROWS - 1, all.width});
    draw_board(v, (area){PLAYER_ROWS - 1, 0, BOARD_ROWS, all.width});
    draw_player(v, v->viewer, (area){PLAYER_ROWS - 1 + BOARD_ROWS, 0, PLAYER_ROWS, all.width});
    int top = PLAYER_ROWS * 2 - 1 + BOARD_ROWS, rows = all.height - top - 1;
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

void show_piles(const game* g, int viewer) {
    static pile_page page;
    int enemy = tf_enemy(g, viewer);
    const player *me = &g->players[viewer], *other = &g->players[enemy];
    page.count = 0;
    add_pile(&page, "你", "蛻變牌", &me->metamorphosis);
    add_pile(&page, "你", "棄牌堆", &me->discard);
    add_pile(&page, "你", "必殺牌", &me->ultimates);
    add_pile(&page, "對手", "蛻變牌", &other->metamorphosis);
    add_pile(&page, "對手", "棄牌堆", &other->discard);
    add_row(&page, "", "供應牌庫");
    for (int supply = TF_SUPPLY_FIRST; supply <= TF_SUPPLY_LAST; supply++) {
        if (supply == 0) continue;
        tf_card top = tf_supply_top(g, viewer, supply);
        add_row(&page, top ? tf_info(top)->text : "", "  %s：剩 %d 張", tf_supply_name(supply),
                tf_supply_left(g, viewer, supply));
    }
    choose_from_list("牌堆", "上下選擇  Enter 或 Esc 返回遊戲", page.items, page.count);
}
