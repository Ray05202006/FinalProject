#ifndef SLEEPINGBEAUTY_FUNCTIONS_H
#define SLEEPINGBEAUTY_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 睡美人專屬函數聲明

/**
 * 初始化睡美人的覺醒系統
 * @param p 玩家指標
 */
void sleepingBeauty_init_awaken_system(player* p);

/**
 * 添加覺醒TOKEN
 * @param p 玩家指標
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int sleepingBeauty_add_awaken_tokens(player* p, int count);

/**
 * 消耗覺醒TOKEN
 * @param p 玩家指標
 * @param count 要消耗的TOKEN數量
 * @return 實際消耗的TOKEN數量
 */
int sleepingBeauty_spend_awaken_tokens(player* p, int count);

/**
 * 檢查當前覺醒狀態
 * @param p 玩家指標
 * @return 1為覺醒狀態，0為沉睡狀態
 */
int sleepingBeauty_is_awaken(player* p);

/**
 * 切換覺醒/沉睡狀態
 * @param p 玩家指標
 * @param awaken 1為覺醒，0為沉睡
 */
void sleepingBeauty_set_awaken_state(player* p, int awaken);

/**
 * 處理心靈震顫攻擊技能 (等級一)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param self_damage 選擇對自己造成的傷害
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_mind_tremor(game* g, int player_id, int target_id, int self_damage);

/**
 * 處理心靈之怒攻擊技能 (等級二)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param self_damage 選擇對自己造成的傷害
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_mind_fury(game* g, int player_id, int target_id, int self_damage);

/**
 * 處理心靈狂怒攻擊技能 (等級三)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param self_damage 選擇對自己造成的傷害
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_mind_rage(game* g, int player_id, int target_id, int self_damage);

/**
 * 處理爆裂之鎖防禦技能 (等級一)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_explosive_lock(game* g, int player_id);

/**
 * 處理爆裂之骨防禦技能 (等級二)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_explosive_bone(game* g, int player_id);

/**
 * 處理爆裂之魂防禦技能 (等級三)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_explosive_soul(game* g, int player_id);

/**
 * 處理黑暗碰觸移動技能 (等級一)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_dark_touch(game* g, int player_id, int target_id);

/**
 * 處理黑暗糾纏移動技能 (等級二)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_dark_entangle(game* g, int player_id, int target_id);

/**
 * 處理黑暗絞殺移動技能 (等級三)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 對目標造成的傷害值
 */
int sleepingBeauty_dark_strangle(game* g, int player_id, int target_id);

/**
 * 處理喚醒沉睡必殺技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_awaken_sleep(game* g, int player_id);

/**
 * 處理白日夢魘必殺技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 技能效果處理結果
 */
int sleepingBeauty_daymare(game* g, int player_id);

/**
 * 處理血脈重鑄必殺技能
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @return 恢復的生命值
 */
int sleepingBeauty_blood_reforge(game* g, int player_id);

/**
 * 處理放血療法蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param life_cost 選擇失去的生命值 (2/4/6)
 * @return 對應的基本牌等級 (1/2/3)
 */
int sleepingBeauty_bloodletting_therapy(game* g, int player_id, int life_cost);

/**
 * 處理血祭之禮蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage_dealt 造成的傷害
 * @return 是否成功從棄牌堆取回攻擊牌
 */
int sleepingBeauty_blood_sacrifice(game* g, int player_id, int damage_dealt);

/**
 * 處理精神屏障蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param skill_level 移動技能的等級
 * @return 獲得的防禦值
 */
int sleepingBeauty_mental_barrier(game* g, int player_id, int skill_level);

/**
 * 處理強制治療蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 恢復的生命值
 */
int sleepingBeauty_forced_healing(game* g, int player_id);

/**
 * 將對手向自己方向移動
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param distance 移動距離
 */
void sleepingBeauty_pull_target(game* g, int player_id, int target_id, int distance);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int sleepingBeauty_apply_damage(player* target, int damage);

/**
 * 檢查睡美人是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int sleepingBeauty_can_use_skill(player* p, int skill_type);

/**
 * 處理睡美人的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void sleepingBeauty_end_turn_effect(game* g, int player_id);

/**
 * 處理睡美人的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int sleepingBeauty_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 檢查睡美人是否可以使用放血療法
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 可以使用返回true，否則返回false
 */
bool sleepingBeauty_can_use_bloodletting_therapy(game* g, int player_id);

/**
 * 執行睡美人的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_sleeping_beauty_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

#endif // SLEEPINGBEAUTY_FUNCTIONS_H