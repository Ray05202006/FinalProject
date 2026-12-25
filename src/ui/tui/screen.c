#include "screen.h"

#include <locale.h>
#include <ncurses.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { MIN_ROWS = 24, MIN_COLUMNS = 80, TEXT_SIZE = 1024 };

bool screen_open(void) {
    setlocale(LC_ALL, "");
    if (!initscr()) return false;
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    set_escdelay(25);
    curs_set(0);
    if (has_colors()) {
        static const short INK[] = {0, COLOR_RED, COLOR_GREEN, COLOR_YELLOW, COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN};
        start_color();
        use_default_colors();
        for (short i = COLOR_LIFE; i <= COLOR_TITLE; i++) init_pair(i, INK[i], -1);
    }
    return true;
}

void screen_close(void) { endwin(); }
area screen_area(void) { return (area){0, 0, LINES, COLS}; }

bool screen_large_enough(void) {
    if (LINES >= MIN_ROWS && COLS >= MIN_COLUMNS) return true;
    erase();
    put_text(screen_area(), 0, 0, COLOR_TEXT, "視窗至少要 %d x %d，目前是 %d x %d", MIN_COLUMNS, MIN_ROWS, COLS, LINES);
    refresh();
    return false;
}

static chtype attributes(int style) {
    chtype result = COLOR_PAIR(style & 0xff);
    if (style & STYLE_BOLD) result |= A_BOLD;
    if (style & STYLE_DIM) result |= A_DIM;
    if (style & STYLE_REVERSE) result |= A_REVERSE;
    return result;
}

static int column_count(wchar_t c) {
    int width = wcwidth(c);
    return width < 0 ? 0 : width;
}

static void widen(const char* text, wchar_t* out, size_t cap) {
    size_t length = mbstowcs(out, text, cap - 1);
    out[length == (size_t)-1 ? 0 : length] = L'\0';
}

int text_width(const char* text) {
    wchar_t wide[TEXT_SIZE];
    int width = 0;
    widen(text, wide, TEXT_SIZE);
    for (const wchar_t* c = wide; *c; c++) width += column_count(*c);
    return width;
}

// Returns how many characters fit into the width and what they occupy.
static int fitting(const wchar_t* text, int width, int* used) {
    int count = 0;
    *used = 0;
    while (text[count] && text[count] != L'\n' && *used + column_count(text[count]) <= width)
        *used += column_count(text[count++]);
    return count;
}

static int put_wide(area a, int row, int column, int style, const wchar_t* text, int count) {
    if (row < 0 || row >= a.height || column >= a.width) return 0;
    attron(attributes(style));
    mvaddnwstr(a.row + row, a.column + column, text, count);
    attroff(attributes(style));
    return count;
}

int put_text(area a, int row, int column, int style, const char* format, ...) {
    char text[TEXT_SIZE];
    wchar_t wide[TEXT_SIZE];
    int used;
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    widen(text, wide, TEXT_SIZE);
    int count = fitting(wide, a.width - column, &used);
    if (count > 0) put_wide(a, row, column, style, wide, count);
    return column + used;
}

// Draws nothing when no area is given and only counts the rows.
static int wrap(const area* a, int width, int row, int style, const char* text) {
    wchar_t wide[TEXT_SIZE];
    int used;
    widen(text, wide, TEXT_SIZE);
    for (const wchar_t* rest = wide; *rest; row++) {
        int count = fitting(rest, width, &used);
        if (count == 0 && *rest != L'\n') break;
        if (a && count > 0) put_wide(*a, row, 0, style, rest, count);
        rest += count;
        if (*rest == L'\n') rest++;
    }
    return row;
}

int put_paragraph(area a, int row, int style, const char* text) { return wrap(&a, a.width, row, style, text); }
int paragraph_rows(const char* text, int width) { return wrap(NULL, width, 0, COLOR_TEXT, text); }

area put_frame(area a, int style, const char* title) {
    attron(attributes(style));
    mvhline(a.row, a.column, ACS_HLINE, a.width);
    mvhline(a.row + a.height - 1, a.column, ACS_HLINE, a.width);
    mvvline(a.row, a.column, ACS_VLINE, a.height);
    mvvline(a.row, a.column + a.width - 1, ACS_VLINE, a.height);
    mvaddch(a.row, a.column, ACS_ULCORNER);
    mvaddch(a.row, a.column + a.width - 1, ACS_URCORNER);
    mvaddch(a.row + a.height - 1, a.column, ACS_LLCORNER);
    mvaddch(a.row + a.height - 1, a.column + a.width - 1, ACS_LRCORNER);
    attroff(attributes(style));
    if (title[0]) put_text((area){a.row, a.column, 1, a.width - 2}, 0, 2, style | STYLE_BOLD, " %s ", title);
    return (area){a.row + 1, a.column + 2, a.height - 2, a.width - 4};
}

int first_visible(int selected, int count, int height) {
    if (count <= height || selected < height / 2) return 0;
    int first = selected - height / 2;
    return first > count - height ? count - height : first;
}

int choose_from_list(const char* title, const char* keys, const list_item* items, int count) {
    int selected = 0;
    while (true) {
        if (screen_large_enough()) {
            erase();
            area all = screen_area();
            int list_width = 34;
            area list = put_frame((area){1, 0, all.height - 2, list_width}, COLOR_TITLE, title);
            area detail = put_frame((area){1, list_width, all.height - 2, all.width - list_width}, COLOR_TEXT, "");
            int first = first_visible(selected, count, list.height);
            for (int i = first; i < count && i < first + list.height; i++)
                put_text(list, i - first, 0, i == selected ? STYLE_REVERSE : COLOR_TEXT, " %s ", items[i].label);
            if (count > 0) {
                put_text(detail, 0, 0, STYLE_BOLD, "%s", items[selected].label);
                put_paragraph(detail, 2, COLOR_TEXT, items[selected].detail);
            }
            put_text(all, all.height - 1, 1, STYLE_DIM, "%s", keys);
            refresh();
        }
        switch (getch()) {
            case KEY_UP: selected = selected > 0 ? selected - 1 : count - 1; break;
            case KEY_DOWN: selected = selected + 1 < count ? selected + 1 : 0; break;
            case KEY_PPAGE: selected = selected > 10 ? selected - 10 : 0; break;
            case KEY_NPAGE: selected = selected + 10 < count ? selected + 10 : count - 1; break;
            case '\n':
            case KEY_ENTER:
            case ' ': return selected;
            case 'q':
            case 27: return -1;
            case ERR: return -1;  // the terminal is gone
            default: break;
        }
        if (selected < 0) selected = 0;
    }
}
