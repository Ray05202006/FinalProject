#include "bot.h"
#include "../tui/tui_validation.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

static bot_config_t bot_config = {
    .difficulty = BOT_DIFFICULTY_MEDIUM,
    .player_id = 1,
    .character_id = 0,
    .aggressive_mode = false,
    .conservative_mode = false
};

void init_bot(bot_config_t* config) {
    if (config) {
        bot_config = *config;
    }
    srand(time(NULL));
    
    // 初始化角色策略系統
    init_character_strategies();
}

void cleanup_bot() {
    // Cleanup resources if needed
}

void set_bot_difficulty(bot_difficulty_t difficulty) {
    bot_config.difficulty = difficulty;
}

bot_difficulty_t get_bot_difficulty() {
    return bot_config.difficulty;
}

int32_t get_bot_decision(game* game_state) {
    if (!game_state) {
        return 0;
    }
    
    switch (game_state->status) {
        case CHOOSE_MOVE:
            return bot_decide_choose_move(game_state);
            
        case USE_ATK:
        case USE_DEF:
        case USE_MOV:
            return bot_decide_use_card(game_state, game_state->status);
            
        case BUY_CARD_TYPE:
            return bot_decide_buy_card_type(game_state);
            
        case REMOVE_HG:
            return bot_decide_remove_card(game_state);
            
        case CHOOSE_MOVING_DIR:
            return bot_decide_movement_direction(game_state);
            
        case USE_SKILL:
            return bot_decide_skill_usage(game_state);
            
        default:
            // For unknown states, return a safe default
            return 0;
    }
}

int32_t bot_decide_choose_move(game* game_state) {
    if (!game_state) return BOT_ACTION_END_TURN;
    
    // 首先嘗試使用角色專屬策略
    int32_t character_decision = character_based_decide_action_priority(game_state);
    
    // 如果角色策略有明確建議，先驗證其有效性
    if (character_decision >= 0 && character_decision < BOT_ACTION_COUNT) {
        if (is_action_valid(game_state, (bot_action_type_t)character_decision)) {
            return character_decision;
        }
    }
    
    // 嘗試使用角色專屬優先級配置
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    character_strategy_functions_t* functions = get_character_functions(bot_player->character);
    
    action_priority_t priority;
    if (functions && functions->get_action_priority) {
        priority = functions->get_action_priority(game_state, bot_player_id);
    } else {
        priority = get_default_action_priority(game_state);
    }
    
    int32_t selected_action = get_action_by_priority(game_state, &priority);
    
    // 最終安全檢查：確保選擇的行動有效
    if (!is_action_valid(game_state, (bot_action_type_t)selected_action)) {
        // 如果所有邏輯都失敗，強制結束回合
        return BOT_ACTION_END_TURN;
    }
    
    return selected_action;
}

int32_t bot_decide_use_card(game* game_state, enum state card_type) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // 首先驗證是否有對應類型的卡牌
    if (!has_cards_of_type_in_hand(bot_player, card_type)) {
        return 0; // 沒有對應類型卡牌，停止使用
    }
    
    // 尋找第一張符合條件的卡牌
    for (uint32_t i = 1; i <= bot_player->hand.SIZE; i++) {
        int32_t card_id = bot_player->hand.array[i];
        
        // 使用實際的卡牌類型檢測
        if (is_valid_card_for_state(card_id, card_type)) {
            return (int32_t)i; // 返回1-based索引
        }
    }
    
    return 0; // 沒有找到合適的卡牌（這應該不會發生，因為上面已經驗證過了）
}

int32_t bot_decide_buy_card_type(game* game_state) {
    // 使用角色專屬策略
    return character_based_decide_buy_card_type(game_state);
}

int32_t bot_decide_remove_card(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Remove first card from hand if available
    if (bot_player->hand.SIZE > 0) {
        return 1; // Remove first hand card (1-based index)
    }
    
    return 0; // Cancel focus if no cards to remove
}

int32_t bot_decide_movement_direction(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    uint8_t opponent_id = 1 - bot_player_id;
    
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[opponent_id];
    
    // Move towards opponent for attack
    if (bot_player->locate[0] > opponent->locate[0]) {
        return 0; // Move left
    } else {
        return 1; // Move right
    }
}

int32_t bot_decide_skill_usage(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Use first available skill card
    for (int i = 0; i < bot_player->hand.SIZE; i++) {
        return i + 1; // Return 1-based index of first card
    }
    
    return 0; // No skills to use
}

bool bot_should_focus(game* game_state) {
    // Bot永遠不使用Focus功能
    // 因為無法準確追蹤首次行動，為避免違規
    return false;
}

bool bot_should_attack(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[1 - bot_player_id];
    
    // Attack when we have energy and cards, and opponent is in range
    bool has_energy = bot_player->energy >= 2;
    bool has_cards = bot_player->hand.SIZE > 0;
    bool opponent_in_range = abs(bot_player->locate[0] - opponent->locate[0]) <= 2;
    
    return has_energy && has_cards && opponent_in_range;
}

bool bot_should_defend(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Defend when health is low
    return bot_player->life <= bot_player->maxlife / 3;
}

bool bot_should_move(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[1 - bot_player_id];
    
    // Move when not in optimal attack range
    int distance = abs(bot_player->locate[0] - opponent->locate[0]);
    return distance > 2 && bot_player->hand.SIZE > 0;
}

bool bot_should_buy_card(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // Buy cards when we have energy and small hand
    return bot_player->energy >= 4 && bot_player->hand.SIZE < 3;
}

bool bot_should_end_turn(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // End turn when low on energy or no useful actions
    return bot_player->energy < 2 || bot_player->hand.SIZE == 0;
}

// ===== 角色專屬策略整合函數 =====

int32_t character_based_decide_buy_card_type(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // 獲取角色策略函數
    character_strategy_functions_t* functions = get_character_functions(bot_player->character);
    
    if (functions && functions->decide_card_purchase) {
        return functions->decide_card_purchase(game_state, bot_player_id);
    }
    
    // 備用策略
    if (bot_player->life < bot_player->maxlife / 2) {
        return 2; // Defense
    }
    if (bot_player->energy >= 5) {
        return 1; // Attack
    }
    return 3; // Move
}

int32_t character_based_decide_action_priority(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // 獲取角色策略函數
    character_strategy_functions_t* functions = get_character_functions(bot_player->character);
    
    if (functions && functions->decide_action_priority) {
        return functions->decide_action_priority(game_state, bot_player_id);
    }
    
    // 備用策略：返回 -1 表示使用原始邏輯
    return -1;
}

int32_t character_based_decide_target(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // 獲取角色策略函數
    character_strategy_functions_t* functions = get_character_functions(bot_player->character);
    
    if (functions && functions->decide_target_selection) {
        return functions->decide_target_selection(game_state, bot_player_id);
    }
    
    // 備用策略：1v1 模式下選擇對手
    return 1 - bot_player_id;
}

bool character_based_should_use_ultimate(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // 獲取角色策略函數
    character_strategy_functions_t* functions = get_character_functions(bot_player->character);
    
    if (functions && functions->should_use_ultimate) {
        return functions->should_use_ultimate(game_state, bot_player_id);
    }
    
    // 備用策略：血量低於特殊門檻時使用
    return bot_player->life <= bot_player->specialGate;
}

int32_t character_based_evaluate_position(game* game_state) {
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    
    // 獲取角色策略函數
    character_strategy_functions_t* functions = get_character_functions(bot_player->character);
    
    if (functions && functions->evaluate_position) {
        return functions->evaluate_position(game_state, bot_player_id);
    }
    
    // 備用策略：基本位置評估
    player* opponent = &game_state->players[1 - bot_player_id];
    int distance = abs(bot_player->locate[0] - opponent->locate[0]);
    
    if (distance == 2) return 100;  // 最佳射程
    if (distance == 1 || distance == 3) return 80;
    return 60;
}

// ===== 優先級決策系統實作 =====

bool is_action_valid(game* game_state, bot_action_type_t action) {
    if (!game_state) return false;
    
    player* current_player = &game_state->players[game_state->now_turn_player_id];
    
    switch (action) {
        case BOT_ACTION_FOCUS:
            // Focus只能在回合的首次行動時使用
            // 由於無法準確追蹤首次行動，為避免違規：
            // BOT永遠不使用Focus功能
            return false;
            
        case BOT_ACTION_ATTACK:
            return has_cards_of_type_in_hand(current_player, USE_ATK);
            
        case BOT_ACTION_DEFEND:
            return has_cards_of_type_in_hand(current_player, USE_DEF);
            
        case BOT_ACTION_MOVE:
            return has_cards_of_type_in_hand(current_player, USE_MOV);
            
        case BOT_ACTION_SKILL:
        case BOT_ACTION_SPECIAL:
            return current_player->hand.SIZE > 0;
            
        case BOT_ACTION_BUY: {
            // 檢查是否有卡牌可買
            for (int type = 0; type < 4; type++) {
                for (int level = 0; level < 3; level++) {
                    if (game_state->basicBuyDeck[type][level].SIZE > 0) {
                        return true;
                    }
                }
            }
            return false;
        }
        
        case BOT_ACTION_METAMORPHOSIS:
            // 檢查愛麗絲是否可以進行變身
            return (current_player->character == 3 && current_player->metamorphosis.SIZE > 0);
            
        case BOT_ACTION_ALCHEMY:
            // 檢查白雪公主是否可以進行煉金
            return (current_player->character == 1 && current_player->energy >= 3);
            
        case BOT_ACTION_AWAKEN:
            // 檢查睡美人是否可以覺醒
            return (current_player->character == 2 && 
                    current_player->sleepingBeauty.AWAKEN_TOKEN >= 3);
        
        case BOT_ACTION_END_TURN:
            return true; // 總是可以結束回合
            
        default:
            return false;
    }
}

action_validity_t get_valid_actions(game* game_state) {
    action_validity_t result = {0};
    
    if (!game_state) return result;
    
    for (int i = 0; i < BOT_ACTION_COUNT; i++) {
        result.valid_actions[i] = is_action_valid(game_state, (bot_action_type_t)i);
        if (result.valid_actions[i]) {
            result.valid_count++;
        }
    }
    
    return result;
}

action_priority_t get_default_action_priority(game* game_state) {
    action_priority_t priority = {0};
    uint8_t bot_player_id = game_state->now_turn_player_id;
    player* bot_player = &game_state->players[bot_player_id];
    player* opponent = &game_state->players[1 - bot_player_id];
    
    // 基本優先級配置
    priority.actions[0] = BOT_ACTION_ATTACK;
    priority.priorities[0] = 0.8f;
    
    priority.actions[1] = BOT_ACTION_DEFEND;  
    priority.priorities[1] = 0.6f;
    
    priority.actions[2] = BOT_ACTION_MOVE;
    priority.priorities[2] = 0.5f;
    
    priority.actions[3] = BOT_ACTION_SKILL;
    priority.priorities[3] = 0.7f;
    
    priority.actions[4] = BOT_ACTION_BUY;
    priority.priorities[4] = 0.4f;
    
    priority.actions[5] = BOT_ACTION_FOCUS;
    priority.priorities[5] = 0.1f; // 大幅降低基礎優先級
    
    priority.actions[6] = BOT_ACTION_SPECIAL;
    priority.priorities[6] = 0.6f;
    
    priority.actions[7] = BOT_ACTION_METAMORPHOSIS;
    priority.priorities[7] = 0.5f;
    
    priority.actions[8] = BOT_ACTION_ALCHEMY;
    priority.priorities[8] = 0.5f;
    
    priority.actions[9] = BOT_ACTION_AWAKEN;
    priority.priorities[9] = 0.9f;
    
    priority.actions[10] = BOT_ACTION_END_TURN;
    priority.priorities[10] = 0.05f;
    
    priority.count = 11;
    
    // 動態調整優先級
    
    // 血量危險時提高防禦優先級
    if (bot_player->life <= bot_player->maxlife / 3) {
        priority.priorities[1] += 0.3f; // 防禦
        priority.priorities[0] -= 0.2f; // 攻擊
    }
    
    // Bot永遠不使用Focus功能（無法準確追蹤首次行動）
    priority.priorities[5] = 0.0f;
    
    // 距離遠時提高移動優先級
    int distance = abs(bot_player->locate[0] - opponent->locate[0]);
    if (distance > 2) {
        priority.priorities[2] += 0.3f; // 移動
        priority.priorities[0] -= 0.2f; // 攻擊
    }
    
    // 血量接近特殊門檻時提高覺醒/技能優先級
    if (bot_player->life <= bot_player->specialGate + 2) {
        priority.priorities[3] += 0.3f; // 技能
        priority.priorities[9] += 0.3f; // 覺醒
    }
    
    // 能量充足時提高購買優先級
    if (bot_player->energy >= 6) {
        priority.priorities[4] += 0.3f; // 購買
    }
    
    // 能量不足時降低需要能量的行動優先級
    if (bot_player->energy < 3) {
        priority.priorities[4] -= 0.3f; // 購買
        if (bot_player->energy == 0) {
            priority.priorities[4] = 0.01f; // 沒能量不能買
        }
    }
    
    return priority;
}

int32_t get_action_by_priority(game* game_state, action_priority_t* priority_config) {
    if (!game_state || !priority_config) return BOT_ACTION_END_TURN;
    
    action_validity_t validity = get_valid_actions(game_state);
    
    if (validity.valid_count == 0) {
        return BOT_ACTION_END_TURN; // 沒有有效動作時結束回合
    }
    
    // 找出優先級最高的有效動作
    float max_priority = -1.0f;
    bot_action_type_t best_action = BOT_ACTION_END_TURN;
    
    for (int i = 0; i < priority_config->count; i++) {
        bot_action_type_t action = priority_config->actions[i];
        float current_priority = priority_config->priorities[i];
        
        // 檢查動作是否有效且優先級更高
        if (validity.valid_actions[action] && current_priority > max_priority) {
            max_priority = current_priority;
            best_action = action;
        }
    }
    
    // 特殊策略：如果最高優先級行動是Focus且優先級很低，考慮直接結束回合
    if (best_action == BOT_ACTION_FOCUS && max_priority < 0.15f) {
        uint8_t bot_player_id = game_state->now_turn_player_id;
        player* bot_player = &game_state->players[bot_player_id];
        
        // 如果能量為0且沒有緊急威脅，直接結束回合可能更好
        if (bot_player->energy == 0 && bot_player->life > bot_player->maxlife / 2) {
            return BOT_ACTION_END_TURN;
        }
    }
    
    return (int32_t)best_action;
}