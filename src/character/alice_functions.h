#ifndef ALICE_FUNCTIONS_H
#define ALICE_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 愛麗絲專屬函數聲明

/**
 * 初始化愛麗絲的身份系統
 * @param p 玩家指標
 */
void alice_init_identity_system(player* p);

/**
 * 設置愛麗絲的身份
 * @param p 玩家指標
 * @param identity 身份類型 (0:無 1:紅心皇后 2:瘋帽子 3:柴郡貓)
 * @return 設置成功返回1，否則返回0
 */
int alice_set_identity(player* p, int identity);

/**
 * 獲取愛麗絲的當前身份
 * @param p 玩家指標
 * @return 身份類型 (0:無 1:紅心皇后 2:瘋帽子 3:柴郡貓)
 */
int alice_get_identity(player* p);

/**
 * 檢查愛麗絲是否可以重啟回合
 * @param p 玩家指標
 * @return 可以重啟返回1，否則返回0
 */
int alice_can_restart_turn(player* p);

/**
 * 設置愛麗絲的重啟回合狀態
 * @param p 玩家指標
 * @param restart 重啟回合數值
 */
void alice_set_restart_turn(player* p, int restart);

/**
 * 增加基本牌強化效果
 * @param p 玩家指標
 * @param boost 強化數值
 */
void alice_add_basic_boost(player* p, int boost);

/**
 * 處理愛麗絲的攻擊技能（基於身份）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param skill_level 技能等級
 * @return 技能效果處理結果
 */
int alice_identity_attack(game* g, int player_id, int target_id, int skill_level);

/**
 * 處理愛麗絲的防禦技能（基於身份）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param skill_level 技能等級
 * @return 技能效果處理結果
 */
int alice_identity_defense(game* g, int player_id, int skill_level);

/**
 * 處理愛麗絲的移動技能（基於身份）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param skill_level 技能等級
 * @return 技能效果處理結果
 */
int alice_identity_move(game* g, int player_id, int target_id, int skill_level);

/**
 * 處理紅心皇后身份效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param skill_level 技能等級
 * @return 效果處理結果
 */
int alice_red_queen_effect(game* g, int player_id, int skill_level);

/**
 * 處理瘋帽子身份效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param skill_level 技能等級
 * @return 效果處理結果
 */
int alice_mad_hatter_effect(game* g, int player_id, int skill_level);

/**
 * 處理柴郡貓身份效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param skill_level 技能等級
 * @return 效果處理結果
 */
int alice_cheshire_cat_effect(game* g, int player_id, int skill_level);

/**
 * 處理愛麗絲的重啟回合機制
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 重啟效果處理結果
 */
int alice_restart_turn_effect(game* g, int player_id);

/**
 * 處理愛麗絲的必殺技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param ultimate_type 必殺技類型
 * @return 技能效果處理結果
 */
int alice_ultimate_skill(game* g, int player_id, int target_id, int ultimate_type);

/**
 * 處理愛麗絲的身份變換蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param new_identity 新身份
 * @return 變換效果處理結果
 */
int alice_identity_change_metamorphosis(game* g, int player_id, int new_identity);

/**
 * 處理愛麗絲的基本牌強化蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param boost_amount 強化數量
 * @return 強化效果處理結果
 */
int alice_basic_boost_metamorphosis(game* g, int player_id, int boost_amount);

/**
 * 處理愛麗絲的特殊抽牌效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param draw_count 抽牌數量
 * @return 實際抽到的牌數
 */
int alice_special_draw(game* g, int player_id, int draw_count);

/**
 * 處理愛麗絲的手牌置換效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param cards_to_discard 要棄置的牌數
 * @param cards_to_draw 要抽取的牌數
 * @return 置換效果處理結果
 */
int alice_hand_swap_effect(game* g, int player_id, int cards_to_discard, int cards_to_draw);

/**
 * 處理愛麗絲的位置交換效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 交換效果處理結果
 */
int alice_position_swap(game* g, int player_id, int target_id);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int alice_apply_damage(player* target, int damage);

/**
 * 檢查愛麗絲是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int alice_can_use_skill(player* p, int skill_type);

/**
 * 處理愛麗絲的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void alice_end_turn_effect(game* g, int player_id);

/**
 * 處理愛麗絲的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int alice_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

// 輔助函數聲明

/**
 * 移動並檢查是否穿過對手
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param distance 移動距離
 * @param direction 移動方向 (0:左 1:右)
 * @return 是否穿過對手
 */
int alice_move_and_check_pass(game* g, int player_id, int target_id, int distance, int direction);

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int alice_draw_cards(player* p, int count);

/**
 * 檢查卡牌是否為基本牌
 * @param card_id 卡牌ID
 * @return 是基本牌返回1，否則返回0
 */
int alice_is_basic_card(int card_id);

/**
 * 執行愛麗絲的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_alice_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

#endif // ALICE_FUNCTIONS_H