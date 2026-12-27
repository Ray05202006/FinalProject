#ifndef TF_TESTS_RULES_H
#define TF_TESTS_RULES_H

#include "tf/engine.h"

// Small scenes that check one rule at a time against TwistedFables_Introduction.md.
// Player 0 always has the turn and stands next to player 1.

extern game g;
#define ME (&g.players[0])
#define FOE (&g.players[1])

void scene(int my_character, int enemy_character);
// Players 0 and 2 against 1 and 3; 0 meets 1 in the first lane, 2 meets 3 in the second.
void team_scene(int first, int second, int third, int fourth);
void relic_scene(int my_character, int enemy_character);
void stand(int my_cell, int enemy_cell);
void give(int pid, tf_card card);
void unlock(int pid, tf_card card);
void play_action(int menu_action, tf_card card);          // attack 1, defend 2, move 3
void play_by_first_rules(void);                         // asks everything, as games that began then
void play_skill(tf_card skill, tf_card basic);
void play_ultimate(tf_card card);
void answer(enum tf_step_kind expected, int32_t value);
void end_turn(void);                                      // then passes the enemy's whole turn
void end_my_turn(void);                                   // stops at the enemy's menu

void check(bool ok, const char* text, const char* file, int row);
void check_equal(long actual, long expected, const char* text, const char* file, int row);
#define CHECK(condition) check(condition, #condition, __FILE__, __LINE__)
#define CHECK_EQUAL(actual, expected) check_equal(actual, expected, #actual, __FILE__, __LINE__)
#define CHECK_LOSS(who, amount) check_equal((who)->max_life - (who)->life, amount, #who " lost life", __FILE__, __LINE__)

#endif
