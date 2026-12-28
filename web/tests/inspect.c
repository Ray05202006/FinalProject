// Only for the tests: the complete state of the game, hidden cards included.

#include "dump.h"
#include "tf/bot.h"

#define EXPORT(name) __attribute__((export_name(#name))) name

enum { MAX_VALUES = 600 };

static game g;
static int32_t values[MAX_VALUES];

bool EXPORT(test_start)(int players, int a, int b, int c, int d, bool relics, bool custom, uint32_t seed, int rules) {
    return tf_new_game(&g, &(tf_setup){.player_count = (uint8_t)players,
                                       .character = {(uint8_t)a, (uint8_t)b, (uint8_t)c, (uint8_t)d},
                                       .relics = relics,
                                       .custom_relics = custom,
                                       .rules = (uint8_t)rules,
                                       .seed = seed});
}

bool EXPORT(test_choose)(int32_t value) { return tf_apply(&g, value); }
int32_t EXPORT(test_advise)(int level, uint64_t seed) { return tf_bot_choose(&g, (tf_bot_level)level, seed); }

int EXPORT(test_count)(void) { return tf_legal_values(&g, values, MAX_VALUES); }
const int32_t* EXPORT(test_values)(void) { return values; }

bool EXPORT(test_is_menu)(void) { return tf_state(&g) == TF_MENU; }
const char* EXPORT(test_state)(void) { return tf_state_name(tf_state(&g)); }
int EXPORT(test_turn)(void) { return g.turn_number; }
int EXPORT(test_actor)(void) { return tf_actor(&g); }
int EXPORT(test_winner)(void) { return g.winner; }

const char* EXPORT(test_dump)(void) {
    static char text[1 << 15];
    dump_game(&g, text, sizeof(text));
    return text;
}
