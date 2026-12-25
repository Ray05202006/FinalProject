#ifndef TF_UI_SCREEN_H
#define TF_UI_SCREEN_H

#include <stdbool.h>

// Text on the terminal, measured in columns, because a Chinese character takes two.

enum { COLOR_TEXT, COLOR_LIFE, COLOR_GOOD, COLOR_ENERGY, COLOR_SHIELD, COLOR_MAGIC, COLOR_TITLE };
enum { STYLE_BOLD = 1 << 8, STYLE_DIM = 1 << 9, STYLE_REVERSE = 1 << 10 };  // added to a color

typedef struct {
    int row, column, height, width;
} area;

bool screen_open(void);
void screen_close(void);
area screen_area(void);          // the whole terminal
bool screen_large_enough(void);  // otherwise asks for a larger terminal

int text_width(const char* text);
// Writes one row, clipped at the edge of the area, and returns the column after it.
int put_text(area a, int row, int column, int style, const char* format, ...) __attribute__((format(printf, 5, 6)));
// Wraps the text over as many rows as it needs and returns the row after it.
int put_paragraph(area a, int row, int style, const char* text);
int paragraph_rows(const char* text, int width);
// Draws a box and returns the area inside it.
area put_frame(area a, int style, const char* title);

typedef struct {
    const char* label;
    const char* detail;  // shown beside the list while the item is selected
} list_item;

// First item to draw so that the selected one is visible.
int first_visible(int selected, int count, int height);

// A full screen with one list. Returns the chosen index, or -1 when the player leaves.
int choose_from_list(const char* title, const char* keys, const list_item* items, int count);

#endif
