#include "game_state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void resetGameState(GameState* state) {
    memset(state, 0, sizeof(GameState));
}

bool saveGameState(const GameState* state, const char* filePath) {
    FILE* f = fopen(filePath, "wb");
    if (!f) return false;
    size_t written = fwrite(state, sizeof(GameState), 1, f);
    fclose(f);
    return written == 1;
}

bool loadGameState(GameState* state, const char* filePath) {
    FILE* f = fopen(filePath, "rb");
    if (!f) return false;
    size_t read = fread(state, sizeof(GameState), 1, f);
    fclose(f);
    return read == 1;
}

GameState* cloneGameState(const GameState* state) {
    GameState* copy = malloc(sizeof(GameState));
    if (!copy) return NULL;
    memcpy(copy, state, sizeof(GameState));
    return copy;
}