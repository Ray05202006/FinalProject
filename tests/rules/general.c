#include "rules.h"

static void attacks_need_an_enemy_in_range(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(1, CARD_ATTACK_2);
    CHECK_LOSS(FOE, 2);
    CHECK_EQUAL(ME->energy, 2);
    stand(3, 5);
    give(0, CARD_GENERAL);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(tf_is_legal(&g, 2));
    CHECK(tf_is_legal(&g, 3));
}

static void skills_need_an_enemy_in_range(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    stand(3, 5);
    give(0, CARD_SNOW_WHITE_ATTACK_3);
    give(0, CARD_ATTACK_3);
    CHECK(!tf_is_legal(&g, 4));
    // The basic card can be what makes the range long enough.
    give(0, CARD_SNOW_WHITE_MOVE_1);
    give(0, CARD_MOVE_1);
    CHECK(!tf_is_legal(&g, 4));
    give(0, CARD_MOVE_2);
    answer(TF_MENU, 4);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_CHOOSE_SKILL, 3);
    CHECK(!tf_is_legal(&g, 4));
    answer(TF_PAY_BASIC, 5);
    answer(TF_STEP_BESIDE, 1);
    CHECK_LOSS(FOE, 1);

    scene(TF_MULAN, TF_LITTLE_RED_HOOD);
    stand(0, 8);
    play_skill(CARD_MULAN_DEFENSE_1, CARD_DEFENSE_2);
    CHECK_EQUAL(ME->defense, 2);

    scene(TF_SLEEPING_BEAUTY, TF_LITTLE_RED_HOOD);
    stand(1, 5);
    unlock(0, CARD_SLEEPING_BEAUTY_META_ATTACK);
    give(0, CARD_SLEEPING_BEAUTY_MOVE_2);
    CHECK(!tf_is_legal(&g, 4));
    stand(2, 5);
    CHECK(tf_is_legal(&g, 4));
}

static void ultimates_need_an_enemy_in_range(void) {
    scene(TF_SNOW_WHITE, TF_LITTLE_RED_HOOD);
    stand(3, 5);
    give(0, CARD_SNOW_WHITE_ULTIMATE_1);
    CHECK(!tf_is_legal(&g, 5));
    give(0, CARD_SNOW_WHITE_ULTIMATE_3);
    answer(TF_MENU, 5);
    CHECK(!tf_is_legal(&g, 1));
    CHECK(tf_is_legal(&g, 2));

    scene(TF_KAGUYA, TF_LITTLE_RED_HOOD);
    stand(0, 8);
    give(0, CARD_KAGUYA_ULTIMATE_2);
    CHECK(tf_is_legal(&g, 5));
}

static void defense_is_capped_and_absorbs_damage(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(2, CARD_DEFENSE_3);
    play_action(2, CARD_DEFENSE_3);
    play_action(2, CARD_DEFENSE_3);
    CHECK_EQUAL(ME->defense, 6);
    FOE->defense = 2;
    play_action(1, CARD_ATTACK_3);
    CHECK_LOSS(FOE, 1);
    CHECK_EQUAL(FOE->defense, 0);
}

static void moves_go_past_the_enemy_but_never_on_top(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(3, CARD_MOVE_2);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(ME->cell, 6);
    play_action(3, CARD_MOVE_1);
    answer(TF_MOVE_DIRECTION, -1);
    CHECK_EQUAL(ME->cell, 6);
    play_action(3, CARD_MOVE_3);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(ME->cell, 8);
}

static void nobody_chooses_a_way_that_is_blocked(void) {
    for (int left = 0; left < 2; left++) {
        scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
        stand(left ? 0 : 8, left ? 1 : 7);
        play_action(3, CARD_MOVE_1);
        CHECK_EQUAL(tf_state(&g), TF_MENU);
        CHECK_EQUAL(ME->cell, left ? 0 : 8);
        CHECK_EQUAL(ME->energy, 1);
        play_by_first_rules();
        play_action(3, CARD_MOVE_1);
        answer(TF_MOVE_DIRECTION, left ? 1 : -1);
        CHECK_EQUAL(ME->cell, left ? 0 : 8);
        // Two cells lead past the enemy.
        g.rules = TF_RULES;
        play_action(3, CARD_MOVE_2);
        answer(TF_MOVE_DIRECTION, left ? 1 : -1);
        CHECK_EQUAL(ME->cell, left ? 2 : 6);
    }
    // One free side is enough of a choice, because staying is the other one.
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(3, CARD_MOVE_1);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(ME->cell, 4);

    // In the other lane nobody is in the way.
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_ALICE, TF_MULAN);
    stand(0, 5);
    g.players[3].cell = 1;
    play_action(3, CARD_MOVE_1);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(ME->cell, 1);

    tf_setup setup = {.player_count = 2, .rules = TF_RULES + 1};
    CHECK(!tf_new_game(&g, &setup));
}

static void general_cards_count_as_level_one(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(1, CARD_GENERAL);
    play_action(2, CARD_GENERAL);
    CHECK_LOSS(FOE, 1);
    CHECK_EQUAL(ME->defense, 1);
}

static void buying_costs_energy_and_reveals_metamorphosis(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    CHECK(!tf_is_legal(&g, 6));
    ME->energy = 5;
    answer(TF_MENU, 6);
    CHECK(!tf_is_legal(&g, CARD_ATTACK_3));
    answer(TF_BUY, -1);
    CHECK_EQUAL(ME->energy, 3);
    CHECK_EQUAL(ME->metamorphosis.size, 0);
    answer(TF_MENU, 6);
    answer(TF_BUY, -1);
    CHECK_EQUAL(ME->energy, 1);
    CHECK_EQUAL(ME->metamorphosis.at[0], CARD_LITTLE_RED_HOOD_META_ATTACK);
    CHECK_EQUAL(tf_supply_cost(&g, 0, -1), 4);
    CHECK_EQUAL(ME->discard.at[ME->discard.size - 1], CARD_LITTLE_RED_HOOD_ATTACK_2);
}

static void everyone_may_redraw_the_opening_hand_once(void) {
    tf_setup setup = {.player_count = 2, .character = {TF_LITTLE_RED_HOOD, TF_SNOW_WHITE}, .seed = 1};
    tf_new_game(&g, &setup);
    int first = g.turn_order[0];
    CHECK_EQUAL(tf_state(&g), TF_MULLIGAN);
    CHECK_EQUAL(tf_actor(&g), first);
    CHECK_EQUAL(g.players[first].hand.size, 4);
    CHECK_EQUAL(g.players[1 - first].hand.size, 6);
    tf_pile before = g.players[first].hand;
    answer(TF_MULLIGAN, 1);
    CHECK_EQUAL(tf_actor(&g), 1 - first);
    CHECK_EQUAL(g.players[first].hand.size, 4);
    CHECK_EQUAL(g.players[first].deck.size, 8);
    int same = 0;
    for (int i = 0; i < 4; i++) same += g.players[first].hand.at[i] == before.at[i];
    CHECK(same < 4);
    before = g.players[1 - first].hand;
    answer(TF_MULLIGAN, 0);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    for (int i = 0; i < 6; i++) CHECK_EQUAL(g.players[1 - first].hand.at[i], before.at[i]);
}

static void duels_have_fewer_basic_cards(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    CHECK_EQUAL(tf_supply_left(&g, 0, CARD_ATTACK_1), 12 - 2 * 3);
    CHECK_EQUAL(tf_supply_left(&g, 0, CARD_MOVE_3), 12);
    CHECK_EQUAL(tf_supply_left(&g, 0, CARD_GENERAL), 12);
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_ALICE, TF_MULAN);
    CHECK_EQUAL(tf_supply_left(&g, 0, CARD_ATTACK_1), 18 - 4 * 3);
    CHECK_EQUAL(tf_supply_left(&g, 0, CARD_GENERAL), 18);
}

static void focus_removes_a_card_and_ends_the_turn(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    give(0, CARD_ATTACK_1);
    answer(TF_MENU, 0);
    answer(TF_FOCUS, 1);
    CHECK_EQUAL(g.removed.size, 1);
    CHECK_EQUAL(g.turn_player, 1);
    CHECK_EQUAL(ME->hand.size, 6);

    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    give(0, CARD_ATTACK_1);
    play_action(2, CARD_DEFENSE_1);
    CHECK(!tf_is_legal(&g, 0));
}

static void low_life_gives_one_ultimate_once(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    FOE->life = 18;
    play_action(1, CARD_ATTACK_1);
    CHECK_EQUAL(tf_actor(&g), 1);
    answer(TF_TAKE_ULTIMATE, 2);
    CHECK_EQUAL(FOE->hand.at[0], CARD_SNOW_WHITE_ULTIMATE_2);
    play_action(1, CARD_ATTACK_1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    FOE->life = 1;
    play_action(1, CARD_ATTACK_3);
    CHECK(tf_is_over(&g));
    CHECK_EQUAL(g.winner, 0);
}

static void energy_and_defense_reset(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    play_action(2, CARD_DEFENSE_3);
    end_my_turn();
    CHECK_EQUAL(ME->energy, 0);
    CHECK_EQUAL(ME->defense, 3);
    answer(TF_MENU, 10);
    CHECK_EQUAL(ME->defense, 0);
}

static void cancelling_changes_nothing(void) {
    scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE);
    give(0, CARD_ATTACK_1);
    give(0, CARD_LITTLE_RED_HOOD_ATTACK_1);
    answer(TF_MENU, 1);
    answer(TF_PLAY_BASIC, 0);
    answer(TF_MENU, 4);
    answer(TF_CHOOSE_SKILL, 2);
    answer(TF_PAY_BASIC, 0);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK(!g.acted);
    CHECK(!tf_apply(&g, 77));
}

void test_general(void) {
    attacks_need_an_enemy_in_range();
    skills_need_an_enemy_in_range();
    ultimates_need_an_enemy_in_range();
    defense_is_capped_and_absorbs_damage();
    moves_go_past_the_enemy_but_never_on_top();
    nobody_chooses_a_way_that_is_blocked();
    general_cards_count_as_level_one();
    buying_costs_energy_and_reveals_metamorphosis();
    everyone_may_redraw_the_opening_hand_once();
    duels_have_fewer_basic_cards();
    focus_removes_a_card_and_ends_the_turn();
    low_life_gives_one_ultimate_once();
    energy_and_defense_reset();
    cancelling_changes_nothing();
}
