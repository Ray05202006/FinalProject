#include "journal.h"

static void write_row(void* context, const char* text) {
    journal* j = context;
    snprintf(j->row[j->count++ % JOURNAL_ROWS], JOURNAL_TEXT, "%s", text);
    if (!j->file) return;
    fprintf(j->file, "%s\n", text);
    fflush(j->file);
}

tf_listener journal_listener(journal* j) { return (tf_listener){write_row, j}; }
const char* journal_row(const journal* j, int index) { return j->row[index % JOURNAL_ROWS]; }
