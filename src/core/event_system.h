#ifndef EVENT_SYSTEM_H
#define EVENT_SYSTEM_H

#include "../../API/architecture.h"
#include <stdbool.h>

// 遊戲事件類型
typedef enum {
    EVENT_ATTACK_ACTION,        // 攻擊行動
    EVENT_ATTACK_SKILL,         // 攻擊技能
    EVENT_DEFENSE_SKILL,        // 防禦技能
    EVENT_MOVE_SKILL,          // 移動技能
    EVENT_DAMAGE_TAKEN,         // 承受傷害
    EVENT_CARD_USED,           // 卡牌使用
    EVENT_MATCH_CARD_USED,     // 火柴牌使用
    EVENT_TURN_START,          // 回合開始
    EVENT_TURN_END             // 回合結束
} game_event_type;

// 事件數據結構
typedef struct {
    game_event_type type;
    int player_id;             // 觸發玩家
    int target_id;             // 目標玩家
    int card_id;              // 相關卡牌ID
    int damage_amount;        // 傷害數值
    int skill_level;          // 技能等級
    void* extra_data;         // 額外數據
} game_event;

// 火柴使用類型（用於限制檢查）
typedef enum {
    MATCH_USE_ATTACK = 0,         // 作為攻擊牌使用
    MATCH_USE_DEFENSE = 1,        // 作為防禦牌使用  
    MATCH_USE_MOVE = 2,           // 作為移動牌使用
    MATCH_USE_ENERGY,         // 轉換為能量
    MATCH_USE_OTHER           // 其他用途
} match_use_type_event;

// 事件處理函數聲明
void trigger_game_event(game* g, game_event* event);
void process_match_girl_passive_effects(game* g, game_event* event);
void process_opponent_match_usage(game* g, int match_girl_id, game_event* event);

// 火柴限制檢查
bool can_use_match_as_attack(game* g, int player_id);
bool can_use_match_as_defense(game* g, int player_id);
bool can_use_match_as_move(game* g, int player_id);

// 便利函數
void trigger_attack_action_event(game* g, int player_id, int target_id);
void trigger_attack_skill_event(game* g, int player_id, int target_id, int skill_level);
void trigger_defense_skill_event(game* g, int player_id, int skill_level);
void trigger_damage_taken_event(game* g, int player_id, int damage);
void trigger_match_usage_event(game* g, int player_id, int target_id, match_use_type_event use_type);

// 調試和日誌
void log_event(game_event* event);

#endif // EVENT_SYSTEM_H
