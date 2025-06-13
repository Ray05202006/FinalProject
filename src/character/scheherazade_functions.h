#ifndef SCHEHERAZADE_FUNCTIONS_H
#define SCHEHERAZADE_FUNCTIONS_H

#include "../../API/architecture.h"
#include "../core/game_engine.h"

// 山魯佐德專屬函數聲明

/**
 * 初始化山魯佐德的命運TOKEN系統
 * @param p 玩家指標
 */
void scheherazade_init_fate_system(player* p);

/**
 * 添加藍色命運TOKEN到供應牌庫
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @param count 要添加的TOKEN數量
 * @return 實際添加的TOKEN數量
 */
int scheherazade_add_blue_fate_tokens(game* g, int player_id, int supply_deck_id, int count);

/**
 * 將藍色命運TOKEN翻轉為紅色
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @param count 要翻轉的TOKEN數量
 * @return 實際翻轉的TOKEN數量
 */
int scheherazade_flip_blue_to_red(game* g, int player_id, int supply_deck_id, int count);

/**
 * 翻轉任意藍色TOKEN為紅色（不指定供應牌庫）
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param count 要翻轉的TOKEN數量
 * @return 實際翻轉的TOKEN數量
 */
int scheherazade_flip_any_blue_to_red(game* g, int player_id, int count);

/**
 * 移動命運TOKEN到其他供應牌庫
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_deck 目標牌庫ID
 * @param count 要移動的TOKEN數量
 * @return 實際移動的TOKEN數量
 */
int scheherazade_move_fate_tokens(game* g, int player_id, int from_deck, int to_deck, int count);

/**
 * 獲取供應牌庫上的命運TOKEN數量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @param token_color 1:藍色, 2:紅色
 * @return TOKEN數量
 */
int scheherazade_get_fate_token_count(game* g, int player_id, int supply_deck_id, int token_color);

/**
 * 計算所有紅色命運TOKEN的數量
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @return 紅色TOKEN總數
 */
int scheherazade_get_total_red_tokens(game* g, int player_id);

/**
 * 處理消除夢境攻擊技能 (等級一)
 * 射程1 傷害1+O，你可以將至多1枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_flip 要翻轉的TOKEN數量
 * @return 造成的傷害值
 */
int scheherazade_eliminate_dream(game* g, int player_id, int target_id, int tokens_to_flip);

/**
 * 處理銷毀記憶攻擊技能 (等級二)
 * 射程2 傷害2+O，你可以將至多2枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_flip 要翻轉的TOKEN數量
 * @return 造成的傷害值
 */
int scheherazade_destroy_memory(game* g, int player_id, int target_id, int tokens_to_flip);

/**
 * 處理扼殺存在攻擊技能 (等級三)
 * 射程3 傷害3+O，你可以將至多3枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param tokens_to_flip 要翻轉的TOKEN數量
 * @return 造成的傷害值
 */
int scheherazade_strangle_existence(game* g, int player_id, int target_id, int tokens_to_flip);

/**
 * 處理浸沒之網防禦技能 (等級一)
 * 防禦O，將至多1枚命運TOKEN移動到另一個任意一個對手可以購買的供應牌庫上
 * 持續：當一個對手購買一張牌時該供應牌庫上每有一枚命運TOKEN則他必須額外花費1點能量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_deck 目標牌庫ID
 * @param tokens_to_move 要移動的TOKEN數量
 * @return 獲得的防禦值
 */
int scheherazade_immersion_web(game* g, int player_id, int from_deck, int to_deck, int tokens_to_move);

/**
 * 處理沈迷之網防禦技能 (等級二)
 * 防禦O，將至多2枚命運TOKEN移動到另一個任意一個或多個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_decks 目標牌庫ID陣列
 * @param deck_count 目標牌庫數量
 * @param tokens_per_deck 每個牌庫分配的TOKEN數量陣列
 * @return 獲得的防禦值
 */
int scheherazade_addiction_web(game* g, int player_id, int from_deck, int* to_decks, int deck_count, int* tokens_per_deck);

/**
 * 處理消融之網防禦技能 (等級三)
 * 防禦O，將至多3枚命運TOKEN移動到另一個任意一個或多個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param from_deck 來源牌庫ID
 * @param to_decks 目標牌庫ID陣列
 * @param deck_count 目標牌庫數量
 * @param tokens_per_deck 每個牌庫分配的TOKEN數量陣列
 * @return 獲得的防禦值
 */
int scheherazade_dissolution_web(game* g, int player_id, int from_deck, int* to_decks, int deck_count, int* tokens_per_deck);

/**
 * 處理監視之眼移動技能 (等級一)
 * 射程1 傷害1，展示對手牌庫頂部的O張牌，每有一張來源於帶有藍色命運TOKEN的牌庫的牌
 * 將該牌庫上的1枚藍色命運TOKEN翻轉至紅色，之後將每張展示的牌棄掉或以原本順序放回
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_reveal 要展示的牌數
 * @param discard_flags 每張牌是否棄掉的標記陣列
 * @return 造成的傷害值
 */
int scheherazade_surveillance_eye(game* g, int player_id, int target_id, int cards_to_reveal, int* discard_flags);

/**
 * 處理操縱之手移動技能 (等級二)
 * 射程2 傷害2，展示對手牌庫頂部的O張牌，每有一張來源於帶有藍色命運TOKEN的牌庫的牌
 * 將該牌庫上的1枚藍色命運TOKEN翻轉至紅色，之後將每張展示的牌棄掉或以原本順序放回
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_reveal 要展示的牌數
 * @param discard_flags 每張牌是否棄掉的標記陣列
 * @return 造成的傷害值
 */
int scheherazade_manipulation_hand(game* g, int player_id, int target_id, int cards_to_reveal, int* discard_flags);

/**
 * 處理支配之腦移動技能 (等級三)
 * 射程3 傷害3，展示對手牌庫頂部的O張牌，每有一張來源於帶有藍色命運TOKEN的牌庫的牌
 * 將該牌庫上的1枚藍色命運TOKEN翻轉至紅色，之後將每張展示的牌棄掉或以原本順序放回
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param cards_to_reveal 要展示的牌數
 * @param discard_flags 每張牌是否棄掉的標記陣列
 * @return 造成的傷害值
 */
int scheherazade_domination_brain(game* g, int player_id, int target_id, int cards_to_reveal, int* discard_flags);

/**
 * 處理系統刪除必殺技能
 * 射程3 傷害3，選擇一個帶有命運TOKEN的供應牌庫並檢查對手的牌庫
 * 從對手牌庫中棄掉所有來源於該牌庫的牌並獲得傷害X，X等於以此棄掉的卡牌數量，之後重洗他的牌庫
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param supply_deck_id 選擇的供應牌庫ID
 * @return 造成的傷害值
 */
int scheherazade_system_delete(game* g, int player_id, int target_id, int supply_deck_id);

/**
 * 處理無法自拔必殺技能
 * 射程3 傷害3，選擇一個帶有命運TOKEN的供應牌庫
 * 在對手棄牌堆中每有一張來源於該供應牌庫的牌則傷害+1(如果該供應牌庫帶有紅色命運TOKEN則傷害+2)
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param supply_deck_id 選擇的供應牌庫ID
 * @return 造成的傷害值
 */
int scheherazade_unable_to_extricate(game* g, int player_id, int target_id, int supply_deck_id);

/**
 * 處理切斷通路必殺技能
 * 射程3 傷害X，將至多3枚藍色命運TOKEN翻轉至紅色，X等於以此翻轉的命運TOKEN的數量
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int scheherazade_cut_passage(game* g, int player_id, int target_id);

/**
 * 處理命運之手蛻變效果
 * 當你透過一個攻擊行動對對手造成至少3點傷害時，你可以將至多1枚藍色命運TOKEN翻轉至紅色
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param damage_dealt 造成的傷害
 * @return 翻轉的TOKEN數量
 */
int scheherazade_hand_of_fate_metamorphosis(game* g, int player_id, int damage_dealt);

/**
 * 處理改寫欲望蛻變效果
 * 當對手購買一張牌時，該牌庫上每有一枚命運TOKEN，對手失去1點生命
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 購買者ID
 * @param supply_deck_id 購買的牌庫ID
 * @return 對手失去的生命值
 */
int scheherazade_rewrite_desire_metamorphosis(game* g, int player_id, int target_id, int supply_deck_id);

/**
 * 處理重組思想蛻變效果
 * 當位於相同軌道的對手在他的回合結束階段抽取卡牌之前，展示他牌庫頂的2張牌
 * 每有一張來源於帶有命運TOKEN的牌庫的牌，則他為該牌庫上的每一枚命運TOKEN失去1點生命並棄掉該牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @return 對手失去的生命值
 */
int scheherazade_restructure_thought_metamorphosis(game* g, int player_id, int target_id);

/**
 * 處理童話編織者蛻變效果
 * 立即獲得一枚新的藍色命運TOKEN並放置到任意一個對手可以購買的供應牌庫上，之後移除此牌
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 目標供應牌庫ID
 * @return 是否成功執行
 */
int scheherazade_fairy_tale_weaver_metamorphosis(game* g, int player_id, int supply_deck_id);

/**
 * 處理山魯佐德的特殊規則
 * 在你的第一個回合開始時：獲得3枚藍色命運TOKEN，將3枚藍色命運TOKEN放置到3個不同的、對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_ids 三個供應牌庫ID
 * @return 是否成功執行
 */
int scheherazade_first_turn_setup(game* g, int player_id, int* supply_deck_ids);

/**
 * 處理山魯佐德的回合開始效果
 * 每一個你的回合開始時，位於相同軌道的對手為每一枚紅色命運TOKEN失去1點生命
 * 之後將所有的紅色命運TOKEN翻轉至藍色，將所有的命運TOKEN移動到其他的一個或多個對手可以購買的供應牌庫上
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param new_locations 新的TOKEN位置陣列
 * @param location_count 新位置數量
 * @return 對手失去的總生命值
 */
int scheherazade_turn_start_effect(game* g, int player_id, int* new_locations, int location_count);

/**
 * 處理對手購買後的TOKEN翻轉
 * 在一個對手從一個供應牌庫購買一張牌之後，將該牌庫上的一枚紅色命運標記翻轉至藍色
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param supply_deck_id 供應牌庫ID
 * @return 翻轉的TOKEN數量
 */
int scheherazade_opponent_purchase_effect(game* g, int player_id, int supply_deck_id);

/**
 * 檢查卡牌來源的供應牌庫是否有命運TOKEN
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param token_color 1:藍色, 2:紅色, 0:任意顏色
 * @return 有TOKEN返回1，否則返回0
 */
int scheherazade_check_card_source_has_token(game* g, int player_id, int card_id, int token_color);

/**
 * 計算對手棄牌堆中來源於指定供應牌庫的牌數
 * @param target 目標玩家指標
 * @param supply_deck_id 供應牌庫ID
 * @return 牌數
 */
int scheherazade_count_cards_from_deck(player* target, int supply_deck_id);

/**
 * 從對手牌庫中移除來源於指定供應牌庫的所有牌
 * @param target 目標玩家指標
 * @param supply_deck_id 供應牌庫ID
 * @return 移除的牌數
 */
int scheherazade_remove_cards_from_deck(player* target, int supply_deck_id);

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int scheherazade_apply_damage(player* target, int damage);

/**
 * 檢查山魯佐德是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int scheherazade_can_use_skill(player* p, int skill_type);

/**
 * 處理山魯佐德的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void scheherazade_end_turn_effect(game* g, int player_id);

/**
 * 處理山魯佐德的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int scheherazade_metamorphosis_effect(game* g, int player_id, int metamorphosis_id);

/**
 * 執行山魯佐德的卡牌效果（統一介面）
 * @param g 遊戲狀態指標
 * @param player_id 玩家ID
 * @param card_id 卡牌ID
 * @param target_id 目標玩家ID
 * @param params 額外參數
 * @param result 執行結果
 * @return 成功返回true，失敗返回false
 */
bool execute_scheherazade_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result);

#endif // SCHEHERAZADE_FUNCTIONS_H