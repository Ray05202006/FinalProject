#ifndef TF_RULES_H
#define TF_RULES_H

#include "tf/engine.h"

// What the parts of the engine share with each other. Nothing outside
// src/engine and src/characters includes this file.

#define TF_LENGTH(array) ((int)(sizeof(array) / sizeof((array)[0])))

static inline int tf_min(int a, int b) { return a < b ? a : b; }
static inline int tf_max(int a, int b) { return a > b ? a : b; }

// ---------------------------------------------------------------- steps

// Schedules a step to run after the current one. Steps scheduled by one handler
// run in the order in which it scheduled them.
void tf_then(game* g, enum tf_step_kind kind, int pid, int a, int b, int c);
void tf_log(game* g, const char* format, ...) __attribute__((format(printf, 2, 3)));

#define TF_DECLARE_DECISION(NAME, name, choice, low, high, prompt) \
    bool tf_legal_##name(const game* g, tf_step step, int32_t value); \
    void tf_choose_##name(game* g, tf_step step, int32_t value);
#define TF_DECLARE_AUTOMATIC(NAME, name) void tf_run_##name(game* g, tf_step step);
TF_DECISIONS(TF_DECLARE_DECISION)
TF_AUTOMATIC(TF_DECLARE_AUTOMATIC)

// ---------------------------------------------------------------- characters

typedef enum { TF_BY_ACTION, TF_BY_SKILL, TF_FORCED } tf_move_reason;

// Everything a character changes about the rules. A missing function means that
// the general rule applies. `me` is always the player of this character.
typedef struct {
    const char* name;
    uint8_t life, defense, ultimate_gate;

    void (*set_up)(game* g, int me);  // before the opening hands
    void (*lasting)(game* g, int me, tf_lasting effect);
    void (*turn_start)(game* g, int me);
    void (*clean_up)(game* g, int me);
    int (*extra_draw)(const game* g, int me);
    void (*before_draw)(game* g, int me);
    void (*after_draw)(game* g, int me);
    void (*turn_end)(game* g, int me);
    // Asked once at the end of each turn; true when the next turn is this player's again.
    bool (*takes_another_turn)(game* g, int me);

    void (*skill)(game* g, int me, const tf_use* use);
    bool (*can_use_ultimate)(const game* g, int me, tf_card card);
    void (*ultimate)(game* g, int me, tf_card card);
    // An ultimate just taken; true when it does not go to the hand.
    bool (*take_ultimate)(game* g, int me, tf_card card);
    // A metamorphosis card just revealed; true when it is spent at once.
    bool (*unlock)(game* g, int me, tf_card card);
    bool (*can_use_metamorphosis)(const game* g, int me, int index);
    void (*use_metamorphosis)(game* g, int me, int index);
    // Relics that count as lying in this player's own cell.
    bool (*reaches_relic)(const game* g, int me, int cell);
    bool (*can_act)(const game* g, int me);
    void (*act)(game* g, int me);
    const char* act_name;

    // Level of a card that this character may play in the slot although its type
    // does not fit, or -1.
    int (*basic_level)(const game* g, int me, tf_card card, enum tf_slot slot);
    bool (*skills_are_basics)(const game* g, int me);
    // Paying life in place of a basic card of the given level.
    bool (*can_bleed)(const game* g, int me, int level);
    void (*bled)(game* g, int me);
    // Using a skill without any basic card, which offer_skip proposes.
    bool (*can_skip_basic)(const game* g, int me);
    void (*offer_skip)(game* g, int me, int skill_index);
    void (*played_basic)(game* g, int me, tf_card card, enum tf_slot slot);
    int (*basic_bonus)(const game* g, int me, enum tf_slot slot);

    // How much farther a skill can reach at most, by means of other cards in the
    // hand. skill_index is where the skill lies in the hand, or -1.
    int (*extra_range)(const game* g, int me, tf_card skill, int skill_index);
    void (*before_use)(game* g, int me);
    void (*after_use)(game* g, int me);
    bool (*attacks_anywhere)(const game* g, int me);
    bool (*cannot_defend)(const game* g, int me);  // actions give no defense

    bool (*untouchable)(const game* g, int me);  // neither takes damage nor loses life
    int (*reduce_damage)(const game* g, int me);
    void (*answer_damage)(game* g, int me);
    void (*hurt)(game* g, int me, int source, int lost);
    void (*passed)(game* g, int me, int mover, tf_move_reason reason);
    void (*arrived)(game* g, int me, int who);

    // Effects that say "may": whether using one now would do something, and what it
    // does. x is whatever tf_offer was given with it.
    bool (*can_apply)(const game* g, int me, tf_card card, int x);
    void (*apply)(game* g, int me, tf_card card, int x);

    void (*enemy_discarded)(game* g, int me, int enemy, tf_card card, bool from_hand);
    void (*enemy_used)(game* g, int me, int enemy, tf_card card);
    void (*enemy_before_draw)(game* g, int me, int enemy);
    bool (*blocks_basic)(const game* g, int me, tf_card card, enum tf_slot slot);
    int (*buy_surcharge)(const game* g, int me, int enemy, int supply);
    void (*defeated)(game* g, int me);  // takes this character's own things out of the game
    void (*enemy_defeated)(game* g, int me, int enemy);
    // Removes every copy of the card from places that only this character has.
    int (*give_up)(game* g, int me, tf_card card);
    void (*enemy_bought)(game* g, int me, int enemy, int supply);

    void (*status)(const game* g, int me, char* out, size_t cap);
} character_ops;

extern const character_ops* const tf_characters[TF_CHARACTER_COUNT];

static inline const character_ops* tf_ops(const game* g, int pid) { return tf_characters[g->players[pid].character]; }

// Asks the player whether to use an effect of a card. Nobody is asked about an
// effect that would do nothing.
void tf_offer(game* g, int pid, tf_card card, int x);

// Whether the other player is an opponent who is still in the game.
bool tf_opposes(const game* g, int other, int pid);

// ---------------------------------------------------------------- piles

uint32_t tf_random(game* g, uint32_t bound);
void tf_push(tf_pile* pile, tf_card card);
tf_card tf_take(tf_pile* pile, int index);
tf_card tf_take_top(tf_pile* pile);
int tf_count(const tf_pile* pile, tf_card card);
void tf_shuffle(game* g, tf_pile* pile);

// The nth card of a type that belongs to the character, counted from 0, or TF_NO_CARD.
tf_card tf_find_card(int character, enum tf_card_type type, int nth);
int tf_metas(const player* p, tf_card card);
// Turns an empty deck into the shuffled discard pile. Returns whether there is a card.
bool tf_ready_deck(game* g, int pid);
void tf_draw(game* g, int pid, int count);
// Every way into a discard pile goes through here, because poison and matches react to it.
void tf_to_discard(game* g, int pid, tf_card card);
void tf_discard_hand_card(game* g, int pid, int index);
void tf_discard_hand(game* g, int pid);
void tf_mill(game* g, int pid, int count);
void tf_remove_card(game* g, tf_card card);
// Takes every copy of a card away from a player, wherever it is; returns how many.
int tf_confiscate(game* g, int pid, tf_card card);

// Values of TF_CHOICE_CARD: hand card n or discard card -n.
tf_card tf_card_at(const player* p, int32_t value);
tf_card tf_take_card_at(player* p, int32_t value);
// Whether there is such a card and an effect may remove it from the game. Matches stay.
bool tf_can_remove(const player* p, int32_t value);

// ---------------------------------------------------------------- supplies

tf_card tf_take_skill(game* g, int pid, enum tf_slot slot);
void tf_unlock(game* g, int pid, tf_card card);
// The supply of a player's enemies' or own cards that a card came from, or 0.
int tf_supply_of(const game* g, int pid, tf_card card);
bool tf_is_supply(int supply);

// ---------------------------------------------------------------- cards in use

bool tf_is_skill(tf_card card);
bool tf_is_basic(tf_card card);
// The same for a card in this player's hand, which may count as one by an effect.
bool tf_is_basic_for(const game* g, int pid, tf_card card);
enum tf_slot tf_skill_slot(tf_card skill);
// Whether the card is of the slot's type, or a general card or a match in its place.
bool tf_fits(const game* g, tf_card card, enum tf_slot slot);
// The same for a value that means a hand card.
bool tf_hand_fits(const game* g, int pid, int32_t value, enum tf_slot slot);
// Value of a card played in the slot, or -1 when it cannot be played there.
int tf_basic_value(const game* g, int pid, tf_card card, enum tf_slot slot);
int tf_basic_energy(const game* g, int pid, tf_card card, enum tf_slot slot);
bool tf_has_basic(const game* g, int pid, enum tf_slot slot);
bool tf_can_bleed(const game* g, int pid, int level);
bool tf_can_skip_basic(const game* g, int pid);
// Whether the enemy is close enough for the skill at the hand index when the basic
// card played with it is worth o.
bool tf_skill_reaches(const game* g, int pid, int skill_index, int o);
// Whether something in the hand can go with the skill so that it reaches the enemy.
bool tf_can_pay(const game* g, int pid, int skill_index);
// The same, but only with a basic card or with life.
bool tf_can_pay_basic(const game* g, int pid, int skill_index);
void tf_play_from_hand(game* g, int pid, int index);
// Uses the skill at the hand index. paid_index is -1 when no card pays for it.
void tf_begin_skill(game* g, int pid, int skill_index, int paid_index, int o);
// Whether an action or a skill that was used once could be used again from here.
bool tf_can_repeat(const game* g, int pid, const tf_use* use);
// Attack actions need an enemy in range; the others can always be used.
bool tf_action_reaches(const game* g, int pid, enum tf_slot slot);
// Carries out g->use once more, without cards.
void tf_repeat_use(game* g, int pid);
void tf_make_lasting(game* g, int pid);
// Anything but an action or a skill breaks the link to the one before it.
void tf_did_something_else(game* g);

// ---------------------------------------------------------------- relics

void tf_deal_relics(game* g, bool custom);
void tf_refill_relics(game* g);
bool tf_can_use_relic(const game* g, int pid);

// ---------------------------------------------------------------- combat

bool tf_in_range(const game* g, int pid, int range);
// Damage is a step of its own. A card schedules it after its other effects, because
// the enemy may only answer it when the card is done.
void tf_damage(game* g, int source, int target, int amount);
// Damages the enemy when the range reaches.
void tf_strike(game* g, int pid, int range, int amount);
int tf_lose_life(game* g, int pid, int amount);
void tf_heal(game* g, int pid, int amount);
void tf_gain_defense(game* g, int pid, int amount);
void tf_gain_energy(game* g, int pid, int amount);
void tf_check_winner(game* g);

// ---------------------------------------------------------------- board

bool tf_is_cell(const game* g, int cell);
int tf_occupant(const game* g, int lane, int cell);
void tf_place(game* g, int pid, int cell);
void tf_move(game* g, int pid, int cell, tf_move_reason reason);
bool tf_can_move_by(const game* g, int pid, int distance);
// The direction from one player to another, -1 or 1.
int tf_toward(const game* g, int from, int to);
int tf_room_behind(const game* g, int pid, int enemy);
void tf_knock_back(game* g, int pid, int cells);
bool tf_at_edge(const game* g, int pid);
// Looks for the opponent of every player anew. Between two of these calls "the
// enemy" stays the same, even when that player is defeated in the middle of a card.
void tf_face(game* g);
bool tf_can_switch_lane(const game* g, int pid);
void tf_switch_lane(game* g, int team);
int tf_starting_cell(const game* g, int team);
// When one player is left on each side they have to meet in one lane.
bool tf_must_regroup(const game* g);
bool tf_can_stand_beside(const game* g, int pid, int other, int side);

#endif
