#ifndef CHARACTER_MANAGER_H
#define CHARACTER_MANAGER_H
#include "../../API/architecture.h" // Adjust path as necessary
#include "../util/card.h"

enum character_id {
    LITTLE_RED_RIDING_HOOD = 0,
    SNOW_WHITE,
    SLEEPING_BEAUTY,
    ALICE,
    MULAN,
    KAGUYA,
    MERMAID,
    MATCHGIRL,
    DOROTHY,
    SCHEHERAZADE,
    CHARACTER_COUNT // Total number of characters
};
// Initializes a player structure with character-specific attributes
void initialize_character(player* p, uint8_t character_id);

#endif // CHARACTER_MANAGER_H  