#include "game_engine.h"
#include "../ui/ui_manager.h"
#include "../logic/deck_manager.h"
#include "../logic/phases/beginning.h"
#include "../logic/phases/refresh.h"
#include "../logic/phases/activation.h"
#include "../logic/phases/ending.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char** argv) {
    initUI();
    loadGameResources();
    startGameLoop();
    return 0;
}

void startGameLoop(void) {
    GameState state;
    initializeGame(&state);
    gameMainLoop(&state);
}

void gameMainLoop(GameState* gameState) {
    while (!isGameOver(gameState)) {
        // Execute one full player turn
        executePlayerTurn(gameState);
        // Update global state and UI
        updateGameState(gameState);
        // Advance to next player
        gameState->now_turn_player_id = getNextPlayer(gameState);
    }
    handleGameOver(gameState);
}

void initializeGame(GameState* gameState) {
    memset(gameState, 0, sizeof(*gameState));
    setGameMode(gameState);
    int count = getPlayerCount(gameState);
    for (int i = 0; i < count; i++) {
        initializePlayer(&gameState->players[i]);
    }
    initializeDeck(gameState);
    setupInitialPositions(gameState);
    characterSelection(gameState);
}

void setGameMode(GameState* gameState) {
    // Stub: default to 1v1
    gameState->playerMode = 0;
}

void initializePlayer(player* p) {
    // Initialize all vectors
    p->hand = initVector();
    p->deck = initVector();
    p->usecards = initVector();
    p->graveyard = initVector();
    p->metamorphosis = initVector();
    p->attackSkill = initVector();
    p->defenseSkill = initVector();
    p->moveSkill = initVector();
    p->specialDeck = initVector();
    p->redHood.saveCard[0] = p->redHood.saveCard[1] = p->redHood.saveCard[2] = 0;
    p->snowWhite.remindPosion = initVector();
    p->scheherazade.destiny_TOKEN_locate = initVector();
    p->scheherazade.destiny_TOKEN_type = initVector();
    // Default resources
    p->energy = 0;
    p->defense = 0;
}

void initializeDeck(GameState* gameState) {
    // Seed random
    srand((unsigned)time(NULL));
    initializeCardSystem((game*)gameState);
}

void setupInitialPositions(GameState* gameState) {
    int cnt = getPlayerCount(gameState);
    for (int i = 0; i < cnt; ++i) {
        player* p = &gameState->players[i];
        // Simple positions: line up at y=0, x= i*2
        p->locate[0] = i * 2;
        p->locate[1] = 0;
    }
}

int selectAICharacter(void) {
    return 0; // Stub choose first character
}

int promptCharacterSelection(int playerId) {
    return 0; // Stub: choose character 0
}

void characterSelection(GameState* gameState) {
    int cnt = getPlayerCount(gameState);
    for (int i = 0; i < cnt; ++i) {
        int id = isAIPlayer(i) ? selectAICharacter() : promptCharacterSelection(i);
        player* p = &gameState->players[i];
        setupCharacter(p, id);
        // Setup deck and initial hand
        setupStartingDeck(&p->deck);
        shuffleDeck(&p->deck);
        int cardsToDraw = (i == 0) ? 4 : 6;
        drawCards(p, cardsToDraw);
        // Set life and special gate
        p->life = p->maxlife;
        p->specialGate = getCharacterSpecialGate(p->character);
    }
}

int getCharacterSpecialGate(int character) {
    // Stub: all characters threshold 10
    return 10;
}

int getPlayerCount(const GameState* gameState) {
    return (gameState->playerMode == 0) ? 2 : 4;
}

player* getCurrentPlayer(GameState* gameState) {
    return &gameState->players[gameState->now_turn_player_id];
}

bool isAIPlayer(int playerId) {
    // treat all but player 0 as AI
    return playerId != 0;
}

int getNextPlayer(GameState* gameState) {
    int cnt = getPlayerCount(gameState);
    return (gameState->now_turn_player_id + 1) % cnt;
}

bool isGameOver(const GameState* gameState) {
    int cnt = getPlayerCount(gameState);
    if (gameState->playerMode == 0) {
        return (gameState->players[0].life == 0 || gameState->players[1].life == 0);
    } else {
        bool team0_dead = (gameState->players[0].life == 0 && gameState->players[2].life == 0);
        bool team1_dead = (gameState->players[1].life == 0 && gameState->players[3].life == 0);
        return (team0_dead || team1_dead);
    }
}

void updateGameState(GameState* gameState) {
    // update ongoing effects and UI
    updateGameUI(gameState);
}

void executePlayerTurn(GameState* gameState) {
    // 1. Beginning phase
    handle_beginning_phase(gameState);
    // 2. Refresh (cleanup) phase
    handle_refresh_phase(gameState);
    // 3. Action phase: loop until player ends turn or game over
    while (!isGameOver(gameState) && gameState->status != END_TURN) {
        handle_action_phase(gameState);
    }
    // 4. Ending phase
    handle_end_phase(gameState);
}

void handleGameOver(GameState* gameState) {
    // determine and display results
    displayGameResult(gameState, determineWinner(gameState));
    displayGameStatistics(gameState);
}