#ifndef ENGINE_PORT_H
#define ENGINE_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The only place where the play-test touches the engine. The refactor changes
// the engine API; the tests and golden files keep talking to this interface.

enum { PORT_CHARACTER_COUNT = 10, PORT_SEATS = 2 };

void port_new_game(int character0, int character1, uint64_t seed);

int port_state(void);
const char* port_state_name(int state);
int port_turn_player(void);
int port_life(int seat);
bool port_is_menu(void);      // waiting for the top-level action of a turn
bool port_is_over(int* winner);

bool port_is_legal(int32_t value);
bool port_apply(int32_t value);
int32_t port_ai_decision(void);

// Canonical, layout-independent text of everything a player could observe.
size_t port_dump(char* out, size_t cap);

// NULL when every invariant holds, otherwise a description of the first breach.
const char* port_broken_invariant(void);

#endif
