#include <stdio.h>
#include <stdlib.h>

#include "rules.h"

game g;
static int failures, checks;

void check_equal(long actual, long expected, const char* text, const char* file, int row) {
    checks++;
    if (actual == expected) return;
    failures++;
    fprintf(stderr, "%s:%d: %s is %ld, expected %ld (waiting in %s)\n", file, row, text, actual, expected,
            tf_state_name(tf_state(&g)));
}

void check(bool ok, const char* text, const char* file, int row) { check_equal(ok, true, text, file, row); }

static int first_legal(void) {
    int32_t value = 0;
    tf_legal_values(&g, &value, 1);
    return value;
}

static void set_scene(tf_setup setup) {
    do {
        setup.seed++;
        if (!tf_new_game(&g, &setup)) abort();
        while (tf_state(&g) != TF_MENU) tf_apply(&g, first_legal());
    } while (g.turn_player != 0);
    for (int pid = 0; pid < g.player_count; pid++) g.players[pid].hand.size = 0;
}

void team_scene(int first, int second, int third, int fourth) {
    set_scene((tf_setup){.player_count = 4,
                         .character = {(uint8_t)first, (uint8_t)second, (uint8_t)third, (uint8_t)fourth}});
}

void scene(int my_character, int enemy_character) {
    set_scene((tf_setup){.player_count = 2, .character = {(uint8_t)my_character, (uint8_t)enemy_character}});
    stand(4, 5);
}

void relic_scene(int my_character, int enemy_character) {
    set_scene((tf_setup){.player_count = 2,
                         .character = {(uint8_t)my_character, (uint8_t)enemy_character},
                         .relics = true,
                         .custom_relics = true});
    stand(4, 5);
}

void play_by_first_rules(void) { g.rules = 1; }

void stand(int my_cell, int enemy_cell) {
    ME->cell = (uint8_t)my_cell;
    FOE->cell = (uint8_t)enemy_cell;
}

void give(int pid, tf_card card) {
    tf_pile* hand = &g.players[pid].hand;
    hand->at[hand->size++] = card;
}

void unlock(int pid, tf_card card) {
    tf_pile* metas = &g.players[pid].metamorphosis;
    metas->at[metas->size++] = card;
}

static int32_t in_hand(tf_card card) {
    const tf_pile* hand = &g.players[tf_actor(&g)].hand;
    for (int i = hand->size - 1; i >= 0; i--)
        if (hand->at[i] == card) return i + 1;
    fprintf(stderr, "card %d is not in the hand\n", card);
    failures++;
    return 0;
}

void answer(enum tf_step_kind expected, int32_t value) {
    checks++;
    if (tf_state(&g) == expected && tf_apply(&g, value)) return;
    fprintf(stderr, "%s %d is not possible in %s\n", tf_state_name(expected), value, tf_state_name(tf_state(&g)));
    failures++;
}

void play_action(int menu_action, tf_card card) {
    give(0, card);
    answer(TF_MENU, menu_action);
    answer(TF_PLAY_BASIC, in_hand(card));
    if (!tf_is_over(&g) && tf_state(&g) == TF_PLAY_BASIC) answer(TF_PLAY_BASIC, 0);
}

void play_skill(tf_card skill, tf_card basic) {
    give(0, skill);
    give(0, basic);
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, in_hand(skill));
    answer(TF_PAY_BASIC, in_hand(basic));
}

void play_ultimate(tf_card card) {
    give(0, card);
    answer(TF_MENU, 5);
    answer(TF_CHOOSE_ULTIMATE, in_hand(card));
}

void end_my_turn(void) {
    answer(TF_MENU, 10);
    while (tf_state(&g) != TF_MENU) tf_apply(&g, first_legal());
}

void end_turn(void) {
    end_my_turn();
    answer(TF_MENU, 10);
    while (tf_state(&g) != TF_MENU) tf_apply(&g, first_legal());
}

#define SCENES(X) \
    X(general) \
    X(red_hood) \
    X(snow_white) \
    X(sleeping_beauty) \
    X(alice) \
    X(mulan) \
    X(kaguya) \
    X(mermaid) \
    X(match_girl) \
    X(dorothy) \
    X(scheherazade) \
    X(teams) X(relics) \
    X(plans)

#define DECLARE(name) void test_##name(void);
SCENES(DECLARE)

int main(void) {
#define RUN(name) test_##name();
    SCENES(RUN)
    printf("%d rule checks, %d failed\n", checks, failures);
    return failures > 0;
}
