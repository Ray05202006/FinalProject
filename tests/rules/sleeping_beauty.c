#include "rules.h"

static void damage_wakes_her(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SLEEPING_BEAUTY);
    play_action(1, CARD_ATTACK_3);
    CHECK_EQUAL(FOE->sleeping_beauty.tokens, 3);
    CHECK(!FOE->sleeping_beauty.awake);
    play_action(1, CARD_ATTACK_3);
    CHECK(FOE->sleeping_beauty.awake);
    play_action(1, CARD_ATTACK_3);
    CHECK_EQUAL(FOE->sleeping_beauty.tokens, 6);
}

static void attack_multiplies_and_hurts_herself(void) {
    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    play_skill(CARD_SLEEPING_BEAUTY_ATTACK_2, CARD_ATTACK_3);
    answer(TF_HURT_SELF, 2);
    CHECK_LOSS(FOE, 8);
    CHECK_LOSS(ME, 2);
    CHECK_EQUAL(ME->sleeping_beauty.tokens, 2);
}

static void bursts_strengthen_attack_actions(void) {
    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    play_skill(CARD_SLEEPING_BEAUTY_DEFENSE_2, CARD_DEFENSE_1);
    play_skill(CARD_SLEEPING_BEAUTY_DEFENSE_1, CARD_DEFENSE_2);
    play_action(1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 1 + 2 + 1);
    play_action(1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 4 + 1 + 1);
    play_action(1, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 6 + 1);
}

static void awake_she_spends_tokens_and_cannot_defend(void) {
    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    ME->sleeping_beauty.awake = true;
    ME->sleeping_beauty.tokens = 3;
    stand(2, 5);
    play_action(2, CARD_DEFENSE_2);
    CHECK_EQUAL(ME->defense, 0);
    CHECK_EQUAL(ME->energy, 2);
    unlock(0, CARD_SLEEPING_BEAUTY_META_MOVE);
    play_skill(CARD_SLEEPING_BEAUTY_MOVE_2, CARD_MOVE_1);
    answer(TF_SPEND_AWAKEN, 3);
    answer(TF_APPLY_EFFECT, 1);
    CHECK_LOSS(FOE, 4);
    CHECK_EQUAL(FOE->cell, 4);
    CHECK_EQUAL(ME->defense, 2);
    CHECK(!ME->sleeping_beauty.awake);
}

static void bloodletting_pays_with_life_once(void) {
    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_SLEEPING_BEAUTY_META_ATTACK);
    answer(TF_MENU, 1);
    answer(TF_PLAY_BASIC, -2);
    CHECK_LOSS(FOE, 2);
    CHECK_LOSS(ME, 4);
    CHECK_EQUAL(ME->energy, 0);
    CHECK_EQUAL(ME->sleeping_beauty.tokens, 0);
    CHECK(!tf_is_legal(&g, 1));
}

static void blood_gift_returns_an_attack_card(void) {
    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    unlock(0, CARD_SLEEPING_BEAUTY_META_DEFENSE);
    ME->discard.at[0] = CARD_ATTACK_2;
    ME->discard.at[1] = CARD_ATTACK_1;
    ME->discard.size = 2;
    play_action(1, CARD_ATTACK_3);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_BLOOD_GIFT, 2);
    CHECK_EQUAL(ME->hand.at[0], CARD_ATTACK_1);
}

static void ultimates(void) {
    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    play_ultimate(CARD_SLEEPING_BEAUTY_ULTIMATE_1);
    answer(TF_WAKE_UP, 1);
    CHECK_EQUAL(ME->sleeping_beauty.tokens, 3);
    ME->life = 30;
    play_ultimate(CARD_SLEEPING_BEAUTY_ULTIMATE_3);
    CHECK_EQUAL(ME->life, 33);
    CHECK(!ME->sleeping_beauty.awake);

    play_ultimate(CARD_SLEEPING_BEAUTY_ULTIMATE_2);
    end_my_turn();
    int cards = ME->hand.size;
    give(1, CARD_ATTACK_3);
    answer(TF_MENU, 1);
    answer(TF_PLAY_BASIC, 1);
    CHECK_EQUAL(ME->hand.size, cards + 3);

    // Six cards are the limit for the whole time, not for each attack.
    ME->deck.size = 0;
    while (ME->deck.size < 12) ME->deck.at[ME->deck.size++] = CARD_ATTACK_1;
    for (int hit = 0; hit < 2; hit++) {
        give(1, CARD_ATTACK_2);
        answer(TF_MENU, 1);
        answer(TF_PLAY_BASIC, 1);
    }
    CHECK_EQUAL(ME->hand.size, cards + 6);
}

void test_sleeping_beauty(void) {
    damage_wakes_her();
    attack_multiplies_and_hurts_herself();
    bursts_strengthen_attack_actions();
    awake_she_spends_tokens_and_cannot_defend();
    bloodletting_pays_with_life_once();
    blood_gift_returns_an_attack_card();
    ultimates();
}
