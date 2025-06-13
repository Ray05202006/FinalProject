#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

// 簡單測試原有的 getinput 函數而不使用 input_manager
extern int getinput_original(int *ch);

// 添加原始版本的 getinput
int getinput_original(int *ch) {
    if (ch == NULL) {
        return -1;
    }
    
    char buffer[256];
    
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return -1;
    }
    
    // 移除換行符
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
        len--;
    }
    
    if (len == 0) {
        *ch = 0;
        return -2;
    }
    
    // 處理負數
    char *endptr;
    long val = strtol(buffer, &endptr, 10);
    
    if (*endptr != '\0') {
        return -1;
    }
    
    if (val > INT_MAX || val < INT_MIN) {
        return -1;
    }
    
    *ch = (int)val;
    return 0;
}

int main() {
    int value;
    int result;
    
    printf("Testing original getinput with negative number support:\n");
    printf("Enter a number (including negative): ");
    
    result = getinput_original(&value);
    
    switch (result) {
        case 0:
            printf("Success! Input value: %d\n", value);
            break;
        case -1:
            printf("Error: Invalid input\n");
            break;
        case -2:
            printf("Empty input, value: %d\n", value);
            break;
        default:
            printf("Unexpected result: %d\n", result);
            break;
    }
    
    return 0;
}