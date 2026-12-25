#include "engine/rules.h"

extern const character_ops tf_red_hood, tf_snow_white, tf_sleeping_beauty, tf_alice, tf_mulan, tf_kaguya, tf_mermaid,
    tf_match_girl, tf_dorothy, tf_scheherazade;

const character_ops* const tf_characters[TF_CHARACTER_COUNT] = {
    [TF_LITTLE_RED_HOOD] = &tf_red_hood, [TF_SNOW_WHITE] = &tf_snow_white, [TF_SLEEPING_BEAUTY] = &tf_sleeping_beauty,
    [TF_ALICE] = &tf_alice,              [TF_MULAN] = &tf_mulan,           [TF_KAGUYA] = &tf_kaguya,
    [TF_MERMAID] = &tf_mermaid,          [TF_MATCH_GIRL] = &tf_match_girl, [TF_DOROTHY] = &tf_dorothy,
    [TF_SCHEHERAZADE] = &tf_scheherazade,
};
