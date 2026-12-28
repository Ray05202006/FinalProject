#include "rules.h"

static void as(enum tf_identity identity) { ME->alice.identity = (uint8_t)identity; }

static void identities_change_card_values_but_not_energy(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_RED_QUEEN);
    play_action(1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 2);
    CHECK_EQUAL(ME->energy, 1);
    as(TF_MAD_HATTER);
    play_action(1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 2);
    play_action(2, CARD_DEFENSE_1);
    CHECK_EQUAL(ME->defense, 2);
    as(TF_CHESHIRE_CAT);
    play_action(3, CARD_MOVE_1);
    answer(TF_MOVE_DIRECTION, -1);
    CHECK_EQUAL(ME->cell, 2);
}

static void every_turn_needs_another_identity(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_RED_QUEEN);
    end_my_turn();
    answer(TF_MENU, 10);
    CHECK_EQUAL(tf_state(&g), TF_CHOOSE_IDENTITY);
    CHECK(!tf_is_legal(&g, TF_RED_QUEEN));
    CHECK(tf_is_legal(&g, TF_MAD_HATTER));
}

static void enemy_shows_cards(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_CHESHIRE_CAT);
    give(1, CARD_ATTACK_2);
    give(1, CARD_DEFENSE_1);
    give(1, CARD_MOVE_1);
    play_skill(CARD_ALICE_ATTACK_1, CARD_ATTACK_2);
    CHECK_EQUAL(tf_actor(&g), 1);
    answer(TF_SHOW_CARD, 1);
    answer(TF_SHOW_CARD, 0);
    answer(TF_COPY_SHOWN, 1);
    CHECK_EQUAL(ME->discard.at[ME->discard.size - 1], CARD_ATTACK_2);
    CHECK_EQUAL(FOE->hand.size, 3);
    answer(TF_BECOME, 1);
    CHECK_EQUAL(ME->alice.identity, TF_RED_QUEEN);
    CHECK_LOSS(FOE, 1 + 2 * 2);

    // Off With Her Head may bring the copy into her hand.
    unlock(0, CARD_ALICE_META_ATTACK);
    for (int yes = 0; yes < 2; yes++) {
        ME->hand.size = 0;
        play_skill(CARD_ALICE_ATTACK_1, CARD_ATTACK_1);
        answer(TF_SHOW_CARD, 1);
        answer(TF_SHOW_CARD, 0);
        answer(TF_COPY_SHOWN, 1);
        answer(TF_APPLY_EFFECT, yes);
        CHECK_EQUAL(ME->hand.size, yes);
    }
}

// With X = 0 a card that is not shown costs the enemy nothing.
static void nobody_shows_cards_for_nothing(void) {
    for (int first_rules = 0; first_rules < 2; first_rules++) {
        scene(TF_ALICE, TF_LITTLE_RED_HOOD);
        if (first_rules) play_by_first_rules();
        as(TF_MAD_HATTER);
        give(1, CARD_ATTACK_2);
        play_skill(CARD_ALICE_ATTACK_1, CARD_ATTACK_1);
        if (first_rules) answer(TF_SHOW_CARD, 0);
        answer(TF_BECOME, 0);
        CHECK_LOSS(FOE, 1);
        play_skill(CARD_ALICE_ATTACK_1, CARD_ATTACK_2);
        answer(TF_SHOW_CARD, 0);
        answer(TF_BECOME, 0);
        CHECK_LOSS(FOE, 1 + 1 + 3);
    }
}

// The awakened mermaid can show her skill cards, but no supply has a copy of them.
static void awakened_mermaid_shows_skill_cards(void) {
    for (int awakened = 0; awakened < 2; awakened++) {
        scene(TF_ALICE, TF_MERMAID);
        as(TF_CHESHIRE_CAT);
        if (awakened) unlock(1, CARD_MERMAID_ULTIMATE_2);
        give(1, CARD_MERMAID_MOVE_2);
        give(1, CARD_DEFENSE_1);
        give(1, CARD_MERMAID_ULTIMATE_1);
        play_skill(CARD_ALICE_ATTACK_1, CARD_ATTACK_2);
        CHECK_EQUAL(tf_state(&g), TF_SHOW_CARD);
        CHECK_EQUAL(tf_is_legal(&g, 1), awakened);
        CHECK(!tf_is_legal(&g, 3));
        if (awakened) answer(TF_SHOW_CARD, 1);
        answer(TF_SHOW_CARD, 2);
        if (tf_state(&g) == TF_SHOW_CARD) answer(TF_SHOW_CARD, 0);
        CHECK_EQUAL(tf_state(&g), TF_COPY_SHOWN);
        CHECK_EQUAL(tf_is_legal(&g, 1), !awakened);
        CHECK_EQUAL(tf_is_legal(&g, 2), awakened);
        answer(TF_COPY_SHOWN, 1 + awakened);
        CHECK_EQUAL(ME->discard.at[ME->discard.size - 1], CARD_DEFENSE_1);
        answer(TF_BECOME, 0);
        CHECK_LOSS(FOE, 1 + (awakened ? 1 : 2) * 2);
    }
}

static void trick_swaps_a_basic_card(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_MAD_HATTER);
    unlock(0, CARD_ALICE_META_DEFENSE);
    give(0, CARD_ATTACK_1);
    play_skill(CARD_ALICE_DEFENSE_1, CARD_DEFENSE_1);  // counts as 2 for the Mad Hatter
    CHECK_EQUAL(ME->defense, 1);
    answer(TF_REMOVE_BASIC, 1);
    CHECK(!tf_is_legal(&g, 0));
    CHECK(!tf_is_legal(&g, CARD_ATTACK_3));
    answer(TF_GAIN_BASIC, CARD_ATTACK_2);
    answer(TF_APPLY_EFFECT, 1);
    CHECK_EQUAL(ME->hand.at[0], CARD_ATTACK_2);
}

static void higher_tricks_swap_more_cards(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_MAD_HATTER);
    unlock(0, CARD_ALICE_META_DEFENSE);
    for (int i = 0; i < 4; i++) give(0, CARD_ATTACK_1);
    play_skill(CARD_ALICE_DEFENSE_3, CARD_DEFENSE_3);
    for (int i = 0; i < 3; i++) answer(TF_REMOVE_BASIC, 1);
    CHECK_EQUAL(ME->hand.size, 1);
    // Wonderland brings only one of them into the hand.
    answer(TF_GAIN_BASIC, CARD_ATTACK_3);
    answer(TF_APPLY_EFFECT, 0);
    answer(TF_GAIN_BASIC, CARD_MOVE_3);
    answer(TF_APPLY_EFFECT, 1);
    answer(TF_GAIN_BASIC, CARD_ATTACK_3);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK_EQUAL(ME->hand.at[1], CARD_MOVE_3);
    CHECK_EQUAL(ME->discard.size, 2);

    // She may stop earlier and gets as many cards as she gave.
    play_skill(CARD_ALICE_DEFENSE_2, CARD_DEFENSE_1);
    answer(TF_REMOVE_BASIC, 1);
    answer(TF_REMOVE_BASIC, 0);
    answer(TF_GAIN_BASIC, CARD_MOVE_1);
    answer(TF_APPLY_EFFECT, 0);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
}

static void glide_draws_for_passing(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_RED_QUEEN);
    play_skill(CARD_ALICE_MOVE_2, CARD_MOVE_2);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(!tf_is_legal(&g, 4));
    answer(TF_GLIDE, 3);
    CHECK_EQUAL(ME->hand.size, 2);
    answer(TF_BECOME, 0);
    CHECK_EQUAL(ME->alice.identity, TF_RED_QUEEN);
}

static void all_mad_here_needs_a_move_action(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_CHESHIRE_CAT);
    unlock(0, CARD_ALICE_META_MOVE);
    play_skill(CARD_ALICE_MOVE_1, CARD_MOVE_1);
    answer(TF_GLIDE, 2);
    CHECK_EQUAL(ME->hand.size, 1);  // from the skill itself
    play_action(3, CARD_MOVE_1);
    answer(TF_MOVE_DIRECTION, -1);
    answer(TF_APPLY_EFFECT, 1);
    CHECK_EQUAL(ME->hand.size, 2);
}

static void ultimates(void) {
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    as(TF_RED_QUEEN);
    unlock(0, CARD_ALICE_META_LAST);
    play_ultimate(CARD_ALICE_ULTIMATE_1);
    answer(TF_MENU, 10);
    CHECK_EQUAL(ME->hand.size, 7);
    for (int i = 0; i < 3; i++) answer(TF_DISCARD, 1);
    answer(TF_CHOOSE_IDENTITY, TF_CHESHIRE_CAT);
    CHECK_EQUAL(g.turn_player, 0);
    CHECK_EQUAL(ME->hand.size, 4);

    ME->hand.size = 0;
    play_ultimate(CARD_ALICE_ULTIMATE_2);
    play_action(1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 2);

    int deck = FOE->deck.size;
    give(0, CARD_ATTACK_1);
    play_ultimate(CARD_ALICE_ULTIMATE_3);
    answer(TF_SEND_CARD, 1);
    answer(TF_SEND_CARD, 0);
    CHECK_EQUAL(FOE->deck.size, deck + 1);
    CHECK_LOSS(FOE, 5);
}

void test_alice(void) {
    identities_change_card_values_but_not_energy();
    every_turn_needs_another_identity();
    enemy_shows_cards();
    nobody_shows_cards_for_nothing();
    awakened_mermaid_shows_skill_cards();
    trick_swaps_a_basic_card();
    higher_tricks_swap_more_cards();
    glide_draws_for_passing();
    all_mad_here_needs_a_move_action();
    ultimates();
}
