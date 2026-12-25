#include "rules.h"

static void attack_counts_her_defense(void) {
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    ME->defense = 3;
    play_skill(CARD_KAGUYA_ATTACK_1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 3);
    ME->defense = 8;
    play_skill(CARD_KAGUYA_ATTACK_1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 3 + 4);
}

static void defense_skill_reveals_her_deck(void) {
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    tf_card top[] = {CARD_MOVE_1, CARD_ATTACK_1, CARD_DEFENSE_1};
    for (int i = 0; i < 3; i++) ME->deck.at[i] = top[i];
    ME->deck.size = 3;
    play_skill(CARD_KAGUYA_DEFENSE_3, CARD_DEFENSE_1);
    CHECK_EQUAL(ME->defense, 4);
    CHECK_EQUAL(ME->hand.at[0], CARD_DEFENSE_1);
    answer(TF_STACK_REVEALED, 1);  // the attack card, which lay above the move card
    answer(TF_STACK_REVEALED, 1);  // and is now below it
    CHECK_EQUAL(ME->deck.size, 2);
    CHECK_EQUAL(ME->deck.at[0], CARD_ATTACK_1);
    CHECK_EQUAL(ME->deck.at[1], CARD_MOVE_1);
    CHECK_EQUAL(ME->discard.size, 0);

    // What she does not put back is discarded.
    play_skill(CARD_KAGUYA_DEFENSE_2, CARD_DEFENSE_1);
    answer(TF_STACK_REVEALED, 2);
    answer(TF_STACK_REVEALED, 0);
    CHECK_EQUAL(ME->deck.size, 1);
    CHECK_EQUAL(ME->deck.at[0], CARD_ATTACK_1);
    CHECK_EQUAL(ME->discard.at[0], CARD_MOVE_1);

    // With too few cards in the deck, the discard pile becomes the new deck.
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    ME->deck.at[0] = CARD_DEFENSE_1;
    ME->deck.size = 1;
    ME->discard.at[0] = CARD_DEFENSE_2;
    ME->discard.size = 1;
    play_skill(CARD_KAGUYA_DEFENSE_2, CARD_DEFENSE_1);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK_EQUAL(ME->discard.size, 0);
}

static void purification_lasts(void) {
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    give(0, CARD_ATTACK_1);
    play_skill(CARD_KAGUYA_MOVE_3, CARD_MOVE_1);
    answer(TF_PURGE, 1);
    CHECK_LOSS(FOE, 3);
    CHECK_LOSS(ME, 1);
    CHECK_EQUAL(g.removed.at[0], CARD_ATTACK_1);
    end_my_turn();
    stand(0, 4);
    answer(TF_MENU, 10);
    CHECK_LOSS(FOE, 9);

    // Level 1 lasts as well: 2 damage beyond range 4 - 2.
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    play_skill(CARD_KAGUYA_MOVE_1, CARD_MOVE_2);
    CHECK_LOSS(FOE, 1);
    end_my_turn();
    stand(4, 7);
    answer(TF_MENU, 10);
    CHECK_LOSS(FOE, 3);
}

static void metamorphosis(void) {
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_KAGUYA_META_ATTACK);
    play_action(1, CARD_DEFENSE_2);
    CHECK_LOSS(FOE, 2);
    give(0, CARD_DEFENSE_2);
    CHECK(!tf_is_legal(&g, 1));

    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_KAGUYA_META_MOVE);
    CHECK(!tf_is_legal(&g, 7));
    ME->defense = 1;
    answer(TF_MENU, 7);
    answer(TF_USE_METAMORPHOSIS, 1);
    answer(TF_MOVE_ENEMY, 1);
    CHECK_EQUAL(FOE->cell, 6);
    CHECK(!tf_is_legal(&g, 7));

    unlock(0, CARD_KAGUYA_META_LAST);
    unlock(0, CARD_KAGUYA_META_LAST);
    unlock(0, CARD_KAGUYA_META_DEFENSE);
    end_my_turn();
    CHECK_EQUAL(ME->defense, 5);
    answer(TF_MENU, 10);
    CHECK_EQUAL(ME->hand.size, 7);
}

static void she_strikes_back(void) {
    scene(TF_LITTLE_RED_HOOD, TF_KAGUYA);
    give(1, CARD_ATTACK_2);
    play_action(1, CARD_ATTACK_1);
    answer(TF_RETALIATE, 1);
    CHECK_LOSS(ME, 2);
    CHECK_EQUAL(FOE->hand.size, 1);
}

static void ultimates(void) {
    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    play_ultimate(CARD_KAGUYA_ULTIMATE_2);
    CHECK_EQUAL(ME->defense, 6);
    end_my_turn();
    FOE->defense = 1;
    answer(TF_MENU, 10);
    CHECK_LOSS(FOE, 5);

    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    stand(1, 7);
    play_ultimate(CARD_KAGUYA_ULTIMATE_3);
    answer(TF_PULL_BESIDE, 1);
    CHECK_EQUAL(FOE->cell, 2);
    CHECK_LOSS(FOE, 3);

    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    play_ultimate(CARD_KAGUYA_ULTIMATE_1);
    end_my_turn();
    give(1, CARD_ATTACK_3);
    answer(TF_MENU, 1);
    answer(TF_PLAY_BASIC, 1);
    CHECK_LOSS(ME, 0);
}

void test_kaguya(void) {
    attack_counts_her_defense();
    defense_skill_reveals_her_deck();
    purification_lasts();
    metamorphosis();
    she_strikes_back();
    ultimates();
}
