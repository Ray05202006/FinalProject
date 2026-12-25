#include "rules.h"

static void attack_mills_and_coffin_poisons(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    int deck = FOE->deck.size;
    unlock(0, CARD_SNOW_WHITE_META_ATTACK);
    play_skill(CARD_SNOW_WHITE_ATTACK_2, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 3);
    CHECK_EQUAL(FOE->deck.size, deck - 2);
    CHECK_EQUAL(tf_value_card(&g, 1), CARD_SNOW_WHITE_META_ATTACK);
    answer(TF_APPLY_EFFECT, 1);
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
    CHECK(!tf_is_legal(&g, 4));
    answer(TF_HAND_OUT_POISON, 3);
    CHECK_EQUAL(FOE->discard.size, 3);
    CHECK_LOSS(FOE, 1 + 3 * 2);
    CHECK_EQUAL(ME->snow_white.poison.size, 15);
}

static int in_foe_deck(tf_card card) {
    int count = 0;
    for (int i = 0; i < FOE->deck.size; i++) count += FOE->deck.at[i] == card;
    return count;
}

static void fallen_calamity_buries_one(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    int deck = FOE->deck.size;
    unlock(0, CARD_SNOW_WHITE_META_DEFENSE);
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_2);
    answer(TF_HAND_OUT_POISON, 2);
    answer(TF_BURY_POISON, 1);
    CHECK_EQUAL(FOE->deck.size, deck + 1);
    CHECK_EQUAL(FOE->discard.size, 1);

    // She chooses which of the cards it is.
    ME->snow_white.poison.at[ME->snow_white.poison.size - 2] = CARD_POISON_3;
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_2);
    answer(TF_HAND_OUT_POISON, 2);
    CHECK_EQUAL(tf_value_card(&g, 2), CARD_POISON_3);
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_BURY_POISON, 2);
    CHECK_EQUAL(in_foe_deck(CARD_POISON_3), 1);
    CHECK_EQUAL(FOE->discard.at[FOE->discard.size - 1], CARD_POISON_1);

    // Or none of them, or no poison at all.
    int left = ME->snow_white.poison.size, discard = FOE->discard.size;
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_1);
    answer(TF_HAND_OUT_POISON, 1);
    answer(TF_BURY_POISON, 0);
    CHECK_EQUAL(FOE->discard.size, discard + 1);
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_1);
    answer(TF_HAND_OUT_POISON, 0);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(ME->snow_white.poison.size, left - 1);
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
    answer(TF_APPLY_EFFECT, 1);
    CHECK_EQUAL(FOE->discard.size, 1);
    play_action(3, CARD_MOVE_2);
    answer(TF_MOVE_DIRECTION, -1);
    answer(TF_APPLY_EFFECT, 0);
    CHECK_EQUAL(FOE->discard.size, 1);

    // Nothing is asked once the poison has run out.
    ME->snow_white.poison.size = 0;
    play_action(3, CARD_MOVE_2);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
}

static void poison_hurts_whenever_it_is_discarded(void) {
    // Discarding it by hand is an action that earns one energy.
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    give(0, CARD_POISON_3);
    answer(TF_MENU, 9);
    answer(TF_USE_POISON, 1);
    CHECK_LOSS(ME, 2);
    CHECK_EQUAL(ME->energy, 1);
    CHECK_EQUAL(ME->discard.at[0], CARD_POISON_3);
    CHECK_EQUAL(g.removed.size, 0);

    // So does the end of the turn, without the energy.
    give(0, CARD_POISON_1);
    give(0, CARD_POISON_2);
    end_my_turn();
    CHECK_LOSS(ME, 3);

    // And so does her attack that throws the card off the deck.
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_SNOW_WHITE_META_LAST);
    FOE->deck.at[FOE->deck.size - 1] = CARD_POISON_3;
    play_skill(CARD_SNOW_WHITE_ATTACK_1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 2 + 2 + 1);
}

static void ultimates(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    play_skill(CARD_SNOW_WHITE_DEFENSE_1, CARD_DEFENSE_3);
    answer(TF_HAND_OUT_POISON, 3);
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
    poison_hurts_whenever_it_is_discarded();
    ultimates();
}
