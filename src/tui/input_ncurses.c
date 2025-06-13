#include "input_backends.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <ctype.h>
#include <unistd.h>
#include <math.h>
#include <stdarg.h>
#include <sys/time.h>
#include <ncurses.h>

// === ncurses後端私有數據 ===
typedef struct {
    // 配置
    bool echo_enabled;          // 是否啟用回顯
    bool raw_mode_enabled;      // 是否啟用原始模式
    int current_timeout_ms;     // 當前超時設置
    
    // 狀態
    bool input_in_progress;     // 是否正在進行輸入
    volatile bool cancel_flag;  // 取消標志
    bool ncurses_initialized;   // ncurses是否已初始化
    
    // 緩衝區
    char input_buffer[4096];    // 輸入緩衝區
    size_t buffer_size;         // 緩衝區大小
    size_t buffer_pos;          // 緩衝區位置
    
    // 顯示位置
    int prompt_y, prompt_x;     // 提示位置
    int input_y, input_x;       // 輸入位置
    
    // 統計
    uint32_t last_response_time; // 最後響應時間
} ncurses_backend_data_t;

// === 內部工具函數 ===

static void ncurses_debug_log(const input_backend_t* backend, const char* format, ...) {
    if (!backend || !backend->debug_enabled) return;
    
    va_list args;
    va_start(args, format);
    fprintf(stderr, "[NCURSES_BACKEND] ");
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
}

static void ncurses_set_error(input_backend_t* backend, input_result_t result, const char* format, ...) {
    if (!backend) return;
    
    backend->last_result = result;
    
    va_list args;
    va_start(args, format);
    vsnprintf(backend->last_error, sizeof(backend->last_error), format, args);
    va_end(args);
    
    ncurses_debug_log(backend, "Error: %s", backend->last_error);
}

static uint32_t ncurses_get_timestamp_ms() {
    struct timeval tv;
    if (gettimeofday(&tv, NULL) == 0) {
        return (uint32_t)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
    }
    return 0;
}

// 初始化ncurses環境
static input_result_t ncurses_init_display(ncurses_backend_data_t* data) {
    if (data->ncurses_initialized) {
        return INPUT_SUCCESS;
    }
    
    if (!initscr()) {
        return INPUT_BACKEND_ERROR;
    }
    
    // 設置ncurses選項
    if (data->raw_mode_enabled) {
        raw();
    } else {
        cbreak();
    }
    
    if (!data->echo_enabled) {
        noecho();
    }
    
    keypad(stdscr, TRUE);    // 啟用功能鍵
    scrollok(stdscr, TRUE);  // 啟用滾動
    
    data->ncurses_initialized = true;
    return INPUT_SUCCESS;
}

// 清理ncurses環境
static void ncurses_cleanup_display(ncurses_backend_data_t* data) {
    if (data->ncurses_initialized) {
        endwin();
        data->ncurses_initialized = false;
    }
}

// 帶超時的字符讀取
static input_result_t ncurses_read_char_with_timeout(
    input_backend_t* backend,
    int timeout_ms,
    int* ch
) {
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    
    if (timeout_ms > 0) {
        timeout(timeout_ms);
    } else if (timeout_ms == 0) {
        nodelay(stdscr, TRUE);
    } else {
        timeout(-1); // 無超時
    }
    
    int input_ch = getch();
    
    // 恢復阻塞模式
    if (timeout_ms == 0) {
        nodelay(stdscr, FALSE);
    }
    
    if (data->cancel_flag) {
        data->cancel_flag = false;
        return INPUT_CANCELLED;
    }
    
    if (input_ch == ERR) {
        if (timeout_ms > 0) {
            return INPUT_TIMEOUT;
        }
        return INPUT_ERROR;
    }
    
    *ch = input_ch;
    return INPUT_SUCCESS;
}

// 多字符輸入處理
static input_result_t ncurses_read_string_with_timeout(
    input_backend_t* backend,
    const input_options_t* options,
    char* buffer,
    size_t buffer_size,
    size_t* bytes_read
) {
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    size_t pos = 0;
    uint32_t start_time = ncurses_get_timestamp_ms();
    
    buffer[0] = '\0';
    
    while (pos < buffer_size - 1) {
        // 檢查超時
        if (options->timeout_ms > 0) {
            uint32_t elapsed = ncurses_get_timestamp_ms() - start_time;
            if (elapsed >= (uint32_t)options->timeout_ms) {
                return INPUT_TIMEOUT;
            }
        }
        
        int ch;
        input_result_t result = ncurses_read_char_with_timeout(
            backend, 
            options->timeout_ms > 0 ? options->timeout_ms / 10 : -1, 
            &ch
        );
        
        if (result == INPUT_TIMEOUT) {
            continue; // 檢查總超時
        }
        
        if (result != INPUT_SUCCESS) {
            return result;
        }
        
        // 處理特殊按鍵
        if (ch == '\n' || ch == '\r' || ch == KEY_ENTER) {
            break; // 結束輸入
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            // 退格鍵
            if (pos > 0) {
                pos--;
                buffer[pos] = '\0';
                
                if (options->echo_input) {
                    int y, x;
                    getyx(stdscr, y, x);
                    if (x > data->input_x) {
                        mvaddch(y, x - 1, ' ');
                        move(y, x - 1);
                        refresh();
                    }
                }
            }
        } else if (ch == 27) { // ESC鍵
            if (options->allow_cancel) {
                return INPUT_CANCELLED;
            }
        } else if (isprint(ch)) {
            // 可打印字符
            buffer[pos] = (char)ch;
            pos++;
            buffer[pos] = '\0';
            
            if (options->echo_input) {
                addch(ch);
                refresh();
            }
            
            // 單字符自動提交
            if (options->auto_submit && pos == 1) {
                break;
            }
        }
        // 忽略其他控制字符
    }
    
    *bytes_read = pos;
    return INPUT_SUCCESS;
}

// 解析整數輸入
static input_result_t ncurses_parse_integer(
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
static input_result_t ncurses_parse_float(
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
static input_result_t ncurses_parse_character(
    const char* input_str,
    const input_options_t* options,
    char* result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    if (strlen(input_str) == 0) {
        return options->constraints.allow_empty ? INPUT_EMPTY : INPUT_INVALID_FORMAT;
    }
    
    char ch = input_str[0];
    
    // 檢查字符集約束
    const char* allowed = options->constraints.character_set.allowed_chars;
    if (strlen(allowed) > 0 && strchr(allowed, ch) == NULL) {
        return INPUT_INVALID_FORMAT;
    }
    
    *result = ch;
    return INPUT_SUCCESS;
}

// 解析字符串輸入
static input_result_t ncurses_parse_string(
    const char* input_str,
    const input_options_t* options,
    char** result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    size_t len = strlen(input_str);
    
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
    
    strcpy(*result, input_str);
    return INPUT_SUCCESS;
}

// 解析布爾值輸入
static input_result_t ncurses_parse_boolean(
    const char* input_str,
    const input_options_t* options,
    bool* result
) {
    if (!input_str || !options || !result) {
        return INPUT_ERROR;
    }
    
    if (strlen(input_str) == 0) {
        return options->constraints.allow_empty ? INPUT_EMPTY : INPUT_INVALID_FORMAT;
    }
    
    char ch = tolower(input_str[0]);
    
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

static input_result_t ncurses_initialize(input_backend_t* backend, const backend_config_t* config) {
    if (!backend || !config) {
        return INPUT_ERROR;
    }
    
    ncurses_backend_data_t* data = calloc(1, sizeof(ncurses_backend_data_t));
    if (!data) {
        ncurses_set_error(backend, INPUT_ERROR, "Failed to allocate private data");
        return INPUT_ERROR;
    }
    
    // 初始化私有數據
    data->echo_enabled = config->echo_by_default;
    data->raw_mode_enabled = config->raw_mode_by_default;
    data->current_timeout_ms = config->default_timeout_ms;
    data->buffer_size = sizeof(data->input_buffer);
    data->buffer_pos = 0;
    data->input_in_progress = false;
    data->cancel_flag = false;
    data->ncurses_initialized = false;
    
    backend->private_data = data;
    backend->private_data_size = sizeof(ncurses_backend_data_t);
    
    // 初始化ncurses
    input_result_t result = ncurses_init_display(data);
    if (result != INPUT_SUCCESS) {
        ncurses_set_error(backend, result, "Failed to initialize ncurses");
        free(data);
        backend->private_data = NULL;
        return result;
    }
    
    backend->state = BACKEND_STATE_READY;
    ncurses_debug_log(backend, "ncurses backend initialized");
    
    return INPUT_SUCCESS;
}

static void ncurses_cleanup(input_backend_t* backend) {
    if (!backend) return;
    
    ncurses_debug_log(backend, "Cleaning up ncurses backend");
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (data) {
        ncurses_cleanup_display(data);
        free(data);
        backend->private_data = NULL;
        backend->private_data_size = 0;
    }
    
    backend->state = BACKEND_STATE_TERMINATED;
}

static input_result_t ncurses_get_input(
    input_backend_t* backend,
    const input_options_t* options,
    input_response_t* response
) {
    if (!backend || !options || !response) {
        return INPUT_ERROR;
    }
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) {
        ncurses_set_error(backend, INPUT_BACKEND_ERROR, "Backend not initialized");
        return INPUT_BACKEND_ERROR;
    }
    
    if (data->input_in_progress) {
        ncurses_set_error(backend, INPUT_ERROR, "Input already in progress");
        return INPUT_ERROR;
    }
    
    uint32_t start_time = ncurses_get_timestamp_ms();
    data->input_in_progress = true;
    backend->state = BACKEND_STATE_BUSY;
    
    // 清空響應
    memset(response, 0, sizeof(input_response_t));
    
    // 獲取當前位置
    getyx(stdscr, data->prompt_y, data->prompt_x);
    
    // 顯示提示
    if (options->prompt) {
        printw("%s", options->prompt);
        refresh();
        getyx(stdscr, data->input_y, data->input_x);
    } else {
        data->input_y = data->prompt_y;
        data->input_x = data->prompt_x;
    }
    
    // 讀取輸入
    size_t bytes_read = 0;
    input_result_t read_result;
    
    if (options->type == INPUT_TYPE_CHARACTER && options->auto_submit) {
        // 單字符自動提交模式
        int ch;
        read_result = ncurses_read_char_with_timeout(backend, options->timeout_ms, &ch);
        if (read_result == INPUT_SUCCESS) {
            data->input_buffer[0] = (char)ch;
            data->input_buffer[1] = '\0';
            bytes_read = 1;
            
            if (options->echo_input) {
                addch(ch);
                refresh();
            }
        }
    } else {
        // 多字符輸入模式
        read_result = ncurses_read_string_with_timeout(
            backend, options, data->input_buffer, data->buffer_size, &bytes_read
        );
    }
    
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
            parse_result = ncurses_parse_integer(
                data->input_buffer, options, &response->value.integer_value);
            break;
            
        case INPUT_TYPE_FLOAT:
            parse_result = ncurses_parse_float(
                data->input_buffer, options, &response->value.float_value);
            break;
            
        case INPUT_TYPE_CHARACTER:
            parse_result = ncurses_parse_character(
                data->input_buffer, options, &response->value.character_value);
            break;
            
        case INPUT_TYPE_STRING:
            parse_result = ncurses_parse_string(
                data->input_buffer, options, &response->value.string_value);
            break;
            
        case INPUT_TYPE_BOOLEAN:
            parse_result = ncurses_parse_boolean(
                data->input_buffer, options, &response->value.boolean_value);
            break;
            
        default:
            parse_result = INPUT_ERROR;
            ncurses_set_error(backend, INPUT_ERROR, "Unsupported input type: %d", options->type);
            break;
    }
    
    uint32_t end_time = ncurses_get_timestamp_ms();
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
    
    ncurses_debug_log(backend, "Input completed: %s (%u ms)", 
                     input_get_error_string(parse_result), data->last_response_time);
    
    return parse_result;
}

static input_result_t ncurses_cancel_input(input_backend_t* backend) {
    if (!backend) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->cancel_flag = true;
    ncurses_debug_log(backend, "Input cancellation requested");
    
    return INPUT_SUCCESS;
}

static bool ncurses_is_ready(const input_backend_t* backend) {
    if (!backend) return false;
    
    const ncurses_backend_data_t* data = (const ncurses_backend_data_t*)backend->private_data;
    if (!data) return false;
    
    return backend->state == BACKEND_STATE_READY && data->ncurses_initialized;
}

static backend_state_t ncurses_get_state(const input_backend_t* backend) {
    if (!backend) return BACKEND_STATE_ERROR;
    return backend->state;
}

static input_result_t ncurses_reset(input_backend_t* backend) {
    if (!backend) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->input_in_progress = false;
    data->cancel_flag = false;
    data->buffer_pos = 0;
    backend->state = BACKEND_STATE_READY;
    
    // 清空輸入緩衝區
    memset(data->input_buffer, 0, data->buffer_size);
    
    // 清空ncurses輸入緩衝區
    flushinp();
    
    ncurses_debug_log(backend, "Backend reset");
    return INPUT_SUCCESS;
}

static input_result_t ncurses_set_timeout(input_backend_t* backend, int timeout_ms) {
    if (!backend) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->current_timeout_ms = timeout_ms;
    ncurses_debug_log(backend, "Timeout set to: %d ms", timeout_ms);
    
    return INPUT_SUCCESS;
}

static input_result_t ncurses_set_echo(input_backend_t* backend, bool enable) {
    if (!backend) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->echo_enabled = enable;
    
    if (data->ncurses_initialized) {
        if (enable) {
            echo();
        } else {
            noecho();
        }
    }
    
    ncurses_debug_log(backend, "Echo %s", enable ? "enabled" : "disabled");
    return INPUT_SUCCESS;
}

static input_result_t ncurses_set_raw_mode(input_backend_t* backend, bool enable) {
    if (!backend) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    data->raw_mode_enabled = enable;
    
    if (data->ncurses_initialized) {
        if (enable) {
            raw();
        } else {
            cbreak();
        }
    }
    
    ncurses_debug_log(backend, "Raw mode %s", enable ? "enabled" : "disabled");
    return INPUT_SUCCESS;
}

static backend_capabilities_t ncurses_get_capabilities(const input_backend_t* backend) {
    (void)backend; // 未使用參數
    return BACKEND_CAP_TIMEOUT | BACKEND_CAP_NONBLOCKING | BACKEND_CAP_CANCEL | 
           BACKEND_CAP_ECHO_CONTROL | BACKEND_CAP_RAW_MODE | BACKEND_CAP_CURSOR_CONTROL |
           BACKEND_CAP_COLOR | BACKEND_CAP_RESIZE;
}

static input_result_t ncurses_get_statistics(const input_backend_t* backend, backend_stats_t* stats) {
    if (!backend || !stats) return INPUT_ERROR;
    
    *stats = backend->stats;
    return INPUT_SUCCESS;
}

static const char* ncurses_get_last_error(const input_backend_t* backend) {
    if (!backend) return "Invalid backend";
    return backend->last_error;
}

static input_result_t ncurses_flush_input(input_backend_t* backend) {
    if (!backend) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data) return INPUT_BACKEND_ERROR;
    
    // 清空ncurses輸入緩衝區
    flushinp();
    
    // 清空內部緩衝區
    memset(data->input_buffer, 0, data->buffer_size);
    data->buffer_pos = 0;
    
    ncurses_debug_log(backend, "Input buffer flushed");
    return INPUT_SUCCESS;
}

static input_result_t ncurses_poll_input(input_backend_t* backend, bool* has_input) {
    if (!backend || !has_input) return INPUT_ERROR;
    
    ncurses_backend_data_t* data = (ncurses_backend_data_t*)backend->private_data;
    if (!data || !data->ncurses_initialized) return INPUT_BACKEND_ERROR;
    
    nodelay(stdscr, TRUE);
    int ch = getch();
    nodelay(stdscr, FALSE);
    
    if (ch == ERR) {
        *has_input = false;
    } else {
        *has_input = true;
        ungetch(ch); // 放回字符
    }
    
    return INPUT_SUCCESS;
}

static input_result_t ncurses_set_input_filter(
    input_backend_t* backend,
    bool (*filter_func)(char ch, void* user_data),
    void* user_data
) {
    (void)backend;
    (void)filter_func;
    (void)user_data;
    
    // ncurses後端暫不支持輸入過濾器
    return INPUT_ERROR;
}

// === 虛擬函數表定義 ===
static const backend_vtable_t ncurses_vtable = {
    .initialize = ncurses_initialize,
    .cleanup = ncurses_cleanup,
    .get_input = ncurses_get_input,
    .cancel_input = ncurses_cancel_input,
    .is_ready = ncurses_is_ready,
    .get_state = ncurses_get_state,
    .reset = ncurses_reset,
    .set_timeout = ncurses_set_timeout,
    .set_echo = ncurses_set_echo,
    .set_raw_mode = ncurses_set_raw_mode,
    .get_capabilities = ncurses_get_capabilities,
    .get_statistics = ncurses_get_statistics,
    .get_last_error = ncurses_get_last_error,
    .flush_input = ncurses_flush_input,
    .poll_input = ncurses_poll_input,
    .set_input_filter = ncurses_set_input_filter
};

// === 公共工廠函數 ===
input_backend_t* create_ncurses_backend(const backend_config_t* config) {
    input_backend_t* backend = calloc(1, sizeof(input_backend_t));
    if (!backend) {
        return NULL;
    }
    
    // 設置基本信息
    backend->vtable = &ncurses_vtable;
    backend->type = INPUT_BACKEND_NCURSES;
    backend->name = "ncurses Backend";
    backend->version = "1.0.0";
    backend->state = BACKEND_STATE_UNINITIALIZED;
    backend->caps = ncurses_get_capabilities(backend);
    
    // 複製配置
    if (config) {
        backend->config = *config;
    } else {
        backend->config = create_default_backend_config(INPUT_BACKEND_NCURSES);
    }
    
    // 初始化統計
    backend_stats_init(&backend->stats);
    
    backend->last_result = INPUT_SUCCESS;
    memset(backend->last_error, 0, sizeof(backend->last_error));
    backend->debug_enabled = backend->config.debug_mode;
    
    return backend;
}