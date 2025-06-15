#include "character_strategies.h"
#include "bot.h"
#include <stdlib.h>
#include <math.h>

// 全局角色策略配置
static character_strategy_t character_strategies[10];
static character_strategy_functions_t character_functions[10];

void init_character_strategies() {
    // 小紅帽 (ID: 0) - 遠程爆發型
    character_strategies[0] = (character_strategy_t){
        .attack_card_priority = 0.8f,
        .defense_card_priority = 0.3f,
        .move_card_priority = 0.6f,
        .aggression_level = 0.9f,
        .defense_preference = 0.2f,
        .positioning_importance = 0.7f,
        .special_ability_threshold = 0.6f,
        .ultimate_trigger_health_ratio = 0.5f,
        .preferred_range = 2,
        .prioritize_card_removal = true,
        .focus_on_energy_management = false,
        .use_hit_and_run_tactics = true
    };
    
    character_functions[0] = (character_strategy_functions_t){
        .decide_card_purchase = red_hood_decide_card_purchase,
        .decide_action_priority = red_hood_decide_action_priority,
        .decide_target_selection = red_hood_decide_target_selection,
        .should_use_ultimate = red_hood_should_use_ultimate,
        .evaluate_position = red_hood_evaluate_position,
        .get_action_priority = red_hood_get_action_priority
    };

    // 白雪公主 (ID: 1) - 毒素控制型
    character_strategies[1] = (character_strategy_t){
        .attack_card_priority = 0.4f,
        .defense_card_priority = 0.7f,
        .move_card_priority = 0.5f,
        .aggression_level = 0.3f,
        .defense_preference = 0.8f,
        .positioning_importance = 0.9f,
        .special_ability_threshold = 0.4f,
        .ultimate_trigger_health_ratio = 0.3f,
        .preferred_range = 3,
        .prioritize_card_removal = false,
        .focus_on_energy_management = true,
        .use_hit_and_run_tactics = true
    };
    
    character_functions[1] = (character_strategy_functions_t){
        .decide_card_purchase = snow_white_decide_card_purchase,
        .decide_action_priority = snow_white_decide_action_priority,
        .decide_target_selection = snow_white_decide_target_selection,
        .should_use_ultimate = snow_white_should_use_ultimate,
        .evaluate_position = snow_white_evaluate_position,
        .get_action_priority = snow_white_get_action_priority
    };

    // 睡美人 (ID: 2) - 覺醒爆發型
    character_strategies[2] = (character_strategy_t){
        .attack_card_priority = 0.9f,
        .defense_card_priority = 0.4f,
        .move_card_priority = 0.3f,
        .aggression_level = 0.7f,
        .defense_preference = 0.3f,
        .positioning_importance = 0.4f,
        .special_ability_threshold = 0.7f,
        .ultimate_trigger_health_ratio = 0.6f,
        .preferred_range = 1,
        .prioritize_card_removal = false,
        .focus_on_energy_management = false,
        .use_hit_and_run_tactics = false
    };
    
    character_functions[2] = (character_strategy_functions_t){
        .decide_card_purchase = sleeping_beauty_decide_card_purchase,
        .decide_action_priority = sleeping_beauty_decide_action_priority,
        .decide_target_selection = sleeping_beauty_decide_target_selection,
        .should_use_ultimate = sleeping_beauty_should_use_ultimate,
        .evaluate_position = sleeping_beauty_evaluate_position,
        .get_action_priority = sleeping_beauty_get_action_priority
    };

    // 愛麗絲 (ID: 3) - 變身強化型
    character_strategies[3] = (character_strategy_t){
        .attack_card_priority = 0.6f,
        .defense_card_priority = 0.5f,
        .move_card_priority = 0.4f,
        .aggression_level = 0.5f,
        .defense_preference = 0.6f,
        .positioning_importance = 0.5f,
        .special_ability_threshold = 0.5f,
        .ultimate_trigger_health_ratio = 0.4f,
        .preferred_range = 2,
        .prioritize_card_removal = true,
        .focus_on_energy_management = true,
        .use_hit_and_run_tactics = false
    };
    
    character_functions[3] = (character_strategy_functions_t){
        .decide_card_purchase = alice_decide_card_purchase,
        .decide_action_priority = alice_decide_action_priority,
        .decide_target_selection = alice_decide_target_selection,
        .should_use_ultimate = alice_should_use_ultimate,
        .evaluate_position = alice_evaluate_position
    };

    // 花木蘭 (ID: 4) - 氣息壓制型
    character_strategies[4] = (character_strategy_t){
        .attack_card_priority = 0.7f,
        .defense_card_priority = 0.8f,
        .move_card_priority = 0.9f,
        .aggression_level = 0.8f,
        .defense_preference = 0.7f,
        .positioning_importance = 0.9f,
        .special_ability_threshold = 0.6f,
        .ultimate_trigger_health_ratio = 0.5f,
        .preferred_range = 1,
        .prioritize_card_removal = false,
        .focus_on_energy_management = false,
        .use_hit_and_run_tactics = false
    };
    
    character_functions[4] = (character_strategy_functions_t){
        .decide_card_purchase = mulan_decide_card_purchase,
        .decide_action_priority = mulan_decide_action_priority,
        .decide_target_selection = mulan_decide_target_selection,
        .should_use_ultimate = mulan_should_use_ultimate,
        .evaluate_position = mulan_evaluate_position
    };

    // 輝夜姬 (ID: 5) - 防禦反擊型
    character_strategies[5] = (character_strategy_t){
        .attack_card_priority = 0.5f,
        .defense_card_priority = 0.9f,
        .move_card_priority = 0.4f,
        .aggression_level = 0.4f,
        .defense_preference = 0.9f,
        .positioning_importance = 0.6f,
        .special_ability_threshold = 0.8f,
        .ultimate_trigger_health_ratio = 0.7f,
        .preferred_range = 2,
        .prioritize_card_removal = false,
        .focus_on_energy_management = true,
        .use_hit_and_run_tactics = false
    };
    
    character_functions[5] = (character_strategy_functions_t){
        .decide_card_purchase = kaguya_decide_card_purchase,
        .decide_action_priority = kaguya_decide_action_priority,
        .decide_target_selection = kaguya_decide_target_selection,
        .should_use_ultimate = kaguya_should_use_ultimate,
        .evaluate_position = kaguya_evaluate_position
    };

    // 初始化其他角色為默認策略 (ID: 6-9)
    for (int i = 6; i < 10; i++) {
        character_strategies[i] = (character_strategy_t){
            .attack_card_priority = 0.6f,
            .defense_card_priority = 0.6f,
            .move_card_priority = 0.6f,
            .aggression_level = 0.6f,
            .defense_preference = 0.6f,
            .positioning_importance = 0.6f,
            .special_ability_threshold = 0.5f,
            .ultimate_trigger_health_ratio = 0.5f,
            .preferred_range = 2,
            .prioritize_card_removal = false,
            .focus_on_energy_management = false,
            .use_hit_and_run_tactics = false
        };
        
        // 使用小紅帽的策略作為默認策略
        character_functions[i] = character_functions[0];
    }
}

character_strategy_t* get_character_strategy(uint8_t character_id) {
    if (character_id >= 10) return &character_strategies[0]; // 默認使用小紅帽策略
    return &character_strategies[character_id];
}

character_strategy_functions_t* get_character_functions(uint8_t character_id) {
    if (character_id >= 10) return &character_functions[0]; // 默認使用小紅帽策略
    return &character_functions[character_id];
}

// ===== 小紅帽策略實作 =====
int32_t red_hood_decide_card_purchase(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    player* opponent = &g->players[1 - player_id];
    
    // 小紅帽優先攻擊牌和移動牌
    if (p->energy >= 6) {
        // 有足夠能量時優先高級攻擊牌
        return 1; // 攻擊牌
    } else if (bot_calculate_distance(g, player_id, 1 - player_id) > 2) {
        // 距離太遠時購買移動牌
        return 3; // 移動牌
    } else if (p->life < p->maxlife / 3) {
        // 血量危險時購買防禦牌
        return 2; // 防禦牌
    }
    
    return 1; // 默認攻擊牌
}

int32_t red_hood_decide_action_priority(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 血量低且可以使用必殺技時優先使用
    if (p->life <= p->specialGate && red_hood_should_use_ultimate(g, player_id)) {
        return 4; // 必殺技
    }
    
    // 在射程內且有攻擊牌時優先攻擊
    if (distance <= 2 && p->hand.SIZE > 0) {
        return 1; // 攻擊
    }
    
    // 距離太遠時移動靠近
    if (distance > 2) {
        return 3; // 移動
    }
    
    // 血量危險時防禦
    if (p->life < p->maxlife / 3) {
        return 2; // 防禦
    }
    
    return 0; // Focus
}

int32_t red_hood_decide_target_selection(game* g, uint8_t player_id) {
    // 1v1 模式下直接選擇對手
    return 1 - player_id;
}

bool red_hood_should_use_ultimate(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    player* opponent = &g->players[1 - player_id];
    
    // 血量降到特殊門檻以下且對手在射程內
    return (p->life <= p->specialGate && 
            bot_calculate_distance(g, player_id, 1 - player_id) <= 3 &&
            p->energy >= 5);
}

int32_t red_hood_evaluate_position(game* g, uint8_t player_id) {
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 最佳射程是2格，給予最高分數
    if (distance == 2) return 100;
    if (distance == 1 || distance == 3) return 80;
    if (distance == 4) return 60;
    return 40; // 距離過遠
}

// ===== 白雪公主策略實作 =====
int32_t snow_white_decide_card_purchase(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    int poison_count = count_poison_cards_in_opponent_graveyard(g, player_id);
    
    // 前期優先防禦牌來放置毒牌
    if (poison_count < 3) {
        return 2; // 防禦牌
    }
    
    // 毒牌足夠後根據距離選擇
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    if (distance < 2) {
        return 3; // 移動牌保持距離
    } else if (p->energy >= 8) {
        return 1; // 攻擊牌加速循環
    }
    
    return 2; // 默認防禦牌
}

int32_t snow_white_decide_action_priority(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    int poison_count = count_poison_cards_in_opponent_graveyard(g, player_id);
    
    // 距離太近時優先移動
    if (distance < 2) {
        return 3; // 移動
    }
    
    // 毒牌不足時優先防禦來放毒
    if (poison_count < 2) {
        return 2; // 防禦
    }
    
    // 對手中毒嚴重時可以攻擊加速
    if (poison_count >= 4) {
        return 1; // 攻擊
    }
    
    return 2; // 默認防禦
}

int32_t snow_white_decide_target_selection(game* g, uint8_t player_id) {
    return 1 - player_id;
}

bool snow_white_should_use_ultimate(game* g, uint8_t player_id) {
    player* opponent = &g->players[1 - player_id];
    int poison_count = count_poison_cards_in_opponent_graveyard(g, player_id);
    
    // 對手中毒嚴重且血量較低時使用必殺
    return (poison_count >= 3 && opponent->life <= opponent->maxlife / 2);
}

int32_t snow_white_evaluate_position(game* g, uint8_t player_id) {
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 白雪公主偏好保持距離
    if (distance == 3) return 100;
    if (distance == 2 || distance == 4) return 80;
    if (distance == 1) return 40; // 太近危險
    return 60;
}

// ===== 睡美人策略實作 =====
int32_t sleeping_beauty_decide_card_purchase(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 高血量時可以考慮自傷換覺醒標記的牌
    if (p->life > p->maxlife * 0.7f && !is_awakened(g, player_id)) {
        return 2; // 防禦牌（包含自傷技能）
    }
    
    // 覺醒狀態時全力攻擊
    if (is_awakened(g, player_id)) {
        return 1; // 攻擊牌
    }
    
    // 血量中等時混合購買
    if (p->energy >= 7) {
        return 1; // 攻擊牌
    }
    
    return 2; // 防禦牌
}

int32_t sleeping_beauty_decide_action_priority(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 覺醒狀態時激進攻擊
    if (is_awakened(g, player_id)) {
        return 1; // 攻擊
    }
    
    // 血量充足時可以自傷來獲得覺醒標記
    if (p->life > p->maxlife * 0.6f) {
        return 2; // 使用自傷防禦技能
    }
    
    // 血量危險但有覺醒標記時準備爆發
    if (p->sleepingBeauty.AWAKEN_TOKEN >= 3) {
        return 1; // 攻擊
    }
    
    return 0; // Focus
}

int32_t sleeping_beauty_decide_target_selection(game* g, uint8_t player_id) {
    return 1 - player_id;
}

bool sleeping_beauty_should_use_ultimate(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 覺醒狀態且有足夠覺醒標記時使用必殺
    return (is_awakened(g, player_id) && p->sleepingBeauty.AWAKEN_TOKEN >= 5);
}

int32_t sleeping_beauty_evaluate_position(game* g, uint8_t player_id) {
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 睡美人偏好近距離戰鬥
    if (distance == 1) return 100;
    if (distance == 2) return 80;
    return 60 - (distance * 10);
}

// ===== 愛麗絲策略實作 =====
int32_t alice_decide_card_purchase(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 優先購買高品質基礎牌
    if (p->energy >= 8) {
        // 根據當前身分選擇合適的牌
        return 1; // 攻擊牌（簡化邏輯）
    } else if (p->hand.SIZE < 3) {
        return 2; // 防禦牌補充手牌
    }
    
    return 3; // 移動牌
}

int32_t alice_decide_action_priority(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 前期專注於清理低品質牌
    if (p->metamorphosis.SIZE < 2) {
        return 0; // Focus 清理牌庫
    }
    
    // 後期發揮強化基礎牌優勢
    if (p->hand.SIZE >= 5) {
        return 1; // 攻擊
    }
    
    return 2; // 防禦
}

int32_t alice_decide_target_selection(game* g, uint8_t player_id) {
    return 1 - player_id;
}

bool alice_should_use_ultimate(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 牌庫清理完畢且手牌充足時使用必殺
    return (p->metamorphosis.SIZE >= 3 && p->hand.SIZE >= 6);
}

int32_t alice_evaluate_position(game* g, uint8_t player_id) {
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 愛麗絲適中距離
    if (distance == 2) return 100;
    if (distance == 1 || distance == 3) return 80;
    return 60;
}

// ===== 花木蘭策略實作 =====
int32_t mulan_decide_card_purchase(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    int qi_tokens = get_qi_tokens(g, player_id);
    
    // 前期購買防禦牌集氣
    if (qi_tokens < 3) {
        return 2; // 防禦牌
    }
    
    // 有氣後購買攻擊和移動牌
    if (p->energy >= 6) {
        return 1; // 攻擊牌
    }
    
    return 3; // 移動牌
}

int32_t mulan_decide_action_priority(game* g, uint8_t player_id) {
    player* opponent = &g->players[1 - player_id];
    int qi_tokens = get_qi_tokens(g, player_id);
    
    // 嘗試將對手推到邊緣
    if (opponent->locate[0] <= 2 || opponent->locate[0] >= 8) {
        return 1; // 攻擊或移動技能
    }
    
    // 氣不足時先集氣
    if (qi_tokens < 2) {
        return 2; // 防禦集氣
    }
    
    // 有氣時爆發攻擊
    if (qi_tokens >= 3) {
        return 1; // 攻擊
    }
    
    return 3; // 移動
}

int32_t mulan_decide_target_selection(game* g, uint8_t player_id) {
    return 1 - player_id;
}

bool mulan_should_use_ultimate(game* g, uint8_t player_id) {
    player* opponent = &g->players[1 - player_id];
    int qi_tokens = get_qi_tokens(g, player_id);
    
    // 氣滿且對手在邊緣時使用必殺
    return (qi_tokens >= 5 && (opponent->locate[0] <= 2 || opponent->locate[0] >= 8));
}

int32_t mulan_evaluate_position(game* g, uint8_t player_id) {
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 花木蘭偏好近距離壓制
    if (distance == 1) return 100;
    if (distance == 2) return 90;
    return 70 - (distance * 10);
}

// ===== 輝夜姬策略實作 =====
int32_t kaguya_decide_card_purchase(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 輝夜姬專注防禦牌
    if (p->defense < p->maxdefense * 0.8f) {
        return 2; // 防禦牌
    }
    
    // 防禦足夠後可以考慮攻擊牌
    if (p->energy >= 8) {
        return 1; // 攻擊牌
    }
    
    return 2; // 默認防禦牌
}

int32_t kaguya_decide_action_priority(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 優先堆防禦
    if (p->defense < p->maxdefense) {
        return 2; // 防禦
    }
    
    // 防禦滿時可以反擊
    if (can_counter_attack(g, player_id)) {
        return 1; // 攻擊
    }
    
    return 2; // 默認防禦
}

int32_t kaguya_decide_target_selection(game* g, uint8_t player_id) {
    return 1 - player_id;
}

bool kaguya_should_use_ultimate(game* g, uint8_t player_id) {
    player* p = &g->players[player_id];
    
    // 防禦飽和且對手在射程內時使用必殺
    return (p->defense >= p->maxdefense * 0.9f && 
            bot_calculate_distance(g, player_id, 1 - player_id) <= 3);
}

int32_t kaguya_evaluate_position(game* g, uint8_t player_id) {
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 輝夜姬適中距離便於反擊
    if (distance == 2) return 100;
    if (distance == 3) return 90;
    if (distance == 1) return 80;
    return 60;
}

// ===== 輔助函數實作 =====
int bot_calculate_distance(game* g, uint8_t player1_id, uint8_t player2_id) {
    if (player1_id >= 4 || player2_id >= 4) return 10; // 無效ID
    
    player* p1 = &g->players[player1_id];
    player* p2 = &g->players[player2_id];
    
    return abs(p1->locate[0] - p2->locate[0]);
}

int count_poison_cards_in_opponent_graveyard(game* g, uint8_t player_id) {
    if (player_id >= 4) return 0;
    
    player* opponent = &g->players[1 - player_id];
    int poison_count = 0;
    
    for (int i = 0; i < opponent->graveyard.SIZE; i++) {
        // 假設毒牌ID範圍 (需要根據實際卡牌數據調整)
        if (opponent->graveyard.array[i] >= 135 && opponent->graveyard.array[i] <= 140) {
            poison_count++;
        }
    }
    
    return poison_count;
}

bool is_awakened(game* g, uint8_t player_id) {
    if (player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    
    // 檢查睡美人的覺醒狀態
    return (p->character == 2 && p->sleepingBeauty.AWAKEN_TOKEN >= 3);
}

int get_qi_tokens(game* g, uint8_t player_id) {
    if (player_id >= 4) return 0;
    
    player* p = &g->players[player_id];
    
    // 檢查花木蘭的氣TOKEN
    if (p->character == 4) {
        return p->mulan.KI_TOKEN;
    }
    
    return 0;
}

bool can_counter_attack(game* g, uint8_t player_id) {
    if (player_id >= 4) return false;
    
    player* p = &g->players[player_id];
    
    // 輝夜姬的反擊條件：防禦力充足且在適當距離
    if (p->character == 5) {
        return (p->defense >= p->maxdefense * 0.7f && 
                bot_calculate_distance(g, player_id, 1 - player_id) <= 3);
    }
    
    return false;
}

// ===== 角色專屬優先級系統實作 =====

action_priority_t red_hood_get_action_priority(game* g, uint8_t player_id) {
    action_priority_t priority = {0};
    player* p = &g->players[player_id];
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    
    // 小紅帽：遠程爆發型，優先攻擊
    priority.actions[0] = BOT_ACTION_ATTACK;
    priority.priorities[0] = 0.9f;
    
    priority.actions[1] = BOT_ACTION_MOVE;
    priority.priorities[1] = (distance > 2) ? 0.8f : 0.3f; // 距離遠時提高移動優先級
    
    priority.actions[2] = BOT_ACTION_SKILL;
    priority.priorities[2] = (p->life <= p->specialGate) ? 0.95f : 0.6f; // 血量低時優先技能
    
    priority.actions[3] = BOT_ACTION_DEFEND;
    priority.priorities[3] = (p->life <= p->maxlife / 3) ? 0.7f : 0.2f;
    
    priority.actions[4] = BOT_ACTION_BUY;
    priority.priorities[4] = (p->energy >= 6) ? 0.5f : 0.2f;
    
    priority.actions[5] = BOT_ACTION_FOCUS;
    // Bot永遠不使用Focus（無法準確追蹤首次行動）
    priority.priorities[5] = 0.0f;
    
    priority.actions[6] = BOT_ACTION_END_TURN;
    priority.priorities[6] = 0.05f;
    
    priority.count = 7;
    return priority;
}

action_priority_t snow_white_get_action_priority(game* g, uint8_t player_id) {
    action_priority_t priority = {0};
    player* p = &g->players[player_id];
    int distance = bot_calculate_distance(g, player_id, 1 - player_id);
    int poison_count = count_poison_cards_in_opponent_graveyard(g, player_id);
    
    // 白雪公主：毒素控制型，優先防禦和位置控制
    priority.actions[0] = BOT_ACTION_DEFEND;
    priority.priorities[0] = (poison_count < 3) ? 0.8f : 0.5f; // 毒不夠時優先防禦
    
    priority.actions[1] = BOT_ACTION_MOVE;
    priority.priorities[1] = (distance < 2) ? 0.9f : 0.3f; // 太近時優先移動
    
    priority.actions[2] = BOT_ACTION_ALCHEMY;
    priority.priorities[2] = (p->character == 1 && p->energy >= 3) ? 0.7f : 0.0f;
    
    priority.actions[3] = BOT_ACTION_ATTACK;
    priority.priorities[3] = (poison_count >= 4) ? 0.8f : 0.4f; // 毒夠時可以攻擊
    
    priority.actions[4] = BOT_ACTION_SKILL;
    priority.priorities[4] = 0.6f;
    
    priority.actions[5] = BOT_ACTION_BUY;
    priority.priorities[5] = 0.4f;
    
    priority.actions[6] = BOT_ACTION_FOCUS;
    // Bot永遠不使用Focus（無法準確追蹤首次行動）
    priority.priorities[6] = 0.0f;
    
    priority.actions[7] = BOT_ACTION_END_TURN;
    priority.priorities[7] = 0.05f;
    
    priority.count = 8;
    return priority;
}

action_priority_t sleeping_beauty_get_action_priority(game* g, uint8_t player_id) {
    action_priority_t priority = {0};
    player* p = &g->players[player_id];
    bool awakened = is_awakened(g, player_id);
    
    // 睡美人：覺醒爆發型
    if (awakened) {
        // 覺醒狀態：全力攻擊
        priority.actions[0] = BOT_ACTION_ATTACK;
        priority.priorities[0] = 0.95f;
        
        priority.actions[1] = BOT_ACTION_SKILL;
        priority.priorities[1] = 0.9f;
        
        priority.actions[2] = BOT_ACTION_AWAKEN;
        priority.priorities[2] = (p->sleepingBeauty.AWAKEN_TOKEN >= 5) ? 0.98f : 0.0f;
        
        priority.actions[3] = BOT_ACTION_MOVE;
        priority.priorities[3] = 0.4f;
        
        priority.actions[4] = BOT_ACTION_BUY;
        priority.priorities[4] = 0.3f;
        
        priority.count = 5;
    } else {
        // 非覺醒狀態：準備覺醒
        priority.actions[0] = BOT_ACTION_DEFEND;
        priority.priorities[0] = (p->life > p->maxlife * 0.6f) ? 0.8f : 0.3f; // 血量足夠時自傷
        
        priority.actions[1] = BOT_ACTION_AWAKEN;
        priority.priorities[1] = (p->sleepingBeauty.AWAKEN_TOKEN >= 3) ? 0.9f : 0.0f;
        
        priority.actions[2] = BOT_ACTION_ATTACK;
        priority.priorities[2] = (p->sleepingBeauty.AWAKEN_TOKEN >= 3) ? 0.7f : 0.4f;
        
        priority.actions[3] = BOT_ACTION_FOCUS;
        // Bot永遠不使用Focus（無法準確追蹤首次行動）
        priority.priorities[3] = 0.0f;
        
        priority.actions[4] = BOT_ACTION_BUY;
        priority.priorities[4] = 0.3f;
        
        priority.count = 5;
    }
    
    priority.actions[priority.count] = BOT_ACTION_END_TURN;
    priority.priorities[priority.count] = 0.05f;
    priority.count++;
    
    return priority;
}