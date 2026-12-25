#include "rules.h"

static void attack_mills_and_coffin_poisons(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    int deck = FOE->deck.size;
    unlock(0, CARD_SNOW_WHITE_META_ATTACK);
    play_skill(CARD_SNOW_WHITE_ATTACK_2, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 3);
    CHECK_EQUAL(FOE->deck.size, deck - 2);
    CHECK_EQUAL(FOE->discard.at[FOE->discard.size - 1], CARD_POISON_1);
    int discard = FOE->discard.size;
    play_action(1, CARD_ATTACK_1);
    CHECK_EQUAL(FOE->discard.size, discard);
}

static void purest_poison_adds_up(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_SNOW_WHITE_META_LAST);
    unlock(0, CARD_SNOW_WHITE_META_LAST);
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_3);
    CHECK_EQUAL(FOE->discard.size, 3);
    CHECK_LOSS(FOE, 1 + 3 * 2);
    CHECK_EQUAL(ME->snow_white.poison.size, 15);
}

static void fallen_calamity_buries_one(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    int deck = FOE->deck.size;
    unlock(0, CARD_SNOW_WHITE_META_DEFENSE);
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_2);
    answer(TF_BURY_POISON, 1);
    CHECK_EQUAL(FOE->deck.size, deck + 1);
    CHECK_EQUAL(FOE->discard.size, 1);
}

static void move_skill_stands_beside(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    stand(1, 5);
    play_skill(CARD_SNOW_WHITE_MOVE_2, CARD_MOVE_3);
    answer(TF_STEP_BESIDE, 1);
    CHECK_LOSS(FOE, 2);
    CHECK_EQUAL(ME->cell, 6);
}

static void passing_poisons(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_SNOW_WHITE_META_MOVE);
    play_action(3, CARD_MOVE_2);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(FOE->discard.size, 1);
}

static void poison_cards_hurt_and_disappear(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    give(0, CARD_POISON_3);
    answer(TF_MENU, 9);
    answer(TF_USE_POISON, 1);
    CHECK_LOSS(ME, 3);
    CHECK_EQUAL(g.removed.at[0], CARD_POISON_3);
}

static void ultimates(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_3);
    play_ultimate(CARD_SNOW_WHITE_ULTIMATE_1);
    CHECK_LOSS(FOE, 4);

    give(1, CARD_ATTACK_1);
    play_ultimate(CARD_SNOW_WHITE_ULTIMATE_2);
    CHECK_LOSS(FOE, 7);
    CHECK_EQUAL(FOE->hand.size, 4);

    int discard = FOE->discard.size, deck = FOE->deck.size;
    play_ultimate(CARD_SNOW_WHITE_ULTIMATE_3);
    answer(TF_BREW, 1);
    answer(TF_BREW, 1);
    answer(TF_BREW, 0);
    CHECK_EQUAL(FOE->discard.size, discard - 2);
    CHECK_EQUAL(FOE->deck.size, deck + 2);
}

void test_snow_white(void) {
    attack_mills_and_coffin_poisons();
    purest_poison_adds_up();
    fallen_calamity_buries_one();
    move_skill_stands_beside();
    passing_poisons();
    poison_cards_hurt_and_disappear();
    ultimates();
}
