/**
 * 統一輸入抽象層系統使用範例
 * 演示如何在遊戲環境中使用新的輸入管理器
 */

#include "input_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// === 遊戲模擬結構 ===
typedef struct {
    char player_name[64];
    int character_id;
    int difficulty_level;
    bool sound_enabled;
} game_config_t;

// === 輔助函數 ===
static void print_banner() {
    printf("\n=== 統一輸入抽象層系統範例 ===\n");
    printf("演示在遊戲環境中的使用\n\n");
}

static void print_separator() {
    printf("\n==================================================\n\n");
}

// === 角色選擇範例 ===
static int choose_character(input_manager_t* manager) {
    printf("=== 角色選擇 ===\n");
    printf("1. 小紅帽 (攻擊型)\n");
    printf("2. 白雪公主 (防禦型)\n");
    printf("3. 睡美人 (平衡型)\n");
    
    int64_t choice;
    input_result_t result = input_get_integer(
        manager,
        "請選擇角色 (1-3): ",
        1, 3,
        10000,  // 10秒超時
        &choice
    );
    
    if (result == INPUT_SUCCESS) {
        const char* names[] = {"", "小紅帽", "白雪公主", "睡美人"};
        printf("你選擇了: %s\n", names[choice]);
        return (int)choice;
    } else if (result == INPUT_TIMEOUT) {
        printf("選擇超時，默認選擇小紅帽\n");
        return 1;
    } else {
        printf("選擇失敗: %s，默認選擇小紅帽\n", input_get_error_string(result));
        return 1;
    }
}

// === 難度設置範例 ===
static int choose_difficulty(input_manager_t* manager) {
    printf("\n=== 難度設置 ===\n");
    printf("簡單 (E), 普通 (N), 困難 (H)\n");
    
    char choice;
    input_result_t result = input_get_character(
        manager,
        "請選擇難度: ",
        "enEhNH",  // 允許的字符
        8000,      // 8秒超時
        &choice
    );
    
    if (result == INPUT_SUCCESS) {
        switch (choice) {
            case 'e': case 'E':
                printf("選擇了簡單難度\n");
                return 1;
            case 'n': case 'N':
                printf("選擇了普通難度\n");
                return 2;
            case 'h': case 'H':
                printf("選擇了困難難度\n");
                return 3;
            default:
                printf("無效選擇，使用普通難度\n");
                return 2;
        }
    } else {
        printf("選擇失敗: %s，使用普通難度\n", input_get_error_string(result));
        return 2;
    }
}

// === 玩家名稱輸入範例 ===
static char* get_player_name(input_manager_t* manager) {
    printf("\n=== 玩家設置 ===\n");
    
    char* name;
    input_result_t result = input_get_string(
        manager,
        "請輸入你的名字 (3-20字符): ",
        20,     // 最大長度
        15000,  // 15秒超時
        &name
    );
    
    if (result == INPUT_SUCCESS) {
        // 驗證名稱長度
        if (strlen(name) < 3) {
            printf("名稱太短，使用默認名稱: Player\n");
            free(name);
            return strdup("Player");
        }
        printf("歡迎, %s!\n", name);
        return name;
    } else {
        printf("輸入失敗: %s，使用默認名稱: Player\n", input_get_error_string(result));
        return strdup("Player");
    }
}

// === 音效設置範例 ===
static bool choose_sound_setting(input_manager_t* manager) {
    printf("\n=== 音效設置 ===\n");
    
    bool sound_enabled;
    input_result_t result = input_get_boolean(
        manager,
        "啟用音效? (y/n): ",
        5000,   // 5秒超時
        &sound_enabled
    );
    
    if (result == INPUT_SUCCESS) {
        printf("音效: %s\n", sound_enabled ? "啟用" : "關閉");
        return sound_enabled;
    } else {
        printf("設置失敗: %s，默認啟用音效\n", input_get_error_string(result));
        return true;
    }
}

// === 遊戲動作輸入範例 ===
static void game_action_example(input_manager_t* manager) {
    printf("\n=== 遊戲動作範例 ===\n");
    printf("可用動作:\n");
    printf("1. 攻擊  2. 防禦  3. 移動  4. 使用技能  0. 結束回合\n");
    
    while (1) {
        int64_t action;
        input_result_t result = input_get_integer(
            manager,
            "選擇動作 (0-4): ",
            0, 4,
            30000,  // 30秒思考時間
            &action
        );
        
        if (result == INPUT_SUCCESS) {
            switch (action) {
                case 0:
                    printf("結束回合\n");
                    return;
                case 1:
                    printf("執行攻擊動作\n");
                    // 這裡可以添加攻擊目標選擇
                    break;
                case 2:
                    printf("執行防禦動作\n");
                    break;
                case 3:
                    printf("執行移動動作\n");
                    // 可以添加方向選擇
                    break;
                case 4:
                    printf("使用技能\n");
                    // 可以添加技能選擇
                    break;
            }
        } else if (result == INPUT_TIMEOUT) {
            printf("動作超時，自動結束回合\n");
            return;
        } else if (result == INPUT_CANCELLED) {
            printf("動作被取消，結束回合\n");
            return;
        } else {
            printf("輸入錯誤: %s\n", input_get_error_string(result));
        }
    }
}

// === 高級輸入範例：多位數卡牌選擇 ===
static void advanced_card_selection_example(input_manager_t* manager) {
    printf("\n=== 高級範例：卡牌選擇 ===\n");
    printf("假設你有15張手牌，選擇要使用的卡牌:\n");
    for (int i = 1; i <= 15; i++) {
        printf("%2d. 卡牌%d  ", i, i);
        if (i % 5 == 0) printf("\n");
    }
    printf("\n");
    
    // 使用自定義選項處理大範圍數字
    input_options_t options = input_create_default_options(INPUT_TYPE_INTEGER);
    options.prompt = "選擇卡牌編號 (1-15, 0取消): ";
    options.timeout_ms = 20000;  // 20秒
    options.constraints.integer_range.min_value = 0;
    options.constraints.integer_range.max_value = 15;
    options.allow_cancel = true;
    
    input_response_t response;
    input_result_t result = input_manager_get_input(manager, &options, &response);
    
    if (result == INPUT_SUCCESS) {
        int64_t card = response.value.integer_value;
        if (card == 0) {
            printf("取消選擇\n");
        } else {
            printf("選擇了卡牌%ld\n", card);
            printf("原始輸入: \"%s\"\n", response.raw_input ? response.raw_input : "無");
        }
    } else {
        printf("選擇失敗: %s\n", input_get_error_string(result));
    }
    
    input_response_cleanup(&response);
}

// === 錯誤恢復範例 ===
static void error_recovery_example(input_manager_t* manager) {
    printf("\n=== 錯誤恢復範例 ===\n");
    printf("嘗試輸入一個無效值來測試錯誤處理\n");
    
    int attempts = 0;
    const int max_attempts = 3;
    
    while (attempts < max_attempts) {
        attempts++;
        
        int64_t value;
        input_result_t result = input_get_integer(
            manager,
            "請輸入1到10之間的數字: ",
            1, 10,
            5000,  // 5秒超時
            &value
        );
        
        if (result == INPUT_SUCCESS) {
            printf("成功！你輸入了: %ld\n", value);
            return;
        } else {
            printf("第%d次嘗試失敗: %s\n", attempts, input_get_error_string(result));
            
            if (attempts < max_attempts) {
                printf("還有%d次機會\n", max_attempts - attempts);
            }
        }
    }
    
    printf("達到最大嘗試次數，放棄輸入\n");
}

// === 性能測試範例 ===
static void performance_test_example() {
    printf("\n=== 性能測試範例 ===\n");
    
    const int iterations = 100;
    printf("測試創建/銷毀%d個管理器實例的性能...\n", iterations);
    
    // 簡單的性能測量
    for (int i = 0; i < iterations; i++) {
        input_manager_t* temp = input_manager_create(INPUT_BACKEND_STDIN);
        if (temp) {
            input_manager_destroy(temp);
        }
        
        if ((i + 1) % 25 == 0) {
            printf("完成 %d/%d\n", i + 1, iterations);
        }
    }
    
    printf("性能測試完成！\n");
}

// === 主函數 ===
int main(int argc, char* argv[]) {
    print_banner();
    
    // 檢查命令行參數
    bool interactive = true;
    bool use_ncurses = false;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--non-interactive") == 0) {
            interactive = false;
        } else if (strcmp(argv[i], "--ncurses") == 0) {
            use_ncurses = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            printf("用法: %s [選項]\n", argv[0]);
            printf("選項:\n");
            printf("  --non-interactive  非互動模式\n");
            printf("  --ncurses         強制使用ncurses後端\n");
            printf("  --help            顯示這個幫助\n");
            return 0;
        }
    }
    
    // 創建輸入管理器
    input_backend_type_t backend_type = INPUT_BACKEND_AUTO;
    if (use_ncurses) {
        backend_type = INPUT_BACKEND_NCURSES;
    }
    
    input_manager_t* manager = input_manager_create(backend_type);
    if (!manager) {
        fprintf(stderr, "錯誤: 無法創建輸入管理器\n");
        return 1;
    }
    
    printf("使用後端類型: %d\n", input_manager_get_backend_type(manager));
    if (!input_manager_is_ready(manager)) {
        printf("警告: 輸入管理器未準備就緒\n");
    }
    
    if (interactive) {
        // 互動式演示
        game_config_t config = {0};
        
        // 遊戲配置流程
        config.character_id = choose_character(manager);
        config.difficulty_level = choose_difficulty(manager);
        
        char* name = get_player_name(manager);
        strncpy(config.player_name, name, sizeof(config.player_name) - 1);
        free(name);
        
        config.sound_enabled = choose_sound_setting(manager);
        
        print_separator();
        
        // 顯示最終配置
        printf("=== 遊戲配置總結 ===\n");
        printf("玩家名稱: %s\n", config.player_name);
        printf("選擇角色: %d\n", config.character_id);
        printf("難度等級: %d\n", config.difficulty_level);
        printf("音效設置: %s\n", config.sound_enabled ? "啟用" : "關閉");
        
        print_separator();
        
        // 遊戲動作演示
        game_action_example(manager);
        
        print_separator();
        
        // 高級功能演示
        advanced_card_selection_example(manager);
        
        print_separator();
        
        // 錯誤處理演示
        error_recovery_example(manager);
        
    } else {
        printf("非互動模式 - 運行性能測試\n");
        performance_test_example();
    }
    
    print_separator();
    
    // 顯示最終統計
    printf("=== 輸入管理器狀態 ===\n");
    input_manager_print_status(manager);
    
    // 清理
    input_manager_destroy(manager);
    
    printf("\n範例程序執行完畢！\n");
    return 0;
}