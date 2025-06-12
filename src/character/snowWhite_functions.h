#ifndef SNOWWHITE_FUNCTIONS_H
#define SNOWWHITE_FUNCTIONS_H

#include "../../API/architecture.h"

// 白雪公主專屬函數聲明

/**
 * 初始化白雪公主的毒藥系統
 * @param p 玩家指標
 */
void snowWhite_init_poison_system(player* p);

/**
 * 添加毒藥提醒到向量中
 * @param p 玩家指標
 * @param poison_id 毒藥ID
 * @return 成功返回1，失敗返回0
 */
int snowWhite_add_poison_remind(player* p, int32_t poison_id);

/**
 * 移除毒藥提醒
 * @param p 玩家指標
 * @param index 毒藥提醒索引
 * @return 成功返回1，失敗返回0
 */
int snowWhite_remove_poison_remind(player* p, int index);

/**
 * 檢查毒藥提醒列表
 * @param p 玩家指標
 * @return 毒藥提醒數量
 */
int snowWhite_get_poison_remind_count(player* p);

/**
 * 處理白雪公主的毒藥攻擊技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param poison_power 毒藥威力
 * @return 技能效果處理結果
 */
int snowWhite_poison_attack(game* g, int player_id, int target_id, int poison_power);

/**
 * 處理白雪公主的水晶防禦技能
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param defense_amount 防禦值
 * @return 技能效果處理結果
 */
int snowWhite_crystal_defense(game* g, int player_id, int defense_amount);

/**
 * 處理白雪公主的水晶治療技能
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param heal_amount 治療量
 * @return 技能效果處理結果
 */
int snowWhite_crystal_heal(game* g, int player_id, int heal_amount);

/**
 * 處理毒藥卡牌的放置效果
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param poison_count 毒藥數量
 * @return 放置的毒藥數量
 */
int snowWhite_place_poison_cards(game* g, int player_id, int target_id, int poison_count);

/**
 * 檢查目標的毒藥狀態
 * @param target 目標玩家指標
 * @return 目標身上的毒藥數量
 */
int snowWhite_check_poison_status(player* target);

/**
 * 處理毒藥的持續傷害效果
 * @param game 遊戲狀態指標
 * @param player_id 受到毒藥傷害的玩家ID
 * @return 造成的傷害值
 */
int snowWhite_poison_damage_over_time(game* g, int player_id);

/**
 * 處理白雪公主的毒藥淨化技能
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID（可以是自己或盟友）
 * @return 淨化的毒藥數量
 */
int snowWhite_purify_poison(game* g, int player_id, int target_id);

/**
 * 處理白雪公主的毒藥爆發技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 爆發傷害值
 */
int snowWhite_poison_burst(game* g, int player_id, int target_id);

/**
 * 檢查白雪公主是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int snowWhite_can_use_skill(player* p, int skill_type);

/**
 * 處理白雪公主的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void snowWhite_end_turn_effect(game* g, int player_id);

/**
 * 處理白雪公主的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int snowWhite_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 處理毒藥卡片的洗入牌組效果
 * @param game 遊戲狀態指標
 * @param target_id 目標玩家ID
 * @param poison_count 毒藥數量
 * @return 實際洗入的毒藥數量
 */
int snowWhite_shuffle_poison_to_deck(game* g, int target_id, int poison_count);

#endif // SNOWWHITE_FUNCTIONS_H