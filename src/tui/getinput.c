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
    if(buffer[strlen(buffer) - 1] == '\n') {
        buffer[strlen(buffer) - 1] = '\0'; // Remove newline character
    }
    if(strlen(buffer)>1){
        //是否純數字
        int is_digit = 1;
        for(int i = 0; buffer[i]!='\0'; i++) {
            if(!isdigit((unsigned char)buffer[i])) {
                is_digit = 0;
                break;
            }
        }
        if(is_digit) {
            *ch = atoi(buffer); // Convert to integer
            return 0; // Success
        } else {
            return -1; // Invalid input
        }
        
    }
    else if(strlen(buffer)==1){
            *ch = atoi(buffer[0]); // Convert single character to integer
            return 0; // Success
}