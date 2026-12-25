#ifndef TF_UI_JOURNAL_H
#define TF_UI_JOURNAL_H

#include <stdio.h>

#include "tf/game.h"

// What has happened so far, as the engine reports it.

enum { JOURNAL_ROWS = 256, JOURNAL_TEXT = 200 };

typedef struct {
    char row[JOURNAL_ROWS][JOURNAL_TEXT];
    int count;   // rows written since the start; only the last JOURNAL_ROWS are kept
    FILE* file;  // NULL when nothing is saved
} journal;

tf_listener journal_listener(journal* j);
const char* journal_row(const journal* j, int index);

#endif
