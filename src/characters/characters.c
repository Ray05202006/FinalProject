#include "engine/rules.h"

extern const character_ops tf_red_hood, tf_snow_white, tf_sleeping_beauty;

const character_ops* const tf_characters[TF_CHARACTER_COUNT] = {
    [TF_LITTLE_RED_HOOD] = &tf_red_hood,
    [TF_SNOW_WHITE] = &tf_snow_white,
    [TF_SLEEPING_BEAUTY] = &tf_sleeping_beauty,
};
