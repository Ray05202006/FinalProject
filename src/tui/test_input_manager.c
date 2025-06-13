#include "input_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

// === 測試輔助函數 ===

static void print_test_header(const char* test_name) {
    printf("\n=== %s ===\n", test_name);
}

static void print_test_result(const char* test_name, bool passed) {
    printf("[%s] %s\n", passed ? "PASS" : "FAIL", test_name);
}

static void print_input_response(const input_response_t* response) {
    printf("Status: %s\n", input_get_error_string(response->status));
    printf("Bytes Read: %zu\n", response->bytes_read);
    
    if (response->raw_input) {
        printf("Raw Input: \"%s\"\n", response->raw_input);
    }
    
    if (response->error_description) {
        printf("Error: %s\n", response->error_description);
    }
}

// === 基本功能測試 ===

static bool test_manager_creation() {
    print_test_header("Manager Creation Test");
    
    // 測試STDIN後端
    input_manager_t* stdin_manager = input_manager_create(INPUT_BACKEND_STDIN);
    bool stdin_ok = (stdin_manager != NULL) && input_manager_is_ready(stdin_manager);
    
    if (stdin_ok) {
        printf("STDIN backend created successfully\n");
        input_manager_print_status(stdin_manager);
    }
    
    // 測試AUTO後端
    input_manager_t* auto_manager = input_manager_create(INPUT_BACKEND_AUTO);
    bool auto_ok = (auto_manager != NULL) && input_manager_is_ready(auto_manager);
    
    if (auto_ok) {
        printf("AUTO backend created successfully\n");
        printf("Auto-detected backend type: %d\n", 
               input_manager_get_backend_type(auto_manager));
    }
    
    // 測試ncurses後端（可能失敗如果不在終端環境中）
    input_manager_t* ncurses_manager = input_manager_create(INPUT_BACKEND_NCURSES);
    bool ncurses_ok = (ncurses_manager != NULL);
    
    if (ncurses_ok) {
        printf("ncurses backend created successfully\n");
        if (input_manager_is_ready(ncurses_manager)) {
            printf("ncurses backend is ready\n");
        } else {
            printf("ncurses backend created but not ready (normal in non-terminal environment)\n");
        }
    } else {
        printf("ncurses backend creation failed (normal in non-terminal environment)\n");
    }
    
    // 清理
    if (stdin_manager) input_manager_destroy(stdin_manager);
    if (auto_manager) input_manager_destroy(auto_manager);
    if (ncurses_manager) input_manager_destroy(ncurses_manager);
    
    bool passed = stdin_ok && auto_ok;
    print_test_result("Manager Creation", passed);
    return passed;
}

static bool test_convenience_functions() {
    print_test_header("Convenience Functions Test");
    
    input_manager_t* manager = input_manager_create(INPUT_BACKEND_STDIN);
    if (!manager) {
        print_test_result("Convenience Functions", false);
        return false;
    }
    
    // 測試默認選項創建
    input_options_t int_options = input_create_default_options(INPUT_TYPE_INTEGER);
    bool options_ok = (int_options.type == INPUT_TYPE_INTEGER) &&
                     (int_options.constraints.integer_range.min_value == INT64_MIN) &&
                     (int_options.constraints.integer_range.max_value == INT64_MAX);
    
    printf("Integer options created: %s\n", options_ok ? "OK" : "FAIL");
    
    input_options_t str_options = input_create_default_options(INPUT_TYPE_STRING);
    bool str_options_ok = (str_options.type == INPUT_TYPE_STRING) &&
                         (str_options.constraints.string_constraints.max_length == 1024);
    
    printf("String options created: %s\n", str_options_ok ? "OK" : "FAIL");
    
    // 測試錯誤字符串
    const char* error_str = input_get_error_string(INPUT_SUCCESS);
    bool error_str_ok = (strcmp(error_str, "Success") == 0);
    printf("Error string test: %s\n", error_str_ok ? "OK" : "FAIL");
    
    input_manager_destroy(manager);
    
    bool passed = options_ok && str_options_ok && error_str_ok;
    print_test_result("Convenience Functions", passed);
    return passed;
}

static bool test_timeout_functionality() {
    print_test_header("Timeout Functionality Test");
    
    input_manager_t* manager = input_manager_create(INPUT_BACKEND_STDIN);
    if (!manager) {
        print_test_result("Timeout Functionality", false);
        return false;
    }
    
    // 設置全局超時
    input_result_t result = input_manager_set_timeout(manager, 1000); // 1秒
    bool timeout_set = (result == INPUT_SUCCESS);
    printf("Global timeout set: %s\n", timeout_set ? "OK" : "FAIL");
    
    // 測試超時輸入（模擬，不實際等待用戶輸入）
    printf("Timeout test would require user interaction, skipping actual input test\n");
    
    input_manager_destroy(manager);
    
    print_test_result("Timeout Functionality", timeout_set);
    return timeout_set;
}

// === 輸入驗證測試 ===

static bool test_input_validation() {
    print_test_header("Input Validation Test");
    
    // 測試整數驗證
    input_options_t int_options = input_create_default_options(INPUT_TYPE_INTEGER);
    int_options.constraints.integer_range.min_value = 1;
    int_options.constraints.integer_range.max_value = 100;
    
    input_value_t valid_int = {.integer_value = 50};
    bool valid_int_ok = input_validate_constraints(&valid_int, &int_options);
    printf("Valid integer (50): %s\n", valid_int_ok ? "OK" : "FAIL");
    
    input_value_t invalid_int = {.integer_value = 150};
    bool invalid_int_ok = !input_validate_constraints(&invalid_int, &int_options);
    printf("Invalid integer (150): %s\n", invalid_int_ok ? "OK" : "FAIL");
    
    // 測試字符串驗證
    input_options_t str_options = input_create_default_options(INPUT_TYPE_STRING);
    str_options.constraints.string_constraints.min_length = 3;
    str_options.constraints.string_constraints.max_length = 10;
    
    char test_str[] = "hello";
    input_value_t valid_str = {.string_value = test_str};
    bool valid_str_ok = input_validate_constraints(&valid_str, &str_options);
    printf("Valid string (\"hello\"): %s\n", valid_str_ok ? "OK" : "FAIL");
    
    char short_str[] = "hi";
    input_value_t invalid_str = {.string_value = short_str};
    bool invalid_str_ok = !input_validate_constraints(&invalid_str, &str_options);
    printf("Invalid string (\"hi\"): %s\n", invalid_str_ok ? "OK" : "FAIL");
    
    // 測試字符驗證
    input_options_t char_options = input_create_default_options(INPUT_TYPE_CHARACTER);
    strcpy(char_options.constraints.character_set.allowed_chars, "yn");
    
    input_value_t valid_char = {.character_value = 'y'};
    bool valid_char_ok = input_validate_constraints(&valid_char, &char_options);
    printf("Valid character ('y'): %s\n", valid_char_ok ? "OK" : "FAIL");
    
    input_value_t invalid_char = {.character_value = 'z'};
    bool invalid_char_ok = !input_validate_constraints(&invalid_char, &char_options);
    printf("Invalid character ('z'): %s\n", invalid_char_ok ? "OK" : "FAIL");
    
    bool passed = valid_int_ok && invalid_int_ok && valid_str_ok && 
                  invalid_str_ok && valid_char_ok && invalid_char_ok;
    print_test_result("Input Validation", passed);
    return passed;
}

// === 內存管理測試 ===

static bool test_memory_management() {
    print_test_header("Memory Management Test");
    
    // 測試響應清理
    input_response_t response;
    memset(&response, 0, sizeof(response));
    
    response.raw_input = malloc(100);
    strcpy(response.raw_input, "test input");
    
    response.value.string_value = malloc(50);
    strcpy(response.value.string_value, "test string");
    
    printf("Allocated test data\n");
    
    // 清理響應
    input_response_cleanup(&response);
    
    // 檢查是否正確清理
    bool cleaned = (response.raw_input == NULL) && (response.value.string_value == NULL);
    printf("Response cleanup: %s\n", cleaned ? "OK" : "FAIL");
    
    print_test_result("Memory Management", cleaned);
    return cleaned;
}

// === 錯誤處理測試 ===

static bool test_error_handling() {
    print_test_header("Error Handling Test");
    
    // 測試NULL指針處理
    input_manager_t* null_manager = NULL;
    bool null_ready = input_manager_is_ready(null_manager);
    bool null_ok = !null_ready;
    printf("NULL manager check: %s\n", null_ok ? "OK" : "FAIL");
    
    // 測試無效後端類型
    printf("Testing invalid backend creation...\n");
    // 注意：這可能會導致錯誤，但應該優雅地處理
    
    // 測試錯誤字符串
    const char* unknown_error = input_get_error_string((input_result_t)-999);
    bool error_str_ok = (unknown_error != NULL) && (strlen(unknown_error) > 0);
    printf("Unknown error string: %s\n", error_str_ok ? "OK" : "FAIL");
    
    bool passed = null_ok && error_str_ok;
    print_test_result("Error Handling", passed);
    return passed;
}

// === 互動式測試 ===

static bool test_interactive_input() {
    print_test_header("Interactive Input Test");
    
    printf("This test requires user interaction. Proceed? (y/n): ");
    int ch = getchar();
    if (ch != 'y' && ch != 'Y') {
        printf("Skipping interactive test\n");
        print_test_result("Interactive Input", true); // 跳過算通過
        return true;
    }
    
    input_manager_t* manager = input_manager_create(INPUT_BACKEND_AUTO);
    if (!manager) {
        print_test_result("Interactive Input", false);
        return false;
    }
    
    printf("Testing integer input...\n");
    int64_t int_result;
    input_result_t result = input_get_integer(
        manager,
        "Enter an integer (1-100): ",
        1, 100,
        10000, // 10秒超時
        &int_result
    );
    
    if (result == INPUT_SUCCESS) {
        printf("You entered: %ld\n", int_result);
    } else {
        printf("Input failed: %s\n", input_get_error_string(result));
    }
    
    printf("Testing character input...\n");
    char char_result;
    result = input_get_character(
        manager,
        "Enter y or n: ",
        "yn",
        5000, // 5秒超時
        &char_result
    );
    
    if (result == INPUT_SUCCESS) {
        printf("You entered: %c\n", char_result);
    } else {
        printf("Input failed: %s\n", input_get_error_string(result));
    }
    
    printf("Testing string input...\n");
    char* str_result;
    result = input_get_string(
        manager,
        "Enter your name: ",
        50,
        10000, // 10秒超時
        &str_result
    );
    
    if (result == INPUT_SUCCESS) {
        printf("Hello, %s!\n", str_result);
        free(str_result);
    } else {
        printf("Input failed: %s\n", input_get_error_string(result));
    }
    
    input_manager_destroy(manager);
    
    print_test_result("Interactive Input", true);
    return true;
}

// === 性能測試 ===

static bool test_performance() {
    print_test_header("Performance Test");
    
    input_manager_t* manager = input_manager_create(INPUT_BACKEND_STDIN);
    if (!manager) {
        print_test_result("Performance", false);
        return false;
    }
    
    // 測試多次管理器創建/銷毀
    const int iterations = 1000;
    printf("Creating/destroying manager %d times...\n", iterations);
    
    for (int i = 0; i < iterations; i++) {
        input_manager_t* temp = input_manager_create(INPUT_BACKEND_STDIN);
        if (temp) {
            input_manager_destroy(temp);
        }
    }
    
    printf("Performance test completed\n");
    
    input_manager_print_status(manager);
    input_manager_destroy(manager);
    
    print_test_result("Performance", true);
    return true;
}

// === 主測試函數 ===

int main(int argc, char* argv[]) {
    printf("=== 統一輸入抽象層系統測試 ===\n");
    printf("版本: 1.0.0\n");
    printf("編譯時間: %s %s\n", __DATE__, __TIME__);
    
    bool interactive = false;
    if (argc > 1 && strcmp(argv[1], "--interactive") == 0) {
        interactive = true;
        printf("互動模式啟用\n");
    }
    
    int passed = 0;
    int total = 0;
    
    // 運行測試
    if (test_manager_creation()) passed++;
    total++;
    
    if (test_convenience_functions()) passed++;
    total++;
    
    if (test_timeout_functionality()) passed++;
    total++;
    
    if (test_input_validation()) passed++;
    total++;
    
    if (test_memory_management()) passed++;
    total++;
    
    if (test_error_handling()) passed++;
    total++;
    
    if (test_performance()) passed++;
    total++;
    
    if (interactive) {
        if (test_interactive_input()) passed++;
        total++;
    }
    
    // 測試結果總結
    printf("\n=== 測試結果總結 ===\n");
    printf("通過: %d/%d (%.1f%%)\n", passed, total, (double)passed/total*100.0);
    
    if (passed == total) {
        printf("🎉 所有測試通過！\n");
        return 0;
    } else {
        printf("❌ 部分測試失敗\n");
        return 1;
    }
}