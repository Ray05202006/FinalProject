#include "{角色名稱}_functions.h"
#include "../../API/architecture.h"
#include "../util/card.h"
#include "../util/card_data.h"

// ========== 通用卡牌效果實作 ==========

// {角色名稱}專屬函數實作
// 使用 API/architecture.h 中定義的 {角色名稱}.{特殊屬性} 向量

/**
 * 初始化{角色名稱}的特殊系統
 * @param p 玩家指標
 */
void {角色名稱}_init_special_system(player* p) {
    // 初始化角色特殊屬性向量
    clearVector(&p->{角色名稱}.{特殊屬性});
    
    // 根據角色特性添加初始化邏輯
    // 例如：添加特殊卡牌、設定初始狀態等
}

/**
 * 從特殊系統取得資源
 * @param p 玩家指標
 * @return 資源ID，如果沒有則返回-1
 */
int {角色名稱}_get_resource_from_system(player* p) {
    if (p->{角色名稱}.{特殊屬性}.SIZE > 0) {
        return popup_vector(&p->{角色名稱}.{特殊屬性});
    }
    return -1; // 沒有資源了
}

/**
 * 將特殊效果應用到目標
 * @param p {角色名稱}玩家指標
 * @param target 目標玩家指標
 * @param count 效果數量
 * @return 實際應用的效果數量
 */
int {角色名稱}_apply_special_effect(player* p, player* target, int count) {
    int actual_applied = 0;
    
    for (int i = 0; i < count; i++) {
        int effect = {角色名稱}_get_resource_from_system(p);
        if (effect != -1) {
            // 根據角色特性實作效果應用邏輯
            pushbackVector(&target->graveyard, effect);
            actual_applied++;
        }
    }
    
    return actual_applied;
}

/**
 * 計算角色特殊效果數量
 * @param target 目標玩家指標
 * @return 特殊效果數量
 */
int {角色名稱}_count_special_effects(player* target) {
    int effect_count = 0;
    
    for (int i = 0; i < target->graveyard.SIZE; i++) {
        int card_id = target->graveyard.array[i];
        // 檢查是否為角色特殊卡牌 (根據角色調整ID範圍)
        if (card_id >= {特殊卡牌起始ID} && card_id <= {特殊卡牌結束ID}) {
            effect_count++;
        }
    }
    
    return effect_count;
}

// ========== 攻擊技能實作 ==========

/**
 * 處理{技能名稱}攻擊技能 (等級一)
 * 射程{射程} 傷害{基礎傷害}+O，{特殊效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int {角色名稱}_{技能名稱}_lv1(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害{基礎傷害}+O
    int damage = {基礎傷害} + calculate_o_value(g->nowUsingCardID);
    
    // 特殊效果實作
    // 根據技能描述實作相應邏輯
    
    // 造成傷害
    {角色名稱}_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理{技能名稱}攻擊技能 (等級二)
 * 射程{射程} 傷害{基礎傷害}+O，{特殊效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int {角色名稱}_{技能名稱}_lv2(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害{基礎傷害}+O
    int damage = {基礎傷害} + calculate_o_value(g->nowUsingCardID);
    
    // 特殊效果實作
    
    // 造成傷害
    {角色名稱}_apply_damage(target, damage);
    
    return damage;
}

/**
 * 處理{技能名稱}攻擊技能 (等級三)
 * 射程{射程} 傷害{基礎傷害}+O，{特殊效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int {角色名稱}_{技能名稱}_lv3(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 基礎傷害{基礎傷害}+O
    int damage = {基礎傷害} + calculate_o_value(g->nowUsingCardID);
    
    // 特殊效果實作
    
    // 造成傷害
    {角色名稱}_apply_damage(target, damage);
    
    return damage;
}

// ========== 防禦技能實作 ==========

/**
 * 處理{技能名稱}防禦技能 (等級一)
 * 射程{射程} 傷害{基礎傷害}，{特殊效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @param param 技能參數
 * @return 造成的傷害值
 */
int {角色名稱}_{防禦技能名稱}_lv1(game* g, int player_id, int target_id, int param) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害
    int damage = {基礎傷害};
    
    // 特殊效果實作
    int o_value = calculate_o_value(g->nowUsingCardID);
    if (param > o_value) param = o_value;
    
    // 應用特殊效果
    {角色名稱}_apply_special_effect(p, target, param);
    
    // 造成傷害
    {角色名稱}_apply_damage(target, damage);
    
    return damage;
}

// ========== 移動技能實作 ==========

/**
 * 處理{技能名稱}移動技能 (等級一)
 * 射程{射程} 傷害{基礎傷害}，{移動效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的傷害值
 */
int {角色名稱}_{移動技能名稱}_lv1(game* g, int player_id, int target_id) {
    player* p = &g->players[player_id];
    player* target = &g->players[target_id];
    
    // 基礎傷害
    int damage = {基礎傷害};
    
    // 移動效果實作
    // 根據技能描述實作移動邏輯
    
    // 造成傷害
    {角色名稱}_apply_damage(target, damage);
    
    return damage;
}

// ========== 必殺技能實作 ==========

/**
 * 處理{必殺技名稱}
 * 射程{射程} {效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 使用技能的玩家ID
 * @param target_id 目標玩家ID
 * @return 造成的效果值
 */
int {角色名稱}_{必殺技名稱}(game* g, int player_id, int target_id) {
    player* target = &g->players[target_id];
    
    // 根據必殺技描述實作邏輯
    int effect_value = {角色名稱}_count_special_effects(target);
    
    // 應用必殺技效果
    
    return effect_value;
}

// ========== 蛻變效果處理 ==========

/**
 * 處理{蛻變名稱}蛻變效果
 * {蛻變效果描述}
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param target_id 目標玩家ID
 * @param trigger_value 觸發值
 * @return 蛻變效果值
 */
int {角色名稱}_{蛻變名稱}_metamorphosis(game* g, int player_id, int target_id, int trigger_value) {
    if (trigger_value >= {觸發條件}) {
        player* p = &g->players[player_id];
        player* target = &g->players[target_id];
        return {角色名稱}_apply_special_effect(p, target, 1);
    }
    return 0;
}

// ========== 輔助函數實作 ==========

/**
 * 抽牌
 * @param p 玩家指標
 * @param count 抽牌數量
 * @return 實際抽到的牌數
 */
int {角色名稱}_draw_cards(player* p, int count) {
    int actual_drawn = 0;
    
    for (int i = 0; i < count && p->deck.SIZE > 0; i++) {
        int card = popup_vector(&p->deck);
        if (card != -1) {
            pushbackVector(&p->hand, card);
            actual_drawn++;
        }
    }
    
    return actual_drawn;
}

/**
 * 應用傷害給目標（考慮防禦力）
 * @param target 目標玩家指標
 * @param damage 傷害值
 * @return 實際造成的傷害
 */
int {角色名稱}_apply_damage(player* target, int damage) {
    int actual_damage = damage;
    
    // 先扣除防禦力
    if (target->defense > 0) {
        int defense_absorbed = (target->defense >= damage) ? damage : target->defense;
        target->defense -= defense_absorbed;
        actual_damage -= defense_absorbed;
    }
    
    // 剩餘傷害扣除生命值
    if (actual_damage > 0) {
        target->life = (target->life >= actual_damage) ? 
                      (target->life - actual_damage) : 0;
    }
    
    return actual_damage;
}

/**
 * 檢查{角色名稱}是否可以使用特殊技能
 * @param p 玩家指標
 * @param skill_type 技能類型
 * @return 可以使用返回1，否則返回0
 */
int {角色名稱}_can_use_skill(player* p, int skill_type) {
    switch (skill_type) {
        case 0: // 攻擊技能
            return 1;
            
        case 1: // 防禦技能
            return 1;
            
        case 2: // 移動技能
            return 1;
            
        case 3: // 必殺技能
            return p->life <= p->specialGate;
            
        case 4: // 特殊效果相關
            return (p->{角色名稱}.{特殊屬性}.SIZE > 0);
            
        default:
            return 0;
    }
}

/**
 * 處理{角色名稱}的回合結束效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 */
void {角色名稱}_end_turn_effect(game* g, int player_id) {
    // 根據角色特性實作回合結束效果
}

/**
 * 處理{角色名稱}的蛻變效果
 * @param game 遊戲狀態指標
 * @param player_id 玩家ID
 * @param metamorphosis_id 蛻變卡ID
 * @return 蛻變效果處理結果
 */
int {角色名稱}_metamorphosis_effect(game* g, int player_id, int metamorphosis_id) {
    switch (metamorphosis_id) {
        case 0: // 蛻變效果1
            return 1; // 被動效果處理邏輯
            
        case 1: // 蛻變效果2
            return 1;
            
        case 2: // 蛻變效果3
            return 1;
            
        case 3: // 蛻變效果4
            return 1;
            
        default:
            return 0;
    }
}

/**
 * 執行{角色名稱}的卡牌效果（統一介面）
 * 根據cardData.json實現所有{角色名稱}的卡牌效果
 */
bool execute_{角色名稱}_card_effect(game* g, uint8_t player_id, int32_t card_id, uint8_t target_id, void* params, card_effect_result* result) {
    if (!g || !result || player_id >= 4) {
        if (result) result->error_message = "Invalid parameters";
        return false;
    }
    
    player* p = &g->players[player_id];
    player* target = (target_id < 4) ? &g->players[target_id] : NULL;
    
    // Initialize result
    result->success = false;
    result->damage_dealt = 0;
    result->healing_done = 0;
    result->energy_consumed = 0;
    result->error_message = NULL;
    
    // Route based on card ID
    switch (card_id) {
        // ========== 攻擊技能 ==========
        case {攻擊技能1_ID}: // {攻擊技能1名稱}
            return {角色名稱}_execute_{攻擊技能1}(g, player_id, target_id, result);
            
        case {攻擊技能2_ID}: // {攻擊技能2名稱}
            return {角色名稱}_execute_{攻擊技能2}(g, player_id, target_id, result);
            
        case {攻擊技能3_ID}: // {攻擊技能3名稱}
            return {角色名稱}_execute_{攻擊技能3}(g, player_id, target_id, result);
            
        // ========== 防禦技能 ==========
        case {防禦技能1_ID}: // {防禦技能1名稱}
            return {角色名稱}_execute_{防禦技能1}(g, player_id, target_id, result);
            
        case {防禦技能2_ID}: // {防禦技能2名稱}
            return {角色名稱}_execute_{防禦技能2}(g, player_id, target_id, result);
            
        case {防禦技能3_ID}: // {防禦技能3名稱}
            return {角色名稱}_execute_{防禦技能3}(g, player_id, target_id, result);
            
        // ========== 移動技能 ==========
        case {移動技能1_ID}: // {移動技能1名稱}
            return {角色名稱}_execute_{移動技能1}(g, player_id, target_id, result);
            
        case {移動技能2_ID}: // {移動技能2名稱}
            return {角色名稱}_execute_{移動技能2}(g, player_id, target_id, result);
            
        case {移動技能3_ID}: // {移動技能3名稱}
            return {角色名稱}_execute_{移動技能3}(g, player_id, target_id, result);
            
        // ========== 必殺技能 ==========
        case {必殺技能1_ID}: // {必殺技能1名稱}
            return {角色名稱}_execute_{必殺技能1}(g, player_id, target_id, result);
            
        case {必殺技能2_ID}: // {必殺技能2名稱}
            return {角色名稱}_execute_{必殺技能2}(g, player_id, target_id, result);
            
        case {必殺技能3_ID}: // {必殺技能3名稱}
            return {角色名稱}_execute_{必殺技能3}(g, player_id, target_id, result);
            
        // ========== 蛻變卡牌 ==========
        case {蛻變卡1_ID}: // {蛻變卡1名稱}
            return {角色名稱}_execute_{蛻變卡1}(g, player_id, result);
            
        case {蛻變卡2_ID}: // {蛻變卡2名稱}
            return {角色名稱}_execute_{蛻變卡2}(g, player_id, result);
            
        case {蛻變卡3_ID}: // {蛻變卡3名稱}
            return {角色名稱}_execute_{蛻變卡3}(g, player_id, result);
            
        case {蛻變卡4_ID}: // {蛻變卡4名稱}
            return {角色名稱}_execute_{蛻變卡4}(g, player_id, result);
            
        default:
            result->error_message = "Unknown {角色名稱} card";
            return false;
    }
}

// ========== 具體技能執行函數模板 ==========

bool {角色名稱}_execute_{技能名稱}(game* g, uint8_t player_id, uint8_t target_id, card_effect_result* result) {
    // 檢查射程和目標有效性
    if (!{角色名稱}_validate_target_in_range(g, player_id, target_id, {射程})) {
        result->error_message = "Target out of range";
        return false;
    }
    
    int base_damage = {基礎傷害};
    int o_value = {角色名稱}_calculate_o_value(g, player_id);
    int total_damage = base_damage + o_value;
    
    // 造成傷害
    result->damage_dealt = {角色名稱}_apply_damage(&g->players[target_id], total_damage);
    
    // 實作特殊效果
    // ...
    
    result->success = true;
    log_engine("[{角色名稱大寫}] {技能名稱}: P%d → P%d, Damage: %d", 
               player_id, target_id, result->damage_dealt);
    return true;
}

// ========== 輔助驗證函數 ==========

bool {角色名稱}_validate_target_in_range(game* g, uint8_t player_id, uint8_t target_id, int range) {
    if (target_id >= 4) return false;
    
    int distance = abs(g->players[player_id].locate[0] - g->players[target_id].locate[0]);
    return distance <= range;
}

int {角色名稱}_calculate_o_value(game* g, uint8_t player_id) {
    // 根據當前使用的卡牌計算O值
    // 這裡需要根據具體的遊戲邏輯實作
    return calculate_o_value(g->nowUsingCardID);
}