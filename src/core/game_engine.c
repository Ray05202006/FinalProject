// filepath: /home/raylinux/CP113-2/FinalProject/src/core/game_engine.c
#include "game_engine.h"
#include <stdio.h>  // For printf in process_action (temporary)
#include <string.h> // For memset
#include <stdlib.h> // For exit (if needed)

// Static instance of the game state
static game current_game_state;

// Initializes the game to a starting state
void init_game() {
    // Clear the entire game state structure
    memset(&current_game_state, 0, sizeof(game));

    current_game_state.playerMode = 0; // 0 for 1v1 MODE
    current_game_state.relicMode = 0;  // 0 for no Relic Mode initially
    current_game_state.now_turn_player_id = 0; // Player 0 starts

    // Initialize players (0 and 1 for 1v1)
    for (int i = 0; i < 2; ++i) {
        player *p = &current_game_state.players[i];
        p->team = i; // Simple team assignment for 1v1
        p->character = 0; // Default character (e.g., Little Red Riding Hood as per struct order)
        p->maxlife = 20;
        p->life = 20;
        p->maxdefense = 5; // Example value
        p->defense = 0;
        p->energy = 0;     // Example starting energy
        p->specialGate = 10; // Example value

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

        // Initialize character-specific structs (memset to zero for now)
        memset(&p->redHood, 0, sizeof(p->redHood));
        p->snowWhite.remindPosion = initVector(); // Snow White has a vector
        memset(&p->sleepingBeauty, 0, sizeof(p->sleepingBeauty));
        memset(&p->alice, 0, sizeof(p->alice));
        memset(&p->mulan, 0, sizeof(p->mulan));
        memset(&p->kaguya, 0, sizeof(p->kaguya));
        memset(&p->mermaid, 0, sizeof(p->mermaid));
        memset(&p->matchGirl, 0, sizeof(p->matchGirl));
        memset(&p->dorothy, 0, sizeof(p->dorothy));
        p->scheherazade.destiny_TOKEN_locate = initVector();
        p->scheherazade.destiny_TOKEN_type = initVector();
        memset(&p->scheherazade.selectToken, 0, sizeof(p->scheherazade.selectToken));


        // Example: Add some placeholder cards to deck for testing later
        // for (int j = 0; j < 10; ++j) {
        //     pushbackVector(&p->deck, j + 1); // Card IDs 1-10
        // }
    }
    
    // Initialize game-wide vectors if any (mermaid's tentacle for example)
    current_game_state.tentacle_TOKEN_locate = initVector();

    // Initialize relic related vectors
    current_game_state.relicDeck = initVector();
    current_game_state.relicGraveyard = initVector();

    // Initialize basicBuyDeck (example: 3 levels for 4 types)
    for (int type = 0; type < 4; ++type) {
        for (int level = 0; level < 3; ++level) {
            current_game_state.basicBuyDeck[type][level] = initVector();
            // Populate with placeholder card IDs if necessary
            // for(int card_idx = 0; card_idx < 5; ++card_idx) {
            //    pushbackVector(&current_game_state.basicBuyDeck[type][level], (type * 100) + (level * 10) + card_idx);
            // }
        }
    }


    current_game_state.status = CHOOSE_MOVE; // Initial game state: Player 0 chooses a move

    // Initialize other game state variables
    current_game_state.nowATK = 0;
    current_game_state.nowDEF = 0;
    current_game_state.nowMOV = 0;
    current_game_state.nowUsingCardID = 0;
    current_game_state.nowShowingCards = initVector();
    current_game_state.totalDamage = 0;

    // Relics array can be zeroed out
    memset(current_game_state.relic, 0, sizeof(current_game_state.relic));

    printf("Game engine initialized. Player %d's turn.\n", current_game_state.now_turn_player_id);
}

// Returns a pointer to the current game state
game* get_current_game_state() {
    return &current_game_state;
}

// Processes an action received from a client (TUI or AI)
void process_action(void *action_data, size_t size) {
    // Placeholder: Print a message indicating an action was received.
    // In a real implementation, this function would parse action_data
    // based on current_game_state.status and update the game state.
    printf("Game Engine: Received action of size %zu bytes. Processing not yet implemented.\n", size);
    if (action_data) {
        // Potentially log the first few bytes or type of action if known
    }
    // Example: after processing, the state might change
    // current_game_state.status = ...;
    // current_game_state.now_turn_player_id = ...;
}

// A function to simulate the engine providing its state to the client API
void engine_provide_state_to_client_api(game *target_game_state_buffer) {
    if (target_game_state_buffer) {
        memcpy(target_game_state_buffer, &current_game_state, sizeof(game));
    }
}