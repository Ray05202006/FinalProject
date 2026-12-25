#include "rules.h"

#include <string.h>

static int count_of(const tf_pile* pile, tf_card card) {
    int count = 0;
    for (int i = 0; i < pile->size; i++) count += pile->at[i] == card;
    return count;
}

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
    CHECK_EQUAL(g.relic_deck.size, tf_relic_count(true) - 9);
    CHECK(!tf_is_legal(&g, 11));
    give(0, CARD_ATTACK_1);
    CHECK(!tf_is_legal(&g, 11));
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK(tf_is_legal(&g, 11));
}

static void custom_ones_are_a_setting(void) {
    CHECK_EQUAL(tf_relic_count(false), 50);
    CHECK_EQUAL(tf_relic_count(true), 100);
    for (int custom = 0; custom < 2; custom++) {
        tf_setup setup = {.player_count = 2, .relics = true, .custom_relics = custom};
        CHECK(tf_new_game(&g, &setup));
        CHECK_EQUAL(g.cells + g.relic_deck.size, tf_relic_count(custom));
        CHECK_EQUAL(count_of(&g.relic_deck, CARD_RELIC_ALTAR) > 0, custom);
    }
    CHECK(strstr(tf_info(CARD_RELIC_ENERGY)->name, "自訂") != NULL);
    CHECK(strstr(tf_info(CARD_RELIC_THIRST)->name, "自訂") == NULL);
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
    CHECK_EQUAL(g.relic_deck.size, tf_relic_count(true) - 9);
}

// ---------------------------------------------------------------- relics of the printed game

static void set_pile(tf_pile* pile, int size, const tf_card* cards) {
    for (int i = 0; i < size; i++) pile->at[i] = cards[i];
    pile->size = (uint16_t)size;
}
#define SET_PILE(pile, ...) \
    set_pile(pile, sizeof((tf_card[]){__VA_ARGS__}) / sizeof(tf_card), (const tf_card[]){__VA_ARGS__})

static void simple_effects(void) {
    trigger(CARD_RELIC_COMMAND, CARD_LITTLE_RED_HOOD_ATTACK_3);
    CHECK_EQUAL(ME->energy, 3);
    trigger(CARD_RELIC_THIRST, CARD_LITTLE_RED_HOOD_ATTACK_2);
    CHECK_EQUAL(ME->life, 22);
}

static void treasures_unlocked(void) {
    trigger(CARD_RELIC_TREASURES, CARD_LITTLE_RED_HOOD_ATTACK_3);
    CHECK_EQUAL(ME->hand.size, 3);
    CHECK(!tf_is_legal(&g, 0));
    answer(TF_DISCARD, 1);
    answer(TF_DISCARD, 1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(ME->hand.size, 1);
    trigger(CARD_RELIC_TREASURES, CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(ME->hand.size, 1);
}

static void tales_retold(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_TALES;
    SET_PILE(&ME->deck, CARD_MOVE_1);
    SET_PILE(&ME->discard, CARD_ATTACK_3, CARD_DEFENSE_3);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    answer(TF_RETELL, 1);
    answer(TF_RETELL, 2);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(count_of(&ME->deck, CARD_ATTACK_3), 1);
    CHECK_EQUAL(count_of(&ME->deck, CARD_LITTLE_RED_HOOD_ATTACK_2), 1);
    CHECK_EQUAL(ME->discard.size, 1);
    CHECK_EQUAL(ME->discard.at[0], CARD_DEFENSE_3);
}

static void snicker_snack(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_SNACK;
    SET_PILE(&ME->discard, CARD_MOVE_1);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_3);
    give(0, CARD_ATTACK_1);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    answer(TF_TRIM, 1);
    answer(TF_TRIM, -1);
    give(0, CARD_MATCH);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_TRIM, 0);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(ME->hand.size, 1);
    CHECK_EQUAL(ME->discard.size, 1);
    CHECK_EQUAL(count_of(&g.removed, CARD_ATTACK_1), 1);
    CHECK_EQUAL(count_of(&g.removed, CARD_MOVE_1), 1);
}

static void navigating_dreams(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_DREAMS;
    SET_PILE(&ME->deck, CARD_ATTACK_3, CARD_DEFENSE_2, CARD_POISON_1, CARD_LITTLE_RED_HOOD_ULTIMATE_1,
             CARD_LITTLE_RED_HOOD_MOVE_1);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK(!tf_is_legal(&g, CARD_ATTACK_3));
    CHECK(!tf_is_legal(&g, CARD_POISON_1));
    CHECK(!tf_is_legal(&g, CARD_LITTLE_RED_HOOD_ULTIMATE_1));
    CHECK(!tf_is_legal(&g, CARD_ATTACK_1));
    CHECK(tf_is_legal(&g, CARD_LITTLE_RED_HOOD_MOVE_1));
    answer(TF_SEEK, CARD_DEFENSE_2);
    CHECK_EQUAL(ME->hand.size, 1);
    CHECK_EQUAL(ME->hand.at[0], CARD_DEFENSE_2);
    CHECK_EQUAL(ME->deck.size, 4);
}

// The skill works with a basic card of level 1 that nobody has to play, and it
// lies in the play area until the end of the turn.
static void alakazam(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    ME->hand.size = 0;
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_1);
    give(0, CARD_ATTACK_1);
    int before = FOE->life;
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, 1);
    answer(TF_PAY_BASIC, 2);
    int normal = before - FOE->life;
    CHECK(normal > 0);

    trigger(CARD_RELIC_WAND, CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_LOSS(FOE, normal);
    CHECK_EQUAL(ME->play.size, 1);
    CHECK_EQUAL(ME->play.at[0], CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK_EQUAL(ME->discard.size, 0);
    CHECK_EQUAL(ME->energy, 0);

    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_WAND;
    stand(4, 6);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_1);
    CHECK(!tf_is_legal(&g, 11));
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    answer(TF_MENU, 11);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(tf_is_legal(&g, 2));
}

static void fairest_of_all(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_FAIREST;
    SET_PILE(&ME->deck, CARD_MOVE_3, CARD_LITTLE_RED_HOOD_ULTIMATE_1, CARD_ATTACK_3, CARD_LITTLE_RED_HOOD_MOVE_1);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_3);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK_EQUAL(count_of(&ME->hand, CARD_LITTLE_RED_HOOD_ULTIMATE_1), 1);
    CHECK_EQUAL(count_of(&ME->hand, CARD_LITTLE_RED_HOOD_MOVE_1), 1);
    CHECK_EQUAL(count_of(&ME->discard, CARD_ATTACK_3), 1);
    CHECK_EQUAL(ME->deck.size, 1);
}

static void spying_the_future(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_SPYING;
    SET_PILE(&ME->deck, CARD_MOVE_3, CARD_POISON_2, CARD_GENERAL);
    SET_PILE(&ME->discard, CARD_ATTACK_3);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK_EQUAL(ME->hand.size, 1);
    CHECK_EQUAL(ME->hand.at[0], CARD_GENERAL);
    CHECK_EQUAL(count_of(&ME->discard, CARD_POISON_2), 1);
    CHECK_EQUAL(ME->deck.size, 1);

    // The deck runs out, and what was shown before is not shown again.
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_SPYING;
    SET_PILE(&ME->deck, CARD_POISON_1);
    SET_PILE(&ME->discard, CARD_ATTACK_3);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_3);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK_EQUAL(ME->hand.size, 1);
    CHECK_EQUAL(ME->hand.at[0], CARD_ATTACK_3);
    CHECK_EQUAL(ME->deck.size, 0);
    CHECK_EQUAL(ME->discard.size, 2);
}

static void sold_the_cow(void) {
    relic_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    g.relic[4] = CARD_RELIC_COW;
    SET_PILE(&ME->deck, CARD_MOVE_3, CARD_DEFENSE_3, CARD_ATTACK_3);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_2);
    give(0, CARD_ATTACK_1);
    give(0, CARD_DEFENSE_1);
    answer(TF_MENU, 11);
    answer(TF_USE_RELIC, 1);
    CHECK(!tf_is_legal(&g, -1));
    answer(TF_SELL, 1);
    answer(TF_SELL, 1);
    CHECK_EQUAL(g.removed.size, 2);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK_EQUAL(count_of(&ME->hand, CARD_ATTACK_3), 1);
    CHECK_EQUAL(count_of(&ME->hand, CARD_DEFENSE_3), 1);
}

// ---------------------------------------------------------------- our own relics

static void custom_effects(void) {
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

static void custom_effects_that_choose_a_card(void) {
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
    simple_effects();
    treasures_unlocked();
    tales_retold();
    snicker_snack();
    navigating_dreams();
    alakazam();
    fairest_of_all();
    spying_the_future();
    sold_the_cow();
    custom_effects();
    custom_effects_that_choose_a_card();
    tentacles_reach_other_relics();
}
