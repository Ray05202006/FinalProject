#ifndef DOROTHY_FUNCTIONS_H
#define DOROTHY_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 桃樂絲專屬函數聲明

/**
 * 初始化桃樂絲的連擊TOKEN系統
 * @param p 玩家指標
 */
void dorothy_init_combo_system(player* p);

/**
 * 添加連擊TOKEN
 * @param p 玩家指標
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int dorothy_add_combo_tokens(player* p, int count);

/**
 * 花費連擊TOKEN
 * @param p 玩家指標
 * @param count 要花費的TOKEN數量
 * @return 實際花費的TOKEN數量
 */
int dorothy_spend_combo_tokens(player* p, int count);

/**
 * 獲取當前連擊TOKEN數量
 * @param p 玩家指標
 * @return 連擊TOKEN數量
 */
int dorothy_get_combo_count(player* p);

/**
 * 檢查是否可以完成連擊
 * @param previous_damage 前一個攻擊的傷害
 * @param current_damage 當前攻擊的傷害
 * @return 可以連擊返回1，否則返回0
 */
int dorothy_can_combo(int previous_damage, int current_damage);

/**
 * 處理目標確認攻擊技能 (等級一)
 * 射程1 傷害1+O，將對手擊退O格，如果對手位於戰鬥軌道邊緣而無法後退獲得傷害+X，X為無法後退的格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_target_confirm(game* g, int player_id, int target_id);

/**
 * 處理目標鎖定攻擊技能 (等級二)
 * 射程1 傷害2+O，將對手擊退O格，如果對手位於戰鬥軌道邊緣而無法後退獲得傷害+X，X為無法後退的格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_target_lock(game* g, int player_id, int target_id);

/**
 * 處理目標清除攻擊技能 (等級三)
 * 射程1 傷害3+O，將對手擊退O格，如果對手位於戰鬥軌道邊緣而無法後退獲得傷害+X，X為無法後退的格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_target_eliminate(game* g, int player_id, int target_id);

/**
 * 處理思想刺探防禦技能 (等級一)
 * 射程6 傷害O，你可以從手牌中棄掉至多1張基本牌，抽取X+1張牌，X為你棄掉的卡牌數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_discard 要棄掉的基本牌數量
 * @return 抽到的牌數
 */
int dorothy_mind_probe(game* g, int player_id, int target_id, int cards_to_discard);

/**
 * 處理深度搜索防禦技能 (等級二)
 * 射程7 傷害O，你可以從手牌中棄掉至多2張基本牌，抽取X+1張牌，X為你棄掉的卡牌數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_discard 要棄掉的基本牌數量
 * @return 抽到的牌數
 */
int dorothy_deep_search(game* g, int player_id, int target_id, int cards_to_discard);

/**
 * 處理讀取完畢防禦技能 (等級三)
 * 射程8 傷害O，你可以從手牌中棄掉至多3張基本牌，抽取X+1張牌，X為你棄掉的卡牌數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_discard 要棄掉的基本牌數量
 * @return 抽到的牌數
 */
int dorothy_read_complete(game* g, int player_id, int target_id, int cards_to_discard);

/**
 * 處理發現敵蹤移動技能 (等級一)
 * 射程1+O 傷害X+1，X等於你與對手之間格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_discover_enemy(game* g, int player_id, int target_id);

/**
 * 處理進入視野移動技能 (等級二)
 * 射程2+O 傷害X+1，X等於你與對手之間格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_enter_sight(game* g, int player_id, int target_id);

/**
 * 處理使命終結移動技能 (等級三)
 * 射程3+O 傷害X+1，X等於你與對手之間格子數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int dorothy_mission_end(game* g, int player_id, int target_id);

/**
 * 處理獅子必殺技能
 * 射程1，花費X個連擊TOKEN，獲得傷害X並獲得X點能量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_spend 要花費的連擊TOKEN數量
 * @return 造成的傷害值
 */
int dorothy_lion(game* g, int player_id, int target_id, int tokens_to_spend);

/**
 * 處理鐵皮人必殺技能
 * 花費X個連擊TOKEN，恢復X點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tokens_to_spend 要花費的連擊TOKEN數量
 * @return 恢復的生命值
 */
int dorothy_tin_man(game* g, int player_id, int tokens_to_spend);

/**
 * 處理稻草人必殺技能
 * 花費X個連擊TOKEN，抽取X/2張牌（向上取整）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param tokens_to_spend 要花費的連擊TOKEN數量
 * @return 抽到的牌數
 */
int dorothy_scarecrow(game* g, int player_id, int tokens_to_spend);

/**
 * 處理殺戮指令蛻變效果
 * 在你使用一個攻擊行動後如果你立即使用另一個攻擊行動並造成傷害大於前一個，完成一次連擊並獲得一個連擊TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param previous_damage 前一個攻擊的傷害
 * @param current_damage 當前攻擊的傷害
 * @return 是否成功連擊
 */
int dorothy_kill_command_metamorphosis(game* g, int player_id, int previous_damage, int current_damage);

/**
 * 處理超越機器蛻變效果
 * 每當你完成一次連擊，如果後一個技能的等級高於前一個，額外獲得1個連擊TOKEN（可以與其他蛻變牌效果累積）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param previous_level 前一個技能等級
 * @param current_level 當前技能等級
 * @return 額外獲得的連擊TOKEN數量
 */
int dorothy_beyond_machine_metamorphosis(game* g, int player_id, int previous_level, int current_level);

/**
 * 處理獲准極刑蛻變效果
 * 在你使用任意一個技能之後，你可以從手牌棄掉任意數量的移動牌（或通用牌），將對手移動至多X格，X為你棄掉的所有卡牌O之和（不會打破連擊狀態）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param card_indices 要棄掉的卡牌索引陣列
 * @param card_count 要棄掉的卡牌數量
 * @param direction 移動方向
 * @return 移動的總距離
 */
int dorothy_authorized_execution_metamorphosis(game* g, int player_id, int target_id, int* card_indices, int card_count, int direction);

/**
 * 處理無所遁形蛻變效果
 * 每當你完成一次連擊，額外獲得1個連擊TOKEN（可以與其他蛻變牌效果累積）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 額外獲得的連擊TOKEN數量
 */
int dorothy_nowhere_to_hide_metamorphosis(game* g, int player_id);

/**
 * 處理桃樂絲的特殊連擊規則
 * 在你使用一個技能後可以立即使用另一個技能並且只打出技能牌而不為他打出基本牌（視為打出一張Lv0的基本牌）完成一次連擊並獲得一個連擊TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 是否成功連擊
 */
int dorothy_special_combo_rule(game* g, int player_id);

/**
 * 計算兩個位置之間的距離
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 距離
 */
int dorothy_calculate_distance(game* g, int player_id, int target_id);

/**
 * 計算擊退時無法後退的格子數
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param knockback_distance 擊退距離
 * @return 無法後退的格子數
 */
int dorothy_calculate_blocked_knockback(game* g, int target_id, int knockback_distance);

/**
 * 擊退目標
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param distance 擊退距離
 * @return 實際擊退的距離
 */
int dorothy_knockback_target(game* g, int target_id, int distance);

/**
 * 移動目標
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param distance 移動距離
 * @param direction 移動方向
 * @return 實際移動的距離
 */
int dorothy_move_target(game* g, int target_id, int distance, int direction);

/**
 * 檢查卡牌是否為基本牌
 * @param card_id 卡牌ID
 * @return 是基本牌返回1，否則返回0
 */
int dorothy_is_basic_card(int card_id);

/**
 * 檢查卡牌是否為移動牌或通用牌
 * @param card_id 卡牌ID
 * @return 是移動牌或通用牌返回1，否則返回0
 */
int dorothy_is_move_or_general_card(int card_id);

/**
 * 獲取卡牌的O值
 * @param card_id 卡牌ID
 * @return 卡牌的O值
 */
int dorothy_get_card_o_value(int card_id);

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int dorothy_draw_cards(player* p, int count);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int dorothy_apply_damage(player* target, int damage);

/**
 * 檢查桃樂絲是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int dorothy_can_use_skill(player* p, int skill_type);

/**
 * 處理桃樂絲的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void dorothy_end_turn_effect(game* g, int player_id);

/**
 * 處理桃樂絲的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int dorothy_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 執行桃樂絲的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_dorothy_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

#endif // DOROTHY_FUNCTIONS_H