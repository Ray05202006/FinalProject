#include "rules.h"

static void skills(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    stand(2, 5);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_3, CARD_ATTACK_2);
    CHECK_LOSS(FOE, 5);
    CHECK_EQUAL(ME->energy, 0);
    stand(4, 5);
    play_skill(CARD_LITTLE_RED_HOOD_MOVE_1, CARD_MOVE_3);
    CHECK(!tf_is_legal(&g, 4));
    answer(TF_KNOCK_BACK, 2);
    CHECK_LOSS(FOE, 6);
    CHECK_EQUAL(FOE->cell, 7);
}

static void shields_strike_back_next_turn(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_skill(CARD_LITTLE_RED_HOOD_DEFENSE_2, CARD_DEFENSE_3);
    CHECK_LOSS(FOE, 2);
    CHECK_EQUAL(ME->defense, 3);
    end_turn();
    CHECK_LOSS(FOE, 6);
    CHECK_EQUAL(ME->lasting_count, 0);
}

static void discarded_skills_add_damage_and_range(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    stand(2, 5);
    unlock(0, CARD_LITTLE_RED_HOOD_META_ATTACK);
    unlock(0, CARD_LITTLE_RED_HOOD_META_MOVE);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_2);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_3);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_ATTACK_1);
    answer(TF_SENSE, 1);
    answer(TF_OVERLOAD, 1);
    CHECK_LOSS(FOE, 5);

    // Using the skill from too far away obliges her to extend the range.
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    stand(1, 5);
    unlock(0, CARD_LITTLE_RED_HOOD_META_MOVE);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_1);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    give(0, CARD_ATTACK_1);
    CHECK(!tf_is_legal(&g, 4));
    give(0, CARD_LITTLE_RED_HOOD_MOVE_2);
    answer(TF_MENU, 4);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_CHOOSE_SKILL, 2);
    answer(TF_PAY_BASIC, 3);
    CHECK_LOSS(FOE, 3);
    CHECK_EQUAL(ME->hand.size, 1);
    CHECK_EQUAL(ME->hand.at[0], CARD_LITTLE_RED_HOOD_DEFENSE_1);
}

static void sense_is_for_an_enemy_out_of_range(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    unlock(0, CARD_LITTLE_RED_HOOD_META_MOVE);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_2);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_ATTACK_1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_LOSS(FOE, 2);
    CHECK_EQUAL(ME->hand.size, 1);
    stand(2, 5);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_1);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_2, CARD_ATTACK_1);
    answer(TF_SENSE, 1);
    CHECK_LOSS(FOE, 5);

    // Overload is another question.
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    unlock(0, CARD_LITTLE_RED_HOOD_META_ATTACK);
    unlock(0, CARD_LITTLE_RED_HOOD_META_MOVE);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_2);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_ATTACK_1);
    answer(TF_OVERLOAD, 1);
    CHECK_LOSS(FOE, 4);

    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_by_first_rules();
    unlock(0, CARD_LITTLE_RED_HOOD_META_MOVE);
    give(0, CARD_LITTLE_RED_HOOD_DEFENSE_2);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_ATTACK_1);
    answer(TF_SENSE, 0);
    CHECK_LOSS(FOE, 2);
}

// In range as well, she gains something by the discarded card when a relic brings it back.
static void sense_feeds_a_relic(void) {
    static const struct {
        tf_card relic;
        int deck, skills;
        bool used, cached, devours, asks;
    } CASES[] = {
        {CARD_RELIC_TALES, 6, 2, false, false, false, true},
        {CARD_RELIC_TALES, 6, 1, false, false, false, false},  // nothing left to give for the relic
        {CARD_RELIC_TALES, 6, 1, false, true, false, true},
        {CARD_RELIC_TALES, 6, 1, false, false, true, true},
        {CARD_RELIC_TALES, 6, 2, true, false, false, false},
        {CARD_RELIC_THIRST, 0, 2, false, false, false, false},
        {CARD_RELIC_TREASURES, 2, 2, false, false, false, true},
        {CARD_RELIC_TREASURES, 3, 2, false, false, false, false},
        {CARD_RELIC_COW, 2, 2, false, false, false, true},
        {CARD_RELIC_PAGES, 2, 2, false, false, false, true},
        {CARD_RELIC_FAIREST, 2, 2, false, false, false, true},
        {CARD_RELIC_SPYING, 2, 2, false, false, false, true},
    };
    for (size_t i = 0; i < sizeof(CASES) / sizeof(CASES[0]); i++) {
        relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
        for (int cell = 0; cell < g.cells; cell++) g.relic[cell] = CARD_RELIC_COMMAND;
        g.relic[ME->cell] = CASES[i].relic;
        g.relic_used = CASES[i].used;
        ME->deck.size = 0;
        for (int card = 0; card < CASES[i].deck; card++) ME->deck.at[ME->deck.size++] = CARD_MOVE_1;
        ME->discard.size = 0;
        unlock(0, CARD_LITTLE_RED_HOOD_META_MOVE);
        for (int card = 0; card < CASES[i].skills; card++) give(0, CARD_LITTLE_RED_HOOD_DEFENSE_2);
        if (CASES[i].cached) ME->red_hood.cache[0] = CARD_LITTLE_RED_HOOD_DEFENSE_1;
        if (CASES[i].devours) give(0, CARD_LITTLE_RED_HOOD_ULTIMATE_1);
        play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_ATTACK_1);
        CHECK_EQUAL(tf_state(&g), CASES[i].asks ? TF_SENSE : TF_MENU);
        if (i > 0) continue;
        answer(TF_SENSE, 1);
        answer(TF_MENU, 11);
        answer(TF_USE_RELIC, 1);
        CHECK_EQUAL(ME->discard.size, 2);
        answer(TF_RETELL, 1);
        answer(TF_RETELL, 1);
        CHECK_EQUAL(ME->deck.size, 8);
    }
}

static void hood_system_reduces_damage(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    unlock(1, CARD_LITTLE_RED_HOOD_META_DEFENSE);
    give(1, CARD_LITTLE_RED_HOOD_ATTACK_2);
    play_action(1, CARD_ATTACK_3);
    CHECK_EQUAL(tf_actor(&g), 1);
    answer(TF_HOOD, 1);
    CHECK_LOSS(FOE, 1);
}

static void hood_system_needs_damage(void) {
    // Without a basic card the search of Dorothy hurts nobody.
    scene(TF_DOROTHY, TF_LITTLE_RED_HOOD);
    unlock(1, CARD_LITTLE_RED_HOOD_META_DEFENSE);
    give(1, CARD_LITTLE_RED_HOOD_ATTACK_2);
    play_skill(CARD_DOROTHY_DEFENSE_1, CARD_DEFENSE_1);
    answer(TF_HOOD, 0);
    CHECK_LOSS(FOE, 1);
    give(0, CARD_DOROTHY_DEFENSE_2);
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, 1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_LOSS(FOE, 1);
    CHECK_EQUAL(FOE->hand.size, 1);
    play_by_first_rules();
    give(0, CARD_DOROTHY_DEFENSE_3);
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, 1);
    answer(TF_HOOD, 1);
    CHECK_LOSS(FOE, 1);

    // The same goes for any other card.
    scene(TF_ALICE, TF_LITTLE_RED_HOOD);
    unlock(1, CARD_LITTLE_RED_HOOD_META_DEFENSE);
    give(1, CARD_LITTLE_RED_HOOD_ATTACK_2);
    ME->alice.identity = TF_MAD_HATTER;
    play_action(1, CARD_ATTACK_1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    play_action(1, CARD_ATTACK_2);
    answer(TF_HOOD, 1);
    CHECK_LOSS(FOE, 0);
}

static void she_answers_when_the_card_is_done(void) {
    // She has to discard three cards before she may use one to reduce the damage.
    scene(TF_LITTLE_RED_HOOD, TF_LITTLE_RED_HOOD);
    unlock(1, CARD_LITTLE_RED_HOOD_META_DEFENSE);
    give(1, CARD_LITTLE_RED_HOOD_ATTACK_3);
    give(1, CARD_LITTLE_RED_HOOD_ATTACK_2);
    give(1, CARD_ATTACK_1);
    give(1, CARD_ATTACK_1);
    play_ultimate(CARD_LITTLE_RED_HOOD_ULTIMATE_3);
    answer(TF_KNOCK_BACK, 0);
    answer(TF_DISCARD, 1);
    answer(TF_DISCARD, 2);
    answer(TF_DISCARD, 2);
    CHECK_LOSS(FOE, 0);
    answer(TF_HOOD, 1);
    CHECK_LOSS(FOE, 1);

    // The card that Mulan takes at the edge cannot help any more.
    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    stand(7, 8);
    unlock(1, CARD_LITTLE_RED_HOOD_META_DEFENSE);
    give(1, CARD_LITTLE_RED_HOOD_ATTACK_3);
    play_skill(CARD_MULAN_ATTACK_1, CARD_ATTACK_1);
    answer(TF_SWITCH_SIDE, 0);
    answer(TF_DISCARD_AT_EDGE, 1);
    CHECK_EQUAL(FOE->hand.size, 0);
    CHECK_LOSS(FOE, 2);
}

static void cache_keeps_a_card(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    unlock(0, CARD_LITTLE_RED_HOOD_META_LAST);
    unlock(0, CARD_LITTLE_RED_HOOD_META_LAST);
    give(0, CARD_ATTACK_3);
    give(0, CARD_ATTACK_1);
    answer(TF_MENU, 7);
    answer(TF_USE_METAMORPHOSIS, 2);
    answer(TF_STORE_CARD, 1);
    CHECK_EQUAL(ME->red_hood.cache[1], CARD_ATTACK_3);
    end_turn();
    int cards = ME->hand.size;
    answer(TF_MENU, 7);
    answer(TF_USE_METAMORPHOSIS, 2);
    CHECK_EQUAL(ME->hand.size, cards + 1);
    CHECK_EQUAL(ME->hand.at[cards], CARD_ATTACK_3);
}

static void ultimates(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_ultimate(CARD_LITTLE_RED_HOOD_ULTIMATE_1);
    answer(TF_DEVOUR, 3);
    answer(TF_DEVOUR, 3);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK_EQUAL(ME->metamorphosis.size, 1);

    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_ATTACK_3);
    play_ultimate(CARD_LITTLE_RED_HOOD_ULTIMATE_2);
    CHECK_LOSS(FOE, 8);

    // An attack is not repeated against an enemy who is out of range by then.
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(1, CARD_ATTACK_1);
    give(0, CARD_LITTLE_RED_HOOD_ULTIMATE_2);
    CHECK(tf_is_legal(&g, 5));
    stand(2, 5);
    CHECK(!tf_is_legal(&g, 5));

    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    stand(2, 5);
    for (int i = 0; i < 4; i++) give(1, CARD_ATTACK_1);
    play_ultimate(CARD_LITTLE_RED_HOOD_ULTIMATE_3);
    answer(TF_KNOCK_BACK, 3);
    for (int i = 0; i < 3; i++) answer(TF_DISCARD, 1);
    CHECK_LOSS(FOE, 3);
    CHECK_EQUAL(FOE->cell, 8);
    CHECK_EQUAL(FOE->hand.size, 1);
}

void test_red_hood(void) {
    skills();
    shields_strike_back_next_turn();
    discarded_skills_add_damage_and_range();
    sense_is_for_an_enemy_out_of_range();
    sense_feeds_a_relic();
    hood_system_reduces_damage();
    hood_system_needs_damage();
    she_answers_when_the_card_is_done();
    cache_keeps_a_card();
    ultimates();
}
