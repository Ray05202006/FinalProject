#include "rules.h"

#define PARTNER (&g.players[2])
#define OTHER_FOE (&g.players[3])

static void pass(void) {
    answer(TF_MENU, 10);
    while (tf_state(&g) != TF_MENU) {
        int32_t value;
        tf_legal_values(&g, &value, 1);
        tf_apply(&g, value);
    }
}

static void four_players_start_in_two_lanes(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_ALICE, TF_MULAN);
    CHECK_EQUAL(g.cells, 11);
    CHECK_EQUAL(ME->cell, 4);
    CHECK_EQUAL(FOE->cell, 6);
    CHECK(tf_same_lane(&g, 0, 1) && tf_same_lane(&g, 2, 3) && !tf_same_lane(&g, 0, 2));
    CHECK_EQUAL(tf_enemy(&g, 0), 1);
    CHECK_EQUAL(tf_enemy(&g, 2), 3);
    for (int seat = 1; seat <= 4; seat++) {
        pass();
        CHECK_EQUAL(g.turn_player, seat % 4);
    }
    tf_setup twins = {.player_count = 4, .character = {TF_ALICE, TF_MULAN, TF_ALICE, TF_KAGUYA}};
    game other;
    CHECK(!tf_new_game(&other, &twins));
}

static void only_the_own_lane_is_in_reach(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    stand(2, 6);
    OTHER_FOE->cell = 3;
    give(0, CARD_ATTACK_3);
    CHECK(!tf_is_legal(&g, 1));
    play_action(3, CARD_MOVE_1);
    answer(TF_MOVE_DIRECTION, 1);
    CHECK_EQUAL(ME->cell, 3);
}

static void partners_switch_lanes_together(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    give(0, CARD_MOVE_3);
    PARTNER->cell = 6;
    CHECK(!tf_is_legal(&g, 12));
    PARTNER->cell = 5;
    answer(TF_MENU, 12);
    answer(TF_SWITCH_LANE, 1);
    CHECK_EQUAL(ME->hand.size, 0);
    CHECK_EQUAL(ME->energy, 0);
    CHECK_EQUAL(ME->cell, 4);
    CHECK_EQUAL(tf_enemy(&g, 0), 3);
    CHECK_EQUAL(tf_enemy(&g, 2), 1);
    stand(5, 6);
    play_action(1, CARD_ATTACK_2);
    CHECK_LOSS(OTHER_FOE, 2);
    CHECK_LOSS(FOE, 0);
    CHECK(!tf_is_legal(&g, 12));
}

static void awakened_mermaid_switches_with_a_move_skill(void) {
    team_scene(TF_MERMAID, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    give(0, CARD_MERMAID_MOVE_1);
    CHECK(!tf_is_legal(&g, 12));
    unlock(0, CARD_MERMAID_ULTIMATE_2);
    CHECK(tf_is_legal(&g, 12));
    ME->hand.size = 0;
    give(0, CARD_MERMAID_ATTACK_1);
    CHECK(!tf_is_legal(&g, 12));
    give(0, CARD_MERMAID_MOVE_1);
    answer(TF_MENU, 12);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_SWITCH_LANE, 2);
    CHECK_EQUAL(ME->hand.size, 1);
    CHECK_EQUAL(tf_enemy(&g, 0), 3);

    // Behind any number of other cards.
    for (int cards = 1; cards < 80; cards += 13) {
        int32_t values[100];
        team_scene(TF_MERMAID, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
        unlock(0, CARD_MERMAID_ULTIMATE_2);
        for (int i = 0; i < cards; i++) give(0, CARD_DEFENSE_1);
        CHECK(!tf_is_legal(&g, 12));
        give(0, CARD_MERMAID_MOVE_1);
        answer(TF_MENU, 12);
        CHECK_EQUAL(tf_legal_values(&g, values, 100), 2);
        CHECK_EQUAL(values[1], cards + 1);
        CHECK(tf_is_legal(&g, cards + 1));
    }
}

static void tentacles_come_along(void) {
    team_scene(TF_MERMAID, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    unlock(0, CARD_MERMAID_ULTIMATE_3);
    ME->mermaid.tentacle[0] = OTHER_FOE->cell;
    ME->mermaid.tentacle[1] = OTHER_FOE->cell;
    ME->mermaid.tentacle_count = 2;
    give(0, CARD_GENERAL);
    answer(TF_MENU, 12);
    answer(TF_SWITCH_LANE, 1);
    CHECK_LOSS(OTHER_FOE, 2);
    CHECK_LOSS(FOE, 0);
}

static void a_partner_takes_the_turns_of_the_defeated(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    stand(5, 6);
    FOE->life = 1;
    play_skill(CARD_LITTLE_RED_HOOD_MOVE_1, CARD_MOVE_2);
    if (tf_state(&g) == TF_KNOCK_BACK) answer(TF_KNOCK_BACK, 0);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
    CHECK_EQUAL(g.turn_player, 0);
    CHECK(!tf_is_over(&g));
    CHECK_LOSS(OTHER_FOE, 0);
    CHECK_EQUAL(tf_enemy(&g, 0), 3);
    static const int ORDER[] = {3, 2, 3, 0};
    for (int i = 0; i < 4; i++) {
        pass();
        CHECK_EQUAL(g.turn_player, ORDER[i]);
    }
    give(0, CARD_MOVE_1);
    CHECK(tf_is_legal(&g, 12));
}

static void the_last_two_meet_in_one_lane(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    stand(5, 6);
    PARTNER->life = 0;
    OTHER_FOE->cell = 5;
    FOE->life = 1;
    play_action(1, CARD_ATTACK_1);
    CHECK(!tf_is_over(&g));
    CHECK_EQUAL(OTHER_FOE->lane, ME->lane);
    CHECK_EQUAL(OTHER_FOE->cell, 6);
    give(0, CARD_MOVE_1);
    CHECK(!tf_is_legal(&g, 12));
    OTHER_FOE->life = 1;
    play_action(1, CARD_ATTACK_1);
    CHECK(tf_is_over(&g));
    CHECK_EQUAL(g.winner, 0);
}

static void dying_in_the_own_turn_ends_it(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MULAN, TF_KAGUYA);
    ME->life = 2;
    give(0, CARD_POISON_3);
    answer(TF_MENU, 9);
    answer(TF_USE_POISON, 1);
    CHECK(!tf_is_over(&g));
    CHECK_EQUAL(ME->life, 0);
    CHECK_EQUAL(g.turn_player, 1);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
}

static void things_of_the_defeated_leave_the_game(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MATCH_GIRL, TF_ALICE);
    stand(5, 6);
    give(0, CARD_POISON_1);
    PARTNER->deck.at[PARTNER->deck.size++] = CARD_POISON_2;
    ME->red_hood.cache[0] = CARD_POISON_3;
    FOE->life = 1;
    give(1, CARD_MATCH);
    PARTNER->match_girl.matches = 11;
    play_action(1, CARD_ATTACK_1);
    CHECK_EQUAL(ME->hand.size, 0);
    CHECK_EQUAL(ME->red_hood.cache[0], TF_NO_CARD);
    CHECK_EQUAL(g.removed.size, 3);
    CHECK_EQUAL(PARTNER->match_girl.matches, 12);
}

static void destiny_reaches_both_opponents(void) {
    team_scene(TF_SCHEHERAZADE, TF_SNOW_WHITE, TF_MATCH_GIRL, TF_ALICE);
    ME->scheherazade.token_count = 1;
    ME->scheherazade.token_at[0] = -4;
    unlock(0, CARD_SCHEHERAZADE_META_DEFENSE);
    char name[64];
    tf_enemy_supply_name(&g, 0, -4, name, sizeof(name));
    CHECK_EQUAL(tf_enemy_supply(3, -1), -4);
    CHECK_EQUAL(tf_enemy_supply_top(&g, 0, -4), CARD_ALICE_ATTACK_2);
    pass();
    FOE->energy = 2;
    answer(TF_MENU, 6);
    answer(TF_BUY, -1);
    CHECK_LOSS(FOE, 0);
    pass();
    pass();
    OTHER_FOE->energy = 2;
    answer(TF_MENU, 6);
    answer(TF_BUY, -1);
    CHECK_LOSS(OTHER_FOE, 1);
}

// Red tokens can defeat the opponent in the lane before the tokens move. The other
// opponent still buys from the basic supplies.
static void destiny_goes_on_after_a_defeat(void) {
    team_scene(TF_SCHEHERAZADE, TF_SNOW_WHITE, TF_MATCH_GIRL, TF_ALICE);
    for (int seat = 0; seat < 3; seat++) pass();
    ME->scheherazade.opened = true;
    ME->scheherazade.token_count = 1;
    ME->scheherazade.token_at[0] = 1;
    ME->scheherazade.token_red[0] = true;
    FOE->life = 1;
    answer(TF_MENU, 10);
    while (tf_state(&g) != TF_PLACE_TOKEN && tf_state(&g) != TF_MENU) tf_apply(&g, 0);
    CHECK_EQUAL(tf_state(&g), TF_PLACE_TOKEN);
    CHECK_EQUAL(FOE->life, 0);
    CHECK(!tf_is_legal(&g, 1));                          // where it was
    for (int supply = 2; supply <= TF_SUPPLY_LAST; supply++) CHECK(tf_is_legal(&g, supply));
    CHECK(!tf_is_legal(&g, -1));                         // the supplies of the defeated
    CHECK(tf_is_legal(&g, -4));
    answer(TF_PLACE_TOKEN, 2);
    CHECK_EQUAL(ME->scheherazade.token_at[0], 2);
}

static void a_bot_does_not_see_its_partners_hand(void) {
    team_scene(TF_LITTLE_RED_HOOD, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    give(2, CARD_MULAN_ULTIMATE_1);
    bool changed = false;
    for (uint64_t seed = 1; seed <= 20; seed++) {
        game copy = g;
        tf_hide(&copy, 0, seed);
        changed |= copy.players[2].hand.at[0] != CARD_MULAN_ULTIMATE_1;
    }
    CHECK(changed);
}

static void judgment_and_instinct_stay_in_the_lane(void) {
    team_scene(TF_KAGUYA, TF_SNOW_WHITE, TF_MULAN, TF_ALICE);
    play_ultimate(CARD_KAGUYA_ULTIMATE_2);
    unlock(0, CARD_KAGUYA_META_MOVE);
    CHECK(tf_is_legal(&g, 7));
    FOE->life = 0;  // from the next card on, the other opponent is meant
    play_action(2, CARD_DEFENSE_1);
    CHECK_EQUAL(tf_enemy(&g, 0), 3);
    CHECK(!tf_is_legal(&g, 7));
    int life = OTHER_FOE->life;
    pass();
    while (g.turn_player != 0) pass();
    CHECK_EQUAL(OTHER_FOE->life, life);
}

void test_teams(void) {
    four_players_start_in_two_lanes();
    only_the_own_lane_is_in_reach();
    partners_switch_lanes_together();
    awakened_mermaid_switches_with_a_move_skill();
    tentacles_come_along();
    a_partner_takes_the_turns_of_the_defeated();
    the_last_two_meet_in_one_lane();
    dying_in_the_own_turn_ends_it();
    things_of_the_defeated_leave_the_game();
    destiny_reaches_both_opponents();
    destiny_goes_on_after_a_defeat();
    a_bot_does_not_see_its_partners_hand();
    judgment_and_instinct_stay_in_the_lane();
}
