#include "character_manager.h"
#include "../util/card.h" // For card functions
#include "../core/game_engine.h" // For log_engine function
#include "alice_functions.h"
#include "dorothy_functions.h"
#include "kaguya_functions.h"
#include "matchGirl_functions.h"
#include "mermaid_functions.h"
#include "mulan_functions.h"
#include "redHood_functions.h"
#include "snowWhite_functions.h"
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
    
    log_engine("Basic vectors initialized for character ID %d (hand, deck, usecards, graveyard, metamorphosis, skill decks)", character_id);
    
    // Default values for all characters
    p->energy = 0; // Starting energy
    
    log_engine("Default character values set: energy=%d", p->energy);
    
    switch (character_id) {
        case 0: // Little Red Riding Hood
            p->maxlife = 30;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Red Hood specific fields
            memset(p->redHood.saveCard, 0, sizeof(p->redHood.saveCard));
            log_engine("Character initialized: Little Red Riding Hood (ID: %d) - Life: %d/%d, Defense: %d/%d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense);
            // Note: redHood_init_hood_system(player_id) will be called in setup_game when player_id is available
            break;
            
        case 1: // Snow White
            p->maxlife = 34;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Snow White specific fields
            snowWhite_init_poison_system(p);
            log_engine("Character initialized: Snow White (ID: %d) - Life: %d/%d, Defense: %d/%d, Poison deck initialized", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense);
            break;
            
        case 2: // Sleeping Beauty
            p->maxlife = 42;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Sleeping Beauty specific fields
            p->sleepingBeauty.AWAKEN_TOKEN = 0;
            p->sleepingBeauty.AWAKEN = 0;
            p->sleepingBeauty.dayNightmareDrawRemind = 0;
            p->sleepingBeauty.atkRise = 0;
            p->sleepingBeauty.atkRiseTime = 0;
            p->sleepingBeauty.usedmeta1 = 0;
            log_engine("Character initialized: Sleeping Beauty (ID: %d) - Life: %d/%d, Defense: %d/%d, AWAKEN_TOKEN: %d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense, p->sleepingBeauty.AWAKEN_TOKEN);
            // Initialize Sleeping Beauty special systems
            sleepingBeauty_init_awaken_system(p);
            log_engine("Sleeping Beauty awaken system initialized successfully");
            break;
            
        case 3: // Alice
            p->maxlife = 32;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Alice specific fields
            p->alice.identity = 0;
            p->alice.riseBasic = 0;
            p->alice.restartTurn = 0;
            p->alice.havedrestart = 0;
            log_engine("Character initialized: Alice (ID: %d) - Life: %d/%d, Defense: %d/%d, Identity: %d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense, p->alice.identity);
            // Initialize Alice special systems
            alice_init_identity_system(p);
            alice_init_passive_system(p);
            log_engine("Alice identity and passive systems initialized successfully");
            break;
            
        case 4: // Mulan
            p->maxlife = 34;
            p->life = p->maxlife;
            p->maxdefense = 3;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Mulan specific fields
            p->mulan.KI_TOKEN = 0;
            p->mulan.extraCard = 0;
            p->mulan.extraDraw = 0;
            log_engine("Character initialized: Mulan (ID: %d) - Life: %d/%d, Defense: %d/%d, KI_TOKEN: %d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense, p->mulan.KI_TOKEN);
            // Initialize Mulan special systems
            mulan_init_ki_system(p);
            log_engine("Mulan ki system initialized successfully");
            break;
            
        case 5: // Kaguya
            p->maxlife = 32;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Kaguya specific fields
            p->kaguya.useDefenseAsATK = 0;
            p->kaguya.useMoveTarget = 0;
            log_engine("Character initialized: Kaguya (ID: %d) - Life: %d/%d, Defense: %d/%d, DefenseAsATK: %d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense, p->kaguya.useDefenseAsATK);
            // Initialize Kaguya special systems
            kaguya_init_defense_system(p);
            log_engine("Kaguya defense system initialized successfully");
            break;
            
        case 6: // Mermaid
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 3;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            log_engine("Character initialized: Mermaid (ID: %d) - Life: %d/%d, Defense: %d/%d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense);
            // Initialize Mermaid special systems
            mermaid_init_tentacle_system(p);
            log_engine("Mermaid tentacle system initialized successfully");
            break;
            
        case 7: // Match Girl
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Match Girl specific fields
            p->matchGirl.remindMatch = 0;
            p->matchGirl.pushedMatch = 0;
            log_engine("Character initialized: Match Girl (ID: %d) - Life: %d/%d, Defense: %d/%d, Match count: %d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense, p->matchGirl.remindMatch);
            // Initialize Match Girl special systems
            matchGirl_init_match_system(p);
            log_engine("Match Girl match system initialized successfully");
            break;
            
        case 8: // Dorothy
            p->maxlife = 40;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Dorothy specific fields
            p->dorothy.COMBO_TOKEN = 0;
            p->dorothy.canCombo = 0;
            log_engine("Character initialized: Dorothy (ID: %d) - Life: %d/%d, Defense: %d/%d, COMBO_TOKEN: %d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense, p->dorothy.COMBO_TOKEN);
            // Initialize Dorothy special systems
            dorothy_init_combo_system(p);
            log_engine("Dorothy combo system initialized successfully");
            break;
            
        case 9: // Scheherazade
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            // Initialize Scheherazade specific fields
            p->scheherazade.destiny_TOKEN_locate = initVector();
            p->scheherazade.destiny_TOKEN_type = initVector();
            p->scheherazade.selectToken = 0;
            log_engine("Character initialized: Scheherazade (ID: %d) - Life: %d/%d, Defense: %d/%d, Destiny tokens initialized", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense);
            // Initialize Scheherazade special systems
            scheherazade_init_fate_system(p);
            log_engine("Scheherazade fate system initialized successfully");
            break;
            
        default:
            // Handle unknown character
            p->maxlife = 30;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            p->specialGate = p->maxlife / 2;
            log_engine("Special gate set to %d for character ID %d", p->specialGate, character_id);
            log_engine("Unknown character initialized (ID: %d) - Using default values: Life: %d/%d, Defense: %d/%d", 
                      character_id, p->life, p->maxlife, p->defense, p->maxdefense);
            break;
        
    }
    
    // Character-specific initialization complete
    // Note: setup_character_deck will be called later in setup_game after card data is loaded
}

void complete_character_initialization(uint8_t player_id, uint8_t character_id) {
    log_engine("Starting complete character initialization for player %d, character ID %d", player_id, character_id);
    
    switch (character_id) {
        case 0: // Little Red Riding Hood
            // Initialize Red Hood systems that require player_id
            redHood_init_hood_system(player_id);
            log_engine("Little Red Riding Hood hood system initialized for player %d", player_id);
            break;
            
        default:
            // Other characters don't need player_id specific initialization
            log_engine("Character ID %d requires no additional player-specific initialization", character_id);
            break;
    }
    
    log_engine("Character initialization completed for player %d, character ID %d", player_id, character_id);
}