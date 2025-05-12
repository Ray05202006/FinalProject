#include "game_engine.h"
#include "turn_manager.h"
#include "ui_manager.h"
#include "../logic/deck_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "character_factory.h"
#include "deck_manager.h"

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
        begin_turn(gameState);
        // handle turn phases
        while (!isGameOver(gameState) && gameState->status != GAME_OVER) {
            process_phase(gameState);
        }
        end_turn(gameState);
        updateGameState(gameState);
    }
    handleGameOver(gameState);
}

void initializeGame(GameState* gameState) {
    resetGameState(gameState);
    setGameMode(gameState);
    initializeCardSystem(gameState);
    setupInitialPositions(gameState);

    // Character selection and setup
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
    int count = getPlayerCount(gameState);
    for (int i = 0; i < count; ++i) {
        int id = isAIPlayer(i) ? selectAICharacter() : promptCharacterSelection(i);
        player* p = &gameState->players[i];
        setupCharacter(p, id);
        // Setup and shuffle starting deck
        setupStartingDeck(&p->deck);
        shuffleDeck(&p->deck);
        // Draw initial hand: first player 4, others 6
        int drawCount = (i == 0) ? 4 : 6;
        drawCards(p, drawCount);
        // Reset defense and energy
        p->defense = 0;
        p->energy = 0;
    }
}

void setupCharacter(player* p, int characterId) {
    p->character = characterId;
    switch (characterId) {
        case CHARACTER_RED_HOOD:
            p->maxlife = 30; p->life = 30; p->maxdefense = 6; p->defense = 0; p->specialGate = 15;
            break;
        case CHARACTER_SNOW_WHITE:
            p->maxlife = 34; p->life = 34; p->maxdefense = 6; p->defense = 0; p->specialGate = 17;
            break;
        case CHARACTER_SLEEPING_BEAUTY:
            p->maxlife = 42; p->life = 42; p->maxdefense = 6; p->defense = 0; p->specialGate = 21;
            break;
        case CHARACTER_ALICE:
            p->maxlife = 32; p->life = 32; p->maxdefense = 6; p->defense = 0; p->specialGate = 16;
            break;
        case CHARACTER_MULAN:
            p->maxlife = 34; p->life = 34; p->maxdefense = 3; p->defense = 0; p->specialGate = 17;
            break;
        case CHARACTER_KAGUYA:
            p->maxlife = 36; p->life = 36; p->maxdefense = 6; p->defense = 0; p->specialGate = 18;
            break;
        case CHARACTER_MERMAID:
            p->maxlife = 36; p->life = 36; p->maxdefense = 3; p->defense = 0; p->specialGate = 18;
            break;
        case CHARACTER_MATCH_GIRL:
            p->maxlife = 36; p->life = 36; p->maxdefense = 6; p->defense = 0; p->specialGate = 18;
            break;
        case CHARACTER_DOROTHY:
            p->maxlife = 32; p->life = 32; p->maxdefense = 6; p->defense = 0; p->specialGate = 16;
            break;
        case CHARACTER_SCHEHERAZADE:
            p->maxlife = 36; p->life = 36; p->maxdefense = 6; p->defense = 0; p->specialGate = 18;
            break;
        default:
            p->maxlife = 30; p->life = 30; p->maxdefense = 6; p->defense = 0; p->specialGate = 15;
            break;
    }

    // Prepare deck and initial hand in characterSelection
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
    // not used: orchestration in gameMainLoop
}

void handleGameOver(GameState* gameState) {
    // determine and display results
    displayGameResult(gameState, determineWinner(gameState));
    displayGameStatistics(gameState);
}