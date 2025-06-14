#ifndef KAGUYA_FUNCTIONS_H
#define KAGUYA_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 輝夜姬上下文系統定義
typedef enum {
    KAGUYA_CONTEXT_NORMAL = 0,
    KAGUYA_CONTEXT_SPIRITUAL_INSTINCT = 1,    // 靈性本能
    KAGUYA_CONTEXT_RESTLESS_BLOODLUST = 2,    // 躁動血性
    KAGUYA_CONTEXT_COUNTER_ATTACK = 3,        // 反擊
    KAGUYA_CONTEXT_MOVE_SKILL = 4             // 移動技能
} kaguya_context_t;

// 上下文操作宏
#define KAGUYA_CONTEXT_MASK 0xF0000000
#define KAGUYA_CONTEXT_SHIFT 28
#define KAGUYA_CARD_ID_MASK 0x0FFFFFFF

#define SET_KAGUYA_CONTEXT(game, context) \
    ((game)->nowUsingCardID = ((game)->nowUsingCardID & KAGUYA_CARD_ID_MASK) | \
     ((context) << KAGUYA_CONTEXT_SHIFT))

#define GET_KAGUYA_CONTEXT(game) \
    (((game)->nowUsingCardID & KAGUYA_CONTEXT_MASK) >> KAGUYA_CONTEXT_SHIFT)

// 輝夜姬技能卡片ID定義（基於 cardData.json）
#define KAGUYA_ENLIGHTENED_LIGHT    71   // 領悟的光芒
#define KAGUYA_ENLIGHTENED_GLORY    72   // 領悟的榮耀
#define KAGUYA_ENLIGHTENED_AVATAR   73   // 領悟的化身
#define KAGUYA_CONFUSED_ECHO        74   // 困惑的回聲
#define KAGUYA_ANCIENT_ECHO         75   // 久遠的回響
#define KAGUYA_DIVINE_SUMMON        76   // 神性的召換
#define KAGUYA_FOCUSED_INTROSPECTION 77  // 專注的自省
#define KAGUYA_ENLIGHTENED_RESOLVE  78   // 頓悟的決心
#define KAGUYA_PAINFUL_PURIFICATION 79   // 痛徹的淨化
#define KAGUYA_BLAZING_BAMBOO_SWORD 80   // 炙熱的竹刀
#define KAGUYA_DESTINED_JUDGMENT    81   // 注定的審判
#define KAGUYA_RESTLESS_BLOODLUST   82   // 躁動的血性

// 蛻變技能ID（基於 cardData.json）
#define KAGUYA_PUNISHMENT_TIME      155  // 懲戒時刻
#define KAGUYA_BLOOD_MOONLIGHT      156  // 血色月光
#define KAGUYA_SPIRITUAL_INSTINCT   157  // 靈性本能
#define KAGUYA_MOONLIGHT_MEDITATION 158  // 月下沉思

// 輝夜姬專屬函數聲明

/**
 * 初始化輝夜姬的防禦系統
 * @param p 玩家指標
 */
void kaguya_init_defense_system(player* p);

/**
 * 設置防禦轉攻擊狀態
 * @param p 玩家指標
 * @param use_defense_as_attack 是否使用防禦作為攻擊
 */
void kaguya_set_defense_as_attack(player* p, int use_defense_as_attack);

/**
 * 設置移動目標狀態
 * @param p 玩家指標
 * @param use_move_target 是否使用移動目標能力
 */
void kaguya_set_move_target(player* p, int use_move_target);

/**
 * 處理領悟的光芒攻擊技能 (等級一)
 * 射程1 傷害1+O，當前擁有3點防禦即獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_enlightened_light(game* g, int player_id, int target_id);

/**
 * 處理領悟的榮耀攻擊技能 (等級二)
 * 射程1 傷害2+O，當前擁有3點防禦即獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_enlightened_glory(game* g, int player_id, int target_id);

/**
 * 處理領悟的化身攻擊技能 (等級三)
 * 射程1 傷害3+O，當前擁有3點防禦即獲得傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_enlightened_avatar(game* g, int player_id, int target_id);

/**
 * 處理困惑的回聲防禦技能 (等級一)
 * 防禦1+O，展示你牌庫頂部的1張牌，如果是防禦牌則加入手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int kaguya_confused_echo(game* g, int player_id);

/**
 * 處理久遠的回響防禦技能 (等級二)
 * 防禦2+O，展示你牌庫頂部的2張牌，如果是防禦牌則加入手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int kaguya_ancient_echo(game* g, int player_id);

/**
 * 處理神性的召換防禦技能 (等級三)
 * 防禦3+O，展示你牌庫頂部的3張牌，如果是防禦牌則加入手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 獲得的防禦值
 */
int kaguya_divine_summon(game* g, int player_id);

/**
 * 處理專注的自省移動技能 (等級一)
 * 射程O 傷害1，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param remove_card 是否選擇移除卡牌
 * @param card_location 卡牌位置 (0:手牌, 1:棄牌堆)
 * @param card_index 卡牌索引
 * @return 造成的傷害值
 */
int kaguya_focused_introspection(game* g, int player_id, int target_id, int remove_card, int card_location, int card_index);

/**
 * 處理頓悟的決心移動技能 (等級二)
 * 射程O 傷害2，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌
 * 持續：在你下個回合開始階段，如果對手超出射程4-O，對他造成4點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param remove_card 是否選擇移除卡牌
 * @param card_location 卡牌位置
 * @param card_index 卡牌索引
 * @return 造成的傷害值
 */
int kaguya_enlightened_resolve(game* g, int player_id, int target_id, int remove_card, int card_location, int card_index);

/**
 * 處理痛徹的淨化移動技能 (等級三)
 * 射程O 傷害3，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌
 * 持續：在你下個回合開始階段，如果對手超出射程4-O，對他造成6點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param remove_card 是否選擇移除卡牌
 * @param card_location 卡牌位置
 * @param card_index 卡牌索引
 * @return 造成的傷害值
 */
int kaguya_painful_purification(game* g, int player_id, int target_id, int remove_card, int card_location, int card_index);

/**
 * 處理炙熱的竹刀必殺技能
 * 持續：直到你下個回合開始時，你不會承受傷害也不會失去生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int kaguya_blazing_bamboo_sword(game* g, int player_id);

/**
 * 處理注定的審判必殺技能
 * 防禦6，持續：在你下個回合的開始階段，如果對手的防禦低於你的防禦
 * 他失去X點生命，X等於你的防禦與他的防禦之間的差值
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int kaguya_destined_judgment(game* g, int player_id);

/**
 * 處理躁動的血性必殺技能
 * 將對手放置到一個與你相鄰的格子並造成3點傷害
 * 持續：在你下個回合的開始階段，你可以將對手放置到一個與你相鄰的格子並對他造成3點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int kaguya_restless_bloodlust(game* g, int player_id, int target_id);

/**
 * 處理懲戒時刻蛻變效果
 * 防禦值上限+1，每回合限一次，在你的回合內，你可以將一張防禦牌當作一張相同等級的攻擊牌來使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param defense_card_index 防禦牌索引
 * @return 蛻變效果處理結果
 */
int kaguya_punishment_time_metamorphosis(game* g, int player_id, int defense_card_index);

/**
 * 處理月下沉思蛻變效果
 * 在你回合結束時獲得防禦2
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的防禦值
 */
int kaguya_moonlight_meditation_metamorphosis(game* g, int player_id);

/**
 * 處理血色月光蛻變效果
 * 防禦值上限+1，在你的回合的清理階段，每重置3點防禦即抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param defense_reset 重置的防禦值
 * @return 抽取的牌數
 */
int kaguya_blood_moonlight_metamorphosis(game* g, int player_id, int defense_reset);

/**
 * 處理靈性本能蛻變效果
 * 防禦值上限+1，每個自己的行動回合限一次：如果對手防禦低於你的防禦，你可以將他向任意方向移動一格
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param direction 移動方向
 * @return 是否成功移動目標
 */
int kaguya_spiritual_instinct_metamorphosis(game* g, int player_id, int target_id, int direction);

/**
 * 處理輝夜姬的特殊反擊規則
 * 在你的生命因承受來自對手的傷害（不是失去生命）而減少時
 * 你可以從手牌捨棄至多1張攻擊牌（或是通用牌）來對對手造成X點傷害之後抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param attacker_id 攻擊者ID
 * @param card_index 要捨棄的卡牌索引
 * @return 反擊造成的傷害
 */
int kaguya_counter_attack_rule(game* g, int player_id, int attacker_id, int card_index);

/**
 * 檢查卡牌是否為防禦牌（不包括通用牌）
 * @param card_id 卡牌ID
 * @return 是防禦牌返回1，否則返回0
 */
int kaguya_is_defense_card(int card_id);

/**
 * 檢查卡牌是否為攻擊牌
 * @param card_id 卡牌ID
 * @return 是攻擊牌返回1，否則返回0
 */
int kaguya_is_attack_card(int card_id);

/**
 * 檢查卡牌是否為攻擊牌或通用牌
 * @param card_id 卡牌ID
 * @return 是攻擊牌或通用牌返回1，否則返回0
 */
int kaguya_is_attack_or_general_card(int card_id);

/**
 * 展示牌庫頂部的牌並處理
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param count 展示的牌數
 * @return 加入手牌的防禦牌數量
 */
int kaguya_reveal_and_process_top_cards(game* g, int player_id, int count);

/**
 * 移除手牌或棄牌堆中的指定卡牌
 * @param p 玩家指標
 * @param card_location 卡牌位置 (0:手牌, 1:棄牌堆)
 * @param card_index 卡牌索引
 * @return 是否成功移除
 */
int kaguya_remove_card(player* p, int card_location, int card_index);

/**
 * 檢查對手是否超出指定射程
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param range 射程
 * @return 超出射程返回1，否則返回0
 */
int kaguya_is_target_out_of_range(game* g, int player_id, int target_id, int range);

/**
 * 將目標移動到與自己相鄰的位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 */
void kaguya_move_target_adjacent(game* g, int player_id, int target_id);

/**
 * 將目標向指定方向移動一格
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param direction 移動方向 (0:左, 1:右)
 */
void kaguya_move_target_direction(game* g, int target_id, int direction);

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int kaguya_draw_cards(player* p, int count);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int kaguya_apply_damage(player* target, int damage);

/**
 * 檢查輝夜姬是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int kaguya_can_use_skill(player* p, int skill_type);

/**
 * 處理輝夜姬的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void kaguya_end_turn_effect(game* g, int player_id);

/**
 * 處理輝夜姬的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int kaguya_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 獲取卡牌等級
 * @param card_id 卡牌ID
 * @return 卡牌等級
 */
int kaguya_get_card_level(int card_id);

/**
 * 執行輝夜姬的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_kaguya_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

// 新增的狀態轉換系統執行函數聲明
/**
 * 執行靈性本能技能
 */
bool kaguya_execute_spiritual_instinct(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行躁動血性技能
 */
bool kaguya_execute_restless_bloodlust(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行注定審判技能
 */
bool kaguya_execute_destined_judgment(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行移動技能1
 */
bool kaguya_execute_move_skill_1(game* g, uint8_t player_id, card_effect_result* result);

/**
 * 執行移動技能2
 */
bool kaguya_execute_move_skill_2(game* g, uint8_t player_id, card_effect_result* result);

/**
 * 執行移動技能3
 */
bool kaguya_execute_move_skill_3(game* g, uint8_t player_id, card_effect_result* result);

/**
 * 執行蛻變技能
 */
bool kaguya_execute_metamorphosis(game* g, uint8_t player_id, card_effect_result* result);

/**
 * 執行基本卡片效果
 */
bool kaguya_execute_basic_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result);

// 輝夜姬狀態轉換系統函數
/**
 * 檢查靈性本能條件（防禦比較）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 條件滿足返回true，否則返回false
 */
bool kaguya_check_spiritual_instinct_condition(game* g, int player_id, int target_id);

/**
 * 移動對手到自己旁邊（躁動血性用）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param direction 移動方向 (-1左, 1右)
 * @return 是否成功移動
 */
bool kaguya_move_opponent_nearby(game* g, int player_id, int target_id, int8_t direction);

/**
 * 觸發躁動血性持續效果
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 */
void kaguya_trigger_restless_bloodlust_effect(game* g, int player_id);

/**
 * 觸發注定審判持續效果
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 */
void kaguya_trigger_destined_judgment_effect(game* g, int player_id);

/**
 * 檢查注定審判反擊條件
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 可以反擊返回true，否則返回false
 */
bool kaguya_check_counter_attack_condition(game* g, int player_id);

/**
 * 處理注定審判反擊
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要使用的卡片索引
 * @return 造成的反擊傷害
 */
int kaguya_process_counter_attack(game* g, int player_id, int card_index);

/**
 * 輝夜姬回合開始檢查
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 */
void kaguya_turn_start_check(game* g, int player_id);

/**
 * 輝夜姬回合結束檢查
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 */
void kaguya_turn_end_check(game* g, int player_id);

/**
 * 驗證靈性本能使用條件
 * @param g 遊戲狀態指標
 * @return 條件滿足返回true，否則返回false
 */
bool validate_spiritual_instinct_conditions(game* g);

/**
 * 驗證反擊卡片選擇
 * @param g 遊戲狀態指標
 * @param input_data 輸入資料
 * @return 卡片有效返回true，否則返回false
 */
bool validate_kaguya_counter_attack_card(game* g, void* input_data);

#endif // KAGUYA_FUNCTIONS_H