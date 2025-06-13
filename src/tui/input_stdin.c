#include "input_backends.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/select.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <sys/time.h>

// === STDIN後端私有數據 ===
typedef struct {
    // 配置
    bool echo_enabled;          // 是否啟用回顯
    bool raw_mode_enabled;      // 是否啟用原始模式
    int current_timeout_ms;     // 當前超時設置
    
    // 狀態
    bool input_in_progress;     // 是否正在進行輸入
    volatile bool cancel_flag;  // 取消標志
    
    // 緩衝區
    char input_buffer[4096];    // 輸入緩衝區
    size_t buffer_size;         // 緩衝區大小
    
    // 統計
    uint32_t last_response_time; // 最後響應時間
} stdin_backend_data_t;

// === 內部工具函數 ===

static void stdin_debug_log(const input_backend_t* backend, const char* format, ...) {
    if (!backend || !backend->debug_enabled) return;
    
    va_list args;
    va_start(args, format);
    fprintf(stderr, "[STDIN_BACKEND] ");
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
}

static void stdin_set_error(input_backend_t* backend, input_result_t result, const char* format, ...) {
    if (!backend) return;
    
    backend->last_result = result;
    
    va_list args;
    va_start(args, format);
    vsnprintf(backend->last_error, sizeof(backend->last_error), format, args);
    va_end(args);
    
    stdin_debug_log(backend, "Error: %s", backend->last_error);
}

static uint32_t stdin_get_timestamp_ms() {
    struct timeval tv;
    if (gettimeofday(&tv, NULL) == 0) {
        return (uint32_t)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
    }
    return 0;
}

// 設置文件描述符為非阻塞模式
static int stdin_set_nonblocking(int fd, bool nonblocking) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return -1;
    
    if (nonblocking) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }
    
    return fcntl(fd, F_SETFL, flags);
}

// 帶超時的讀取函數
static input_result_t stdin_read_with_timeout(
    input_backend_t* backend,
    char* buffer,
    size_t buffer_size,
    int timeout_ms,
    size_t* bytes_read
) {
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    
    if (timeout_ms <= 0) {
        // 無超時，直接讀取
        if (fgets(buffer, buffer_size, stdin) == NULL) {
            if (feof(stdin)) {
                return INPUT_EOF;
            }
            return INPUT_ERROR;
        }
        *bytes_read = strlen(buffer);
        return INPUT_SUCCESS;
    }
    
    // 設置select超時
    fd_set readfds;
    struct timeval timeout;
    
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);
    
    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;
    
    int result = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);
    
    if (result == -1) {
        stdin_set_error(backend, INPUT_ERROR, "select() failed: %s", strerror(errno));
        return INPUT_ERROR;
    }
    
    if (result == 0) {
        stdin_debug_log(backend, "Input timeout after %d ms", timeout_ms);
        return INPUT_TIMEOUT;
    }
    
    if (data->cancel_flag) {
        data->cancel_flag = false;
        return INPUT_CANCELLED;
    }
    
    // 有數據可讀
    if (fgets(buffer, buffer_size, stdin) == NULL) {
        if (feof(stdin)) {
            return INPUT_EOF;
        }
        return INPUT_ERROR;
    }
    
    *bytes_read = strlen(buffer);
    return INPUT_SUCCESS;
}

// 解析整數輸入
static input_result_t stdin_parse_integer(
    const char* input_str,
    const input_options_t* options,
    int64_t* result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    // 移除前後空白
    while (isspace(*input_str)) input_str++;
    if (*input_str == '\0') {
        return options->constraints.allow_empty ? INPUT_EMPTY : INPUT_INVALID_FORMAT;
    }
    
    char* endptr;
    errno = 0;
    long long val = strtoll(input_str, &endptr, 10);
    
    // 檢查轉換錯誤
    if (errno == ERANGE) {
        return INPUT_INVALID_RANGE;
    }
    
    // 檢查是否完全轉換
    while (isspace(*endptr)) endptr++;
    if (*endptr != '\0') {
        return INPUT_INVALID_FORMAT;
    }
    
    // 檢查範圍
    if (val < options->constraints.integer_range.min_value ||
        val > options->constraints.integer_range.max_value) {
        return INPUT_INVALID_RANGE;
    }
    
    *result = (int64_t)val;
    return INPUT_SUCCESS;
}

// 解析浮點數輸入
static input_result_t stdin_parse_float(
    const char* input_str,
    const input_options_t* options,
    double* result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    // 移除前後空白
    while (isspace(*input_str)) input_str++;
    if (*input_str == '\0') {
        return options->constraints.allow_empty ? INPUT_EMPTY : INPUT_INVALID_FORMAT;
    }
    
    char* endptr;
    errno = 0;
    double val = strtod(input_str, &endptr);
    
    // 檢查轉換錯誤
    if (errno == ERANGE) {
        return INPUT_INVALID_RANGE;
    }
    
    // 檢查是否完全轉換
    while (isspace(*endptr)) endptr++;
    if (*endptr != '\0') {
        return INPUT_INVALID_FORMAT;
    }
    
    // 檢查範圍
    if (val < options->constraints.float_range.min_value ||
        val > options->constraints.float_range.max_value) {
        return INPUT_INVALID_RANGE;
    }
    
    *result = val;
    return INPUT_SUCCESS;
}

// 解析字符輸入
static input_result_t stdin_parse_character(
    const char* input_str,
    const input_options_t* options,
    char* result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    // 移除前後空白
    while (isspace(*input_str)) input_str++;
    if (*input_str == '\0') {
        return options->constraints.allow_empty ? INPUT_EMPTY : INPUT_INVALID_FORMAT;
    }
    
    char ch = *input_str;
    
    // 檢查字符集約束
    const char* allowed = options->constraints.character_set.allowed_chars;
    if (strlen(allowed) > 0 && strchr(allowed, ch) == NULL) {
        return INPUT_INVALID_FORMAT;
    }
    
    *result = ch;
    return INPUT_SUCCESS;
}

// 解析字符串輸入
static input_result_t stdin_parse_string(
    const char* input_str,
    const input_options_t* options,
    char** result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    size_t len = strlen(input_str);
    
    // 移除換行符
    if (len > 0 && input_str[len - 1] == '\n') {
        len--;
    }
    
    // 檢查長度約束
    if (len < options->constraints.string_constraints.min_length ||
        len > options->constraints.string_constraints.max_length) {
        return INPUT_INVALID_RANGE;
    }
    
    if (len == 0 && !options->constraints.allow_empty) {
        return INPUT_EMPTY;
    }
    
    // 分配內存並複製字符串
    *result = malloc(len + 1);
    if (!*result) {
        return INPUT_ERROR;
    }
    
    strncpy(*result, input_str, len);
    (*result)[len] = '\0';
    
    return INPUT_SUCCESS;
}

// 解析布爾值輸入
static input_result_t stdin_parse_boolean(
    const char* input_str,
    const input_options_t* options,
    bool* result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    // 移除前後空白
    while (isspace(*input_str)) input_str++;
    if (*input_str == '\0') {
        return options->constraints.allow_empty ? INPUT_EMPTY : INPUT_INVALID_FORMAT;
    }
    
    char ch = tolower(*input_str);
    
    switch (ch) {
        case 'y':
        case '1':
        case 't':  // true
            *result = true;
            return INPUT_SUCCESS;
            
        case 'n':
        case '0':
        case 'f':  // false
            *result = false;
            return INPUT_SUCCESS;
            
        default:
            return INPUT_INVALID_FORMAT;
    }
}

// === 虛擬函數表實現 ===

static input_result_t stdin_initialize(input_backend_t* backend, const backend_config_t* config) {
    if (!backend || !config) {
        return INPUT_ERROR;
    }
    
    stdin_backend_data_t* data = calloc(1, sizeof(stdin_backend_data_t));
    if (!data) {
        stdin_set_error(backend, INPUT_ERROR, "Failed to allocate private data");
        return INPUT_ERROR;
    }
    
    // 初始化私有數據
    data->echo_enabled = config->echo_by_default;
    data->raw_mode_enabled = config->raw_mode_by_default;
    data->current_timeout_ms = config->default_timeout_ms;
    data->buffer_size = sizeof(data->input_buffer);
    data->input_in_progress = false;
    data->cancel_flag = false;
    
    backend->private_data = data;
    backend->private_data_size = sizeof(stdin_backend_data_t);
    backend->state = BACKEND_STATE_READY;
    
    stdin_debug_log(backend, "STDIN backend initialized");
    return INPUT_SUCCESS;
}

static void stdin_cleanup(input_backend_t* backend) {
    if (!backend) return;
    
    stdin_debug_log(backend, "Cleaning up STDIN backend");
    
    if (backend->private_data) {
        free(backend->private_data);
        backend->private_data = NULL;
        backend->private_data_size = 0;
    }
    
    backend->state = BACKEND_STATE_TERMINATED;
}

static input_result_t stdin_get_input(
    input_backend_t* backend,
    const input_options_t* options,
    input_response_t* response
) {
    if (!backend || !options || !response) {
        return INPUT_ERROR;
    }
    
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    if (!data) {
        stdin_set_error(backend, INPUT_BACKEND_ERROR, "Backend not initialized");
        return INPUT_BACKEND_ERROR;
    }
    
    if (data->input_in_progress) {
        stdin_set_error(backend, INPUT_ERROR, "Input already in progress");
        return INPUT_ERROR;
    }
    
    uint32_t start_time = stdin_get_timestamp_ms();
    data->input_in_progress = true;
    backend->state = BACKEND_STATE_BUSY;
    
    // 清空響應
    memset(response, 0, sizeof(input_response_t));
    
    // 顯示提示
    if (options->prompt) {
        printf("%s", options->prompt);
        if (options->echo_input) {
            fflush(stdout);
        }
    }
    
    // 讀取輸入
    size_t bytes_read = 0;
    input_result_t read_result = stdin_read_with_timeout(
        backend, data->input_buffer, data->buffer_size,
        options->timeout_ms, &bytes_read
    );
    
    data->input_in_progress = false;
    backend->state = BACKEND_STATE_READY;
    
    if (read_result != INPUT_SUCCESS) {
        backend->stats.failed_inputs++;
        if (read_result == INPUT_TIMEOUT) {
            backend->stats.timeout_inputs++;
        } else if (read_result == INPUT_CANCELLED) {
            backend->stats.cancelled_inputs++;
        }
        return read_result;
    }
    
    response->bytes_read = bytes_read;
    
    // 保存原始輸入
    response->raw_input = malloc(bytes_read + 1);
    if (response->raw_input) {
        strcpy(response->raw_input, data->input_buffer);
    }
    
    // 根據類型解析輸入
    input_result_t parse_result = INPUT_SUCCESS;
    
    switch (options->type) {
        case INPUT_TYPE_INTEGER:
            parse_result = stdin_parse_integer(
                data->input_buffer, options, &response->value.integer_value);
            break;
            
        case INPUT_TYPE_FLOAT:
            parse_result = stdin_parse_float(
                data->input_buffer, options, &response->value.float_value);
            break;
            
        case INPUT_TYPE_CHARACTER:
            parse_result = stdin_parse_character(
                data->input_buffer, options, &response->value.character_value);
            break;
            
        case INPUT_TYPE_STRING:
            parse_result = stdin_parse_string(
                data->input_buffer, options, &response->value.string_value);
            break;
            
        case INPUT_TYPE_BOOLEAN:
            parse_result = stdin_parse_boolean(
                data->input_buffer, options, &response->value.boolean_value);
            break;
            
        default:
            parse_result = INPUT_ERROR;
            stdin_set_error(backend, INPUT_ERROR, "Unsupported input type: %d", options->type);
            break;
    }
    
    uint32_t end_time = stdin_get_timestamp_ms();
    data->last_response_time = end_time - start_time;
    
    // 更新統計
    backend->stats.total_inputs++;
    if (parse_result == INPUT_SUCCESS) {
        backend->stats.successful_inputs++;
    } else {
        backend->stats.failed_inputs++;
    }
    
    backend_stats_update(&backend->stats, parse_result, data->last_response_time);
    
    response->status = parse_result;
    if (parse_result != INPUT_SUCCESS) {
        response->error_description = input_get_error_string(parse_result);
    }
    
    stdin_debug_log(backend, "Input completed: %s (%u ms)", 
                   input_get_error_string(parse_result), data->last_response_time);
    
    return parse_result;
}

static input_result_t stdin_cancel_input(input_backend_t* backend) {
    if (!backend) return INPUT_ERROR;
    
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->cancel_flag = true;
    stdin_debug_log(backend, "Input cancellation requested");
    
    return INPUT_SUCCESS;
}

static bool stdin_is_ready(const input_backend_t* backend) {
    if (!backend) return false;
    return backend->state == BACKEND_STATE_READY;
}

static backend_state_t stdin_get_state(const input_backend_t* backend) {
    if (!backend) return BACKEND_STATE_ERROR;
    return backend->state;
}

static input_result_t stdin_reset(input_backend_t* backend) {
    if (!backend) return INPUT_ERROR;
    
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->input_in_progress = false;
    data->cancel_flag = false;
    backend->state = BACKEND_STATE_READY;
    
    // 清空輸入緩衝區
    memset(data->input_buffer, 0, data->buffer_size);
    
    stdin_debug_log(backend, "Backend reset");
    return INPUT_SUCCESS;
}

static input_result_t stdin_set_timeout(input_backend_t* backend, int timeout_ms) {
    if (!backend) return INPUT_ERROR;
    
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->current_timeout_ms = timeout_ms;
    stdin_debug_log(backend, "Timeout set to: %d ms", timeout_ms);
    
    return INPUT_SUCCESS;
}

static input_result_t stdin_set_echo(input_backend_t* backend, bool enable) {
    if (!backend) return INPUT_ERROR;
    
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->echo_enabled = enable;
    stdin_debug_log(backend, "Echo %s", enable ? "enabled" : "disabled");
    
    return INPUT_SUCCESS;
}

static input_result_t stdin_set_raw_mode(input_backend_t* backend, bool enable) {
    if (!backend) return INPUT_ERROR;
    
    stdin_backend_data_t* data = (stdin_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->raw_mode_enabled = enable;
    stdin_debug_log(backend, "Raw mode %s", enable ? "enabled" : "disabled");
    
    // 注意：stdin後端的原始模式實現比較有限
    // 完整的原始模式需要使用termios
    
    return INPUT_SUCCESS;
}

static backend_capabilities_t stdin_get_capabilities(const input_backend_t* backend) {
    (void)backend; // 未使用參數
    return BACKEND_CAP_TIMEOUT | BACKEND_CAP_CANCEL | BACKEND_CAP_ECHO_CONTROL;
}

static input_result_t stdin_get_statistics(const input_backend_t* backend, backend_stats_t* stats) {
    if (!backend || !stats) return INPUT_ERROR;
    
    *stats = backend->stats;
    return INPUT_SUCCESS;
}

static const char* stdin_get_last_error(const input_backend_t* backend) {
    if (!backend) return "Invalid backend";
    return backend->last_error;
}

static input_result_t stdin_flush_input(input_backend_t* backend) {
    if (!backend) return INPUT_ERROR;
    
    // 清空標準輸入緩衝區
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
    
    stdin_debug_log(backend, "Input buffer flushed");
    return INPUT_SUCCESS;
}

static input_result_t stdin_poll_input(input_backend_t* backend, bool* has_input) {
    if (!backend || !has_input) return INPUT_ERROR;
    
    fd_set readfds;
    struct timeval timeout = {0, 0}; // 非阻塞
    
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);
    
    int result = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout);
    
    if (result == -1) {
        stdin_set_error(backend, INPUT_ERROR, "select() failed in poll: %s", strerror(errno));
        return INPUT_ERROR;
    }
    
    *has_input = (result > 0 && FD_ISSET(STDIN_FILENO, &readfds));
    return INPUT_SUCCESS;
}

static input_result_t stdin_set_input_filter(
    input_backend_t* backend,
    bool (*filter_func)(char ch, void* user_data),
    void* user_data
) {
    (void)backend;
    (void)filter_func;
    (void)user_data;
    
    // stdin後端暫不支持輸入過濾器
    return INPUT_ERROR;
}

// === 虛擬函數表定義 ===
static const backend_vtable_t stdin_vtable = {
    .initialize = stdin_initialize,
    .cleanup = stdin_cleanup,
    .get_input = stdin_get_input,
    .cancel_input = stdin_cancel_input,
    .is_ready = stdin_is_ready,
    .get_state = stdin_get_state,
    .reset = stdin_reset,
    .set_timeout = stdin_set_timeout,
    .set_echo = stdin_set_echo,
    .set_raw_mode = stdin_set_raw_mode,
    .get_capabilities = stdin_get_capabilities,
    .get_statistics = stdin_get_statistics,
    .get_last_error = stdin_get_last_error,
    .flush_input = stdin_flush_input,
    .poll_input = stdin_poll_input,
    .set_input_filter = stdin_set_input_filter
};

// === 公共工廠函數 ===
input_backend_t* create_stdin_backend(const backend_config_t* config) {
    input_backend_t* backend = calloc(1, sizeof(input_backend_t));
    if (!backend) {
        return NULL;
    }
    
    // 設置基本信息
    backend->vtable = &stdin_vtable;
    backend->type = INPUT_BACKEND_STDIN;
    backend->name = "STDIN Backend";
    backend->version = "1.0.0";
    backend->state = BACKEND_STATE_UNINITIALIZED;
    backend->caps = stdin_get_capabilities(backend);
    
    // 複製配置
    if (config) {
        backend->config = *config;
    } else {
        backend->config = create_default_backend_config(INPUT_BACKEND_STDIN);
    }
    
    // 初始化統計
    backend_stats_init(&backend->stats);
    
    backend->last_result = INPUT_SUCCESS;
    memset(backend->last_error, 0, sizeof(backend->last_error));
    backend->debug_enabled = backend->config.debug_mode;
    
    return backend;
}