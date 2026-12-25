#include "json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put(json* j, char c) {
    if (j->length + 1 >= j->cap) abort();
    j->out[j->length++] = c;
    j->out[j->length] = '\0';
}

static void put_all(json* j, const char* text) {
    while (*text) put(j, *text++);
}

static void put_string(json* j, const char* text) {
    put(j, '"');
    for (; *text; text++) {
        if (*text == '"' || *text == '\\') put(j, '\\');
        if (*text == '\n') put_all(j, "\\n");
        else put(j, *text);
    }
    put(j, '"');
}

static void begin(json* j, const char* key) {
    if (j->follows) put(j, ',');
    j->follows = true;
    if (!key) return;
    put_string(j, key);
    put(j, ':');
}

void json_start(json* j, char* out, size_t cap) {
    *j = (json){.out = out, .cap = cap};
    out[0] = '\0';
}

void json_open(json* j, const char* key, char bracket) {
    begin(j, key);
    put(j, bracket);
    j->follows = false;
}

void json_close(json* j, char bracket) {
    put(j, bracket);
    j->follows = true;
}

void json_number(json* j, const char* key, int value) {
    char digits[16];
    snprintf(digits, sizeof(digits), "%d", value);
    begin(j, key);
    put_all(j, digits);
}

void json_flag(json* j, const char* key, bool value) {
    begin(j, key);
    put_all(j, value ? "true" : "false");
}

void json_text(json* j, const char* key, const char* text) {
    begin(j, key);
    put_string(j, text);
}

void json_pile(json* j, const char* key, const tf_pile* pile) {
    json_open(j, key, '[');
    for (int i = 0; i < pile->size; i++) json_number(j, NULL, pile->at[i]);
    json_close(j, ']');
}
