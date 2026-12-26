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

// What the rules ask about cards all the time, packed into one number for each
// card: a bit for its type, then its level, its type as a number, its cost and its
// owner. Types are bits so that several of them can be asked about at once.
#define TF_TYPE(type) (1u << (type))
#define TF_TRAITS(type, level, cost, owner) \
    (TF_TYPE(type) | (uint32_t)TF_KIND(type, level) << 16 | (uint32_t)(cost) << 22 | (uint32_t)((owner) & 127) << 25)
// Cards of one type and level are of the same kind.
#define TF_KIND(type, level) ((type) << 2 | (level))
enum { TF_KIND_COUNT = 64 };

extern const uint32_t tf_card_traits[TF_CARD_COUNT];

enum {
    TF_SKILL_TYPES = TF_TYPE(TF_CARD_SKILL_ATTACK) | TF_TYPE(TF_CARD_SKILL_DEFENSE) | TF_TYPE(TF_CARD_SKILL_MOVE),
};

// The cards of a character, by slot and level where they have one.
typedef struct {
    tf_card skill[TF_SLOT_COUNT][3];
    tf_card ultimate[3];
    // Of each skill supply: the metamorphosis card in the middle and the one at the bottom.
    tf_card first_meta[TF_SLOT_COUNT], last_meta[TF_SLOT_COUNT];
} tf_character_cards;

extern const tf_character_cards tf_cards_of[TF_CHARACTER_COUNT];

static inline bool tf_is_type(tf_card card, uint32_t types) { return (tf_card_traits[card] & types) != 0; }
static inline int tf_kind(tf_card card) { return (int)(tf_card_traits[card] >> 16 & 63); }
static inline int tf_level(tf_card card) { return (int)(tf_card_traits[card] >> 16 & 3); }
static inline int tf_cost(tf_card card) { return (int)(tf_card_traits[card] >> 22 & 7); }
static inline bool tf_belongs_to(tf_card card, int character) {
    return (int)(tf_card_traits[card] >> 25) == character;
}

enum { TF_BASIC_CARDS = 10 };  // ids 1..10 are the basic supply
// The basic cards that some energy pays for, bit n for card n. More energy than
// that pays for all of them.
enum { TF_ENOUGH_ENERGY = 7 };
extern const uint16_t tf_basics_for[TF_ENOUGH_ENERGY + 1];

#endif
