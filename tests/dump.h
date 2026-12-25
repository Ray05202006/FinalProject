#ifndef TF_TESTS_DUMP_H
#define TF_TESTS_DUMP_H

#include "tf/engine.h"

// Writes the whole game as text. Two games are equal when their dumps are.
size_t dump_game(const game* g, char* out, size_t cap);

void count_cards(const game* g, int count[TF_CARD_COUNT]);
// What no game may ever show, or NULL. `initial` counts the cards at the start:
// cards move, but none appears or disappears.
const char* broken_invariant(const game* g, const int initial[TF_CARD_COUNT]);

#endif
