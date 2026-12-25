#include "rules.h"

static void matches_in_discard(int count) {
    for (int i = 0; i < count; i++) FOE->discard.at[FOE->discard.size++] = CARD_MATCH;
    ME->match_girl.matches = (uint8_t)(12 - count);
}

static void energy_and_matches_strengthen_attacks(void) {
    scene(TF_MATCH_GIRL, TF_LITTLE_RED_HOOD);
    ME->energy = 7;
    matches_in_discard(1);
    unlock(0, CARD_MATCH_GIRL_META_ATTACK);
    play_skill(CARD_MATCH_GIRL_ATTACK_1, CARD_ATTACK_1);
    answer(TF_APPLY_EFFECT, 1);
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_BOOST, 2);
    CHECK_LOSS(FOE, 6);
    CHECK_EQUAL(ME->energy, 1);
    CHECK_EQUAL(ME->match_girl.matches, 12);

    // She may leave the match where it is.
    matches_in_discard(1);
    play_action(1, CARD_ATTACK_1);
    answer(TF_APPLY_EFFECT, 0);
    CHECK_LOSS(FOE, 6 + 1);
    CHECK_EQUAL(ME->match_girl.matches, 11);
}

static void life_buys_cards(void) {
    scene(TF_MATCH_GIRL, TF_LITTLE_RED_HOOD);
    matches_in_discard(1);
    unlock(0, CARD_MATCH_GIRL_META_DEFENSE);
    play_skill(CARD_MATCH_GIRL_DEFENSE_2, CARD_DEFENSE_3);
    answer(TF_TRADE_LIFE, 2);
    CHECK_EQUAL(ME->hand.size, 2);
    answer(TF_APPLY_EFFECT, 1);
    CHECK_LOSS(ME, 2);
    CHECK_EQUAL(ME->defense, 1);
    CHECK_EQUAL(ME->hand.size, 3);
}

static void recycling_heals(void) {
    scene(TF_MATCH_GIRL, TF_LITTLE_RED_HOOD);
    ME->life = 20;
    matches_in_discard(4);
    play_skill(CARD_MATCH_GIRL_MOVE_3, CARD_MOVE_2);
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_RECYCLE_MATCHES, 2);
    CHECK_EQUAL(ME->energy, 6);
    CHECK_EQUAL(ME->life, 24);
    CHECK_EQUAL(ME->match_girl.matches, 10);
}

static void planting_once_and_only_when_adjacent(void) {
    scene(TF_MATCH_GIRL, TF_LITTLE_RED_HOOD);
    stand(2, 5);
    CHECK(!tf_is_legal(&g, 8));
    stand(4, 5);
    answer(TF_MENU, 8);
    CHECK_EQUAL(FOE->deck.at[FOE->deck.size - 1], CARD_MATCH);
    CHECK(!tf_is_legal(&g, 8));
}

static void matches_feed_her(void) {
    scene(TF_LITTLE_RED_HOOD, TF_MATCH_GIRL);
    play_action(1, CARD_MATCH);
    CHECK_LOSS(FOE, 1);
    CHECK_EQUAL(ME->energy, 0);
    CHECK_EQUAL(FOE->energy, 1);
    play_skill(CARD_LITTLE_RED_HOOD_ATTACK_1, CARD_MATCH);
    CHECK_LOSS(FOE, 1 + 2);
    CHECK_EQUAL(FOE->energy, 2);
    unlock(1, CARD_MATCH_GIRL_META_LAST_ATTACK);
    give(0, CARD_MATCH);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(tf_is_legal(&g, 2));
    end_my_turn();
    CHECK_EQUAL(FOE->energy, 4);
}

// Wherever a general card can be discarded in place of another card.
static void matches_replace_discarded_cards(void) {
    scene(TF_MATCH_GIRL, TF_MULAN);
    give(1, CARD_MATCH);
    play_action(1, CARD_ATTACK_2);
    answer(TF_KI_GUARD, 1);
    CHECK_LOSS(FOE, 1);
    CHECK_EQUAL(FOE->mulan.ki, 1);
    CHECK_EQUAL(ME->energy, 2 + 1);
    // Not while a prank forbids that kind of card.
    unlock(0, CARD_MATCH_GIRL_META_LAST_DEFENSE);
    give(1, CARD_MATCH);
    play_action(1, CARD_ATTACK_2);
    CHECK_LOSS(FOE, 1 + 2);

    scene(TF_MATCH_GIRL, TF_KAGUYA);
    give(1, CARD_MATCH);
    play_action(1, CARD_ATTACK_1);
    answer(TF_RETALIATE, 1);
    CHECK_LOSS(ME, 1);

    scene(TF_DOROTHY, TF_MATCH_GIRL);
    unlock(0, CARD_DOROTHY_META_MOVE);
    give(0, CARD_MATCH);
    play_skill(CARD_DOROTHY_MOVE_1, CARD_MOVE_1);
    answer(TF_EXECUTE, 1);
    answer(TF_MOVE_ENEMY, 1);
    CHECK_EQUAL(FOE->cell, 6);

    scene(TF_MERMAID, TF_MATCH_GIRL);
    ME->mermaid.tentacle[0] = 4;
    ME->mermaid.tentacle_count = 1;
    give(0, CARD_MATCH);
    answer(TF_MENU, 8);
    answer(TF_TENTACLE_FUEL, 1);
    answer(TF_MOVE_TENTACLE, 1);

    team_scene(TF_LITTLE_RED_HOOD, TF_MATCH_GIRL, TF_MULAN, TF_ALICE);
    give(0, CARD_MATCH);
    answer(TF_MENU, 12);
    answer(TF_SWITCH_LANE, 1);
    CHECK_EQUAL(ME->hand.size, 0);
}

static void matches_cannot_be_removed(void) {
    scene(TF_LITTLE_RED_HOOD, TF_MATCH_GIRL);
    ME->discard.size = 0;
    give(0, CARD_MATCH);
    CHECK(!tf_is_legal(&g, 0));
    give(0, CARD_ATTACK_1);
    answer(TF_MENU, 0);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(tf_is_legal(&g, 2));

    scene(TF_KAGUYA, TF_MATCH_GIRL);
    give(0, CARD_MATCH);
    give(0, CARD_ATTACK_1);
    play_skill(CARD_KAGUYA_MOVE_1, CARD_MOVE_1);
    CHECK_EQUAL(tf_state(&g), TF_PURGE);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(tf_is_legal(&g, 2));
}

static void devils_gaze(void) {
    scene(TF_LITTLE_RED_HOOD, TF_MATCH_GIRL);
    unlock(1, CARD_MATCH_GIRL_META_MOVE);
    play_action(1, CARD_ATTACK_1);
    CHECK(!tf_is_legal(&g, -1));
    answer(TF_DRIFT, 1);
    CHECK_EQUAL(FOE->cell, 6);

    stand(4, 5);
    ME->discard.at[ME->discard.size++] = CARD_MATCH;
    FOE->match_girl.matches = 11;
    play_action(1, CARD_ATTACK_1);
    CHECK_EQUAL(tf_actor(&g), 1);
    answer(TF_APPLY_EFFECT, 1);
    CHECK_EQUAL(FOE->match_girl.matches, 12);
    answer(TF_DRIFT, 0);
}

static void ultimates(void) {
    scene(TF_MATCH_GIRL, TF_LITTLE_RED_HOOD);
    ME->energy = 9;
    play_ultimate(CARD_MATCH_GIRL_ULTIMATE_1);
    CHECK_LOSS(FOE, 5);
    play_ultimate(CARD_MATCH_GIRL_ULTIMATE_3);
    answer(TF_CURSE, 3);
    CHECK_EQUAL(ME->match_girl.matches, 9);
    play_ultimate(CARD_MATCH_GIRL_ULTIMATE_2);
    CHECK_LOSS(FOE, 8);
}

void test_match_girl(void) {
    energy_and_matches_strengthen_attacks();
    life_buys_cards();
    recycling_heals();
    planting_once_and_only_when_adjacent();
    matches_feed_her();
    matches_replace_discarded_cards();
    matches_cannot_be_removed();
    devils_gaze();
    ultimates();
}
