#ifndef TF_RULES_H
#define TF_RULES_H

#include <stdlib.h>
#include <string.h>

#include "tf/engine.h"

// What the parts of the engine share with each other. Nothing outside
// src/engine and src/characters includes this file.

// What only a few characters need stays out of the functions that everybody goes
// through, so that those are short.
#define TF_RARE __attribute__((noinline))

#define TF_LENGTH(array) ((int)(sizeof(array) / sizeof((array)[0])))

static inline int tf_min(int a, int b) { return a < b ? a : b; }
static inline int tf_max(int a, int b) { return a > b ? a : b; }

// ---------------------------------------------------------------- steps

// Steps are written and read in one piece, because the processor has to wait when it
// reads something that was written in parts.
typedef union {
    tf_step step;
    uint64_t whole;
} tf_packed_step;
_Static_assert(sizeof(tf_step) == sizeof(uint64_t), "a step fits into one register");

static inline uint64_t tf_pack_step(enum tf_step_kind kind, int pid, int a, int b, int c) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return (uint64_t)(uint8_t)kind | (uint64_t)(uint8_t)pid << 8 | (uint64_t)(uint16_t)a << 16 |
           (uint64_t)(uint16_t)b << 32 | (uint64_t)(uint16_t)c << 48;
#else
    return (tf_packed_step){.step = {(uint8_t)kind, (int8_t)pid, (int16_t)a, (int16_t)b, (int16_t)c}}.whole;
#endif
}

// Schedules a step to run after the current one. Steps scheduled by one handler
// run in the order in which it scheduled them.
static inline void tf_then(game* g, enum tf_step_kind kind, int pid, int a, int b, int c) {
    int count = g->step_count;
    if (count >= TF_MAX_STEPS) abort();
    uint64_t whole = tf_pack_step(kind, pid, a, b, c);
    memcpy(&g->steps[count], &whole, sizeof(whole));
    g->step_count = (uint16_t)(count + 1);
}

void tf_write_log(game* g, const char* format, ...) __attribute__((cold, format(printf, 2, 3)));
// Does not even look at its arguments when nobody reads the log.
#define tf_log(g, ...) ((g)->listener ? tf_write_log(g, __VA_ARGS__) : (void)0)

#define TF_DECLARE_DECISION(NAME, name, choice, low, high, prompt) \
    bool tf_legal_##name(const game* g, tf_step step, int32_t value); \
    void tf_choose_##name(game* g, tf_step step, int32_t value);
#define TF_DECLARE_AUTOMATIC(NAME, name) void tf_run_##name(game* g, tf_step step);
TF_DECISIONS(TF_DECLARE_DECISION)
TF_AUTOMATIC(TF_DECLARE_AUTOMATIC)

enum { TF_SET_CARDS = 60 };  // hand cards that find room in a tf_set
static inline tf_set tf_set_of(bool legal, int value) { return (tf_set)legal << (value - TF_SET_FIRST); }

// The decisions that come up most find all their legal values in one go; the others are
// asked value by value. X(NAME, name)
#define TF_SET_DECISIONS(X)           \
    X(MENU, menu)                     \
    X(PLAY_BASIC, play_basic)         \
    X(CHOOSE_SKILL, choose_skill)     \
    X(PAY_BASIC, pay_basic)           \
    X(MOVE_DIRECTION, move_direction) \
    X(APPLY_EFFECT, apply_effect)     \
    X(PLACE_TOKEN, place_token)       \
    X(USE_POISON, use_poison)         \
    X(SWITCH_LANE, switch_lane)       \
    X(OVERLOAD, overload)             \
    X(HOOD, hood)                     \
    X(REDRAW, redraw)                 \
    X(KI_GUARD, ki_guard)             \
    X(RETALIATE, retaliate)           \
    X(TENTACLE_FUEL, tentacle_fuel)   \
    X(SWAP_BASIC, swap_basic)         \
    X(EXECUTE, execute)               \
    X(BUY, buy)                       \
    X(PICK_RELIC, pick_relic)         \
    X(USE_RELIC, use_relic)
#define TF_DECLARE_SET(NAME, name) tf_set tf_legal_set_##name(const game* g, tf_step step);
TF_SET_DECISIONS(TF_DECLARE_SET)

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

    // Types that this character may play in the slot although they do not fit.
    tf_kinds (*more_basics)(const game* g, int me, enum tf_slot slot);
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
    bool (*blocks_matches)(const game* g, int me, enum tf_slot slot);
    // The supplies that cost an enemy more, and how much more this one costs.
    tf_set (*surcharged)(const game* g, int me, int enemy);
    int (*surcharge)(const game* g, int me, int enemy, int supply);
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

// Whether to leave out a question that is pointless now. since: the first TF_RULES that do
static inline bool tf_leaves_out(const game* g, int since, bool pointless) { return pointless && g->rules >= since; }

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

// Every card that does something when it is used or discarded.
#define TF_REACTIVE_TYPES (TF_TYPE(TF_CARD_POISON) | TF_TYPE(TF_CARD_MATCH))

// Copies the part of a pile that is in use.
void tf_copy_pile(tf_pile* copy, const tf_pile* pile);
void tf_shuffle(game* g, tf_pile* pile);
void tf_reshuffle(game* g, tf_pile* pile, tf_pile* from);
// Puts the top cards, or every card, of a loose pile in their places. Taking a card
// does this by itself; only code that looks at a deck has to ask for it.
void tf_settle_top(tf_pile* pile, int cards);
void tf_settle(tf_pile* pile);

static inline void tf_push(tf_pile* pile, tf_card card) {
    if (pile->size >= TF_PILE_CAPACITY) abort();
    pile->at[pile->size++] = card;
}

static inline tf_card tf_take_top(tf_pile* pile) {
    if (pile->size == 0) abort();
    if (pile->loose == pile->size) tf_settle_top(pile, 1);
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

// Most piles that are searched hold no more than eight cards. Those are read at once
// and gone through to the end, empty places included, which is faster than a loop
// whose end the processor cannot foresee.
enum { TF_FEW_CARDS = 8 };
// The lowest cards of a pile, the first one in the lowest byte. The rest is TF_NO_CARD.
static inline uint64_t tf_few_cards(const tf_pile* pile) {
    uint64_t cards;
    memcpy(&cards, pile->at, sizeof(cards));
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
    cards = __builtin_bswap64(cards);
#endif
    uint64_t kept = (1ULL << (pile->size * 8 & 63)) - 1;
    return pile->size >= TF_FEW_CARDS ? cards : cards & kept;
}

static inline bool tf_has(const tf_pile* pile, tf_card card) { return memchr(pile->at, card, pile->size) != NULL; }

// The kinds of all cards in a pile.
static inline tf_kinds tf_kinds_in(const tf_pile* pile) {
    tf_kinds kinds = 0;
    uint64_t cards = tf_few_cards(pile);
    for (int i = 0; i < TF_FEW_CARDS; i++) kinds |= tf_card_traits[(uint8_t)(cards >> 8 * i)];
    for (int i = TF_FEW_CARDS; i < pile->size; i++) kinds |= tf_card_traits[pile->at[i]];
    return kinds & TF_ALL_KINDS;
}

// The places in a pile where cards of some kinds lie, bit n for index n < 64.
static inline uint64_t tf_places_of(const tf_pile* pile, tf_kinds kinds) {
    // Counting the others is the shorter sum for the processor.
    uint64_t others = 0;
    for (int i = TF_FEW_CARDS - 1; i >= 0; i--) others = others * 2 + ((kinds & tf_card_traits[pile->at[i]]) == 0);
    uint64_t places = ~others & 0xFF;
    if (pile->size < TF_FEW_CARDS) return places & ((1ULL << pile->size) - 1);
    for (int i = TF_FEW_CARDS; i < pile->size && i < 64; i++) places |= (kinds >> tf_card_kind[pile->at[i]] & 1) << i;
    return places;
}

int tf_count_many(const tf_pile* pile, tf_card card);
static inline int tf_count(const tf_pile* pile, tf_card card) {
    enum { LOW = 0x7F };
    if (pile->size > TF_FEW_CARDS) return tf_count_many(pile, card);
    // A byte of `other` is 0 where the card lies, and `same` has the highest bit there.
    const uint64_t each = 0x0101010101010101ULL;
    uint64_t other = tf_few_cards(pile) ^ card * each;
    uint64_t same = ~(((other & LOW * each) + LOW * each) | other | LOW * each);
    return (int)((same >> 7) * each >> 56);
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
#define TF_REMOVABLE_TYPES (TF_ALL_KINDS & ~(TF_TYPE(TF_CARD_NONE) | TF_TYPE(TF_CARD_MATCH)))
static inline bool tf_can_remove(const player* p, int32_t value) {
    return tf_is_type(tf_card_at(p, value), TF_REMOVABLE_TYPES);
}

// ---------------------------------------------------------------- supplies

tf_card tf_take_skill(game* g, int pid, enum tf_slot slot);
void tf_unlock(game* g, int pid, tf_card card);
// Whether something is left that the player can pay for.
bool tf_can_buy(const game* g, int pid, int supply);
// All supplies for which that is so.
tf_set tf_affordable(const game* g, int pid);
bool tf_can_buy_anything(const game* g, int pid);
// The supply of a player's enemies' or own cards that a card came from, or 0.
int tf_supply_of(const game* g, int pid, tf_card card);

// ---------------------------------------------------------------- cards in use

static inline bool tf_is_skill(tf_card card) { return tf_is_type(card, TF_SKILL_TYPES); }
static inline bool tf_is_basic(tf_card card) { return card >= 1 && card <= TF_BASIC_CARDS; }
// The same for a card in this player's hand, which may count as one by an effect.
static inline bool tf_is_basic_for(const game* g, int pid, tf_card card) {
    return tf_is_basic(card) || (tf_is_skill(card) && tf_ops(g, pid)->skills_are_basics && tf_ops(g, pid)->skills_are_basics(g, pid));
}
static inline enum tf_slot tf_skill_slot(tf_card skill) {
    return (enum tf_slot)((tf_kind(skill) >> 2) - TF_CARD_SKILL_ATTACK);
}

// The types that fit into a slot wherever they are played.
static inline tf_kinds tf_slot_types(enum tf_slot slot) {
    return (TF_TYPE(TF_CARD_ATTACK) << 4 * (int)slot) | TF_TYPE(TF_CARD_GENERAL);
}
// Matches fit everywhere, unless somebody forbids it.
TF_RARE bool tf_somebody_blocks_matches(const game* g, enum tf_slot slot);
static inline bool tf_matches_fit(const game* g, enum tf_slot slot) {
    return g->match_blockers == 0 || !tf_somebody_blocks_matches(g, slot);
}
// The types that can be played in a slot by whoever holds cards of these kinds. The
// value of such a card depends on its level only.
static inline tf_kinds tf_fitting_types(const game* g, enum tf_slot slot, tf_kinds held) {
    tf_kinds types = tf_slot_types(slot);
    if ((held & TF_TYPE(TF_CARD_MATCH)) && tf_matches_fit(g, slot)) types |= TF_TYPE(TF_CARD_MATCH);
    return types;
}
static inline tf_kinds tf_basic_types(const game* g, int pid, enum tf_slot slot, tf_kinds held) {
    const character_ops* ops = tf_ops(g, pid);
    return tf_fitting_types(g, slot, held) | (ops->more_basics ? ops->more_basics(g, pid, slot) : 0);
}
// The kinds among some types that are worth at least so much in the slot.
static inline tf_kinds tf_worth(const game* g, int pid, enum tf_slot slot, tf_kinds types, int least) {
    static const tf_kinds FROM_LEVEL[5] = {~0ULL, ~TF_LEVEL(0), TF_LEVEL(2) | TF_LEVEL(3), TF_LEVEL(3), 0};
    // A bonus only counts for cards that have a value to begin with.
    if (least > 0 && tf_ops(g, pid)->basic_bonus) least = tf_max(1, least - tf_ops(g, pid)->basic_bonus(g, pid, slot));
    return types & FROM_LEVEL[tf_min(tf_max(least, 0), 4)];
}

// Defines tf_legal_xxx and tf_legal_set_xxx of a decision that takes a hand card of
// some kinds, or 0 for none. The kinds may depend on g and step.
#define TF_LEGAL_HAND_CARD(name, kinds)                                                                \
    bool tf_legal_##name(const game* g, tf_step step, int32_t value) {                                 \
        const tf_pile* hand = &g->players[step.player].hand;                                           \
        return value == 0 || (value > 0 && value <= hand->size && tf_is_type(hand->at[value - 1], kinds)); \
    }                                                                                                  \
    tf_set tf_legal_set_##name(const game* g, tf_step step) {                                          \
        return tf_set_of(true, 0) | tf_places_of(&g->players[step.player].hand, kinds) << (1 - TF_SET_FIRST); \
    }
// Cards of the slot's type, and what goes in their place.
#define TF_FITTING(slot) tf_fitting_types(g, slot, TF_TYPE(TF_CARD_MATCH))

// Value of a card played in the slot, or -1 when it cannot be played there.
static inline int tf_basic_value(const game* g, int pid, tf_card card, enum tf_slot slot) {
    tf_kinds kind = tf_card_traits[card];
    int level = tf_level(card);
    if (!(kind & tf_slot_types(slot)) && !(kind & tf_basic_types(g, pid, slot, kind))) return -1;
    if (level == 0 || !tf_ops(g, pid)->basic_bonus) return level;
    return tf_max(0, level + tf_ops(g, pid)->basic_bonus(g, pid, slot));
}
// Matches work like a general card, but nobody gains energy from playing them.
static inline int tf_basic_energy(tf_card played) { return tf_is_type(played, TF_TYPE(TF_CARD_MATCH)) ? 0 : tf_level(played); }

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
// Everything in the hand, and life, that is worth at least `least` as a basic card in
// the slot. Like every set of hand cards, only for hands of up to TF_SET_CARDS.
tf_set tf_payments(const game* g, int pid, enum tf_slot slot, int least);
// The skills in the hand that something else in it can go with so that they reach the
// enemy. held: tf_kinds_in of the hand, types: tf_basic_types for each slot
tf_set tf_usable_skills(const game* g, int pid, tf_kinds held, const tf_kinds types[TF_SLOT_COUNT]);
// Whether there is any.
bool tf_can_use_a_skill(const game* g, int pid, tf_kinds held, const tf_kinds types[TF_SLOT_COUNT]);
// Whether that is so for this skill.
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
bool tf_can_use_relic(const game* g, int pid, tf_kinds held);
bool tf_may_recycle(const game* g, int pid);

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
int tf_landing(const game* g, int pid, int side, int distance);
// The direction from one player to another, -1 or 1.
int tf_toward(const game* g, int from, int to);
int tf_room_behind(const game* g, int pid, int enemy);
void tf_knock_back(game* g, int pid, int cells);
bool tf_at_edge(const game* g, int pid);
// Looks for the opponent of every player anew. Between two of these calls "the
// enemy" stays the same, even when that player is defeated in the middle of a card.
void tf_face(game* g);
// Who is still in the game, bit n for player n.
static inline int tf_alive(const game* g) {
    const player* p = g->players;
    return (p[0].life > 0) | (p[1].life > 0) << 1 | (p[2].life > 0) << 2 | (p[3].life > 0) << 3;
}
bool tf_can_switch_lane(const game* g, int pid);
void tf_switch_lane(game* g, int team);
int tf_starting_cell(const game* g, int team);
// When one player is left on each side they have to meet in one lane.
bool tf_must_regroup(const game* g);
bool tf_can_stand_beside(const game* g, int pid, int other, int side);

#endif
