#ifndef TF_RULES_H
#define TF_RULES_H

#include <stdlib.h>
#include <string.h>

#include "tf/engine.h"

// What the parts of the engine share with each other. Nothing outside
// src/engine and src/characters includes this file.

#define TF_LENGTH(array) ((int)(sizeof(array) / sizeof((array)[0])))

static inline int tf_min(int a, int b) { return a < b ? a : b; }
static inline int tf_max(int a, int b) { return a > b ? a : b; }

// ---------------------------------------------------------------- steps

// Schedules a step to run after the current one. Steps scheduled by one handler
// run in the order in which it scheduled them.
static inline void tf_then(game* g, enum tf_step_kind kind, int pid, int a, int b, int c) {
    if (g->step_count >= TF_MAX_STEPS) abort();
    g->steps[g->step_count++] = (tf_step){(uint8_t)kind, (int8_t)pid, (int16_t)a, (int16_t)b, (int16_t)c};
}

void tf_write_log(game* g, const char* format, ...) __attribute__((format(printf, 2, 3)));
// Does not even look at its arguments when nobody reads the log.
#define tf_log(g, ...) ((g)->listener ? tf_write_log(g, __VA_ARGS__) : (void)0)

#define TF_DECLARE_DECISION(NAME, name, choice, low, high, prompt) \
    bool tf_legal_##name(const game* g, tf_step step, int32_t value); \
    void tf_choose_##name(game* g, tf_step step, int32_t value);
#define TF_DECLARE_AUTOMATIC(NAME, name) void tf_run_##name(game* g, tf_step step);
TF_DECISIONS(TF_DECLARE_DECISION)
// The decisions that come up most list their legal values in one go; the others are
// asked value by value. X(NAME, name)
#define TF_LISTED_DECISIONS(X)      \
    X(MENU, menu)                   \
    X(PLAY_BASIC, play_basic)       \
    X(CHOOSE_SKILL, choose_skill)   \
    X(PAY_BASIC, pay_basic)         \
    X(BUY, buy)
#define TF_DECLARE_LIST(NAME, name) int tf_list_##name(const game* g, tf_step step, int32_t* out, int cap);
TF_LISTED_DECISIONS(TF_DECLARE_LIST)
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
// All of them in turn. The seats go round between the two teams.
#define TF_EACH_OPPONENT(g, other, pid)                                     \
    for (int other = 1 - ((pid) & 1); other < (g)->player_count; other += 2) \
        if ((g)->players[other].life > 0)

// ---------------------------------------------------------------- random numbers

// splitmix64. The state counts up by the same number each time, so that skipping
// random numbers is a multiplication.
#define TF_RANDOM_STEP 0x9E3779B97F4A7C15ULL

static inline uint32_t tf_next_random(uint64_t* rng, uint32_t bound) {
    uint64_t z = (*rng += TF_RANDOM_STEP);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return (uint32_t)(((z ^ (z >> 31)) >> 32) * bound >> 32);
}
static inline uint32_t tf_random(game* g, uint32_t bound) { return tf_next_random(&g->rng, bound); }
static inline void tf_skip_random(game* g, int count) { g->rng += (uint64_t)count * TF_RANDOM_STEP; }

// ---------------------------------------------------------------- piles

enum {
    // Every card that does something when it is used or discarded.
    TF_REACTIVE_TYPES = TF_TYPE(TF_CARD_POISON) | TF_TYPE(TF_CARD_MATCH),
};

int tf_count(const tf_pile* pile, tf_card card);
// Copies the part of a pile that is in use.
void tf_copy_pile(tf_pile* copy, const tf_pile* pile);
void tf_shuffle(game* g, tf_pile* pile);
void tf_reshuffle(game* g, tf_pile* pile, tf_pile* from);
// Puts the top card, or every card, of a loose pile in its place. Taking a card
// does this by itself; only code that looks at a deck has to ask for it.
void tf_settle_top(tf_pile* pile);
void tf_settle(tf_pile* pile);

static inline void tf_push(tf_pile* pile, tf_card card) {
    if (pile->size >= TF_PILE_CAPACITY) abort();
    pile->at[pile->size++] = card;
}

static inline tf_card tf_take_top(tf_pile* pile) {
    if (pile->size == 0) abort();
    if (pile->loose == pile->size) tf_settle_top(pile);
    return pile->at[--pile->size];
}

static inline tf_card tf_take(tf_pile* pile, int index) {
    if (index < 0 || index >= pile->size) abort();
    if (index < pile->loose) tf_settle(pile);
    tf_card card = pile->at[index];
    int behind = --pile->size - index;
    tf_card* place = &pile->at[index];
    if (behind <= 8 && index < TF_PILE_CAPACITY - 8) memmove(place, place + 1, 8);
    else memmove(place, place + 1, (size_t)behind);
    return card;
}

static inline void tf_move_all(tf_pile* to, tf_pile* from) {
    if (to->size + from->size > TF_PILE_CAPACITY) abort();
    if (from->size <= 16 && to->size <= TF_PILE_CAPACITY - 16) memcpy(&to->at[to->size], from->at, 16);
    else memcpy(&to->at[to->size], from->at, from->size);
    to->size = (uint16_t)(to->size + from->size);
    from->size = 0;
}

// The types of all cards in a pile, one bit for each.
static inline uint32_t tf_types_in(const tf_pile* pile) {
    uint32_t types = 0;
    for (int i = 0; i < pile->size; i++) types |= tf_card_traits[pile->at[i]];
    return types & 0xFFFF;
}

static inline int tf_metas(const player* p, tf_card card) { return tf_count(&p->metamorphosis, card); }
// Turns an empty deck into the shuffled discard pile. Returns whether there is a card.
static inline bool tf_ready_deck(game* g, int pid) {
    player* p = &g->players[pid];
    if (p->deck.size == 0) tf_reshuffle(g, &p->deck, &p->discard);
    return p->deck.size > 0;
}
void tf_draw(game* g, int pid, int count);
// Every way into a discard pile goes through here, because poison and matches react to it.
void tf_to_discard(game* g, int pid, tf_card card);
void tf_discard_hand_card(game* g, int pid, int index);
void tf_discard_hand(game* g, int pid);
void tf_discard_play(game* g, int pid);
void tf_mill(game* g, int pid, int count);
void tf_remove_card(game* g, tf_card card);
// Takes every copy of a card away from a player, wherever it is; returns how many.
int tf_confiscate(game* g, int pid, tf_card card);

// Values of TF_CHOICE_CARD: hand card n or discard card -n.
static inline tf_card tf_card_at(const player* p, int32_t value) {
    const tf_pile* pile = value > 0 ? &p->hand : &p->discard;
    int index = (value > 0 ? value : -value) - 1;
    return index >= 0 && index < pile->size ? pile->at[index] : TF_NO_CARD;
}
tf_card tf_take_card_at(player* p, int32_t value);
// Whether there is such a card and an effect may remove it from the game. Matches stay.
enum { TF_REMOVABLE_TYPES = 0xFFFF & ~(TF_TYPE(TF_CARD_NONE) | TF_TYPE(TF_CARD_MATCH)) };
static inline bool tf_can_remove(const player* p, int32_t value) {
    return tf_is_type(tf_card_at(p, value), TF_REMOVABLE_TYPES);
}

// ---------------------------------------------------------------- supplies

tf_card tf_take_skill(game* g, int pid, enum tf_slot slot);
void tf_unlock(game* g, int pid, tf_card card);
// Whether something is left that the player can pay for.
bool tf_can_buy(const game* g, int pid, int supply);
// The first supplies for which that is so, in ascending order, up to cap.
int tf_list_supplies(const game* g, int pid, int32_t* out, int cap);
// The supply of a player's enemies' or own cards that a card came from, or 0.
int tf_supply_of(const game* g, int pid, tf_card card);

// ---------------------------------------------------------------- cards in use

static inline bool tf_is_skill(tf_card card) { return tf_is_type(card, TF_SKILL_TYPES); }
static inline bool tf_is_basic(tf_card card) { return card >= 1 && card <= TF_BASIC_CARDS; }
static inline enum tf_slot tf_skill_slot(tf_card skill) {
    return tf_is_type(skill, TF_TYPE(TF_CARD_SKILL_ATTACK))    ? TF_ATTACK
           : tf_is_type(skill, TF_TYPE(TF_CARD_SKILL_DEFENSE)) ? TF_DEFENSE
                                                               : TF_MOVE;
}

// The types that fit into a slot wherever they are played.
static inline uint32_t tf_slot_types(enum tf_slot slot) {
    return TF_TYPE(TF_CARD_ATTACK + (int)slot) | TF_TYPE(TF_CARD_GENERAL);
}
bool tf_match_fits(const game* g, tf_card match, enum tf_slot slot);
// Whether the card is of the slot's type, or a general card or a match in its place.
static inline bool tf_fits(const game* g, tf_card card, enum tf_slot slot) {
    if (tf_is_type(card, tf_slot_types(slot))) return true;
    return tf_is_type(card, TF_TYPE(TF_CARD_MATCH)) && tf_match_fits(g, card, slot);
}
// The same for a value that means a hand card.
static inline bool tf_hand_fits(const game* g, int pid, int32_t value, enum tf_slot slot) {
    const tf_pile* hand = &g->players[pid].hand;
    return value >= 1 && value <= hand->size && tf_fits(g, hand->at[value - 1], slot);
}

// Level of a card played in the slot, or -1 when it cannot be played there.
static inline int tf_basic_level(const game* g, int pid, tf_card card, enum tf_slot slot) {
    if (tf_fits(g, card, slot)) return tf_level(card);
    const character_ops* ops = tf_ops(g, pid);
    return ops->basic_level ? ops->basic_level(g, pid, card, slot) : -1;
}
// Value of a card played in the slot, or -1 when it cannot be played there.
static inline int tf_basic_value(const game* g, int pid, tf_card card, enum tf_slot slot) {
    const character_ops* ops = tf_ops(g, pid);
    int level = tf_basic_level(g, pid, card, slot);
    if (level <= 0) return level;
    return tf_max(0, level + (ops->basic_bonus ? ops->basic_bonus(g, pid, slot) : 0));
}
int tf_basic_energy(const game* g, int pid, tf_card card, enum tf_slot slot);
bool tf_has_basic(const game* g, int pid, enum tf_slot slot);

static inline bool tf_can_bleed(const game* g, int pid, int level) {
    return tf_ops(g, pid)->can_bleed && tf_ops(g, pid)->can_bleed(g, pid, level);
}
static inline bool tf_can_skip_basic(const game* g, int pid) {
    return tf_ops(g, pid)->can_skip_basic && tf_ops(g, pid)->can_skip_basic(g, pid);
}
// The least value of a basic card with which the skill at the hand index reaches the
// enemy, or TF_OUT_OF_REACH.
enum { TF_OUT_OF_REACH = 1000 };
int tf_least_payment(const game* g, int pid, int skill_index);
static inline bool tf_skill_reaches(const game* g, int pid, int skill_index, int o) {
    return o >= tf_least_payment(g, pid, skill_index);
}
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
