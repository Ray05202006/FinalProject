#include "input_backends.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

// === 後端工具函數實現 ===

void destroy_backend(input_backend_t* backend) {
    if (!backend) return;
    
    // 調用清理函數
    if (backend->vtable && backend->vtable->cleanup) {
        backend->vtable->cleanup(backend);
    }
    
    // 釋放內存
    memset(backend, 0, sizeof(input_backend_t));
    free(backend);
}

backend_config_t create_default_backend_config(input_backend_type_t type) {
    backend_config_t config;
    memset(&config, 0, sizeof(backend_config_t));
    
    // 通用默認設置
    config.default_timeout_ms = -1;        // 無超時
    config.max_timeout_ms = 30000;         // 最大30秒
    config.input_buffer_size = 4096;       // 4KB緩衝區
    config.max_input_length = 1024;        // 最大1KB輸入
    config.auto_flush = true;              // 自動刷新
    config.echo_by_default = true;         // 默認回顯
    config.raw_mode_by_default = false;    // 默認非原始模式
    config.max_retry_attempts = 3;         // 最大重試3次
    config.ignore_signals = false;         // 不忽略信號
    config.debug_mode = false;             // 非調試模式
    config.log_file_path = NULL;           // 無日誌文件
    
    // 根據後端類型調整特定設置
    switch (type) {
        case INPUT_BACKEND_STDIN:
            config.echo_by_default = true;
            config.raw_mode_by_default = false;
            break;
            
        case INPUT_BACKEND_NCURSES:
            config.echo_by_default = false;  // ncurses通常不需要自動回顯
            config.raw_mode_by_default = true; // ncurses通常使用原始模式
            break;
            
        default:
            break;
    }
    
    return config;
}

bool backend_supports_capability(const input_backend_t* backend, backend_capabilities_t capability) {
    if (!backend || !backend->vtable || !backend->vtable->get_capabilities) {
        return false;
    }
    
    backend_capabilities_t caps = backend->vtable->get_capabilities(backend);
    return (caps & capability) != 0;
}

input_result_t backend_capabilities_to_string(
    backend_capabilities_t capabilities,
    char* buffer,
    size_t buffer_size
) {
    if (!buffer || buffer_size == 0) {
        return INPUT_ERROR;
    }
    
    buffer[0] = '\0';
    size_t pos = 0;
    
    const struct {
        backend_capabilities_t cap;
        const char* name;
    } cap_names[] = {
        {BACKEND_CAP_TIMEOUT, "Timeout"},
        {BACKEND_CAP_NONBLOCKING, "NonBlocking"},
        {BACKEND_CAP_CANCEL, "Cancel"},
        {BACKEND_CAP_ECHO_CONTROL, "EchoControl"},
        {BACKEND_CAP_RAW_MODE, "RawMode"},
        {BACKEND_CAP_CURSOR_CONTROL, "CursorControl"},
        {BACKEND_CAP_COLOR, "Color"},
        {BACKEND_CAP_MOUSE, "Mouse"},
        {BACKEND_CAP_RESIZE, "Resize"}
    };
    
    bool first = true;
    for (size_t i = 0; i < sizeof(cap_names) / sizeof(cap_names[0]); i++) {
        if (capabilities & cap_names[i].cap) {
            if (!first) {
                if (pos + 2 >= buffer_size) break;
                strcat(buffer + pos, ", ");
                pos += 2;
            }
            
            size_t name_len = strlen(cap_names[i].name);
            if (pos + name_len >= buffer_size) break;
            
            strcat(buffer + pos, cap_names[i].name);
            pos += name_len;
            first = false;
        }
    }
    
    if (first) {
        strncpy(buffer, "None", buffer_size - 1);
        buffer[buffer_size - 1] = '\0';
    }
    
    return INPUT_SUCCESS;
}

void backend_stats_init(backend_stats_t* stats) {
    if (!stats) return;
    
    memset(stats, 0, sizeof(backend_stats_t));
}

void backend_stats_update(backend_stats_t* stats, input_result_t result, uint32_t response_time_ms) {
    if (!stats) return;
    
    stats->total_inputs++;
    
    switch (result) {
        case INPUT_SUCCESS:
            stats->successful_inputs++;
            break;
        case INPUT_TIMEOUT:
            stats->timeout_inputs++;
            stats->failed_inputs++;
            break;
        case INPUT_CANCELLED:
            stats->cancelled_inputs++;
            stats->failed_inputs++;
            break;
        default:
            stats->failed_inputs++;
            break;
    }
    
    // 更新響應時間統計
    if (response_time_ms > stats->max_response_time_ms) {
        stats->max_response_time_ms = response_time_ms;
    }
    
    // 計算平均響應時間
    if (stats->total_inputs > 0) {
        uint64_t total_time = (uint64_t)stats->average_response_time_ms * (stats->total_inputs - 1) + response_time_ms;
        stats->average_response_time_ms = (uint32_t)(total_time / stats->total_inputs);
    }
}

void backend_stats_print(const backend_stats_t* stats, const char* title) {
    if (!stats) {
        printf("Backend Statistics: NULL\n");
        return;
    }
    
    printf("=== %s ===\n", title ? title : "Backend Statistics");
    printf("Total Inputs: %lu\n", stats->total_inputs);
    printf("Successful: %lu\n", stats->successful_inputs);
    printf("Failed: %lu\n", stats->failed_inputs);
    printf("Timeouts: %lu\n", stats->timeout_inputs);
    printf("Cancelled: %lu\n", stats->cancelled_inputs);
    
    if (stats->total_inputs > 0) {
        printf("Success Rate: %.2f%%\n", 
               (double)stats->successful_inputs / stats->total_inputs * 100.0);
    }
    
    printf("Average Response Time: %u ms\n", stats->average_response_time_ms);
    printf("Max Response Time: %u ms\n", stats->max_response_time_ms);
}

bool backend_config_validate(const backend_config_t* config) {
    if (!config) return false;
    
    // 檢查超時設置
    if (config->max_timeout_ms <= 0) return false;
    if (config->default_timeout_ms > config->max_timeout_ms) return false;
    
    // 檢查緩衝區設置
    if (config->input_buffer_size == 0) return false;
    if (config->max_input_length == 0) return false;
    if (config->max_input_length > config->input_buffer_size) return false;
    
    // 檢查重試設置
    if (config->max_retry_attempts < 0) return false;
    
    return true;
}

bool backend_config_compare(const backend_config_t* config1, const backend_config_t* config2) {
    if (!config1 || !config2) return false;
    
    if (config1->default_timeout_ms != config2->default_timeout_ms) return false;
    if (config1->max_timeout_ms != config2->max_timeout_ms) return false;
    if (config1->input_buffer_size != config2->input_buffer_size) return false;
    if (config1->max_input_length != config2->max_input_length) return false;
    if (config1->auto_flush != config2->auto_flush) return false;
    if (config1->echo_by_default != config2->echo_by_default) return false;
    if (config1->raw_mode_by_default != config2->raw_mode_by_default) return false;
    if (config1->max_retry_attempts != config2->max_retry_attempts) return false;
    if (config1->ignore_signals != config2->ignore_signals) return false;
    if (config1->debug_mode != config2->debug_mode) return false;
    
    // 比較字符串指針（簡單比較）
    if (config1->log_file_path != config2->log_file_path) {
        if (!config1->log_file_path || !config2->log_file_path) return false;
        if (strcmp(config1->log_file_path, config2->log_file_path) != 0) return false;
    }
    
    return true;
}

void backend_print_info(const input_backend_t* backend) {
    if (!backend) {
        printf("Backend: NULL\n");
        return;
    }
    
    printf("Name: %s\n", backend->name ? backend->name : "Unknown");
    printf("Version: %s\n", backend->version ? backend->version : "Unknown");
    printf("Type: %d\n", backend->type);
    printf("State: %d\n", backend->state);
    
    // 打印能力
    char caps_str[512];
    if (backend_capabilities_to_string(backend->caps, caps_str, sizeof(caps_str)) == INPUT_SUCCESS) {
        printf("Capabilities: %s\n", caps_str);
    }
    
    printf("Debug Enabled: %s\n", backend->debug_enabled ? "Yes" : "No");
    printf("Operation Counter: %lu\n", backend->operation_counter);
    printf("Last Result: %s\n", input_get_error_string(backend->last_result));
    printf("Last Error: %s\n", backend->last_error[0] ? backend->last_error : "None");
    
    if (backend->private_data_size > 0) {
        printf("Private Data Size: %zu bytes\n", backend->private_data_size);
    }
}

void backend_set_debug(input_backend_t* backend, bool enable) {
    if (!backend) return;
    
    backend->debug_enabled = enable;
    backend_debug_log(backend, "Debug mode %s", enable ? "enabled" : "disabled");
}

void backend_debug_log(const input_backend_t* backend, const char* format, ...) {
    if (!backend || !backend->debug_enabled) return;
    
    va_list args;
    va_start(args, format);
    
    fprintf(stderr, "[BACKEND_%d] ", backend->type);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    
    va_end(args);
}

// === 後端測試函數實現 ===

input_result_t backend_run_basic_tests(input_backend_t* backend) {
    if (!backend || !backend->vtable) {
        return INPUT_ERROR;
    }
    
    backend_debug_log(backend, "Running basic tests");
    
    // 測試是否準備就緒
    if (!backend->vtable->is_ready || !backend->vtable->is_ready(backend)) {
        backend_debug_log(backend, "Backend not ready");
        return INPUT_ERROR;
    }
    
    // 測試狀態獲取
    if (backend->vtable->get_state) {
        backend_state_t state = backend->vtable->get_state(backend);
        if (state != BACKEND_STATE_READY) {
            backend_debug_log(backend, "Backend state not ready: %d", state);
            return INPUT_ERROR;
        }
    }
    
    // 測試重置功能
    if (backend->vtable->reset) {
        input_result_t result = backend->vtable->reset(backend);
        if (result != INPUT_SUCCESS) {
            backend_debug_log(backend, "Backend reset failed: %s", input_get_error_string(result));
            return result;
        }
    }
    
    // 測試輸入緩衝區清空
    if (backend->vtable->flush_input) {
        input_result_t result = backend->vtable->flush_input(backend);
        if (result != INPUT_SUCCESS) {
            backend_debug_log(backend, "Input flush failed: %s", input_get_error_string(result));
            return result;
        }
    }
    
    backend_debug_log(backend, "Basic tests passed");
    return INPUT_SUCCESS;
}

input_result_t backend_test_timeout(input_backend_t* backend, int timeout_ms) {
    if (!backend || !backend->vtable || !backend->vtable->get_input) {
        return INPUT_ERROR;
    }
    
    backend_debug_log(backend, "Testing timeout functionality with %d ms", timeout_ms);
    
    // 創建測試選項
    input_options_t options = input_create_default_options(INPUT_TYPE_CHARACTER);
    options.timeout_ms = timeout_ms;
    options.prompt = "Timeout test (don't press anything): ";
    options.auto_submit = true;
    
    input_response_t response;
    uint32_t start_time = (uint32_t)time(NULL) * 1000; // 簡化時間戳
    
    input_result_t result = backend->vtable->get_input(backend, &options, &response);
    
    uint32_t end_time = (uint32_t)time(NULL) * 1000;
    uint32_t elapsed = end_time - start_time;
    
    input_response_cleanup(&response);
    
    if (result == INPUT_TIMEOUT) {
        backend_debug_log(backend, "Timeout test passed (elapsed: %u ms)", elapsed);
        return INPUT_SUCCESS;
    } else {
        backend_debug_log(backend, "Timeout test failed: %s", input_get_error_string(result));
        return INPUT_ERROR;
    }
}

input_result_t backend_test_cancel(input_backend_t* backend) {
    if (!backend || !backend->vtable || !backend->vtable->cancel_input) {
        return INPUT_ERROR;
    }
    
    backend_debug_log(backend, "Testing cancel functionality");
    
    // 測試取消功能
    input_result_t result = backend->vtable->cancel_input(backend);
    
    if (result == INPUT_SUCCESS) {
        backend_debug_log(backend, "Cancel test passed");
        return INPUT_SUCCESS;
    } else {
        backend_debug_log(backend, "Cancel test failed: %s", input_get_error_string(result));
        return result;
    }
}