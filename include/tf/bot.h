#ifndef TF_BOT_H
#define TF_BOT_H

#include "tf/engine.h"

typedef enum {
    TF_BOT_EASY,    // follows simple rules of thumb
    TF_BOT_NORMAL,  // tries every option once on a copy of the game
    TF_BOT_HARD,    // tries every option several times
    TF_BOT_NEURAL,  // the same, but what is good and how a turn goes on is learned
    TF_BOT_LEVELS,
} tf_bot_level;

// Chooses a legal value for the current decision. The bot plans on copies in
// which it has shuffled everything that the deciding player cannot see. The same
// game, level and seed give the same answer.
int32_t tf_bot_choose(const game* g, tf_bot_level level, uint64_t seed);

// How likely the player's team wins, from 0 to TF_CERTAIN, as the network of TF_BOT_NEURAL
// sees it. It looks at every card of the game, so ask about a plan (see tf_plan) or a copy
// that tf_hide has gone over.
enum { TF_CERTAIN = 65536 };
int32_t tf_neural_chance(const game* g, int pid);

#endif
