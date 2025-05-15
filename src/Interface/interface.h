#ifndef INTERFACE_H
#define INTERFACE_H

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../API/architecture.h"
#include "../../API/vector.h"

// Initializes the client interface.
// In standalone mode, this will initialize the game engine.
void init_client();

// Receives the current game state from the engine.
void receive_in(game *game_status);

// Sends action data to the game engine.
void send_in(void *data, size_t size);

// Destroys/cleans up the client interface.
// In standalone mode, this might do nothing or minimal cleanup.
void destroy_client();

#endif // INTERFACE_H