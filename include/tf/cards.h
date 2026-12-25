#ifndef TF_CARDS_H
#define TF_CARDS_H

#include <stdbool.h>
#include <stdint.h>

#include "tf/card_ids.h"

typedef uint8_t tf_card;

enum tf_character {
    TF_LITTLE_RED_HOOD,
    TF_SNOW_WHITE,
    TF_SLEEPING_BEAUTY,
    TF_ALICE,
    TF_MULAN,
    TF_KAGUYA,
    TF_MERMAID,
    TF_MATCH_GIRL,
    TF_DOROTHY,
    TF_SCHEHERAZADE,
    TF_CHARACTER_COUNT,
    TF_NO_CHARACTER = 255,
};

enum tf_card_type {
    TF_CARD_NONE,
    TF_CARD_ATTACK,
    TF_CARD_DEFENSE,
    TF_CARD_MOVE,
    TF_CARD_GENERAL,
    TF_CARD_SKILL_ATTACK,
    TF_CARD_SKILL_DEFENSE,
    TF_CARD_SKILL_MOVE,
    TF_CARD_ULTIMATE,
    TF_CARD_METAMORPHOSIS,
    TF_CARD_POISON,
    TF_CARD_MATCH,
    TF_CARD_RELIC,         // from the printed game
    TF_CARD_CUSTOM_RELIC,  // our own
};

// What a card is played as, and which supply a skill card comes from.
enum tf_slot { TF_ATTACK, TF_DEFENSE, TF_MOVE, TF_SLOT_COUNT };

enum { TF_ANY_RANGE = 255 };

typedef struct {
    const char* name;
    const char* text;
    uint8_t type;   // enum tf_card_type
    uint8_t level;  // 0 for ultimates and metamorphosis cards
    uint8_t cost;   // energy needed to buy it
    uint8_t owner;  // enum tf_character, or TF_NO_CHARACTER
    uint8_t copies; // in the relic deck; 0 for every other card
    uint8_t range;  // the enemy has to be this close, or TF_ANY_RANGE
    bool range_grows;  // by the value of the basic card played with it
} tf_card_info;

extern const tf_card_info tf_card_table[TF_CARD_COUNT];

static inline const tf_card_info* tf_info(tf_card card) { return &tf_card_table[card]; }

#endif
