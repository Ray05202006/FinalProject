#include "rules.h"

static void attack_puts_the_enemy_on_the_other_side(void) {
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    stand(1, 2);
    give(1, CARD_ATTACK_1);
    play_skill(CARD_MULAN_ATTACK_1, CARD_ATTACK_2);
    answer(TF_SWITCH_SIDE, 1);
    answer(TF_DISCARD_AT_EDGE, 1);
    CHECK_LOSS(FOE, 3);
    CHECK_EQUAL(FOE->cell, 0);
    CHECK_EQUAL(FOE->hand.size, 0);

    // She may let the enemy keep the card, and is not asked away from the edge.
    give(1, CARD_ATTACK_1);
    play_skill(CARD_MULAN_ATTACK_1, CARD_ATTACK_1);
    answer(TF_SWITCH_SIDE, 0);
    answer(TF_DISCARD_AT_EDGE, 0);
    CHECK_EQUAL(FOE->hand.size, 1);
    stand(3, 4);
    play_skill(CARD_MULAN_ATTACK_1, CARD_ATTACK_1);
    answer(TF_SWITCH_SIDE, 0);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
}

static void ki_strengthens_attacks_and_moves(void) {
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    ME->mulan.ki = 5;
    unlock(0, CARD_MULAN_META_ATTACK);
    unlock(0, CARD_MULAN_META_MOVE);
    play_action(1, CARD_ATTACK_1);
    answer(TF_SPEND_KI, 3);
    CHECK_LOSS(FOE, 4);
    play_action(3, CARD_MOVE_1);
    answer(TF_SPEND_KI, 2);
    answer(TF_MOVE_DIRECTION, -1);
    CHECK_EQUAL(ME->cell, 1);
}

static void defense_lets_ki_draw(void) {
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    ME->mulan.ki = 3;
    play_skill(CARD_MULAN_DEFENSE_2, CARD_DEFENSE_2);
    CHECK_EQUAL(ME->defense, 2);
    answer(TF_MENU, 10);
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_KI_DRAW, 2);
    CHECK_EQUAL(ME->hand.size, 8);
}

static void move_skill_drives_the_enemy(void) {
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    play_skill(CARD_MULAN_MOVE_1, CARD_MOVE_2);
    answer(TF_STEP_BESIDE, -1);
    CHECK_EQUAL(FOE->cell, 7);
    CHECK_EQUAL(ME->cell, 6);
}

static void guard_only_in_the_enemy_turn(void) {
    scene(TF_LITTLE_RED_HOOD, TF_MULAN);
    give(1, CARD_DEFENSE_2);
    play_action(1, CARD_ATTACK_3);
    answer(TF_KI_GUARD, 1);
    CHECK_LOSS(FOE, 1);
    CHECK_EQUAL(FOE->mulan.ki, 2);

    // Ki comes from damage of 0 as well.
    scene(TF_ALICE, TF_MULAN);
    ME->alice.identity = TF_MAD_HATTER;
    give(1, CARD_DEFENSE_2);
    play_action(1, CARD_ATTACK_1);
    answer(TF_KI_GUARD, 1);
    CHECK_LOSS(FOE, 0);
    CHECK_EQUAL(FOE->mulan.ki, 2);
}

static void calm_and_fate(void) {
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_MULAN_META_LAST);
    unlock(0, CARD_MULAN_META_LAST);
    unlock(0, CARD_MULAN_META_DEFENSE);
    answer(TF_MENU, 10);
    answer(TF_REDRAW, 1);
    CHECK_EQUAL(ME->hand.size, 6);
    answer(TF_MENU, 10);
    CHECK_EQUAL(ME->mulan.ki, 2);
}

static void ultimates(void) {
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    stand(0, 5);
    play_ultimate(CARD_MULAN_ULTIMATE_2);
    answer(TF_STEP_BESIDE, -1);
    CHECK_EQUAL(ME->cell, 4);
    CHECK_EQUAL(ME->mulan.ki, 3);
    play_ultimate(CARD_MULAN_ULTIMATE_3);
    CHECK_LOSS(FOE, 3);
    CHECK_EQUAL(ME->mulan.ki, 0);
    play_ultimate(CARD_MULAN_ULTIMATE_1);
    end_my_turn();
    CHECK_EQUAL(ME->hand.size, 10);
}

void test_mulan(void) {
    attack_puts_the_enemy_on_the_other_side();
    ki_strengthens_attacks_and_moves();
    defense_lets_ki_draw();
    move_skill_drives_the_enemy();
    guard_only_in_the_enemy_turn();
    calm_and_fate();
    ultimates();
}
