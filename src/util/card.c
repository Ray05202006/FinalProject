#include "card.h"
#include "../core/game_engine.h"

// Function to draw a specific number of cards from deck to hand
void draw_cards(player* p, int count) {
    for (int i = 0; i < count; i++) {
        // Check if deck is empty
        if (p->deck.SIZE == 0) {
            // If no cards in graveyard either, can't draw
            if (p->graveyard.SIZE == 0) {
                break;
            }
            
            // Move all cards from graveyard to deck and shuffle
            for (uint32_t j = 0; j < p->graveyard.SIZE; j++) {
                pushbackVector(&p->deck, p->graveyard.array[j]);
            }
            clearVector(&p->graveyard);
            shuffle_deck(&p->deck);
        }
        
        // Draw top card from deck to hand
        if (p->deck.SIZE > 0) {
            pushbackVector(&p->hand, p->deck.array[p->deck.SIZE - 1]);
            popbackVector(&p->deck);
        }
    }
}

// Function to shuffle a deck (vector)
void shuffle_deck(vector* deck) {
    // Seed random if not already done
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }
    
    for (uint32_t i = deck->SIZE - 1; i > 0; i--) {
        // Generate a random index between 0 and i (inclusive)
        uint32_t j = rand() % (i + 1);
        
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
    
    // 5. 蛻變牌2 (底層) - 根據cardNumber.json, 蛻變牌2是每個角色的最後一張蛻變牌
    int32_t meta2_id = 138 + (p->character * 4); // 小紅帽138, 白雪142, 睡美人146...
    for (int i = 0; i < 3; i++) {
        pushbackVector(&p->attackSkill, meta2_id);
        pushbackVector(&p->defenseSkill, meta2_id);
        pushbackVector(&p->moveSkill, meta2_id);
    }
    
    // 4. LV3技能牌 (各3張)
    for (int i = 0; i < 3; i++) {
        int32_t lv3_attack = base_skill_id + 2;  // 攻擊LV3
        int32_t lv3_defense = base_skill_id + 5; // 防禦LV3  
        int32_t lv3_move = base_skill_id + 8;    // 移動LV3
        pushbackVector(&p->attackSkill, lv3_attack);
        pushbackVector(&p->defenseSkill, lv3_defense);
        pushbackVector(&p->moveSkill, lv3_move);
    }
    
    // 3. 蛻變牌1 (3張) - 蛻變牌1的ID
    int32_t meta1_attack = 135 + (p->character * 4);
    int32_t meta1_defense = 136 + (p->character * 4);
    int32_t meta1_move = 137 + (p->character * 4);
    pushbackVector(&p->attackSkill, meta1_attack);
    pushbackVector(&p->defenseSkill, meta1_defense);
    pushbackVector(&p->moveSkill, meta1_move);
    
    // 2. LV2技能牌 (各2張)
    for (int i = 0; i < 2; i++) {
        int32_t lv2_attack = base_skill_id + 1;  // 攻擊LV2
        int32_t lv2_defense = base_skill_id + 4; // 防禦LV2
        int32_t lv2_move = base_skill_id + 7;    // 移動LV2
        pushbackVector(&p->attackSkill, lv2_attack);
        pushbackVector(&p->defenseSkill, lv2_defense);
        pushbackVector(&p->moveSkill, lv2_move);
    }
    
    // 1. LV1技能牌 (頂層，各1張)
    int32_t lv1_attack = base_skill_id;      // 攻擊LV1
    int32_t lv1_defense = base_skill_id + 3; // 防禦LV1
    int32_t lv1_move = base_skill_id + 6;    // 移動LV1
    pushbackVector(&p->attackSkill, lv1_attack);
    pushbackVector(&p->defenseSkill, lv1_defense);
    pushbackVector(&p->moveSkill, lv1_move);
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
    
    // 從技能供應牌庫取出LV1技能牌（頂部3張）
    if (p->attackSkill.SIZE > 0) {
        int32_t card_id = popup_vector(&p->attackSkill);
        if (card_id != -1) {
            pushbackVector(&p->deck, card_id);
        }
    }
    
    if (p->defenseSkill.SIZE > 0) {
        int32_t card_id = popup_vector(&p->defenseSkill);
        if (card_id != -1) {
            pushbackVector(&p->deck, card_id);
        }
    }
    
    if (p->moveSkill.SIZE > 0) {
        int32_t card_id = popup_vector(&p->moveSkill);
        if (card_id != -1) {
            pushbackVector(&p->deck, card_id);
        }
    }

    // 從基本供應牌庫取出LV1基本牌（攻擊、防禦、移動各3張）
    for (int i = 0; i < 3; i++) {
        // LV1 攻擊牌
        if (g->basicBuyDeck[0][0].SIZE > 0) {
            int32_t card_id = popup_vector(&g->basicBuyDeck[0][0]);
            if (card_id != -1) {
                pushbackVector(&p->deck, card_id);
            }
        }
        
        // LV1 防禦牌
        if (g->basicBuyDeck[1][0].SIZE > 0) {
            int32_t card_id = popup_vector(&g->basicBuyDeck[1][0]);
            if (card_id != -1) {
                pushbackVector(&p->deck, card_id);
            }
        }
        
        // LV1 移動牌
        if (g->basicBuyDeck[2][0].SIZE > 0) {
            int32_t card_id = popup_vector(&g->basicBuyDeck[2][0]);
            if (card_id != -1) {
                pushbackVector(&p->deck, card_id);
            }
        }
    }
    
    // Shuffle the deck
    shuffle_deck(&p->deck);
    
    // Draw initial hand (6 cards)
    draw_cards(p, 6);
}
// If there are Chinese characters or comments, ensure this file is saved in UTF-8 encoding.
