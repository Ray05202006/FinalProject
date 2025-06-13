#ifndef KAGUYA_FUNCTIONS_H
#define KAGUYA_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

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

#endif // KAGUYA_FUNCTIONS_H