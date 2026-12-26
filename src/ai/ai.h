#ifndef TF_AI_H
#define TF_AI_H

#include "tf/bot.h"

// What bot.c and neural.c share. Nothing else includes this file.

// The bots have random numbers of their own. Returns one from 0 to bound - 1.
static inline uint32_t tf_draw_number(uint64_t* state, uint32_t bound) {
    *state = *state * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(((*state >> 33) * bound) >> 31);
}

// Draws one of several options, each as likely as its weight says. The total of all
// weights is not 0.
static inline int tf_draw_weighted(uint64_t* state, const int* weights, int total) {
    int pick = (int)tf_draw_number(state, (uint32_t)total), option = 0;
    while (pick >= weights[option]) pick -= weights[option++];
    return option;
}

// How the neural bot goes on in the rest of a turn. What to do next and what to buy it
// draws by itself, from the legal values as a set. For most other decisions it says how
// much each value appeals, and returns the sum of that.
int32_t tf_neural_menu(const game* g, tf_set legal, uint64_t* state);
int32_t tf_neural_buy(const game* g, tf_set legal, uint64_t* state);
int tf_neural_weigh(const game* g, const int32_t* values, int count, int* weights);

#endif
