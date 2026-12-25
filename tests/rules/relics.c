#include "rules.h"

#include <string.h>

// A new scene in which player 0 has just triggered the relic with a skill card.
static void trigger(tf_card relic, tf_card skill) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    ME->life = 20;
    g.relic[ME->cell] = relic;
    give(0, skill);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
}

static void they_belong_to_a_mode(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK(!tf_is_legal(&g, 11));
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    CHECK_EQUAL(g.relic_deck.size, 50 - 9);
    CHECK(!tf_is_legal(&g, 11));
    give(0, CARD_ATTACK_1);
    CHECK(!tf_is_legal(&g, 11));
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK(tf_is_legal(&g, 11));
}

static void custom_ones_are_a_setting(void) {
    CHECK_EQUAL(tf_relic_count(true) - tf_relic_count(false), 50);
    for (int custom = 0; custom < 2; custom++) {
        tf_setup setup = {.player_count = 2, .relics = true, .custom_relics = custom};
        CHECK_EQUAL(tf_new_game(&g, &setup), tf_relic_count(custom) >= 9);
    }
    tf_setup setup = {.player_count = 2, .relics = true, .custom_relics = true};
    CHECK(tf_new_game(&g, &setup));
    int count = g.cells + g.relic_deck.size;
    CHECK_EQUAL(count, tf_relic_count(true));
    CHECK(strstr(tf_info(CARD_RELIC_ENERGY)->name, "自訂") != NULL);
}

static void one_each_turn_and_refilled_afterwards(void) {
    trigger(CARD_RELIC_ENERGY, CARD_LITTLE_RED_HOOD_ATTACK_2);
    CHECK_EQUAL(ME->energy, 2);
    CHECK_EQUAL(g.relic[4], TF_NO_CARD);
    CHECK_EQUAL(g.relic_discard.at[0], CARD_RELIC_ENERGY);
    CHECK_EQUAL(ME->discard.at[ME->discard.size - 1], CARD_LITTLE_RED_HOOD_ATTACK_2);
    play_action(3, CARD_MOVE_2);
    answer(TF_MOVE_DIRECTION, -1);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    CHECK(!tf_is_legal(&g, 11));
    while (g.relic_deck.size > 0) g.relic_discard.at[g.relic_discard.size++] = g.relic_deck.at[--g.relic_deck.size];
    end_my_turn();
    CHECK(g.relic[4] != TF_NO_CARD);
    CHECK_EQUAL(g.relic_discard.size, 0);
    CHECK_EQUAL(g.relic_deck.size, 50 - 9);
}

static void effects(void) {
    trigger(CARD_RELIC_SHIELD, CARD_LITTLE_RED_HOOD_ATTACK_3);
    CHECK_EQUAL(ME->defense, 3);
    trigger(CARD_RELIC_PAGES, CARD_LITTLE_RED_HOOD_MOVE_2);
    CHECK_EQUAL(ME->hand.size, 2);
    trigger(CARD_RELIC_CHALICE, CARD_LITTLE_RED_HOOD_MOVE_3);
    CHECK_EQUAL(ME->life, 23);
    trigger(CARD_RELIC_ALTAR, CARD_LITTLE_RED_HOOD_MOVE_3);
    CHECK_LOSS(FOE, 3);

    trigger(CARD_RELIC_HORN, CARD_LITTLE_RED_HOOD_MOVE_3);
    CHECK(!tf_is_legal(&g, 4));
    answer(TF_KNOCK_BACK, 3);
    CHECK_EQUAL(FOE->cell, 8);
    trigger(CARD_RELIC_CIRCLE, CARD_LITTLE_RED_HOOD_MOVE_2);
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_GLIDE, 2);
    CHECK_EQUAL(ME->cell, 6);

    trigger(CARD_RELIC_THRONE, CARD_LITTLE_RED_HOOD_MOVE_2);
    CHECK_EQUAL(FOE->discard.size, 2);
}

static void effects_that_choose_a_card(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_FLAME;
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    give(0, CARD_ATTACK_3);
    give(0, CARD_POISON_2);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_RELIC_REMOVE, 2);
    CHECK_EQUAL(g.removed.at[0], CARD_POISON_2);

    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_MIRROR;
    ME->discard.at[0] = CARD_ATTACK_3;
    ME->discard.at[1] = CARD_MOVE_2;
    ME->discard.size = 2;
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_RELIC_RECALL, 2);
    CHECK_EQUAL(ME->hand.at[0], CARD_MOVE_2);
}

static void tentacles_reach_other_relics(void) {
    relic_scene(TF_MERMAID, TF_SNOW_WHITE);
    ME->mermaid.tentacle[0] = 4;
    ME->mermaid.tentacle[1] = 7;
    ME->mermaid.tentacle_count = 2;
    unlock(0, CARD_MERMAID_META_DEFENSE);
    g.relic[7] = CARD_RELIC_ENERGY;
    give(0, CARD_MERMAID_ATTACK_3);
    answer(TF_MENU, 11);
    CHECK(tf_is_legal(&g, 5));
    CHECK(!tf_is_legal(&g, 6));
    answer(TF_PICK_RELIC, 8);
    answer(TF_USE_RELIC, 1);
    CHECK_EQUAL(ME->energy, 3);
}

void test_relics(void) {
    they_belong_to_a_mode();
    custom_ones_are_a_setting();
    one_each_turn_and_refilled_afterwards();
    effects();
    effects_that_choose_a_card();
    tentacles_reach_other_relics();
}
