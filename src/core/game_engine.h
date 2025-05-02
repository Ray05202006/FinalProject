#ifndef CORE_GAME_ENGINE_H
#define CORE_GAME_ENGINE_H

#include "game_state.h"
#include <stdbool.h>

// UI and resources
void initUI(void);
void loadGameResources(void);

// Game loop
void startGameLoop(void);
void gameMainLoop(GameState* gameState);

// Initialization
void initializeGame(GameState* gameState);
void setGameMode(GameState* gameState);
int getPlayerCount(const GameState* gameState);
void initializePlayer(player* p);
void initializeDeck(GameState* gameState);
void setupInitialPositions(GameState* gameState);
void characterSelection(GameState* gameState);
int selectAICharacter(void);
int promptCharacterSelection(int playerId);
void setupCharacter(player* p, int characterId);
int getCharacterSpecialGate(int character);

// Helpers
player* getCurrentPlayer(GameState* gameState);
bool isAIPlayer(int playerId);
int getNextPlayer(GameState* gameState);
bool isGameOver(const GameState* gameState);

// Turn execution
void executePlayerTurn(GameState* gameState);
void updateGameState(GameState* gameState);
void handleGameOver(GameState* gameState);

#endif // CORE_GAME_ENGINE_H