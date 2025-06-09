#ifndef CHARACTER_MANAGER_H
#define CHARACTER_MANAGER_H
#include "../../API/architecture.h" // Adjust path as necessary
#include "../util/card.h"

// Initializes a player structure with character-specific attributes
void initialize_character(player* p, uint8_t character_id);

#endif // CHARACTER_MANAGER_H  