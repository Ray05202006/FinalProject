#include "rules.h"

static void attack_hurts_more_against_the_edge(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    stand(6, 7);
    play_skill(CARD_DOROTHY_ATTACK_1, CARD_ATTACK_3);
    CHECK_LOSS(FOE, 1 + 3 + 2);
    CHECK_EQUAL(FOE->cell, 8);
}

static void searches_draw(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    stand(0, 7);
    give(0, CARD_ATTACK_1);
    give(0, CARD_MOVE_1);
    play_skill(CARD_DOROTHY_DEFENSE_2, CARD_DEFENSE_2);
    answer(TF_SWAP_BASIC, 1);
    answer(TF_SWAP_BASIC, 1);
    CHECK_LOSS(FOE, 2);
    CHECK_EQUAL(ME->hand.size, 3);

    // The cards are the price for every card drawn, the first one too.
    play_action(2, CARD_DEFENSE_1);  // no combo
    play_skill(CARD_DOROTHY_DEFENSE_2, CARD_DEFENSE_2);
    answer(TF_SWAP_BASIC, 0);
    CHECK_EQUAL(ME->hand.size, 3);
}

static void distance_is_damage(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    stand(1, 5);
    play_skill(CARD_DOROTHY_MOVE_2, CARD_MOVE_2);
    CHECK_LOSS(FOE, 4);
}

static void combos_need_no_basic_card(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_DOROTHY_META_DEFENSE);
    unlock(0, CARD_DOROTHY_META_LAST);
    play_skill(CARD_DOROTHY_ATTACK_1, CARD_ATTACK_1);
    stand(4, 5);
    give(0, CARD_DOROTHY_ATTACK_2);
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, 1);
    CHECK_LOSS(FOE, 4);
    CHECK_EQUAL(ME->dorothy.combo, 3);
    stand(2, 5);
    give(0, CARD_DOROTHY_MOVE_2);
    CHECK(!tf_is_legal(&g, 4));  // range 2 without a basic card
    give(0, CARD_MOVE_1);
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, 1);
    answer(TF_PAY_BASIC, 2);
    CHECK_EQUAL(ME->dorothy.combo, 3);
    CHECK_LOSS(FOE, 4 + 3);
    stand(4, 5);
    play_action(2, CARD_DEFENSE_1);
    give(0, CARD_DOROTHY_ATTACK_2);
    CHECK(!tf_is_legal(&g, 4));
}

static void stronger_second_attack_is_a_combo(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_DOROTHY_META_ATTACK);
    play_action(1, CARD_ATTACK_2);
    play_action(1, CARD_ATTACK_2);
    CHECK_EQUAL(ME->dorothy.combo, 0);
    play_action(1, CARD_ATTACK_3);
    CHECK_EQUAL(ME->dorothy.combo, 1);
}

static void execution_moves_the_enemy(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_DOROTHY_META_MOVE);
    give(0, CARD_MOVE_1);
    give(0, CARD_GENERAL);
    play_skill(CARD_DOROTHY_MOVE_1, CARD_MOVE_1);
    answer(TF_EXECUTE, 1);
    answer(TF_EXECUTE, 1);
    CHECK(!tf_is_legal(&g, -1));
    answer(TF_MOVE_ENEMY, -2);
    CHECK_EQUAL(FOE->cell, 3);
}

static void ultimates(void) {
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    CHECK_EQUAL(ME->ultimates.size, 2);
    ME->dorothy.combo = 9;
    ME->life = 30;
    play_ultimate(CARD_DOROTHY_ULTIMATE_1);
    answer(TF_SPEND_COMBO, 4);
    CHECK_LOSS(FOE, 4);
    CHECK_EQUAL(ME->energy, 4);
    play_ultimate(CARD_DOROTHY_ULTIMATE_2);
    answer(TF_SPEND_COMBO, 2);
    CHECK_EQUAL(ME->life, 32);
    play_ultimate(CARD_DOROTHY_ULTIMATE_3);
    answer(TF_SPEND_COMBO, 3);
    CHECK_EQUAL(ME->hand.size, 2);
}

void test_dorothy(void) {
    attack_hurts_more_against_the_edge();
    searches_draw();
    distance_is_damage();
    combos_need_no_basic_card();
    stronger_second_attack_is_a_combo();
    execution_moves_the_enemy();
    ultimates();
}
