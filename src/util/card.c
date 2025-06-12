#include "card.h"
#include "card_data.h"
#include "../core/game_engine.h"

// Function to draw a specific number of cards from deck to hand
void draw_cards(player* p, int count) {
    log_engine("DEBUG: draw_cards called - attempting to draw %d cards", count);
    log_engine("DEBUG: Initial deck size: %d, hand size: %d", p->deck.SIZE, p->hand.SIZE);
    
    for (int i = 1; i <= count; i++) {
        log_engine("DEBUG: Drawing card %d of %d", i, count);
        
        // Check if deck is empty
        if (p->deck.SIZE == 0) {
            log_engine("DEBUG: Deck is empty, checking graveyard (size: %d)", p->graveyard.SIZE);
            // If no cards in graveyard either, can't draw
            if (p->graveyard.SIZE == 0) {
                log_engine("DEBUG: No cards in graveyard either, stopping draw");
                break;
            }
            
            // Move all cards from graveyard to deck and shuffle
            log_engine("DEBUG: Moving %d cards from graveyard to deck", p->graveyard.SIZE);
            for (uint32_t j = 1; j <= p->graveyard.SIZE; j++) { // 1-based: iterate from 1 to SIZE
                log_engine("DEBUG: Moving graveyard card %d: ID %d", j, p->graveyard.array[j]);
                pushbackVector(&p->deck, p->graveyard.array[j]);
            }
            clearVector(&p->graveyard);
            log_engine("DEBUG: Shuffling deck after graveyard restore");
            shuffle_deck(&p->deck);
        }
        
        // Draw top card from deck to hand  
        if (p->deck.SIZE > 0) {
            int32_t card_to_draw = p->deck.array[p->deck.SIZE]; // 1-based: last card is at SIZE
            log_engine("DEBUG: Drawing card from deck[%d]: ID %d", p->deck.SIZE, card_to_draw);
            pushbackVector(&p->hand, card_to_draw);
            popbackVector(&p->deck);
            log_engine("DEBUG: Card added to hand, new hand size: %d, new deck size: %d", p->hand.SIZE, p->deck.SIZE);
        } else {
            log_engine("DEBUG: ERROR - Deck size is 0, cannot draw card %d", i);
        }
    }
    
    log_engine("DEBUG: draw_cards completed - final hand size: %d, final deck size: %d", p->hand.SIZE, p->deck.SIZE);
}

// Function to shuffle a deck (vector)
void shuffle_deck(vector* deck) {
    // Seed random if not already done
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }
    
    for (uint32_t i = deck->SIZE; i > 1; i--) { // 1-based: iterate from SIZE down to 2
        // Generate a random index between 1 and i (inclusive) for 1-based indexing
        uint32_t j = 1 + (rand() % i);
        
        // Swap elements at indices i and j
        int32_t temp = deck->array[i];
        deck->array[i] = deck->array[j];
        deck->array[j] = temp;
    }
}

void setup_character_skill_cards(player* p) {
    // Clear skill decks first
    clearVector(&p->attackSkill);
    clearVector(&p->defenseSkill);
    clearVector(&p->moveSkill);
    
    // 技能供應牌庫堆疊順序（由下往上推入，這樣頂部就是LV1）：
    // 依照cardNumber.json的ID結構來設定正確的卡牌ID
    
    // 根據角色ID計算各類型卡牌的基礎ID
    int32_t base_skill_id = 11 + (p->character * 12); // 技能牌基礎ID
    
    // 2. LV2技能牌 (各2張)
    for (int i = 0; i < 2; i++) {
        int32_t lv2_attack = base_skill_id + 1;  // 攻擊LV2
        int32_t lv2_defense = base_skill_id + 4; // 防禦LV2
        int32_t lv2_move = base_skill_id + 7;    // 移動LV2
        pushbackVector(&p->attackSkill, lv2_attack);
        pushbackVector(&p->defenseSkill, lv2_defense);
        pushbackVector(&p->moveSkill, lv2_move);
    }

    // 3. 蛻變牌1 (1張) - 蛻變牌1的ID
    int32_t meta1_attack = 135 + (p->character * 4);
    int32_t meta1_defense = 136 + (p->character * 4);
    int32_t meta1_move = 137 + (p->character * 4);
    pushbackVector(&p->attackSkill, meta1_attack);
    pushbackVector(&p->defenseSkill, meta1_defense);
    pushbackVector(&p->moveSkill, meta1_move);
    
    // 4. LV3技能牌 (各3張)
    for (int i = 0; i < 3; i++) {
        int32_t lv3_attack = base_skill_id + 2;  // 攻擊LV3
        int32_t lv3_defense = base_skill_id + 5; // 防禦LV3  
        int32_t lv3_move = base_skill_id + 8;    // 移動LV3
        pushbackVector(&p->attackSkill, lv3_attack);
        pushbackVector(&p->defenseSkill, lv3_defense);
        pushbackVector(&p->moveSkill, lv3_move);
    }
    
    // 5. 蛻變牌2 (底層) - 根據cardNumber.json, 蛻變牌2是每個角色的最後一張蛻變牌
    int32_t meta2_id = 138 + (p->character * 4); // 小紅帽138, 白雪142, 睡美人146...
    pushbackVector(&p->attackSkill, meta2_id);
    pushbackVector(&p->defenseSkill, meta2_id);
    pushbackVector(&p->moveSkill, meta2_id);
    
    // LV1技能牌不放入技能供應牌庫，會在初始牌組中直接給予
}

// Note: setup_basicBuyDeck() moved to game_engine.c
// Helper function to setup character special cards
void setup_character_special_cards(player* p) {
    // Clear special deck first
    clearVector(&p->specialDeck);
    
    // Add 3 special cards based on character type
    // Card IDs for special cards should follow a pattern like:
    // 20 + (character_id * 10) + card_number
    for (int i = 0; i < 3; i++) {
        int32_t special_card_id = 20 + (p->character * 10) + i;
        pushbackVector(&p->specialDeck, special_card_id);
    }
}
//TODO: 玩家初始卡組設定
void setup_character_deck(player* p){
    clearVector(&p->deck);
    
    game* g = get_current_game_state();
    // Add character-specific special cards and skill cards first
    setup_character_special_cards(p);
    setup_character_skill_cards(p);

    // 初始牌庫組成: 12張卡片
    // - LV1技能牌 3張（從技能供應牌庫頂部取出）
    // - 基本牌 9張（從基本供應牌庫取出：攻擊、防禦、移動各3張）
    
    // 直接加入LV1技能牌到初始牌組（不從技能供應牌庫取出）
    int32_t base_skill_id = 11 + (p->character * 12);
    log_engine("DEBUG: Adding LV1 skill cards for character %d, base_skill_id=%d", p->character, base_skill_id);
    
    int32_t attack_lv1 = base_skill_id;
    int32_t defense_lv1 = base_skill_id + 3;
    int32_t move_lv1 = base_skill_id + 6;
    
    log_engine("DEBUG: Adding attack LV1 card ID %d", attack_lv1);
    pushbackVector(&p->deck, attack_lv1);
    log_engine("DEBUG: Adding defense LV1 card ID %d", defense_lv1);
    pushbackVector(&p->deck, defense_lv1);
    log_engine("DEBUG: Adding move LV1 card ID %d", move_lv1);
    pushbackVector(&p->deck, move_lv1);

    // 從基本供應牌庫取出LV1基本牌（攻擊、防禦、移動各3張）
    log_engine("DEBUG: Starting to draw basic cards from buy deck");
    for (int i = 0; i < 3; i++) {
        log_engine("DEBUG: Draw iteration %d", i+1);
        
        // LV1 攻擊牌
        log_engine("DEBUG: Attack deck size before draw: %d", g->basicBuyDeck[0][0].SIZE);
        if (g->basicBuyDeck[0][0].SIZE > 0) {
            int32_t card_id = popup_vector(&g->basicBuyDeck[0][0]);
            log_engine("DEBUG: Retrieved attack card ID %d", card_id);
            if (card_id != -1) {
                pushbackVector(&p->deck, card_id);
                log_engine("DEBUG: Added attack card ID %d to deck, deck size now %d", card_id, p->deck.SIZE);
            } else {
                log_engine("DEBUG: ERROR - popup_vector returned -1 for attack card");
            }
        }
        
        // LV1 防禦牌
        log_engine("DEBUG: Defense deck size before draw: %d", g->basicBuyDeck[1][0].SIZE);
        if (g->basicBuyDeck[1][0].SIZE > 0) {
            int32_t card_id = popup_vector(&g->basicBuyDeck[1][0]);
            log_engine("DEBUG: Retrieved defense card ID %d", card_id);
            if (card_id != -1) {
                pushbackVector(&p->deck, card_id);
                log_engine("DEBUG: Added defense card ID %d to deck, deck size now %d", card_id, p->deck.SIZE);
            } else {
                log_engine("DEBUG: ERROR - popup_vector returned -1 for defense card");
            }
        }
        
        // LV1 移動牌
        log_engine("DEBUG: Move deck size before draw: %d", g->basicBuyDeck[2][0].SIZE);
        if (g->basicBuyDeck[2][0].SIZE > 0) {
            int32_t card_id = popup_vector(&g->basicBuyDeck[2][0]);
            log_engine("DEBUG: Retrieved move card ID %d", card_id);
            if (card_id != -1) {
                pushbackVector(&p->deck, card_id);
                log_engine("DEBUG: Added move card ID %d to deck, deck size now %d", card_id, p->deck.SIZE);
            } else {
                log_engine("DEBUG: ERROR - popup_vector returned -1 for move card");
            }
        }
    }
    
    // Log deck size before shuffling
    log_engine("DEBUG: Player deck size before shuffle: %d", p->deck.SIZE);
    
    // Log complete deck contents before shuffling
    log_engine("DEBUG: Complete deck contents before shuffle:");
    for (int i = 1; i <= p->deck.SIZE; i++) { // 1-based: iterate from 1 to SIZE
        log_engine("DEBUG: Deck[%d] = ID %d", i, p->deck.array[i]);
    }
    
    // Shuffle the deck
    shuffle_deck(&p->deck);
    
    // Log complete deck contents after shuffling
    log_engine("DEBUG: Complete deck contents after shuffle:");
    for (int i = 1; i <= p->deck.SIZE; i++) { // 1-based: iterate from 1 to SIZE
        log_engine("DEBUG: Deck[%d] = ID %d", i, p->deck.array[i]);
    }
    
    // Draw initial hand (6 cards)
    log_engine("DEBUG: Starting to draw initial hand of 6 cards");
    draw_cards(p, 6);
}

// Setup basic buy deck for purchasing cards
void setup_basicBuyDeck(game* current_game_state) {
    // Initialize all basic buy deck vectors
    for (int card_type = 0; card_type < 4; card_type++) {
        for (int level = 0; level < 3; level++) {
            current_game_state->basicBuyDeck[card_type][level] = initVector();
        }
    }
    
    // Attack cards
    int32_t found_cards[3];
    int count;
    
    // Level 1-3 Attack cards - 18 copies each level
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 1, found_cards, &count);
    log_engine("DEBUG: Found %d LV1 attack cards", count);
    for (int j = 0; j < count; j++) {
        log_engine("DEBUG: Adding LV1 attack card ID %d", found_cards[j]);
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[0][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[0][0], found_cards[j]); // LV1 attack
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 2, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[0][1].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[0][1], found_cards[j]); // LV2 attack
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_ATTACK, 3, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[0][2].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[0][2], found_cards[j]); // LV3 attack
            }
        }
    }
    
    // Defense cards - 18 copies each level
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 1, found_cards, &count);
    log_engine("DEBUG: Found %d LV1 defense cards", count);
    for (int j = 0; j < count; j++) {
        log_engine("DEBUG: Adding LV1 defense card ID %d", found_cards[j]);
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[1][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[1][0], found_cards[j]); // LV1 defense
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 2, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[1][1].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[1][1], found_cards[j]); // LV2 defense
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_DEFENSE, 3, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[1][2].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[1][2], found_cards[j]); // LV3 defense
            }
        }
    }
    
    // Move cards - 18 copies each level
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 1, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[2][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[2][0], found_cards[j]); // LV1 move
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 2, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[2][1].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[2][1], found_cards[j]); // LV2 move
            }
        }
    }
    
    get_basic_cards_by_type_level(CARD_TYPE_MOVE, 3, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[2][2].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[2][2], found_cards[j]); // LV3 move
            }
        }
    }
    
    // General cards (only level 1) - 18 copies
    get_basic_cards_by_type_level(CARD_TYPE_GENERAL, 1, found_cards, &count);
    for (int j = 0; j < count; j++) {
        for (int i = 0; i < 18; i++) {
            if (current_game_state->basicBuyDeck[3][0].SIZE < MAX_DECK_SIZE) {
                pushbackVector(&current_game_state->basicBuyDeck[3][0], found_cards[j]); // General
            }
        }
    }
    
    // Log the final sizes of all basic buy decks
    log_engine("Basic buy deck initialized:");
    log_engine("  Attack: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state->basicBuyDeck[0][0].SIZE, 
               current_game_state->basicBuyDeck[0][1].SIZE, 
               current_game_state->basicBuyDeck[0][2].SIZE);
    log_engine("  Defense: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state->basicBuyDeck[1][0].SIZE, 
               current_game_state->basicBuyDeck[1][1].SIZE, 
               current_game_state->basicBuyDeck[1][2].SIZE);
    log_engine("  Move: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state->basicBuyDeck[2][0].SIZE, 
               current_game_state->basicBuyDeck[2][1].SIZE, 
               current_game_state->basicBuyDeck[2][2].SIZE);
    log_engine("  General: LV1=%d, LV2=%d, LV3=%d", 
               current_game_state->basicBuyDeck[3][0].SIZE, 
               current_game_state->basicBuyDeck[3][1].SIZE, 
               current_game_state->basicBuyDeck[3][2].SIZE);
}
// If there are Chinese characters or comments, ensure this file is saved in UTF-8 encoding.
