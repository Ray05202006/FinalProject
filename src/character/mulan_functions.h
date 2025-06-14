#ifndef MULAN_FUNCTIONS_H
#define MULAN_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 花木蘭專屬函數聲明

/**
 * 初始化花木蘭的氣TOKEN系統
 * @param p 玩家指標
 */
void mulan_init_ki_system(player* p);

/**
 * 添加氣TOKEN
 * @param p 玩家指標
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int mulan_add_ki_tokens(player* p, int count);

/**
 * 消耗氣TOKEN
 * @param p 玩家指標
 * @param count 要消耗的TOKEN數量
 * @return 實際消耗的TOKEN數量
 */
int mulan_spend_ki_tokens(player* p, int count);

/**
 * 獲取當前氣TOKEN數量
 * @param p 玩家指標
 * @return 氣TOKEN數量
 */
int mulan_get_ki_count(player* p);

/**
 * 設置額外抽牌標記
 * @param p 玩家指標
 * @param extra_draw 額外抽牌數量
 */
void mulan_set_extra_draw(player* p, int extra_draw);

/**
 * 設置額外卡牌標記
 * @param p 玩家指標
 * @param extra_card 額外卡牌數量
 */
void mulan_set_extra_card(player* p, int extra_card);

/**
 * 處理花木蘭的攻擊技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param skill_level 技能等級
 * @return 造成的傷害值
 */
int mulan_attack_skill(game* g, int player_id, int target_id, int skill_level);

/**
 * 處理花木蘭的防禦技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param skill_level 技能等級
 * @return 獲得的防禦值
 */
int mulan_defense_skill(game* g, int player_id, int skill_level);

/**
 * 處理花木蘭的移動技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param skill_level 技能等級
 * @return 移動距離
 */
int mulan_move_skill(game* g, int player_id, int skill_level);

/**
 * 處理花木蘭的必殺技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param ultimate_type 必殺技類型
 * @return 技能效果處理結果
 */
int mulan_ultimate_skill(game* g, int player_id, int target_id, int ultimate_type);

/**
 * 通過棄置防禦或通用牌獲得氣TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要棄置的卡牌索引
 * @return 獲得的氣TOKEN數量
 */
int mulan_get_ki_by_discarding(game* g, int player_id, int card_index);

/**
 * 使用氣TOKEN增強攻擊
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param ki_amount 要使用的氣TOKEN數量
 * @return 增強的攻擊力
 */
int mulan_use_ki_for_attack(game* g, int player_id, int ki_amount);

/**
 * 使用氣TOKEN抽牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param ki_amount 要使用的氣TOKEN數量
 * @return 抽到的牌數
 */
int mulan_use_ki_for_draw(game* g, int player_id, int ki_amount);

/**
 * 使用氣TOKEN增強移動
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param ki_amount 要使用的氣TOKEN數量
 * @return 增強的移動力
 */
int mulan_use_ki_for_move(game* g, int player_id, int ki_amount);

/**
 * 處理花木蘭的棄一抽一效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_index 要棄置的卡牌索引
 * @return 是否成功執行
 */
int mulan_drop_one_draw_one(game* g, int player_id, int card_index);

/**
 * 處理花木蘭的蛻變效果：氣功修煉
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 蛻變效果處理結果
 */
int mulan_ki_cultivation_metamorphosis(game* g, int player_id);

/**
 * 處理花木蘭的蛻變效果：武學精進
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 蛻變效果處理結果
 */
int mulan_martial_advancement_metamorphosis(game* g, int player_id);

/**
 * 處理花木蘭的蛻變效果：軍事戰略
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 蛻變效果處理結果
 */
int mulan_military_strategy_metamorphosis(game* g, int player_id);

/**
 * 處理花木蘭的額外抽牌效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 實際抽到的牌數
 */
int mulan_process_extra_draw(game* g, int player_id);

/**
 * 檢查是否可以棄置卡牌獲得氣TOKEN
 * @param p 玩家指標
 * @param card_index 卡牌索引
 * @return 可以棄置返回1，否則返回0
 */
int mulan_can_discard_for_ki(player* p, int card_index);

/**
 * 檢查卡牌是否為防禦牌或通用牌
 * @param card_id 卡牌ID
 * @return 是防禦或通用牌返回1，否則返回0
 */
int mulan_is_defense_or_general_card(int card_id);

/**
 * 檢查花木蘭是否可以進行防禦反擊（受到傷害時棄置防禦/一般牌來減傷和獲得氣TOKEN）
 * @param p 花木蘭玩家指標
 * @return 可以進行防禦反擊返回1，否則返回0
 */
int mulan_can_defensive_counter(player* p);

/**
 * 處理花木蘭的防禦反擊傷害處理邏輯
 * @param g 遊戲狀態指標
 * @param target_player_id 受到傷害的花木蘭玩家ID
 * @param damage 原始傷害值
 * @return -1表示需要玩家選擇，>=0表示處理後的傷害值
 */
int mulan_apply_damage_with_defensive_counter_check(game* g, uint8_t target_player_id, int damage);

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int mulan_draw_cards(player* p, int count);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int mulan_apply_damage(player* target, int damage);

/**
 * 檢查花木蘭是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int mulan_can_use_skill(player* p, int skill_type);

/**
 * 處理花木蘭的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void mulan_end_turn_effect(game* g, int player_id);

/**
 * 處理花木蘭的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int mulan_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 檢查玩家是否在邊緣位置
 * @param p 玩家指標
 * @return 在邊緣返回1，否則返回0
 */
int mulan_is_at_edge(player* p);

/**
 * 將目標移動到攻擊者相鄰位置
 * @param g 遊戲狀態指標
 * @param player_id 攻擊者ID
 * @param target_id 目標ID
 */
void mulan_move_target_adjacent(game* g, int player_id, int target_id);

/**
 * 擊退目標指定距離
 * @param g 遊戲狀態指標
 * @param target_id 目標ID
 * @param distance 擊退距離
 */
void mulan_knockback_target(game* g, int target_id, int distance);

/**
 * 將攻擊者移動到目標相鄰位置
 * @param g 遊戲狀態指標
 * @param player_id 攻擊者ID
 * @param target_id 目標ID
 */
void mulan_move_adjacent_to_target(game* g, int player_id, int target_id);

/**
 * 從手牌隨機棄置一張卡牌
 * @param p 玩家指標
 */
void mulan_discard_random_card_from_hand(player* p);

/**
 * 獲取卡牌等級
 * @param card_id 卡牌ID
 * @return 卡牌等級
 */
int mulan_get_card_level(int card_id);

/**
 * 執行花木蘭的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_mulan_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

#endif // MULAN_FUNCTIONS_H