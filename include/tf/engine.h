#ifndef TF_ENGINE_H
#define TF_ENGINE_H

#include <stddef.h>

#include "tf/game.h"

// The whole interface that front ends, bots and tests use.

// Questions that no answer can make a difference to are left out, and each time that more
// of them are, this number goes up. A game keeps the number with which it began, because
// its answers only fit the questions of that time.
// 2: Little Red Hood about damage of 0.
// 3: Little Red Hood about more range when the enemy is in range already, the enemy of Alice
//    about cards to show when they are worth nothing, and which way to move when both are blocked.
enum { TF_RULES = 3 };

typedef struct {
    uint8_t player_count;  // 2, or 4 for two teams: players 0 and 2 against 1 and 3
    uint8_t character[TF_MAX_PLAYERS];  // four players need four different ones
    bool relics;           // play with relic cards
    bool custom_relics;    // shuffle our own relics in with those of the printed game
    uint8_t rules;         // for a game that began before, or 0 for the present TF_RULES
    uint64_t seed;         // the same seed and the same answers give the same game
    const tf_listener* listener;
} tf_setup;

// Returns false for a table that cannot be played, for example with fewer relics
// than cells, and for rules that do not exist.
bool tf_new_game(game* g, const tf_setup* setup);
// How many relic cards such a game has.
int tf_relic_count(bool custom_relics);

// The decision the game waits for and the player who has to make it.
enum tf_step_kind tf_state(const game* g);
int tf_actor(const game* g);
bool tf_is_over(const game* g);

bool tf_is_legal(const game* g, int32_t value);
// Every legal value in ascending order; returns how many there are.
int tf_legal_values(const game* g, int32_t* out, int cap);
// Applies the value and runs the game up to the next decision. Changes nothing
// and returns false when the value is not legal.
bool tf_apply(game* g, int32_t value);

// Replaces what the viewer cannot see (the order of the decks, enemy hands) by a
// random arrangement, so that a bot can plan on a copy without peeking.
void tf_hide(game* g, int viewer, uint64_t seed);

// For players that plan ahead. A plan is a copy with everything replaced that the
// viewer cannot see, like tf_hide does it. Its decks are put in order only as far
// as somebody draws from them, so look at their cards only through the engine.
void tf_plan(game* plan, const game* g, int viewer, uint64_t seed);
// The same as *copy = *g, without the unused room in the piles.
void tf_copy(game* copy, const game* g);

// A set of values, bit n for the value n + TF_SET_FIRST.
typedef uint64_t tf_set;
enum { TF_SET_FIRST = -3 };
// The legal values as a set. Where they do not find room it is empty, and
// tf_legal_values has to be asked.
tf_set tf_legal_set(const game* g);
// tf_apply for a value that is known to be legal. Returns the set of the next
// decision where it had to be found anyway, or else an empty one.
tf_set tf_advance(game* g, int32_t value);

// Whether two legal values certainly lead to the same game. True for equal cards that
// lie side by side in one pile; false says nothing.
bool tf_same_outcome(const game* g, int32_t a, int32_t b);

const char* tf_state_name(int state);
const char* tf_prompt(const game* g);
// Writes what a value of the current decision means.
void tf_describe(const game* g, int32_t value, char* out, size_t cap);
// The card that a value stands for, or TF_NO_CARD.
tf_card tf_value_card(const game* g, int32_t value);

const char* tf_character_name(int character);
const char* tf_supply_name(int supply);
// Tokens and other things that only this player's character has.
void tf_character_status(const game* g, int pid, char* out, size_t cap);

// The opponent in the same lane. Without one, the other opponent who is left.
int tf_enemy(const game* g, int pid);
bool tf_same_lane(const game* g, int a, int b);
int tf_distance(const game* g, int a, int b);
// Copies left in a supply, its next card and what that costs the player.
int tf_supply_left(const game* g, int pid, int supply);
tf_card tf_supply_top(const game* g, int pid, int supply);
int tf_supply_cost(const game* g, int pid, int supply);
// The costs of all supplies, beginning with TF_SUPPLY_FIRST.
enum { TF_SUPPLIES = TF_SUPPLY_LAST - TF_SUPPLY_FIRST + 1 };
void tf_supply_costs(const game* g, int pid, uint8_t costs[TF_SUPPLIES]);

// The supplies that the opponents of a player buy from. The basic cards keep
// their numbers; the skill supplies count on from -1 with each opponent.
int tf_enemy_supply(int owner, int supply);
bool tf_is_enemy_supply(const game* g, int pid, int number);
tf_card tf_enemy_supply_top(const game* g, int pid, int number);
void tf_enemy_supply_name(const game* g, int pid, int number, char* out, size_t cap);

#endif
