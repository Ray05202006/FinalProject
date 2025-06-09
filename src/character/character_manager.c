#include "character_manager.h"
#include "../util/card.h" // For card functions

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
            break;
            
        case 5: // Kaguya
            p->maxlife = 32;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Kaguya specific fields
            p->kaguya.useDefenseAsATK = 0;
            p->kaguya.useMoveTarget = 0;
            break;
            
        case 6: // Mermaid
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 3;
            p->defense = 0;
            // Mermaid has no specific fields in the structure
            break;
            
        case 7: // Match Girl
            p->maxlife = 36;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Match Girl specific fields
            p->matchGirl.remindMatch = 0;
            p->matchGirl.pushedMatch = 0;
            break;
            
        case 8: // Dorothy
            p->maxlife = 40;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            // Initialize Dorothy specific fields
            p->dorothy.COMBO_TOKEN = 0;
            p->dorothy.canCombo = 0;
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
            break;
            
        default:
            // Handle unknown character
            p->maxlife = 30;
            p->life = p->maxlife;
            p->maxdefense = 6;
            p->defense = 0;
            break;
    }
    
    // Initialize character decks, hands, etc. (would be implemented in more detail)
    // For now, this is a placeholder
    setup_character_deck(p);
    setup_character_special_cards(p);
}