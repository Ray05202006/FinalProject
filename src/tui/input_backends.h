#ifndef INPUT_BACKENDS_H
#define INPUT_BACKENDS_H

#include "input_manager.h"
#include <stdint.h>
#include <stdbool.h>

// === 前向聲明 ===
typedef struct input_backend input_backend_t;
typedef struct input_manager input_manager_t;

// === 後端狀態枚舉 ===
typedef enum {
    BACKEND_STATE_UNINITIALIZED = 0,
    BACKEND_STATE_READY,
    BACKEND_STATE_BUSY,
    BACKEND_STATE_ERROR,
    BACKEND_STATE_TERMINATED
} backend_state_t;

// === 後端能力標志 ===
typedef enum {
    BACKEND_CAP_NONE = 0,
    BACKEND_CAP_TIMEOUT = 1 << 0,       // 支持超時
    BACKEND_CAP_NONBLOCKING = 1 << 1,   // 支持非阻塞輸入
    BACKEND_CAP_CANCEL = 1 << 2,        // 支持取消操作
    BACKEND_CAP_ECHO_CONTROL = 1 << 3,  // 支持回顯控制
    BACKEND_CAP_RAW_MODE = 1 << 4,      // 支持原始模式
    BACKEND_CAP_CURSOR_CONTROL = 1 << 5, // 支持光標控制
    BACKEND_CAP_COLOR = 1 << 6,         // 支持彩色輸出
    BACKEND_CAP_MOUSE = 1 << 7,         // 支持鼠標輸入
    BACKEND_CAP_RESIZE = 1 << 8         // 支持窗口大小調整檢測
} backend_capabilities_t;

// === 後端統計信息 ===
typedef struct {
    uint64_t total_inputs;          // 總輸入次數
    uint64_t successful_inputs;     // 成功輸入次數
    uint64_t failed_inputs;         // 失敗輸入次數
    uint64_t timeout_inputs;        // 超時輸入次數
    uint64_t cancelled_inputs;      // 取消輸入次數
    uint32_t average_response_time_ms; // 平均響應時間
    uint32_t max_response_time_ms;  // 最大響應時間
} backend_stats_t;

// === 後端配置結構 ===
typedef struct {
    // 超時設置
    int default_timeout_ms;         // 默認超時時間
    int max_timeout_ms;             // 最大允許超時時間
    
    // 緩衝區設置
    size_t input_buffer_size;       // 輸入緩衝區大小
    size_t max_input_length;        // 最大輸入長度
    
    // 行為設置
    bool auto_flush;                // 自動刷新輸出
    bool echo_by_default;           // 默認回顯設置
    bool raw_mode_by_default;       // 默認原始模式設置
    
    // 錯誤處理
    int max_retry_attempts;         // 最大重試次數
    bool ignore_signals;            // 是否忽略信號
    
    // 調試設置
    bool debug_mode;                // 調試模式
    const char* log_file_path;      // 日誌文件路徑
} backend_config_t;

// === 後端虛擬函數表 ===
typedef struct {
    // === 生命周期管理 ===
    /**
     * 初始化後端
     * @param backend 後端實例
     * @param config 配置信息
     * @return 操作狀態碼
     */
    input_result_t (*initialize)(input_backend_t* backend, const backend_config_t* config);
    
    /**
     * 清理後端資源
     * @param backend 後端實例
     */
    void (*cleanup)(input_backend_t* backend);
    
    // === 核心輸入操作 ===
    /**
     * 獲取輸入的核心函數
     * @param backend 後端實例
     * @param options 輸入選項
     * @param response 輸出響應
     * @return 操作狀態碼
     */
    input_result_t (*get_input)(
        input_backend_t* backend,
        const input_options_t* options,
        input_response_t* response
    );
    
    /**
     * 取消當前輸入操作
     * @param backend 後端實例
     * @return 操作狀態碼
     */
    input_result_t (*cancel_input)(input_backend_t* backend);
    
    // === 狀態管理 ===
    /**
     * 檢查後端是否準備就緒
     * @param backend 後端實例
     * @return true如果準備就緒
     */
    bool (*is_ready)(const input_backend_t* backend);
    
    /**
     * 獲取後端當前狀態
     * @param backend 後端實例
     * @return 後端狀態
     */
    backend_state_t (*get_state)(const input_backend_t* backend);
    
    /**
     * 重置後端狀態
     * @param backend 後端實例
     * @return 操作狀態碼
     */
    input_result_t (*reset)(input_backend_t* backend);
    
    // === 配置管理 ===
    /**
     * 設置超時時間
     * @param backend 後端實例
     * @param timeout_ms 超時時間
     * @return 操作狀態碼
     */
    input_result_t (*set_timeout)(input_backend_t* backend, int timeout_ms);
    
    /**
     * 設置回顯模式
     * @param backend 後端實例
     * @param enable 是否啟用回顯
     * @return 操作狀態碼
     */
    input_result_t (*set_echo)(input_backend_t* backend, bool enable);
    
    /**
     * 設置原始模式
     * @param backend 後端實例
     * @param enable 是否啟用原始模式
     * @return 操作狀態碼
     */
    input_result_t (*set_raw_mode)(input_backend_t* backend, bool enable);
    
    // === 信息查詢 ===
    /**
     * 獲取後端能力標志
     * @param backend 後端實例
     * @return 能力標志組合
     */
    backend_capabilities_t (*get_capabilities)(const input_backend_t* backend);
    
    /**
     * 獲取後端統計信息
     * @param backend 後端實例
     * @param stats 輸出統計信息
     * @return 操作狀態碼
     */
    input_result_t (*get_statistics)(const input_backend_t* backend, backend_stats_t* stats);
    
    /**
     * 獲取後端錯誤信息
     * @param backend 後端實例
     * @return 錯誤描述字符串
     */
    const char* (*get_last_error)(const input_backend_t* backend);
    
    // === 高級功能 ===
    /**
     * 清空輸入緩衝區
     * @param backend 後端實例
     * @return 操作狀態碼
     */
    input_result_t (*flush_input)(input_backend_t* backend);
    
    /**
     * 檢查是否有待處理的輸入
     * @param backend 後端實例
     * @param has_input 輸出是否有輸入
     * @return 操作狀態碼
     */
    input_result_t (*poll_input)(input_backend_t* backend, bool* has_input);
    
    /**
     * 設置輸入過濾器（可選）
     * @param backend 後端實例
     * @param filter_func 過濾函數指針
     * @param user_data 用戶數據
     * @return 操作狀態碼
     */
    input_result_t (*set_input_filter)(
        input_backend_t* backend,
        bool (*filter_func)(char ch, void* user_data),
        void* user_data
    );
} backend_vtable_t;

// === 後端基礎結構 ===
struct input_backend {
    // 虛擬函數表
    const backend_vtable_t* vtable;
    
    // 基本信息
    input_backend_type_t type;      // 後端類型
    const char* name;               // 後端名稱
    const char* version;            // 後端版本
    
    // 狀態信息
    backend_state_t state;          // 當前狀態
    backend_capabilities_t caps;    // 支持的能力
    
    // 配置信息
    backend_config_t config;        // 當前配置
    
    // 統計信息
    backend_stats_t stats;          // 統計數據
    
    // 錯誤信息
    char last_error[256];           // 最後錯誤消息
    input_result_t last_result;     // 最後操作結果
    
    // 私有數據（由具體後端實現使用）
    void* private_data;             // 後端私有數據
    size_t private_data_size;       // 私有數據大小
    
    // 調試信息
    bool debug_enabled;             // 是否啟用調試
    uint64_t operation_counter;     // 操作計數器
};

// === 後端工廠函數 ===

/**
 * 創建STDIN後端實例
 * @param config 配置信息
 * @return 後端實例指針，失敗返回NULL
 */
input_backend_t* create_stdin_backend(const backend_config_t* config);

/**
 * 創建ncurses後端實例
 * @param config 配置信息
 * @return 後端實例指針，失敗返回NULL
 */
input_backend_t* create_ncurses_backend(const backend_config_t* config);

/**
 * 銷毀後端實例
 * @param backend 後端實例指針
 */
void destroy_backend(input_backend_t* backend);

// === 後端工具函數 ===

/**
 * 創建默認後端配置
 * @param type 後端類型
 * @return 默認配置結構
 */
backend_config_t create_default_backend_config(input_backend_type_t type);

/**
 * 檢查後端是否支持指定能力
 * @param backend 後端實例
 * @param capability 要檢查的能力
 * @return true如果支持
 */
bool backend_supports_capability(const input_backend_t* backend, backend_capabilities_t capability);

/**
 * 獲取能力標志的字符串描述
 * @param capabilities 能力標志
 * @param buffer 輸出緩衝區
 * @param buffer_size 緩衝區大小
 * @return 操作狀態碼
 */
input_result_t backend_capabilities_to_string(
    backend_capabilities_t capabilities,
    char* buffer,
    size_t buffer_size
);

/**
 * 初始化後端統計信息
 * @param stats 統計信息結構
 */
void backend_stats_init(backend_stats_t* stats);

/**
 * 更新後端統計信息
 * @param stats 統計信息結構
 * @param result 操作結果
 * @param response_time_ms 響應時間
 */
void backend_stats_update(backend_stats_t* stats, input_result_t result, uint32_t response_time_ms);

/**
 * 打印後端統計信息
 * @param stats 統計信息結構
 * @param title 標題字符串
 */
void backend_stats_print(const backend_stats_t* stats, const char* title);

/**
 * 驗證後端配置
 * @param config 配置結構
 * @return true如果配置有效
 */
bool backend_config_validate(const backend_config_t* config);

/**
 * 比較兩個後端配置
 * @param config1 配置1
 * @param config2 配置2
 * @return true如果配置相同
 */
bool backend_config_compare(const backend_config_t* config1, const backend_config_t* config2);

// === 後端調試函數 ===

/**
 * 打印後端詳細信息
 * @param backend 後端實例
 */
void backend_print_info(const input_backend_t* backend);

/**
 * 設置後端調試模式
 * @param backend 後端實例
 * @param enable 是否啟用調試
 */
void backend_set_debug(input_backend_t* backend, bool enable);

/**
 * 記錄後端調試信息
 * @param backend 後端實例
 * @param format 格式字符串
 * @param ... 參數
 */
void backend_debug_log(const input_backend_t* backend, const char* format, ...);

// === 後端測試函數 ===

/**
 * 測試後端基本功能
 * @param backend 後端實例
 * @return 測試結果
 */
input_result_t backend_run_basic_tests(input_backend_t* backend);

/**
 * 測試後端超時功能
 * @param backend 後端實例
 * @param timeout_ms 測試超時時間
 * @return 測試結果
 */
input_result_t backend_test_timeout(input_backend_t* backend, int timeout_ms);

/**
 * 測試後端取消功能
 * @param backend 後端實例
 * @return 測試結果
 */
input_result_t backend_test_cancel(input_backend_t* backend);

#endif // INPUT_BACKENDS_H