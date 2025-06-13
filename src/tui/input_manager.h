#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// === 前向聲明 ===
typedef struct input_manager input_manager_t;
typedef struct input_backend input_backend_t;

// === 輸入結果狀態碼 ===
typedef enum {
    INPUT_SUCCESS = 0,          // 成功獲取輸入
    INPUT_ERROR = -1,           // 一般錯誤
    INPUT_TIMEOUT = -2,         // 超時
    INPUT_CANCELLED = -3,       // 用戶取消
    INPUT_EOF = -4,             // 輸入流結束
    INPUT_INVALID_RANGE = -5,   // 輸入超出有效範圍
    INPUT_INVALID_FORMAT = -6,  // 輸入格式錯誤
    INPUT_EMPTY = -7,           // 空輸入
    INPUT_BUFFER_OVERFLOW = -8, // 緩衝區溢出
    INPUT_BACKEND_ERROR = -9    // 後端特定錯誤
} input_result_t;

// === 輸入類型枚舉 ===
typedef enum {
    INPUT_TYPE_INTEGER,     // 整數輸入
    INPUT_TYPE_FLOAT,       // 浮點數輸入
    INPUT_TYPE_CHARACTER,   // 單字符輸入
    INPUT_TYPE_STRING,      // 字符串輸入
    INPUT_TYPE_BOOLEAN      // 布爾值輸入（y/n, 1/0等）
} input_type_t;

// === 輸入約束結構 ===
typedef struct {
    // 數值範圍約束
    union {
        struct {
            int64_t min_value;
            int64_t max_value;
        } integer_range;
        
        struct {
            double min_value;
            double max_value;
        } float_range;
        
        struct {
            char allowed_chars[256];  // 允許的字符集
        } character_set;
        
        struct {
            size_t min_length;
            size_t max_length;
            const char* pattern;      // 可選的正則表達式模式
        } string_constraints;
    };
    
    // 通用約束
    bool allow_empty;               // 是否允許空輸入
    const char* default_value;      // 默認值（字符串形式）
} input_constraints_t;

// === 輸入選項結構 ===
typedef struct {
    input_type_t type;              // 輸入類型
    input_constraints_t constraints; // 輸入約束
    
    // 超時設置
    int timeout_ms;                 // 超時時間（毫秒），-1為無超時
    
    // 提示信息
    const char* prompt;             // 用戶提示
    const char* error_message;      // 自定義錯誤消息
    
    // 行為選項
    bool echo_input;                // 是否回顯輸入
    bool allow_cancel;              // 是否允許ESC取消
    bool auto_submit;               // 單字符輸入時自動提交
    
    // 多行輸入支持
    bool multiline;                 // 是否支持多行輸入
    const char* delimiter;          // 多行輸入結束標記
} input_options_t;

// === 輸入值聯合體 ===
typedef union {
    int64_t integer_value;
    double float_value;
    char character_value;
    char* string_value;             // 需要調用者釋放內存
    bool boolean_value;
} input_value_t;

// === 輸入結果結構 ===
typedef struct {
    input_result_t status;          // 操作狀態
    input_value_t value;            // 輸入值
    size_t bytes_read;              // 實際讀取的字節數
    char* raw_input;                // 原始輸入字符串（用於調試）
    const char* error_description;  // 詳細錯誤描述
} input_response_t;

// === 後端類型枚舉 ===
typedef enum {
    INPUT_BACKEND_STDIN,    // 標準輸入後端
    INPUT_BACKEND_NCURSES,  // ncurses後端
    INPUT_BACKEND_AUTO      // 自動選擇後端
} input_backend_type_t;

// === 核心輸入管理器介面 ===

/**
 * 創建輸入管理器實例
 * @param backend_type 後端類型
 * @return 輸入管理器指針，失敗返回NULL
 */
input_manager_t* input_manager_create(input_backend_type_t backend_type);

/**
 * 銷毀輸入管理器實例
 * @param manager 輸入管理器指針
 */
void input_manager_destroy(input_manager_t* manager);

/**
 * 獲取輸入的核心函數
 * @param manager 輸入管理器
 * @param options 輸入選項
 * @param response 輸出的輸入結果
 * @return 操作狀態碼
 */
input_result_t input_manager_get_input(
    input_manager_t* manager,
    const input_options_t* options,
    input_response_t* response
);

/**
 * 取消當前正在進行的輸入操作
 * @param manager 輸入管理器
 * @return 操作狀態碼
 */
input_result_t input_manager_cancel_input(input_manager_t* manager);

/**
 * 設置全局輸入超時
 * @param manager 輸入管理器
 * @param timeout_ms 超時時間（毫秒）
 * @return 操作狀態碼
 */
input_result_t input_manager_set_timeout(input_manager_t* manager, int timeout_ms);

/**
 * 獲取當前後端類型
 * @param manager 輸入管理器
 * @return 後端類型
 */
input_backend_type_t input_manager_get_backend_type(const input_manager_t* manager);

/**
 * 檢查輸入管理器是否準備就緒
 * @param manager 輸入管理器
 * @return true如果準備就緒
 */
bool input_manager_is_ready(const input_manager_t* manager);

// === 便利函數介面 ===

/**
 * 獲取整數輸入的便利函數
 * @param manager 輸入管理器
 * @param prompt 提示信息
 * @param min_value 最小值
 * @param max_value 最大值
 * @param timeout_ms 超時時間
 * @param result 輸出結果
 * @return 操作狀態碼
 */
input_result_t input_get_integer(
    input_manager_t* manager,
    const char* prompt,
    int64_t min_value,
    int64_t max_value,
    int timeout_ms,
    int64_t* result
);

/**
 * 獲取浮點數輸入的便利函數
 */
input_result_t input_get_float(
    input_manager_t* manager,
    const char* prompt,
    double min_value,
    double max_value,
    int timeout_ms,
    double* result
);

/**
 * 獲取字符輸入的便利函數
 */
input_result_t input_get_character(
    input_manager_t* manager,
    const char* prompt,
    const char* allowed_chars,
    int timeout_ms,
    char* result
);

/**
 * 獲取字符串輸入的便利函數
 */
input_result_t input_get_string(
    input_manager_t* manager,
    const char* prompt,
    size_t max_length,
    int timeout_ms,
    char** result  // 調用者需要釋放
);

/**
 * 獲取布爾值輸入的便利函數
 */
input_result_t input_get_boolean(
    input_manager_t* manager,
    const char* prompt,
    int timeout_ms,
    bool* result
);

// === 實用工具函數 ===

/**
 * 釋放輸入響應中分配的內存
 * @param response 輸入響應結構
 */
void input_response_cleanup(input_response_t* response);

/**
 * 獲取錯誤狀態的字符串描述
 * @param status 錯誤狀態碼
 * @return 錯誤描述字符串
 */
const char* input_get_error_string(input_result_t status);

/**
 * 創建默認輸入選項
 * @param type 輸入類型
 * @return 默認輸入選項結構
 */
input_options_t input_create_default_options(input_type_t type);

/**
 * 驗證輸入約束
 * @param value 輸入值
 * @param options 輸入選項
 * @return true如果輸入有效
 */
bool input_validate_constraints(const input_value_t* value, const input_options_t* options);

// === 調試和診斷函數 ===

/**
 * 打印輸入管理器狀態信息
 * @param manager 輸入管理器
 */
void input_manager_print_status(const input_manager_t* manager);

/**
 * 設置調試模式
 * @param manager 輸入管理器
 * @param enable 是否啟用調試
 */
void input_manager_set_debug(input_manager_t* manager, bool enable);

#endif // INPUT_MANAGER_H