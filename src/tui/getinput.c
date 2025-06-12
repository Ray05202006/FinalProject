#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<ctype.h>

int getinput(int *ch){
    char buffer[256];
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return -1; // EOF or error
    }
    if(strlen(buffer)==0) {
        return -1; // No input
    }
    if(buffer[0]==10 || buffer[0]=='\n' || buffer[0]=='\r') {
        *ch = NULL; // No input, return NULL
        return -2;
    }
    if(buffer[strlen(buffer) - 1] == '\n') {
        buffer[strlen(buffer) - 1] = '\0'; // Remove newline character
    }

    if(strlen(buffer)==1){
        if(isdigit((unsigned char)buffer[0])) {
            *ch = buffer[0] - '0';  // Convert digit to number
        } else {
            *ch = (int)buffer[0];   // Store ASCII value for non-digit
        }
        return 0;
    }
    
    // Handle potential negative numbers
    char *endptr;
    long val = strtol(buffer, &endptr, 10);
    
    // Check if conversion was successful and entire string was used
    if (*endptr == '\0') {
        *ch = (int)val;
        return 0;
    }
    
    return -1; // Invalid input
}