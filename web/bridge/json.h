#ifndef TF_WEB_JSON_H
#define TF_WEB_JSON_H

#include <stdbool.h>
#include <stddef.h>

#include "tf/game.h"

// Writes JSON into a fixed buffer. A NULL key writes a member of an array.

typedef struct {
    char* out;
    size_t cap, length;
    bool follows;  // whether the next value comes after another one
} json;

void json_start(json* j, char* out, size_t cap);
void json_open(json* j, const char* key, char bracket);
void json_close(json* j, char bracket);
void json_number(json* j, const char* key, int value);
void json_flag(json* j, const char* key, bool value);
void json_text(json* j, const char* key, const char* text);
void json_pile(json* j, const char* key, const tf_pile* pile);

#endif
