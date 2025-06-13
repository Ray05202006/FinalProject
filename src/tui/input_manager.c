#include "input_manager.h"
#include "input_backends.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>
#include <assert.h>
#include <stdarg.h>
#include <unistd.h>
#include <math.h>
#include <stdint.h>
#include <limits.h>
#include <sys/time.h>

// 為了兼容性定義CLOCK_MONOTONIC
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif

// === 輸入管理器內部結構 ===
struct input_manager {
    input_backend_t* backend;           // 當前使用的後端
    input_backend_type_t backend_type;  // 後端類型
    bool initialized;                   // 是否已初始化
    
    // 全局設置
    int global_timeout_ms;              // 全局超時設置
    bool debug_mode;                    // 調試模式
    
    // 統計信息
    uint64_t total_operations;          // 總操作次數
    uint64_t successful_operations;     // 成功操作次數
    
    // 錯誤處理
    char last_error[512];               // 最後錯誤消息
    input_result_t last_result;         // 最後操作結果
    
    // 取消標志
    volatile bool cancel_requested;     // 是否請求取消
};

// === 內部工具函數 ===

static void manager_set_error(input_manager_t* manager, input_result_t result, const char* format, ...) {
    if (!manager) return;
    
    manager->last_result = result;
    
    va_list args;
    va_start(args, format);
    vsnprintf(manager->last_error, sizeof(manager->last_error), format, args);
    va_end(args);
    
    if (manager->debug_mode) {
        fprintf(stderr, "[INPUT_MANAGER] Error: %s\n", manager->last_error);
    }
}

static void manager_debug_log(const input_manager_t* manager, const char* format, ...) {
    if (!manager || !manager->debug_mode) return;
    
    va_list args;
    va_start(args, format);
    fprintf(stderr, "[INPUT_MANAGER] ");
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
}

static uint32_t get_timestamp_ms() {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
    }
    return 0;
}

static input_backend_type_t auto_detect_backend() {
    // 檢查是否在終端環境中
    if (isatty(STDIN_FILENO) && getenv("TERM") != NULL) {
        // 檢查是否支持ncurses
        const char* term = getenv("TERM");
        if (term && strstr(term, "xterm") != NULL) {
            return INPUT_BACKEND_NCURSES;
        }
    }
    
    // 默認使用stdin後端
    return INPUT_BACKEND_STDIN;
}

// === 核心管理器介面實現 ===

input_manager_t* input_manager_create(input_backend_type_t backend_type) {
    input_manager_t* manager = calloc(1, sizeof(input_manager_t));
    if (!manager) {
        return NULL;
    }
    
    // 自動檢測後端類型
    if (backend_type == INPUT_BACKEND_AUTO) {
        backend_type = auto_detect_backend();
    }
    
    manager->backend_type = backend_type;
    manager->global_timeout_ms = -1; // 無超時
    manager->debug_mode = false;
    manager->initialized = false;
    manager->cancel_requested = false;
    
    // 創建後端配置
    backend_config_t config = create_default_backend_config(backend_type);
    
    // 創建後端實例
    switch (backend_type) {
        case INPUT_BACKEND_STDIN:
            manager->backend = create_stdin_backend(&config);
            break;
        case INPUT_BACKEND_NCURSES:
            manager->backend = create_ncurses_backend(&config);
            break;
        default:
            manager_set_error(manager, INPUT_ERROR, "Unsupported backend type: %d", backend_type);
            free(manager);
            return NULL;
    }
    
    if (!manager->backend) {
        manager_set_error(manager, INPUT_BACKEND_ERROR, "Failed to create backend");
        free(manager);
        return NULL;
    }
    
    // 初始化後端
    input_result_t result = manager->backend->vtable->initialize(manager->backend, &config);
    if (result != INPUT_SUCCESS) {
        manager_set_error(manager, result, "Failed to initialize backend: %s", 
                         input_get_error_string(result));
        destroy_backend(manager->backend);
        free(manager);
        return NULL;
    }
    
    manager->initialized = true;
    manager_debug_log(manager, "Input manager created with backend type: %d", backend_type);
    
    return manager;
}

void input_manager_destroy(input_manager_t* manager) {
    if (!manager) return;
    
    manager_debug_log(manager, "Destroying input manager");
    
    if (manager->backend) {
        if (manager->backend->vtable && manager->backend->vtable->cleanup) {
            manager->backend->vtable->cleanup(manager->backend);
        }
        destroy_backend(manager->backend);
    }
    
    memset(manager, 0, sizeof(input_manager_t));
    free(manager);
}

input_result_t input_manager_get_input(
    input_manager_t* manager,
    const input_options_t* options,
    input_response_t* response
) {
    if (!manager || !options || !response) {
        return INPUT_ERROR;
    }
    
    if (!manager->initialized || !manager->backend) {
        manager_set_error(manager, INPUT_ERROR, "Manager not properly initialized");
        return INPUT_ERROR;
    }
    
    if (manager->cancel_requested) {
        manager->cancel_requested = false;
        manager_set_error(manager, INPUT_CANCELLED, "Input was cancelled");
        return INPUT_CANCELLED;
    }
    
    // 清空響應結構
    memset(response, 0, sizeof(input_response_t));
    
    uint32_t start_time = get_timestamp_ms();
    manager->total_operations++;
    
    manager_debug_log(manager, "Getting input of type: %d", options->type);
    
    // 應用全局超時設置
    input_options_t modified_options = *options;
    if (manager->global_timeout_ms > 0 && modified_options.timeout_ms < 0) {
        modified_options.timeout_ms = manager->global_timeout_ms;
    }
    
    // 調用後端獲取輸入
    input_result_t result = manager->backend->vtable->get_input(
        manager->backend, &modified_options, response
    );
    
    uint32_t end_time = get_timestamp_ms();
    uint32_t elapsed_time = end_time - start_time;
    
    // 更新統計信息
    if (result == INPUT_SUCCESS) {
        manager->successful_operations++;
    }
    
    manager->last_result = result;
    
    if (result != INPUT_SUCCESS) {
        manager_set_error(manager, result, "Input operation failed: %s", 
                         input_get_error_string(result));
    } else {
        manager_debug_log(manager, "Input successful, took %u ms", elapsed_time);
    }
    
    return result;
}

input_result_t input_manager_cancel_input(input_manager_t* manager) {
    if (!manager) {
        return INPUT_ERROR;
    }
    
    manager->cancel_requested = true;
    manager_debug_log(manager, "Input cancellation requested");
    
    if (manager->backend && manager->backend->vtable->cancel_input) {
        return manager->backend->vtable->cancel_input(manager->backend);
    }
    
    return INPUT_SUCCESS;
}

input_result_t input_manager_set_timeout(input_manager_t* manager, int timeout_ms) {
    if (!manager) {
        return INPUT_ERROR;
    }
    
    manager->global_timeout_ms = timeout_ms;
    manager_debug_log(manager, "Global timeout set to: %d ms", timeout_ms);
    
    if (manager->backend && manager->backend->vtable->set_timeout) {
        return manager->backend->vtable->set_timeout(manager->backend, timeout_ms);
    }
    
    return INPUT_SUCCESS;
}

input_backend_type_t input_manager_get_backend_type(const input_manager_t* manager) {
    if (!manager) {
        return INPUT_BACKEND_STDIN; // 默認值
    }
    return manager->backend_type;
}

bool input_manager_is_ready(const input_manager_t* manager) {
    if (!manager || !manager->initialized) {
        return false;
    }
    
    if (manager->backend && manager->backend->vtable->is_ready) {
        return manager->backend->vtable->is_ready(manager->backend);
    }
    
    return manager->initialized;
}

// === 便利函數實現 ===

input_result_t input_get_integer(
    input_manager_t* manager,
    const char* prompt,
    int64_t min_value,
    int64_t max_value,
    int timeout_ms,
    int64_t* result
) {
    if (!manager || !result) {
        return INPUT_ERROR;
    }
    
    input_options_t options = input_create_default_options(INPUT_TYPE_INTEGER);
    options.prompt = prompt;
    options.timeout_ms = timeout_ms;
    options.constraints.integer_range.min_value = min_value;
    options.constraints.integer_range.max_value = max_value;
    
    input_response_t response;
    input_result_t status = input_manager_get_input(manager, &options, &response);
    
    if (status == INPUT_SUCCESS) {
        *result = response.value.integer_value;
    }
    
    input_response_cleanup(&response);
    return status;
}

input_result_t input_get_float(
    input_manager_t* manager,
    const char* prompt,
    double min_value,
    double max_value,
    int timeout_ms,
    double* result
) {
    if (!manager || !result) {
        return INPUT_ERROR;
    }
    
    input_options_t options = input_create_default_options(INPUT_TYPE_FLOAT);
    options.prompt = prompt;
    options.timeout_ms = timeout_ms;
    options.constraints.float_range.min_value = min_value;
    options.constraints.float_range.max_value = max_value;
    
    input_response_t response;
    input_result_t status = input_manager_get_input(manager, &options, &response);
    
    if (status == INPUT_SUCCESS) {
        *result = response.value.float_value;
    }
    
    input_response_cleanup(&response);
    return status;
}

input_result_t input_get_character(
    input_manager_t* manager,
    const char* prompt,
    const char* allowed_chars,
    int timeout_ms,
    char* result
) {
    if (!manager || !result) {
        return INPUT_ERROR;
    }
    
    input_options_t options = input_create_default_options(INPUT_TYPE_CHARACTER);
    options.prompt = prompt;
    options.timeout_ms = timeout_ms;
    options.auto_submit = true;
    
    if (allowed_chars) {
        strncpy(options.constraints.character_set.allowed_chars, allowed_chars, 
                sizeof(options.constraints.character_set.allowed_chars) - 1);
    }
    
    input_response_t response;
    input_result_t status = input_manager_get_input(manager, &options, &response);
    
    if (status == INPUT_SUCCESS) {
        *result = response.value.character_value;
    }
    
    input_response_cleanup(&response);
    return status;
}

input_result_t input_get_string(
    input_manager_t* manager,
    const char* prompt,
    size_t max_length,
    int timeout_ms,
    char** result
) {
    if (!manager || !result) {
        return INPUT_ERROR;
    }
    
    input_options_t options = input_create_default_options(INPUT_TYPE_STRING);
    options.prompt = prompt;
    options.timeout_ms = timeout_ms;
    options.constraints.string_constraints.max_length = max_length;
    
    input_response_t response;
    input_result_t status = input_manager_get_input(manager, &options, &response);
    
    if (status == INPUT_SUCCESS) {
        *result = response.value.string_value;
        response.value.string_value = NULL; // 轉移所有權
    }
    
    input_response_cleanup(&response);
    return status;
}

input_result_t input_get_boolean(
    input_manager_t* manager,
    const char* prompt,
    int timeout_ms,
    bool* result
) {
    if (!manager || !result) {
        return INPUT_ERROR;
    }
    
    input_options_t options = input_create_default_options(INPUT_TYPE_BOOLEAN);
    options.prompt = prompt;
    options.timeout_ms = timeout_ms;
    options.auto_submit = true;
    
    input_response_t response;
    input_result_t status = input_manager_get_input(manager, &options, &response);
    
    if (status == INPUT_SUCCESS) {
        *result = response.value.boolean_value;
    }
    
    input_response_cleanup(&response);
    return status;
}

// === 實用工具函數實現 ===

void input_response_cleanup(input_response_t* response) {
    if (!response) return;
    
    if (response->value.string_value) {
        free(response->value.string_value);
        response->value.string_value = NULL;
    }
    
    if (response->raw_input) {
        free(response->raw_input);
        response->raw_input = NULL;
    }
    
    memset(response, 0, sizeof(input_response_t));
}

const char* input_get_error_string(input_result_t status) {
    switch (status) {
        case INPUT_SUCCESS:         return "Success";
        case INPUT_ERROR:           return "General error";
        case INPUT_TIMEOUT:         return "Input timeout";
        case INPUT_CANCELLED:       return "Input cancelled";
        case INPUT_EOF:             return "End of input stream";
        case INPUT_INVALID_RANGE:   return "Input out of valid range";
        case INPUT_INVALID_FORMAT:  return "Invalid input format";
        case INPUT_EMPTY:           return "Empty input";
        case INPUT_BUFFER_OVERFLOW: return "Input buffer overflow";
        case INPUT_BACKEND_ERROR:   return "Backend error";
        default:                    return "Unknown error";
    }
}

input_options_t input_create_default_options(input_type_t type) {
    input_options_t options;
    memset(&options, 0, sizeof(input_options_t));
    
    options.type = type;
    options.timeout_ms = -1; // 無超時
    options.echo_input = true;
    options.allow_cancel = true;
    options.auto_submit = false;
    options.multiline = false;
    options.constraints.allow_empty = false;
    
    switch (type) {
        case INPUT_TYPE_INTEGER:
            options.constraints.integer_range.min_value = INT64_MIN;
            options.constraints.integer_range.max_value = INT64_MAX;
            break;
            
        case INPUT_TYPE_FLOAT:
            options.constraints.float_range.min_value = -HUGE_VAL;
            options.constraints.float_range.max_value = HUGE_VAL;
            break;
            
        case INPUT_TYPE_CHARACTER:
            options.auto_submit = true;
            memset(options.constraints.character_set.allowed_chars, 0, 
                   sizeof(options.constraints.character_set.allowed_chars));
            break;
            
        case INPUT_TYPE_STRING:
            options.constraints.string_constraints.min_length = 0;
            options.constraints.string_constraints.max_length = 1024;
            break;
            
        case INPUT_TYPE_BOOLEAN:
            options.auto_submit = true;
            strcpy(options.constraints.character_set.allowed_chars, "yYnN10");
            break;
    }
    
    return options;
}

bool input_validate_constraints(const input_value_t* value, const input_options_t* options) {
    if (!value || !options) {
        return false;
    }
    
    switch (options->type) {
        case INPUT_TYPE_INTEGER: {
            int64_t val = value->integer_value;
            return val >= options->constraints.integer_range.min_value &&
                   val <= options->constraints.integer_range.max_value;
        }
        
        case INPUT_TYPE_FLOAT: {
            double val = value->float_value;
            return val >= options->constraints.float_range.min_value &&
                   val <= options->constraints.float_range.max_value;
        }
        
        case INPUT_TYPE_CHARACTER: {
            char ch = value->character_value;
            const char* allowed = options->constraints.character_set.allowed_chars;
            if (strlen(allowed) == 0) return true; // 無限制
            return strchr(allowed, ch) != NULL;
        }
        
        case INPUT_TYPE_STRING: {
            const char* str = value->string_value;
            if (!str) return options->constraints.allow_empty;
            
            size_t len = strlen(str);
            return len >= options->constraints.string_constraints.min_length &&
                   len <= options->constraints.string_constraints.max_length;
        }
        
        case INPUT_TYPE_BOOLEAN:
            return true; // 布爾值總是有效的
            
        default:
            return false;
    }
}

// === 調試和診斷函數實現 ===

void input_manager_print_status(const input_manager_t* manager) {
    if (!manager) {
        printf("Input Manager: NULL\n");
        return;
    }
    
    printf("=== Input Manager Status ===\n");
    printf("Initialized: %s\n", manager->initialized ? "Yes" : "No");
    printf("Backend Type: %d\n", manager->backend_type);
    printf("Global Timeout: %d ms\n", manager->global_timeout_ms);
    printf("Debug Mode: %s\n", manager->debug_mode ? "Enabled" : "Disabled");
    printf("Total Operations: %lu\n", manager->total_operations);
    printf("Successful Operations: %lu\n", manager->successful_operations);
    printf("Success Rate: %.2f%%\n", 
           manager->total_operations > 0 ? 
           (double)manager->successful_operations / manager->total_operations * 100.0 : 0.0);
    printf("Last Result: %s\n", input_get_error_string(manager->last_result));
    printf("Last Error: %s\n", manager->last_error[0] ? manager->last_error : "None");
    
    if (manager->backend) {
        printf("\n=== Backend Information ===\n");
        backend_print_info(manager->backend);
    }
}

void input_manager_set_debug(input_manager_t* manager, bool enable) {
    if (!manager) return;
    
    manager->debug_mode = enable;
    manager_debug_log(manager, "Debug mode %s", enable ? "enabled" : "disabled");
    
    if (manager->backend) {
        backend_set_debug(manager->backend, enable);
    }
}