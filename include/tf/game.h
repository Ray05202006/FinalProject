#ifndef TF_GAME_H
#define TF_GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "tf/cards.h"
#include "tf/steps.h"

// The complete state of one game. It is plain data: copying a game copies
// everything, its random numbers included, and two games never share state.

enum {
    TF_MAX_PLAYERS = 4,
    TF_LANES = 2,
    TF_MAX_CELLS = 11,
    TF_MAX_ENERGY = 25,
    TF_PILE_CAPACITY = 320,   // more than every card in the box
    TF_MAX_LASTING = 32,
    TF_MAX_STEPS = 256,
    TF_MAX_TENTACLES = 4,
    TF_MAX_DESTINY = 6,
    TF_MAX_KI = 12,
    TF_MAX_COMBO = 12,
    TF_CACHES = 3,
    TF_MAX_BURSTS = 16,
};

// The top of a deck or supply is its last card.
typedef struct {
    // In a plan (see tf_plan) a shuffled pile is put in order only as far as its
    // cards are taken. The lowest `loose` cards still wait for that, and rng is
    // where their random numbers go on. Anywhere else loose is 0.
    uint64_t rng;
    uint16_t loose;
    uint16_t size;
    tf_card at[TF_PILE_CAPACITY];
} tf_pile;

// A skill or ultimate that keeps working until its player's next clean-up,
// together with the basic card that paid for it.
typedef struct {
    tf_card card;
    tf_card paid;
    uint8_t o;
} tf_lasting;

typedef struct {
    uint8_t team;
    uint8_t lane;
    uint8_t cell;
    uint8_t character;  // enum tf_character
    int8_t foe;         // the opponent that cards mean by "the enemy", see tf_enemy
    uint8_t life, max_life;
    uint8_t defense, max_defense;
    uint8_t energy;
    uint8_t ultimate_gate;
    bool ultimate_taken;
    uint8_t lasting_count;

    struct {
        tf_card cache[TF_CACHES];
        bool filled[TF_CACHES];           // stored something this turn
    } red_hood;
    struct {
        uint8_t tokens;
        bool awake;
        uint8_t daydream;                 // cards that it may still draw
        bool bled, gifted;                // once each turn
        uint8_t burst_count;
        struct {
            uint8_t times, rise;          // the next `times` attack actions do `rise` more damage
        } burst[TF_MAX_BURSTS];
    } sleeping_beauty;
    struct {
        uint8_t identity;                 // enum tf_identity
        bool wonderful_day;
        bool party;
        uint8_t parties_in_a_row;
        bool wonderland_used;             // by the defense skill in progress
    } alice;
    struct {
        uint8_t ki;
        uint8_t extra_draw;               // cards that ki may still buy at the end of this turn
        bool soaring;
    } mulan;
    struct {
        bool untouchable;
        bool judged, instinct_used;       // once each turn
    } kaguya;
    struct {
        uint8_t tentacle[TF_MAX_TENTACLES];  // cells
        uint8_t tentacle_count;
        uint8_t carried;                  // tentacles on the character card after the ancient awakening
    } mermaid;
    struct {
        uint8_t matches;
        bool planted;                     // once each turn
    } match_girl;
    struct {
        uint8_t combo;
    } dorothy;
    struct {
        int8_t token_at[TF_MAX_DESTINY];  // supply number, see tf_supply_*
        bool token_red[TF_MAX_DESTINY];
        int8_t token_left[TF_MAX_DESTINY];  // supplies that all tokens leave this turn
        uint8_t token_count;
        bool opened;
    } scheherazade;

    // tf_copy copies everything above as one block, and of what follows only the
    // part that is in use.
    tf_lasting lasting[TF_MAX_LASTING];
    tf_pile hand, deck, discard, play;
    tf_pile metamorphosis;
    tf_pile skills[TF_SLOT_COUNT];
    tf_pile ultimates;
    struct {
        tf_pile poison;
    } snow_white;
} player;

enum tf_use_kind { TF_USE_NONE, TF_USE_ACTION, TF_USE_SKILL, TF_USE_ULTIMATE };

// The action, skill or ultimate that is being carried out.
typedef struct {
    uint8_t kind;          // enum tf_use_kind
    int8_t player;
    uint8_t slot;          // enum tf_slot, for actions and skills
    tf_card card, paid;
    uint8_t level;
    int16_t o;             // value of the basic cards played for it
    int16_t energy;        // energy an action earns
    int16_t awaken;        // awaken tokens spent on it
    int16_t range_bonus;
    int16_t bonus;         // extra damage, or extra cells for a move action
    int16_t dealt;         // damage it has caused to enemies
} tf_use;

typedef struct {
    void (*write)(void* context, const char* text);
    void* context;
} tf_listener;

typedef struct game {
    uint64_t rng;
    uint8_t player_count;
    uint8_t cells;         // length of the board: 9, or 11 for four players
    int8_t turn_order[TF_MAX_PLAYERS];
    uint8_t turn_index;
    int8_t turn_player;
    uint16_t turn_number;
    int8_t winner;         // winning team, or -1
    int8_t last_fallen;    // player who was defeated last, or -1
    uint8_t faced;         // who was alive when everybody last looked for an opponent, bit n for player n
    bool acted;            // focusing is only possible before anything else
    bool is_plan;          // made by tf_plan
    uint8_t rules;         // which questions are left out, see TF_RULES
    uint8_t match_blockers;  // players who can ever forbid others to play matches
    uint8_t price_raisers;   // players who can ever make supplies dearer for others
    uint8_t supply[TF_BASIC_CARDS + 1];  // copies left of basic card 1..10

    bool relics;           // whether the relic mode is on
    bool relic_used;       // once each turn
    tf_card relic[TF_MAX_CELLS];  // lies beside the cell, for both lanes

    tf_use use;
    tf_use previous;       // the action or skill used just before, if nothing else happened since
    int16_t incoming;      // damage that is still being answered

    const tf_listener* listener;  // NULL when nobody reads the log
    uint16_t step_count;

    // tf_copy copies everything above as one block, and of what follows only the
    // part that is in use.
    _Alignas(8) tf_step steps[TF_MAX_STEPS];  // what remains to be done, next step last
    tf_pile revealed;      // cards lifted from a deck while someone decides about them
    tf_pile shown;         // cards shown from a hand; the cards themselves stay there
    tf_pile removed;
    tf_pile relic_deck, relic_discard;
    player players[TF_MAX_PLAYERS];
} game;

// Supplies are numbered like the values of the buy decision: 1..10 for the
// basic cards, -1, -2 and -3 for the attack, defense and move skills.
enum { TF_SUPPLY_FIRST = -TF_SLOT_COUNT, TF_SUPPLY_LAST = TF_BASIC_CARDS };

enum tf_identity { TF_NO_IDENTITY, TF_RED_QUEEN, TF_MAD_HATTER, TF_CHESHIRE_CAT };

#endif
