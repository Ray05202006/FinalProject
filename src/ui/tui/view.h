#ifndef TF_UI_VIEW_H
#define TF_UI_VIEW_H

#include "journal.h"
#include "tf/engine.h"

// Everything the game screen shows. Drawing never changes the game.
typedef struct {
    const game* g;
    int viewer;             // the player at the keyboard
    const journal* log;
    const int32_t* values;  // the options, empty while the other player is thinking
    int count;
    int selected;
} view;

void draw_game(const view* v);
void show_help(void);
void show_piles(const game* g, int viewer);

#endif
