#include "rules.h"

static void tokens(player* p, int first, int second, int third) {
    int at[] = {first, second, third};
    p->scheherazade.token_count = 3;
    for (int i = 0; i < 3; i++) {
        p->scheherazade.token_at[i] = (int8_t)at[i];
        p->scheherazade.token_red[i] = false;
    }
}

static void opening_tokens_need_different_supplies(void) {
    tf_setup setup = {.player_count = 2, .character = {TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD}};
    do {
        setup.seed++;
        tf_new_game(&g, &setup);
    } while (g.turn_player != 0);
    answer(TF_MULLIGAN, 0);
    answer(TF_MULLIGAN, 0);
    answer(TF_PLACE_TOKEN, 3);
    CHECK(!tf_is_legal(&g, 3));
    answer(TF_PLACE_TOKEN, -1);
    answer(TF_PLACE_TOKEN, 10);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
}

static void attack_flips_and_red_tokens_hurt(void) {
    scene(TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD);
    tokens(ME, 1, 2, -1);
    stand(3, 5);
    play_skill(CARD_SCHEHERAZADE_ATTACK_2, CARD_ATTACK_1);
    answer(TF_FLIP_TOKEN, 1);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_FLIP_TOKEN, 3);
    CHECK_LOSS(FOE, 3);
    end_my_turn();
    answer(TF_MENU, 10);
    CHECK_LOSS(FOE, 5);
    CHECK(!ME->scheherazade.token_red[0]);
    CHECK_EQUAL(tf_state(&g), TF_PLACE_TOKEN);
    // Every token leaves for a supply that had none; two may meet there.
    CHECK(!tf_is_legal(&g, 1));
    CHECK(!tf_is_legal(&g, 2));
    CHECK(!tf_is_legal(&g, -1));
    answer(TF_PLACE_TOKEN, 5);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_PLACE_TOKEN, 5);
    answer(TF_PLACE_TOKEN, 6);
    CHECK_EQUAL(tf_state(&g), TF_MENU);
}

static void nets_make_supplies_expensive(void) {
    scene(TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD);
    tokens(ME, 1, 1, 2);
    unlock(0, CARD_SCHEHERAZADE_META_DEFENSE);
    play_skill(CARD_SCHEHERAZADE_DEFENSE_1, CARD_DEFENSE_2);
    CHECK_EQUAL(ME->defense, 2);
    answer(TF_MOVE_TOKEN, 3);
    CHECK(!tf_is_legal(&g, 2));
    answer(TF_PLACE_TOKEN, 1);
    ME->scheherazade.token_red[0] = true;
    end_my_turn();
    CHECK_EQUAL(tf_supply_cost(&g, 1, 1), 4);
    FOE->energy = 4;
    answer(TF_MENU, 6);
    answer(TF_BUY, 1);
    CHECK_LOSS(FOE, 3);
    CHECK(!ME->scheherazade.token_red[0]);
}

static void watching_the_enemy_deck(void) {
    scene(TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD);
    tokens(ME, 1, 1, -1);
    FOE->deck.at[0] = CARD_MOVE_1;
    FOE->deck.at[1] = CARD_LITTLE_RED_HOOD_ATTACK_1;
    FOE->deck.at[2] = CARD_ATTACK_1;
    FOE->deck.size = 3;
    play_skill(CARD_SCHEHERAZADE_MOVE_1, CARD_MOVE_2);
    CHECK(ME->scheherazade.token_red[0]);
    CHECK(!ME->scheherazade.token_red[1]);
    CHECK(ME->scheherazade.token_red[2]);
    answer(TF_KEEP_REVEALED, 0);
    answer(TF_KEEP_REVEALED, 1);
    CHECK_EQUAL(FOE->deck.size, 2);
    CHECK_EQUAL(FOE->deck.at[1], CARD_ATTACK_1);

    // With too few cards in the deck, the discard pile becomes the new deck.
    scene(TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD);
    tokens(ME, 1, 2, 3);
    FOE->deck.at[0] = CARD_MOVE_1;
    FOE->deck.size = 1;
    FOE->discard.at[0] = CARD_ATTACK_1;
    FOE->discard.size = 1;
    play_skill(CARD_SCHEHERAZADE_MOVE_1, CARD_MOVE_2);
    CHECK_EQUAL(g.revealed.size, 2);
    CHECK(ME->scheherazade.token_red[0]);
}

static void rebuilt_thought(void) {
    scene(TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD);
    tokens(ME, 1, 1, 9);
    unlock(0, CARD_SCHEHERAZADE_META_MOVE);
    end_my_turn();
    FOE->deck.at[FOE->deck.size++] = CARD_DEFENSE_3;
    FOE->deck.at[FOE->deck.size++] = CARD_ATTACK_1;
    answer(TF_MENU, 10);
    CHECK_LOSS(FOE, 2);
}

static void ultimates(void) {
    scene(TF_SCHEHERAZADE, TF_LITTLE_RED_HOOD);
    tokens(ME, 1, 4, 9);
    FOE->deck.size = 0;
    for (int i = 0; i < 4; i++) FOE->deck.at[FOE->deck.size++] = i < 3 ? CARD_ATTACK_1 : CARD_MOVE_1;
    play_ultimate(CARD_SCHEHERAZADE_ULTIMATE_1);
    CHECK(!tf_is_legal(&g, 2));
    answer(TF_ERASE_SUPPLY, 1);
    CHECK_LOSS(FOE, 6);
    CHECK_EQUAL(FOE->deck.size, 1);

    ME->scheherazade.token_red[0] = true;
    play_ultimate(CARD_SCHEHERAZADE_ULTIMATE_2);
    answer(TF_ERASE_SUPPLY, 1);
    CHECK_LOSS(FOE, 6 + 3 + 6);
    answer(TF_TAKE_ULTIMATE, 1);

    FOE->life = 30;
    play_ultimate(CARD_SCHEHERAZADE_ULTIMATE_3);
    answer(TF_FLIP_TOKEN, 2);
    answer(TF_FLIP_TOKEN, 3);
    CHECK_LOSS(FOE, 2);
}

void test_scheherazade(void) {
    opening_tokens_need_different_supplies();
    attack_flips_and_red_tokens_hurt();
    nets_make_supplies_expensive();
    watching_the_enemy_deck();
    rebuilt_thought();
    ultimates();
}
