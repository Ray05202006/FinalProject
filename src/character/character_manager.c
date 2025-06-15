#include "character_manager.h"
#include "../util/card.h" // For card functions
#include "alice_functions.h"
#include "dorothy_functions.h"
#include "kaguya_functions.h"
#include "matchGirl_functions.h"
#include "mermaid_functions.h"
#include "mulan_functions.h"
#include "redHood_functions.h"
#include "scheherazade_functions.h"
#include "sleepingBeauty_functions.h"

void initialize_character(player* p, uint8_t character_id) {
    p->character = character_id;
    
    // Initialize basic vectors for each player
    p->hand = initVector();
    p->deck = initVector();
    p->usecards = initVector();
    p->graveyard = initVector();
    p->metamorphosis = initVector();
    p->attackSkill = initVector();
    p->defenseSkill = initVector();
    p->moveSkill = initVector();
    p->specialDeck = initVector();
    
    // Default values for all characters
    p->energy = 0; // Starting energy
    p->specialGate = 0; // No special gate initially
    
    switch (character_id) {
        case 0: // Little Red Riding Hood
            p->maxlife = 30;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Red Hood specific fields
            memset(p->redHood.saveCard, 0, sizeof(p->redHood.saveCard));
            // Note: redHood_init_hood_system(player_id) will be called in setup_game when player_id is available
            break;
            
        case 1: // Snow White
            p->maxlife = 34;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Snow White specific fields
            p->snowWhite.remindPosion = initVector();
            break;
            
        case 2: // Sleeping Beauty
            p->maxlife = 42;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Sleeping Beauty specific fields
            p->sleepingBeauty.AWAKEN_TOKEN = 0;
            p->sleepingBeauty.AWAKEN = 0;
            p->sleepingBeauty.dayNightmareDrawRemind = 0;
            p->sleepingBeauty.atkRise = 0;
            p->sleepingBeauty.atkRiseTime = 0;
            p->sleepingBeauty.usedmeta1 = 0;
            // Initialize Sleeping Beauty special systems
            sleepingBeauty_init_awaken_system(p);
            break;
            
        case 3: // Alice
            p->maxlife = 32;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Alice specific fields
            p->alice.identity = 0;
            p->alice.riseBasic = 0;
            p->alice.restartTurn = 0;
            p->alice.havedrestart = 0;
            // Initialize Alice special systems
            alice_init_identity_system(p);
            alice_init_passive_system(p);
            break;
            
        case 4: // Mulan
            p->maxlife = 34;
            p->life = p->maxlife;
            p->maxdefense = 3;
            p->defense = 0;
            // Initialize Mulan specific fields
            p->mulan.KI_TOKEN = 0;
            p->mulan.extraCard = 0;
            p->mulan.extraDraw = 0;
            // Initialize Mulan special systems
            mulan_init_ki_system(p);
            break;
            
        case 5: // Kaguya
            p->maxlife = 32;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Kaguya specific fields
            p->kaguya.useDefenseAsATK = 0;
            p->kaguya.useMoveTarget = 0;
            // Initialize Kaguya special systems
            kaguya_init_defense_system(p);
            break;
            
        case 6: // Mermaid
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 3;
            p->defense = 0;
            // Initialize Mermaid special systems
            mermaid_init_tentacle_system(p);
            break;
            
        case 7: // Match Girl
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Match Girl specific fields
            p->matchGirl.remindMatch = 0;
            p->matchGirl.pushedMatch = 0;
            // Initialize Match Girl special systems
            matchGirl_init_match_system(p);
            break;
            
        case 8: // Dorothy
            p->maxlife = 40;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Dorothy specific fields
            p->dorothy.COMBO_TOKEN = 0;
            p->dorothy.canCombo = 0;
            // Initialize Dorothy special systems
            dorothy_init_combo_system(p);
            break;
            
        case 9: // Scheherazade
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Scheherazade specific fields
            p->scheherazade.destiny_TOKEN_locate = initVector();
            p->scheherazade.destiny_TOKEN_type = initVector();
            p->scheherazade.selectToken = 0;
            // Initialize Scheherazade special systems
            scheherazade_init_fate_system(p);
            break;
            
        default:
            // Handle unknown character
            p->maxlife = 30;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            break;
    }
    
    // Character-specific initialization complete
    // Note: setup_character_deck will be called later in setup_game after card data is loaded
}

void complete_character_initialization(uint8_t player_id, uint8_t character_id) {
    switch (character_id) {
        case 0: // Little Red Riding Hood
            // Initialize Red Hood systems that require player_id
            redHood_init_hood_system(player_id);
            break;
            
        default:
            // Other characters don't need player_id specific initialization
            break;
    }
}