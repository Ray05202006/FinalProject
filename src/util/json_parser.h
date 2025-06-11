#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include <stdbool.h>
#include "card_data.h"

// JSON parsing functions
bool parse_card_data_from_json(const char* json_content);

// Helper functions for JSON parsing
char* find_json_string_value(const char* json, const char* key);
int find_json_int_value(const char* json, const char* key);
char* find_json_array_start(const char* json, const char* key);
char* find_next_json_object(const char* json_start);

#endif // JSON_PARSER_H