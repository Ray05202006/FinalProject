#include <stdio.h>
#include <stdlib.h>
#include "getinput.h"

int main() {
    int value;
    int result;
    
    printf("Quick test for negative number support:\n");
    printf("Enter a number: ");
    
    result = getinput(&value);
    
    switch (result) {
        case 0:
            printf("SUCCESS! Input value: %d\n", value);
            if (value < 0) {
                printf("✓ Negative number support working!\n");
            } else {
                printf("✓ Positive number support working!\n");
            }
            break;
        case -1:
            printf("ERROR: Invalid input or EOF\n");
            break;
        case -2:
            printf("EMPTY: Empty input detected, value set to: %d\n", value);
            break;
        default:
            printf("UNEXPECTED: Return code: %d\n", result);
            break;
    }
    
    return 0;
}