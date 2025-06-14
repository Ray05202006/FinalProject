#ifndef PERSISTENT_EFFECTS_H
#define PERSISTENT_EFFECTS_H

#include "../../API/architecture.h"
#include <stdbool.h>

// 清理階段類型
typedef enum {
    CLEANUP_PHASE,  // 清理階段
    END_PHASE      // 結束階段
} cleanup_phase_t;

// 持續效果類型
typedef enum {
    EFFECT_DEFENSE_COUNTER,    // 防禦反擊效果
    EFFECT_DAMAGE_DRAW,        // 受傷抽牌效果
    EFFECT_RANGE_CHECK,        // 射程檢查效果
    EFFECT_IMMUNITY,           // 免疫效果
    EFFECT_DEFENSE_COMPARE,    // 防禦比較效果
    EFFECT_POSITION_CONTROL,   // 位置控制效果
    EFFECT_ENERGY_TAX         // 能量稅收效果
} effect_type_t;

// 持續效果結構
typedef struct {
    int card_id;              // 產生持續效果的卡牌ID
    effect_type_t effect_type; // 效果類型
    int turns_remaining;      // 剩餘回合數（0表示本回合結束清除）
    int value;               // 效果數值
    int range;               // 射程（如適用）
    bool active;             // 是否啟用
    char description[64];     // 效果描述（用於除錯）
} persistent_effect;

// 持續效果管理器
typedef struct {
    persistent_effect effects[32];  // 最多32個持續效果
    int effect_count;              // 當前效果數量
} persistent_effects_manager;

// 全域持續效果管理系統（因為不能修改 architecture.h）
typedef struct {
    bool pure_poison_active;      // 至純之毒是否啟用
    int pure_poison_stacks;       // 至純之毒堆疊數
    persistent_effects_manager persistent_effects;  // 持續效果管理器
    
    // 輝夜姬持續效果
    struct {
        int8_t restless_bloodlust_turns;       // 躁動血性剩餘回合
        int8_t destined_judgment_active;       // 注定審判是否啟動
        int8_t spiritual_instinct_used;        // 本回合靈性本能使用狀態
        int8_t blazing_bamboo_turns;           // 炙熱竹刀剩餘回合
        int8_t defense_as_attack_used;         // 本回合防禦轉攻擊使用狀態
        int8_t enlightened_resolve_damage;     // 頓悟的決心持續傷害值
        int8_t painful_purification_damage;    // 痛徹的淨化持續傷害值
    } kaguya_effects;
} player_extensions;

// 全域玩家擴展陣列（最多4個玩家）
extern player_extensions g_player_extensions[4];

// 核心函式聲明 - 修復後的正確函式簽名
void cleanup_play_area(game* g, int player_id, cleanup_phase_t phase);
void scan_play_area_for_effects(player* p, persistent_effect* effects, int* effect_count, int* poison_count);
bool is_persistent_effect_card(int card_id);
persistent_effect create_persistent_effect(int card_id);
void register_persistent_effects(game* g, player* p, persistent_effect* effects, int count);
void process_turn_start_persistent_effects(game* g, int player_id);
void cleanup_expired_effects(game* g, player* p);

// 至純之毒相關 - 修復後的正確函式簽名
void trigger_pure_poison_for_removed_cards(game* g, player* snow_white, player* target, int poison_count);
void add_to_graveyard_with_poison_check(game* g, player* owner, player* snow_white, int card_id);
void activate_pure_poison(game* g, player* p, int stacks);

// 新增：玩家ID計算相關函式
int get_player_id_from_game(game* g, player* p);
int get_current_player_id(game* g);
int get_opponent_player_id(game* g, int player_id);

// 安全操作與除錯
void safe_vector_clear(vector* vec, const char* context);
int safe_vector_get(vector* vec, int index, const char* context);
void log_cleanup_details(int player_id, int persistent_count, int poison_count);
void log_persistent_effects_state(player* p, int player_id);

// 輔助函式
int calculate_o_value(int card_id);
void log_engine(const char* format, ...);
void log_debug(const char* format, ...);
void log_error(const char* format, ...);

#endif // PERSISTENT_EFFECTS_H