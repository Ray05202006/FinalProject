#include "rules.h"

static void tentacle(int index, int cell) {
    ME->mermaid.tentacle[index] = (uint8_t)cell;
    if (index >= ME->mermaid.tentacle_count) ME->mermaid.tentacle_count = (uint8_t)(index + 1);
}

static void attack_uses_tentacles(void) {
    scene(TF_MERMAID, TF_LITTLE_RED_HOOD);
    tentacle(0, 4);
    tentacle(1, 5);
    play_skill(CARD_MERMAID_ATTACK_2, CARD_ATTACK_1);
    CHECK_LOSS(FOE, 5);
    CHECK_EQUAL(ME->energy, 2);
}

static void defense_rides_a_tentacle(void) {
    scene(TF_MERMAID, TF_LITTLE_RED_HOOD);
    tentacle(0, 5);
    tentacle(1, 8);
    play_skill(CARD_MERMAID_DEFENSE_2, CARD_DEFENSE_3);
    CHECK_LOSS(FOE, 3);
    CHECK(!tf_is_legal(&g, 1));
    answer(TF_RIDE_TENTACLE, 2);
    CHECK_EQUAL(ME->cell, 8);
    CHECK_EQUAL(ME->defense, 2);
}

static void move_skill_moves_a_tentacle(void) {
    scene(TF_MERMAID, TF_LITTLE_RED_HOOD);
    tentacle(0, 4);
    tentacle(1, 7);
    give(1, CARD_ATTACK_1);
    give(1, CARD_ATTACK_1);
    play_skill(CARD_MERMAID_MOVE_2, CARD_MOVE_2);
    answer(TF_PICK_TENTACLE, 2);
    CHECK(!tf_is_legal(&g, 0));
    answer(TF_MOVE_TENTACLE, -2);
    answer(TF_DISCARD, 1);
    CHECK_EQUAL(ME->hand.size, 2);
    CHECK_EQUAL(FOE->hand.size, 1);
}

static void discarding_a_move_card_moves_a_tentacle(void) {
    scene(TF_MERMAID, TF_LITTLE_RED_HOOD);
    tentacle(0, 4);
    give(0, CARD_MOVE_3);
    give(0, CARD_ATTACK_1);
    answer(TF_MENU, 8);
    CHECK(!tf_is_legal(&g, 2));
    answer(TF_TENTACLE_FUEL, 1);
    answer(TF_MOVE_TENTACLE, 3);
    CHECK_EQUAL(ME->mermaid.tentacle[0], 7);
}

static void metamorphosis(void) {
    scene(TF_MERMAID, TF_LITTLE_RED_HOOD);
    stand(0, 8);
    tentacle(0, 8);
    unlock(0, CARD_MERMAID_META_ATTACK);
    play_action(1, CARD_ATTACK_2);
    CHECK_LOSS(FOE, 2);

    unlock(0, CARD_MERMAID_META_MOVE);
    play_action(3, CARD_MOVE_3);
    answer(TF_MOVE_DIRECTION, 1);
    answer(TF_PICK_TENTACLE, 1);  // from the last cell there is only one way to go
    CHECK_EQUAL(ME->mermaid.tentacle[0], 7);

    scene(TF_LITTLE_RED_HOOD, TF_MERMAID);
    unlock(1, CARD_MERMAID_META_DEFENSE);
    FOE->mermaid.tentacle[0] = 5;
    play_action(1, CARD_ATTACK_3);
    CHECK_LOSS(FOE, 2);
}

static void ultimates(void) {
    scene(TF_LITTLE_RED_HOOD, TF_MERMAID);
    FOE->life = 19;
    play_action(1, CARD_ATTACK_1);
    answer(TF_TAKE_ULTIMATE, 1);
    CHECK_EQUAL(FOE->max_life, 18);
    FOE->life = 10;
    end_turn();
    CHECK_EQUAL(FOE->life, 12);

    scene(TF_LITTLE_RED_HOOD, TF_MERMAID);
    FOE->life = 19;
    play_action(1, CARD_ATTACK_1);
    answer(TF_TAKE_ULTIMATE, 2);
    play_action(1, CARD_ATTACK_2);
    CHECK_EQUAL(FOE->life, 17);
    end_my_turn();
    FOE->hand.size = 0;
    give(1, CARD_MERMAID_ATTACK_3);
    give(1, CARD_ATTACK_1);
    CHECK(!tf_is_legal(&g, 4));
    answer(TF_MENU, 1);
    answer(TF_PLAY_BASIC, 1);
    answer(TF_PLAY_BASIC, 0);
    CHECK_LOSS(ME, 3);
    answer(TF_MENU, 10);
    CHECK_EQUAL(FOE->life, 16);

    scene(TF_LITTLE_RED_HOOD, TF_MERMAID);
    unlock(1, CARD_MERMAID_ULTIMATE_3);
    FOE->mermaid.tentacle[0] = FOE->mermaid.tentacle[1] = 2;
    FOE->mermaid.tentacle_count = 2;
    play_action(3, CARD_MOVE_2);
    answer(TF_MOVE_DIRECTION, -1);
    CHECK_LOSS(ME, 2);
}

void test_mermaid(void) {
    attack_uses_tentacles();
    defense_rides_a_tentacle();
    move_skill_moves_a_tentacle();
    discarding_a_move_card_moves_a_tentacle();
    metamorphosis();
    ultimates();
}
