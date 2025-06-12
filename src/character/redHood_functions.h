#ifndef REDHOOD_FUNCTIONS_H
#define REDHOOD_FUNCTIONS_H

#include "../../API/architecture.h"

// 小紅帽專屬函數聲明

/**
 * 初始化小紅帽的救援卡系統
 * @param p 玩家指標
 */
void redHood_init_save_cards(player* p);

/**
 * 檢查救援卡槽是否有空位
 * @param p 玩家指標
 * @return 返回可用的救援卡槽索引，-1表示無空位
 */
int redHood_get_available_save_slot(player* p);

/**
 * 將卡牌保存到救援卡槽
 * @param p 玩家指標
 * @param card_id 要保存的卡牌ID
 * @return 成功返回1，失敗返回0
 */
int redHood_save_card(player* p, int32_t card_id);

/**
 * 從救援卡槽取出卡牌
 * @param p 玩家指標
 * @param slot_index 救援卡槽索引 (0-2)
 * @return 返回卡牌ID，0表示該槽位為空
 */
int32_t redHood_retrieve_save_card(player* p, int slot_index);

/**
 * 檢查救援卡槽中是否有特定卡牌
 * @param p 玩家指標
 * @param card_id 要檢查的卡牌ID
 * @return 返回卡牌所在槽位索引，-1表示未找到
 */
int redHood_find_save_card(player* p, int32_t card_id);

/**
 * 處理小紅帽的射擊技能效果
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param card_id 使用的卡牌ID
 * @return 技能效果處理結果
 */
int redHood_shooting_skill(game* g, int player_id, int target_id, int32_t card_id);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int redHood_apply_damage(player* target, int damage);

/**
 * 處理小紅帽的連續射擊技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 技能效果處理結果
 */
int redHood_rapid_fire(game* g, int player_id, int target_id);

/**
 * 處理小紅帽的救援技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 被救援的玩家ID
 * @return 技能效果處理結果
 */
int redHood_rescue_skill(game* g, int player_id, int target_id);

/**
 * 處理小紅帽的移動技能
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param direction 移動方向 (0:左, 1:右)
 * @param distance 移動距離
 * @return 移動結果
 */
int redHood_move_skill(game* g, int player_id, int direction, int distance);

/**
 * 檢查小紅帽是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int redHood_can_use_skill(player* p, int skill_type);

/**
 * 處理小紅帽的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void redHood_end_turn_effect(game* g, int player_id);

/**
 * 處理小紅帽的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int redHood_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

#endif // REDHOOD_FUNCTIONS_H