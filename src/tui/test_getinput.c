#include <stdio.h>
#include <stdlib.h>
#include "getinput.h"

int main() {
    int result;
    int value;
    
    printf("Testing unified input system with negative number support:\n");
    
    // Initialize input system
    init_input_system();
    
    // Test 1: Basic integer input
    printf("Test 1: Enter any integer (including negative): ");
    result = getinput(&value);
    
    switch (result) {
        case 0:
            printf("Success! Input value: %d\n", value);
            break;
        case -1:
            printf("Error: Invalid input or EOF\n");
            break;
        case -2:
            printf("Empty input detected, value set to: %d\n", value);
            break;
        case -3:
            printf("Timeout occurred\n");
            break;
        default:
            printf("Unexpected return code: %d\n", result);
            break;
    }
    
    // Test 2: Input with timeout
    printf("\nTest 2: Enter integer with 5 second timeout: ");
    result = getinput_with_timeout(&value, 5000);
    
    switch (result) {
        case 0:
            printf("Success! Input value: %d\n", value);
            break;
        case -1:
            printf("Error: Invalid input or EOF\n");
            break;
        case -2:
            printf("Empty input detected, value set to: %d\n", value);
            break;
        case -3:
            printf("Timeout occurred after 5 seconds\n");
            break;
        default:
            printf("Unexpected return code: %d\n", result);
            break;
    }
    
    // Test 3: Character input
    printf("\nTest 3: Character input test:\n");
    int ch = getchar_input("Enter a character (y/n): ", "yYnN", 3000);
    if (ch >= 0) {
        printf("Character entered: '%c'\n", (char)ch);
    } else if (ch == -2) {
        printf("Character input timed out\n");
    } else {
        printf("Character input error\n");
    }
    
    // Test 4: String input
    printf("\nTest 4: String input test:\n");
    char buffer[100];
    result = getstring_input("Enter a string: ", buffer, sizeof(buffer), 10000);
    if (result == 0) {
        printf("String entered: '%s'\n", buffer);
    } else if (result == -2) {
        printf("String input timed out\n");
    } else {
        printf("String input error\n");
    }
    
    // Cleanup
    cleanup_input_system();
    
    printf("\nAll tests completed!\n");
    return 0;
}