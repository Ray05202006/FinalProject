# 統一輸入管理器整合指南

## 概述

本文檔描述如何將當前的簡化輸入系統升級到完整的統一輸入管理器，提供超時、非阻塞、和高級輸入功能。

## 當前狀態

### 已實現
- ✅ 負數輸入支援
- ✅ 基礎API結構
- ✅ 編譯系統整合
- ✅ 向後兼容性

### 待實現
- 🔄 完整的input_manager整合
- 🔄 真正的超時功能
- 🔄 錯誤恢復機制

## 整合步驟

### 第一步：修復input_manager段錯誤

目前在`src/tui/input_manager.c`中存在段錯誤問題，需要調試：

```bash
# 使用gdb調試
cd src/tui
gdb ./test_new_input
(gdb) run
# 輸入測試數據
# 查看段錯誤位置
(gdb) bt
```

**可能的問題點**：
1. 後端初始化失敗
2. NULL指針訪問
3. 內存分配問題

### 第二步：逐步替換getinput函數

一旦input_manager穩定，按以下順序替換：

```c
// 在 getinput.c 中
int getinput(int *ch) {
    // 檢查input_manager是否可用
    if (global_input_manager && input_manager_is_ready(global_input_manager)) {
        // 使用input_manager
        int64_t result;
        input_result_t status = input_get_integer(
            global_input_manager, NULL, INT_MIN, INT_MAX, -1, &result
        );
        if (status == INPUT_SUCCESS) {
            *ch = (int)result;
            return 0;
        }
    }
    
    // 降級到基礎實現
    return getinput_fallback(ch);
}
```

### 第三步：添加超時功能

```c
int getinput_with_timeout(int *ch, int timeout_ms) {
    if (global_input_manager && input_manager_is_ready(global_input_manager)) {
        int64_t result;
        input_result_t status = input_get_integer(
            global_input_manager, NULL, INT_MIN, INT_MAX, timeout_ms, &result
        );
        
        switch (status) {
            case INPUT_SUCCESS:
                *ch = (int)result;
                return 0;
            case INPUT_TIMEOUT:
                return -3;  // 超時
            default:
                return -1;  // 錯誤
        }
    }
    
    // 降級到基礎實現（無超時）
    return getinput(ch);
}
```

## 錯誤處理策略

### 1. 漸進式降級
```c
typedef enum {
    INPUT_MODE_FULL,      // 完整input_manager功能
    INPUT_MODE_BASIC,     // 基礎stdin功能
    INPUT_MODE_EMERGENCY  // 最小功能集
} input_mode_t;

static input_mode_t current_mode = INPUT_MODE_FULL;

int getinput(int *ch) {
    switch (current_mode) {
        case INPUT_MODE_FULL:
            if (try_input_manager(ch) == 0) return 0;
            current_mode = INPUT_MODE_BASIC;  // 降級
            // 繼續執行
            
        case INPUT_MODE_BASIC:
            if (try_basic_input(ch) == 0) return 0;
            current_mode = INPUT_MODE_EMERGENCY;  // 進一步降級
            // 繼續執行
            
        case INPUT_MODE_EMERGENCY:
            return emergency_input(ch);
    }
}
```

### 2. 自動恢復
```c
// 在適當時機嘗試恢復到更高級的模式
void try_recover_input_mode(void) {
    if (current_mode != INPUT_MODE_FULL) {
        if (test_input_manager()) {
            current_mode = INPUT_MODE_FULL;
            log_tui("Input system recovered to full mode");
        }
    }
}
```

## 測試策略

### 1. 單元測試
```c
// test_input_integration.c
void test_negative_numbers(void) {
    int value;
    // 測試各種負數輸入
    assert(simulate_input("-42", &value) == 0);
    assert(value == -42);
    
    assert(simulate_input("-999", &value) == 0);
    assert(value == -999);
}

void test_timeout_functionality(void) {
    int value;
    // 測試超時
    int result = getinput_with_timeout(&value, 100);  // 100ms超時
    assert(result == -3);  // 應該超時
}
```

### 2. 集成測試
```c
void test_tui_integration(void) {
    // 測試TUI中的負數場景
    game test_game;
    setup_test_game(&test_game);
    
    // 模擬墓地卡片選擇（負數索引）
    test_game.status = REMOVE_HG;
    simulate_user_input("-2");
    process_game_state_input('-', &test_game);
    
    // 驗證結果
}
```

## 性能考慮

### 1. 延遲加載
```c
void init_input_system(void) {
    // 只在第一次使用時初始化input_manager
    // 避免啟動時的性能影響
}
```

### 2. 緩存機制
```c
// 緩存常用的輸入模式配置
static input_options_t cached_integer_options;
static bool options_initialized = false;

int getinput(int *ch) {
    if (!options_initialized) {
        cached_integer_options = input_create_default_options(INPUT_TYPE_INTEGER);
        cached_integer_options.constraints.integer_range.min_value = INT_MIN;
        cached_integer_options.constraints.integer_range.max_value = INT_MAX;
        options_initialized = true;
    }
    
    // 使用緩存的選項
    // ...
}
```

## 調試工具

### 1. 輸入系統狀態檢查
```c
void debug_input_system_status(void) {
    printf("=== Input System Debug Info ===\n");
    printf("Current mode: %s\n", input_mode_to_string(current_mode));
    
    if (global_input_manager) {
        input_manager_print_status(global_input_manager);
    } else {
        printf("Input manager: Not initialized\n");
    }
}
```

### 2. 輸入跟蹤
```c
#ifdef DEBUG_INPUT
#define DEBUG_INPUT_LOG(fmt, ...) \
    fprintf(stderr, "[INPUT_DEBUG] " fmt "\n", ##__VA_ARGS__)
#else
#define DEBUG_INPUT_LOG(fmt, ...)
#endif
```

## 遷移檢查清單

### 代碼質量
- [ ] 修復input_manager段錯誤
- [ ] 添加全面的錯誤處理
- [ ] 實現降級機制
- [ ] 添加單元測試

### 功能測試
- [ ] 負數輸入在所有游戲狀態下正常工作
- [ ] 超時功能正確實現
- [ ] 字符和字符串輸入功能測試
- [ ] 性能測試（輸入延遲< 50ms）

### 文檔和維護
- [ ] 更新API文檔
- [ ] 創建故障排除指南
- [ ] 設置自動化測試
- [ ] 代碼審查

## 結論

統一輸入管理器的整合需要小心謹慎，確保在添加高級功能的同時不破壞現有的穩定性。採用漸進式方法和強健的降級機制是成功的關鍵。

---

**創建日期**: 2025年6月13日  
**版本**: v1.0  
**狀態**: 待實施