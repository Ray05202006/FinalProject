#ifndef MERMAID_FUNCTIONS_H
#define MERMAID_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 美人魚專屬函數聲明

/**
 * 初始化美人魚的觸手系統
 * @param p 玩家指標
 */
void mermaid_init_tentacle_system(player* p);

/**
 * 在指定位置放置觸手
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param x 位置X坐標
 * @param y 位置Y坐標
 * @return 成功返回1，失敗返回0
 */
int mermaid_place_tentacle(game* g, int player_id, int x, int y);

/**
 * 移動觸手到指定位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 成功返回1，失敗返回0
 */
int mermaid_move_tentacle(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y);

/**
 * 檢查指定位置是否有觸手
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param x 位置X坐標
 * @param y 位置Y坐標
 * @return 有觸手返回觸手數量，沒有返回0
 */
int mermaid_check_tentacle_at_position(game* g, int player_id, int x, int y);

/**
 * 檢查對手是否位於觸手位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 位於觸手位置返回1，否則返回0
 */
int mermaid_is_target_on_tentacle(game* g, int player_id, int target_id);

/**
 * 檢查自己是否位於觸手位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 位於觸手位置返回1，否則返回0
 */
int mermaid_is_self_on_tentacle(game* g, int player_id);

/**
 * 處理海妖的召喚攻擊技能 (等級一)
 * 射程1 傷害1+O，如果對手位於觸手格子傷害+1，如果你位於觸手格子能量+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mermaid_siren_call(game* g, int player_id, int target_id);

/**
 * 處理海妖的歌聲攻擊技能 (等級二)
 * 射程2 傷害2+O，如果對手位於觸手格子傷害+2，如果你位於觸手格子能量+2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mermaid_siren_song(game* g, int player_id, int target_id);

/**
 * 處理海妖的尖嘯攻擊技能 (等級三)
 * 射程3 傷害3+O，如果對手位於觸手格子傷害+3，如果你位於觸手格子能量+3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int mermaid_siren_scream(game* g, int player_id, int target_id);

/**
 * 處理洶湧之怒防禦技能 (等級一)
 * 如果對手位於觸手格子，對他造成O點傷害，你可以將自己放置到一個觸手格子並獲得防禦1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_to_tentacle 是否選擇移動到觸手位置
 * @param tentacle_x 目標觸手X坐標
 * @param tentacle_y 目標觸手Y坐標
 * @return 獲得的防禦值
 */
int mermaid_surging_fury(game* g, int player_id, int target_id, int move_to_tentacle, int tentacle_x, int tentacle_y);

/**
 * 處理噴薄之怒防禦技能 (等級二)
 * 如果對手位於觸手格子，對他造成O點傷害，你可以將自己放置到一個觸手格子並獲得防禦2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_to_tentacle 是否選擇移動到觸手位置
 * @param tentacle_x 目標觸手X坐標
 * @param tentacle_y 目標觸手Y坐標
 * @return 獲得的防禦值
 */
int mermaid_erupting_fury(game* g, int player_id, int target_id, int move_to_tentacle, int tentacle_x, int tentacle_y);

/**
 * 處理復仇之怒防禦技能 (等級三)
 * 如果對手位於觸手格子，對他造成O點傷害，你可以將自己放置到一個觸手格子並獲得防禦3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param move_to_tentacle 是否選擇移動到觸手位置
 * @param tentacle_x 目標觸手X坐標
 * @param tentacle_y 目標觸手Y坐標
 * @return 獲得的防禦值
 */
int mermaid_vengeful_fury(game* g, int player_id, int target_id, int move_to_tentacle, int tentacle_x, int tentacle_y);

/**
 * 處理深淵的蠶食移動技能 (等級一)
 * 選擇一個觸手並將他移動至多O格，之後如果你位於觸手格子則抽取1張牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 抽到的牌數
 */
int mermaid_abyss_erosion(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y);

/**
 * 處理深淵的入侵移動技能 (等級二)
 * 選擇一個觸手並將他移動至多O格，之後如果你位於觸手格子則抽取2張牌
 * 如果對手位於觸手格子，則他必須捨棄1張手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 抽到的牌數
 */
int mermaid_abyss_invasion(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y);

/**
 * 處理深淵的征服移動技能 (等級三)
 * 選擇一個觸手並將他移動至多O格，之後如果你位於觸手格子則抽取3張牌
 * 如果對手位於觸手格子，則他必須捨棄2張手牌
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 抽到的牌數
 */
int mermaid_abyss_conquest(game* g, int player_id, int tentacle_index, int distance, int target_x, int target_y);

/**
 * 處理人魚復興必殺技能
 * 你的生命值上限減少至18，在你的回合結束時，恢復2點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mermaid_mermaid_revival(game* g, int player_id);

/**
 * 處理遠古甦醒必殺技能
 * 將戰鬥軌道上當前所有觸手移到你的位置上
 * 對手每次對你造成的傷害-X，X等於你角色卡上觸手的數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mermaid_ancient_awakening(game* g, int player_id);

/**
 * 處理淨化之潮必殺技能
 * 當一個觸手因任何原因進入到對手的格子時，對手失去1點生命
 * 當對手因任何原因進入到一個觸手所在的格子時，他失去X點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int mermaid_purifying_tide(game* g, int player_id);

/**
 * 處理暴風之蝕蛻變效果
 * 對手位於一個觸手所在的格子時，你可以忽略射程1的限制對他使用攻擊行動
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 是否可以忽略射程限制
 */
int mermaid_storm_erosion_metamorphosis(game* g, int player_id, int target_id);

/**
 * 處理暗潮湧動蛻變效果
 * 立即獲得一個新的觸手並將他放置到你所在的戰鬥軌道的任意格子
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param x 放置位置X坐標
 * @param y 放置位置Y坐標
 * @return 蛻變效果處理結果
 */
int mermaid_dark_tide_metamorphosis(game* g, int player_id, int x, int y);

/**
 * 處理神秘共鳴蛻變效果
 * 當你位於一個觸手所在的格子時，對手每次對你造成的傷害-1
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param incoming_damage 即將受到的傷害
 * @return 減少的傷害值
 */
int mermaid_mysterious_resonance_metamorphosis(game* g, int player_id, int incoming_damage);

/**
 * 處理海的女兒蛻變效果
 * 在使用一個移動行動之後，你可以選擇一個觸手將他移動至多X格
 * X為該次移動行動的O的一半（向下取整）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param move_value 移動行動的O值
 * @param tentacle_index 觸手索引
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 蛻變效果處理結果
 */
int mermaid_daughter_of_sea_metamorphosis(game* g, int player_id, int move_value, int tentacle_index, int target_x, int target_y);

/**
 * 通過棄置移動牌移動觸手（特殊規則）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要棄置的卡牌索引
 * @param tentacle_index 觸手索引
 * @param distance 移動距離
 * @param target_x 目標X坐標
 * @param target_y 目標Y坐標
 * @return 是否成功移動
 */
int mermaid_discard_move_tentacle(game* g, int player_id, int card_index, int tentacle_index, int distance, int target_x, int target_y);

/**
 * 獲取玩家的觸手數量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 觸手數量
 */
int mermaid_get_tentacle_count(game* g, int player_id);

/**
 * 移動到觸手位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param tentacle_x 觸手X坐標
 * @param tentacle_y 觸手Y坐標
 * @return 是否成功移動
 */
int mermaid_move_to_tentacle(game* g, int player_id, int tentacle_x, int tentacle_y);

/**
 * 強制對手棄牌
 * @param target 目標玩家指標
 * @param card_count 棄牌數量
 */
void mermaid_force_discard(player* target, int card_count);

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int mermaid_draw_cards(player* p, int count);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int mermaid_apply_damage(player* target, int damage);

/**
 * 檢查美人魚是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int mermaid_can_use_skill(player* p, int skill_type);

/**
 * 處理美人魚的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void mermaid_end_turn_effect(game* g, int player_id);

/**
 * 處理美人魚的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int mermaid_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 檢查卡牌是否為移動牌或通用牌
 * @param card_id 卡牌ID
 * @return 是移動牌或通用牌返回1，否則返回0
 */
int mermaid_is_move_or_general_card(int card_id);

/**
 * 執行美人魚的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

/**
 * 執行美人魚攻擊技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_attack_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行美人魚防禦技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_defense_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行美人魚移動技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_move_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行美人魚特殊技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 技能卡ID
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_special_skill(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result);

/**
 * 執行美人魚蛻變技能
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 蛻變卡ID
 * @param target_id 目標玩家ID
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mermaid_metamorphosis(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, card_effect_result* result);

#endif // MERMAID_FUNCTIONS_H