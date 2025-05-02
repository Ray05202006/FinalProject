#include "ui_manager.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>

static SDL_Window* gWindow = NULL;
static SDL_Renderer* gRenderer = NULL;

void initUI(void) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        exit(1);
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        fprintf(stderr, "IMG_Init Error: %s\n", IMG_GetError());
        SDL_Quit();
        exit(1);
    }
    gWindow = SDL_CreateWindow("Twisted Fables", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               1024, 768, SDL_WINDOW_SHOWN);
    if (!gWindow) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        IMG_Quit();
        SDL_Quit();
        exit(1);
    }
    gRenderer = SDL_CreateRenderer(gWindow, -1,
                                   SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!gRenderer) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(gWindow);
        IMG_Quit();
        SDL_Quit();
        exit(1);
    }
}

void loadGameResources(void) {
    // TODO: load textures and assets using IMG_LoadTexture
    // For now, no-op
}

void processInput(GameState* state) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            SDL_DestroyRenderer(gRenderer);
            SDL_DestroyWindow(gWindow);
            IMG_Quit();
            SDL_Quit();
            exit(0);
        }
        if (e.type == SDL_KEYDOWN) {
            switch (e.key.keysym.sym) {
                case SDLK_ESCAPE:
                    exit(0);
                    break;
                case SDLK_1:
                    state->status = USE_ATK;
                    break;
                case SDLK_2:
                    state->status = USE_DEF;
                    break;
                case SDLK_3:
                    state->status = USE_MOV;
                    break;
                case SDLK_4:
                    state->status = USE_SKILL;
                    break;
                case SDLK_6:
                    state->status = BUY_CARD_TYPE;
                    break;
                case SDLK_0:
                    state->status = END_TURN;
                    break;
                default:
                    break;
            }
        }
    }
}

void updateGameUI(GameState* state) {
    // Clear screen
    SDL_SetRenderDrawColor(gRenderer, 0, 0, 0, 255);
    SDL_RenderClear(gRenderer);

    // Draw board background
    SDL_Rect boardRect = {100, 100, 800, 500};
    SDL_SetRenderDrawColor(gRenderer, 50, 50, 50, 255);
    SDL_RenderFillRect(gRenderer, &boardRect);

    // Draw players as colored rectangles
    int playerCount = (state->playerMode == 0) ? 2 : 4;
    for (int i = 0; i < playerCount; ++i) {
        player* p = &state->players[i];
        SDL_Rect pr = {100 + p->locate[0] * 50, 100 + p->locate[1] * 50, 40, 40};
        // color per team
        if (p->team == 0) SDL_SetRenderDrawColor(gRenderer, 0, 128, 255, 255);
        else SDL_SetRenderDrawColor(gRenderer, 255, 100, 0, 255);
        SDL_RenderFillRect(gRenderer, &pr);
    }

    // Present renderer
    SDL_RenderPresent(gRenderer);
}
