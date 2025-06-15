#ifndef CHARACTER_STRATEGIES_H
#define CHARACTER_STRATEGIES_H

#include "../../API/architecture.h"
#include "bot.h"

// 角色策略結構體
typedef struct {
    // 購牌優先順序權重
    float attack_card_priority;
    float defense_card_priority;
    float move_card_priority;
    
    // 行動決策權重
    float aggression_level;
    float defense_preference;
    float positioning_importance;
    
    // 特殊機制參數
    float special_ability_threshold;
    float ultimate_trigger_health_ratio;
    int preferred_range;
    
    // 角色特有標記
    bool prioritize_card_removal;
    bool focus_on_energy_management;
    bool use_hit_and_run_tactics;
} character_strategy_t;

// 前向聲明（避免循環引用）
struct action_priority_t;

// 角色策略函數指針
typedef struct {
    int32_t (*decide_card_purchase)(game* g, uint8_t player_id);
    int32_t (*decide_action_priority)(game* g, uint8_t player_id);
    int32_t (*decide_target_selection)(game* g, uint8_t player_id);
    bool (*should_use_ultimate)(game* g, uint8_t player_id);
    int32_t (*evaluate_position)(game* g, uint8_t player_id);
    struct action_priority_t (*get_action_priority)(game* g, uint8_t player_id);
} character_strategy_functions_t;

// 角色策略初始化
void init_character_strategies();

// 獲取角色策略
character_strategy_t* get_character_strategy(uint8_t character_id);
character_strategy_functions_t* get_character_functions(uint8_t character_id);

// 各角色專屬策略函數
// 小紅帽 (ID: 0) - 遠程爆發型
int32_t red_hood_decide_card_purchase(game* g, uint8_t player_id);
int32_t red_hood_decide_action_priority(game* g, uint8_t player_id);
int32_t red_hood_decide_target_selection(game* g, uint8_t player_id);
bool red_hood_should_use_ultimate(game* g, uint8_t player_id);
int32_t red_hood_evaluate_position(game* g, uint8_t player_id);
struct action_priority_t red_hood_get_action_priority(game* g, uint8_t player_id);

// 白雪公主 (ID: 1) - 毒素控制型
int32_t snow_white_decide_card_purchase(game* g, uint8_t player_id);
int32_t snow_white_decide_action_priority(game* g, uint8_t player_id);
int32_t snow_white_decide_target_selection(game* g, uint8_t player_id);
bool snow_white_should_use_ultimate(game* g, uint8_t player_id);
int32_t snow_white_evaluate_position(game* g, uint8_t player_id);
struct action_priority_t snow_white_get_action_priority(game* g, uint8_t player_id);

// 睡美人 (ID: 2) - 覺醒爆發型
int32_t sleeping_beauty_decide_card_purchase(game* g, uint8_t player_id);
int32_t sleeping_beauty_decide_action_priority(game* g, uint8_t player_id);
int32_t sleeping_beauty_decide_target_selection(game* g, uint8_t player_id);
bool sleeping_beauty_should_use_ultimate(game* g, uint8_t player_id);
int32_t sleeping_beauty_evaluate_position(game* g, uint8_t player_id);
struct action_priority_t sleeping_beauty_get_action_priority(game* g, uint8_t player_id);

// 愛麗絲 (ID: 3) - 變身強化型
int32_t alice_decide_card_purchase(game* g, uint8_t player_id);
int32_t alice_decide_action_priority(game* g, uint8_t player_id);
int32_t alice_decide_target_selection(game* g, uint8_t player_id);
bool alice_should_use_ultimate(game* g, uint8_t player_id);
int32_t alice_evaluate_position(game* g, uint8_t player_id);

// 花木蘭 (ID: 4) - 氣息壓制型
int32_t mulan_decide_card_purchase(game* g, uint8_t player_id);
int32_t mulan_decide_action_priority(game* g, uint8_t player_id);
int32_t mulan_decide_target_selection(game* g, uint8_t player_id);
bool mulan_should_use_ultimate(game* g, uint8_t player_id);
int32_t mulan_evaluate_position(game* g, uint8_t player_id);

// 輝夜姬 (ID: 5) - 防禦反擊型
int32_t kaguya_decide_card_purchase(game* g, uint8_t player_id);
int32_t kaguya_decide_action_priority(game* g, uint8_t player_id);
int32_t kaguya_decide_target_selection(game* g, uint8_t player_id);
bool kaguya_should_use_ultimate(game* g, uint8_t player_id);
int32_t kaguya_evaluate_position(game* g, uint8_t player_id);

// 輔助函數
int bot_calculate_distance(game* g, uint8_t player1_id, uint8_t player2_id);
int count_poison_cards_in_opponent_graveyard(game* g, uint8_t player_id);
bool is_awakened(game* g, uint8_t player_id);
int get_qi_tokens(game* g, uint8_t player_id);
bool can_counter_attack(game* g, uint8_t player_id);

#endif // CHARACTER_STRATEGIES_H