#ifndef UNIFIED_CLIENT_H
#define UNIFIED_CLIENT_H

#include "architecture.h"

// Unified client interface that works for both standalone and competition modes
// Use preprocessor directives to select the appropriate implementation

#ifdef STANDALONE_MODE
    // Include standalone interface
    #include "../src/Interface/interface.h"
#else
    // Include network client interface  
    #include "client.h"
#endif

// These functions will be mapped to the appropriate implementation
// based on the compilation mode
void init_client();
void receive(game *game_status);
void send_data(void *data, size_t size);
void destroy_client();

#endif // UNIFIED_CLIENT_H
