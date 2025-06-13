#ifndef MATCHGIRL_FUNCTIONS_H
#define MATCHGIRL_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 火柴女孩專屬函數聲明

/**
 * 初始化火柴女孩的火柴系統
 * @param p 玩家指標
 */
void matchGirl_init_match_system(player* p);

/**
 * 從火柴牌庫放置火柴到對手牌庫頂
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param match_count 火柴數量
 * @return 實際放置的火柴數量
 */
int matchGirl_place_matches_to_target_deck(game* g, int player_id, int target_id, int match_count);

/**
 * 從對手棄牌堆將火柴放回火柴牌庫
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 實際回收的火柴數量
 */
int matchGirl_return_matches_from_graveyard(game* g, int player_id, int target_id, int max_matches);

/**
 * 處理虛幻的願望攻擊技能 (等級一)
 * 射程1 傷害1+O，你可以花費能量強化此傷害，每花費三點能量傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param energy_spent 花費的能量
 * @return 造成的傷害值
 */
int matchGirl_illusory_wish(game* g, int player_id, int target_id, int energy_spent);

/**
 * 處理隱密的期望攻擊技能 (等級二)
 * 射程1 傷害2+O，你可以花費能量強化此傷害，每花費三點能量傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param energy_spent 花費的能量
 * @return 造成的傷害值
 */
int matchGirl_secret_expectation(game* g, int player_id, int target_id, int energy_spent);

/**
 * 處理無厭的奢望攻擊技能 (等級三)
 * 射程1 傷害3+O，你可以花費能量強化此傷害，每花費三點能量傷害+1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param energy_spent 花費的能量
 * @return 造成的傷害值
 */
int matchGirl_endless_desire(game* g, int player_id, int target_id, int energy_spent);

/**
 * 處理惡魔的祭品防禦技能 (等級一)
 * 防禦1，可以失去X點生命來抽取X張牌，X至多為1
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param life_spent 要失去的生命值
 * @return 獲得的防禦值
 */
int matchGirl_demon_sacrifice(game* g, int player_id, int life_spent);

/**
 * 處理惡魔的賭注防禦技能 (等級二)
 * 防禦1，可以失去X點生命來抽取X張牌，X至多為2
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param life_spent 要失去的生命值
 * @return 獲得的防禦值
 */
int matchGirl_demon_gamble(game* g, int player_id, int life_spent);

/**
 * 處理惡魔的契約防禦技能 (等級三)
 * 防禦1，可以失去X點生命來抽取X張牌，X至多為3
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param life_spent 要失去的生命值
 * @return 獲得的防禦值
 */
int matchGirl_demon_contract(game* g, int player_id, int life_spent);

/**
 * 處理失重的靈魂移動技能 (等級一)
 * 射程1 傷害1，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得1點能量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 造成的傷害值
 */
int matchGirl_weightless_soul(game* g, int player_id, int target_id, int max_matches);

/**
 * 處理虧欠的靈魂移動技能 (等級二)
 * 射程2 傷害2，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得2點能量，恢復1點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 造成的傷害值
 */
int matchGirl_indebted_soul(game* g, int player_id, int target_id, int max_matches);

/**
 * 處理殘破的靈魂移動技能 (等級三)
 * 射程3 傷害3，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得3點能量，恢復2點生命
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param max_matches 最多回收的火柴數量
 * @return 造成的傷害值
 */
int matchGirl_broken_soul(game* g, int player_id, int target_id, int max_matches);

/**
 * 處理地獄烈焰必殺技能
 * 射程1 傷害X，X為你當前擁有的能量數的一半（向上取整）
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int matchGirl_hell_flame(game* g, int player_id, int target_id);

/**
 * 處理厄運降臨必殺技能
 * 射程3，棄掉對手牌庫頂部6張牌，每有一張火柴造成一點傷害
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int matchGirl_doom_descent(game* g, int player_id, int target_id);

/**
 * 處理貪婪詛咒必殺技能
 * 將火柴牌庫至多三張火柴放至對手牌庫頂
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 放置的火柴數量
 */
int matchGirl_greed_curse(game* g, int player_id, int target_id);

/**
 * 處理痛苦的儀式蛻變效果
 * 當你使用攻擊行動或是攻擊技能時，可以從對手棄牌堆將至多一張火柴放回火柴牌庫，該次傷害+2
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 增加的傷害值
 */
int matchGirl_painful_ritual_metamorphosis(game* g, int player_id, int target_id);

/**
 * 處理放縱的渴望蛻變效果
 * 當你使用一個防禦技能時，可以從對手棄牌堆將至多1張火柴放回火柴牌庫來額外抽一張牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 是否成功執行
 */
int matchGirl_indulgent_desire_metamorphosis(game* g, int player_id, int target_id);

/**
 * 處理魔鬼的凝視蛻變效果
 * 在你的生命因承受傷害而減少後（非失去生命），可以從對手棄牌堆將至多1張火柴放回火柴牌庫，向任意方向移動一格（並非移動行動）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param direction 移動方向 (0:左, 1:右)
 * @return 是否成功執行
 */
int matchGirl_devil_gaze_metamorphosis(game* g, int player_id, int target_id, int direction);

/**
 * 處理火焰的捉弄蛻變效果
 * 當對手使用一張火柴牌時額外獲得一點能量（可與其他蛻變牌累積），火柴牌不能作為攻擊牌使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_flame_trickery_metamorphosis(game* g, int player_id);

/**
 * 處理欲望的捉弄蛻變效果
 * 當對手使用一張火柴牌時額外獲得一點能量（可與其他蛻變牌累積），火柴牌不能作為防禦牌使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_desire_trickery_metamorphosis(game* g, int player_id);

/**
 * 處理命運的捉弄蛻變效果
 * 當對手使用一張火柴牌時額外獲得一點能量（可與其他蛻變牌累積），火柴牌不能作為移動牌使用
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_fate_trickery_metamorphosis(game* g, int player_id);

/**
 * 處理火柴女孩的特殊放置火柴規則
 * 每次自己行動回合限一次，如果對手位於相鄰的格子，可以將火柴牌從火柴牌庫放置到對手牌庫頂
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 是否成功放置火柴
 */
int matchGirl_special_place_match_rule(game* g, int player_id, int target_id);

/**
 * 處理對手使用火柴牌的效果
 * 當對手使用一張火柴牌（包含捨棄）你獲得一點能量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 獲得的能量
 */
int matchGirl_opponent_uses_match(game* g, int player_id);

/**
 * 檢查對手是否在相鄰位置
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 相鄰返回1，否則返回0
 */
int matchGirl_is_target_adjacent(game* g, int player_id, int target_id);

/**
 * 計算火柴牌庫中的火柴數量
 * @param p 玩家指標
 * @return 火柴牌庫中的火柴數量
 */
int matchGirl_get_match_deck_count(player* p);

/**
 * 計算對手棄牌堆中的火柴數量
 * @param target 目標玩家指標
 * @return 棄牌堆中的火柴數量
 */
int matchGirl_count_matches_in_graveyard(player* target);

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int matchGirl_draw_cards(player* p, int count);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int matchGirl_apply_damage(player* target, int damage);

/**
 * 檢查火柴女孩是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int matchGirl_can_use_skill(player* p, int skill_type);

/**
 * 處理火柴女孩的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void matchGirl_end_turn_effect(game* g, int player_id);

/**
 * 處理火柴女孩的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int matchGirl_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 執行火柴女孩的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_match_girl_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

#endif // MATCHGIRL_FUNCTIONS_H