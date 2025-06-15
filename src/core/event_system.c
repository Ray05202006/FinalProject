#include "event_system.h"
#include "persistent_effects.h"
#include "game_engine.h"
#include "../character/matchGirl_functions.h"
#include "../util/card.h"
#include <stdio.h>
#include <string.h>

// 全域事件處理函數
void trigger_game_event(game* g, game_event* event) {
    if (!g || !event) return;
    
    log_event(event);
    
    // 處理火柴女孩被動效果
    process_match_girl_passive_effects(g, event);
}

// 火柴女孩被動效果處理
void process_match_girl_passive_effects(game* g, game_event* event) {
    if (!g || !event) return;
    
    // 檢查是否有火柴女孩玩家
    for (int i = 0; i < 4; i++) {
        if (g->players[i].character == 7) { // 火柴女孩角色ID
            player_extensions* ext = &g_player_extensions[i];
            
            switch (event->type) {
                case EVENT_ATTACK_ACTION:
                case EVENT_ATTACK_SKILL:
                    // 檢查痛苦的儀式
                    if (event->player_id == i && ext->match_girl_effects.painful_ritual_active) {
                        log_engine("Triggering Painful Ritual for player %d", i);
                        matchGirl_painful_ritual_metamorphosis(g, i, event->target_id);
                    }
                    break;
                    
                case EVENT_DEFENSE_SKILL:
                    // 檢查放縱的渴望
                    if (event->player_id == i && ext->match_girl_effects.indulgent_desire_active) {
                        log_engine("Triggering Indulgent Desire for player %d", i);
                        matchGirl_indulgent_desire_metamorphosis(g, i, event->target_id);
                    }
                    break;
                    
                case EVENT_DAMAGE_TAKEN:
                    // 檢查魔鬼的凝視
                    if (event->target_id == i && ext->match_girl_effects.devil_gaze_active) {
                        log_engine("Triggering Devil's Gaze for player %d", i);
                        // 暫時使用預設方向，實際實作時需要用戶選擇
                        matchGirl_devil_gaze_metamorphosis(g, i, event->player_id, 1);
                    }
                    break;
                    
                case EVENT_MATCH_CARD_USED:
                    // 檢查對手使用火柴的捉弄效果
                    if (event->player_id != i) {
                        process_opponent_match_usage(g, i, event);
                    }
                    break;
                    
                default:
                    break;
            }
        }
    }
}

// 處理對手使用火柴的捉弄效果
void process_opponent_match_usage(game* g, int match_girl_id, game_event* event) {
    if (!g || !event || match_girl_id >= 4) return;
    
    player_extensions* ext = &g_player_extensions[match_girl_id];
    player* match_girl = &g->players[match_girl_id];
    
    // 檢查各種捉弄效果
    bool energy_gained = false;
    
    if (ext->match_girl_effects.flame_trickery_active) {
        match_girl->energy += 1;
        energy_gained = true;
        log_engine("Flame Trickery: Player %d gained 1 energy from opponent's match usage", match_girl_id);
    }
    
    if (ext->match_girl_effects.desire_trickery_active) {
        match_girl->energy += 1;
        energy_gained = true;
        log_engine("Desire Trickery: Player %d gained 1 energy from opponent's match usage", match_girl_id);
    }
    
    if (ext->match_girl_effects.fate_trickery_active) {
        match_girl->energy += 1;
        energy_gained = true;
        log_engine("Fate Trickery: Player %d gained 1 energy from opponent's match usage", match_girl_id);
    }
    
    if (energy_gained) {
        log_engine("Total energy for player %d: %d", match_girl_id, match_girl->energy);
    }
}

// 火柴限制檢查函數
bool can_use_match_as_attack(game* g, int player_id) {
    if (!g || player_id >= 4 || player_id < 0) return true;
    
    // 檢查是否有火柴女孩限制此玩家使用火柴作攻擊牌
    for (int i = 0; i < 4; i++) {
        if (g->players[i].character == 7 && i != player_id) {
            player_extensions* ext = &g_player_extensions[i];
            if (ext->match_girl_effects.flame_trickery_active) {
                log_engine("Player %d cannot use match as attack due to Flame Trickery", player_id);
                return false;
            }
        }
    }
    return true;
}

bool can_use_match_as_defense(game* g, int player_id) {
    if (!g || player_id >= 4 || player_id < 0) return true;
    
    // 檢查是否有火柴女孩限制此玩家使用火柴作防禦牌
    for (int i = 0; i < 4; i++) {
        if (g->players[i].character == 7 && i != player_id) {
            player_extensions* ext = &g_player_extensions[i];
            if (ext->match_girl_effects.desire_trickery_active) {
                log_engine("Player %d cannot use match as defense due to Desire Trickery", player_id);
                return false;
            }
        }
    }
    return true;
}

bool can_use_match_as_move(game* g, int player_id) {
    if (!g || player_id >= 4 || player_id < 0) return true;
    
    // 檢查是否有火柴女孩限制此玩家使用火柴作移動牌
    for (int i = 0; i < 4; i++) {
        if (g->players[i].character == 7 && i != player_id) {
            player_extensions* ext = &g_player_extensions[i];
            if (ext->match_girl_effects.fate_trickery_active) {
                log_engine("Player %d cannot use match as move due to Fate Trickery", player_id);
                return false;
            }
        }
    }
    return true;
}

// 便利函數實作
void trigger_attack_action_event(game* g, int player_id, int target_id) {
    game_event event = {
        .type = EVENT_ATTACK_ACTION,
        .player_id = player_id,
        .target_id = target_id,
        .card_id = 0,
        .damage_amount = 0,
        .skill_level = 0,
        .extra_data = NULL
    };
    trigger_game_event(g, &event);
}

void trigger_attack_skill_event(game* g, int player_id, int target_id, int skill_level) {
    game_event event = {
        .type = EVENT_ATTACK_SKILL,
        .player_id = player_id,
        .target_id = target_id,
        .card_id = 0,
        .damage_amount = 0,
        .skill_level = skill_level,
        .extra_data = NULL
    };
    trigger_game_event(g, &event);
}

void trigger_defense_skill_event(game* g, int player_id, int skill_level) {
    game_event event = {
        .type = EVENT_DEFENSE_SKILL,
        .player_id = player_id,
        .target_id = -1,
        .card_id = 0,
        .damage_amount = 0,
        .skill_level = skill_level,
        .extra_data = NULL
    };
    trigger_game_event(g, &event);
}

void trigger_damage_taken_event(game* g, int player_id, int damage) {
    game_event event = {
        .type = EVENT_DAMAGE_TAKEN,
        .player_id = -1,
        .target_id = player_id,
        .card_id = 0,
        .damage_amount = damage,
        .skill_level = 0,
        .extra_data = NULL
    };
    trigger_game_event(g, &event);
}

void trigger_match_usage_event(game* g, int player_id, int target_id, match_use_type_event use_type) {
    game_event event = {
        .type = EVENT_MATCH_CARD_USED,
        .player_id = player_id,
        .target_id = target_id,
        .card_id = 134, // 火柴牌ID
        .damage_amount = 0,
        .skill_level = 0,
        .extra_data = &use_type
    };
    trigger_game_event(g, &event);
}

// 調試函數
void log_event(game_event* event) {
    if (!event) return;
    
    const char* event_names[] = {
        "ATTACK_ACTION", "ATTACK_SKILL", "DEFENSE_SKILL", "MOVE_SKILL",
        "DAMAGE_TAKEN", "CARD_USED", "MATCH_CARD_USED", "TURN_START", "TURN_END"
    };
    
    log_debug("Event: %s, Player: %d, Target: %d, Card: %d, Damage: %d", 
              event_names[event->type], event->player_id, event->target_id, 
              event->card_id, event->damage_amount);
}
