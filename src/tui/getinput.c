#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<ctype.h>
#include<errno.h>
#include<limits.h>

// Simplified input system - no global manager needed for basic functionality
// Initialize input system (placeholder for future enhanced features)
void init_input_system(void) {
    // Currently no initialization needed for basic stdin input
    // Future: Initialize input_manager when ready
}

// Cleanup input system (placeholder for future enhanced features)
void cleanup_input_system(void) {
    // Currently no cleanup needed for basic stdin input
    // Future: Cleanup input_manager when ready
}

/**
 * Get integer input with enhanced negative number support
 * @param ch: Pointer to store the parsed integer value
 * @return: 0 on success, -1 on error/EOF, -2 on empty input
 */
int getinput(int *ch) {
    if (ch == NULL) {
        return -1; // Invalid parameter
    }
    
    char buffer[256];
    
    // Clear any previous input buffer
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        if (feof(stdin)) {
            return -1; // EOF reached
        }
        if (ferror(stdin)) {
            return -1; // Input error
        }
        return -1; // Other error
    }
    
    // Check for empty input or immediate newline
    size_t len = strlen(buffer);
    if (len == 0) {
        return -1; // Shouldn't happen with fgets, but safety check
    }
    
    // Handle immediate newline (empty input)
    if (len == 1 && (buffer[0] == '\n' || buffer[0] == '\r')) {
        *ch = 0; // Empty input defaults to 0
        return -2; // Special return code for empty input
    }
    
    // Remove trailing newline if present
    if (buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
        len--;
    }
    
    // Handle carriage return (Windows line ending)
    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
        len--;
    }
    
    // Check for empty string after newline removal
    if (len == 0) {
        *ch = 0;
        return -2;
    }
    
    // Handle single character input (including negative sign)
    if (len == 1) {
        if (isdigit((unsigned char)buffer[0])) {
            *ch = buffer[0] - '0';  // Convert single digit to number
            return 0;
        } else if (buffer[0] == '-') {
            // Single minus sign, invalid
            return -1;
        } else {
            *ch = (int)buffer[0];   // Store ASCII value for non-digit characters
            return 0;
        }
    }
    
    // Handle multi-character input (numbers, including negative)
    char *endptr;
    errno = 0; // Clear errno before conversion
    long val = strtol(buffer, &endptr, 10);
    
    // Check for conversion errors
    if (errno == ERANGE) {
        return -1; // Number out of range
    }
    
    // Check if entire string was converted
    if (*endptr != '\0') {
        return -1; // Invalid characters in input
    }
    
    // Check for integer overflow
    if (val > INT_MAX || val < INT_MIN) {
        return -1; // Value out of int range
    }
    
    *ch = (int)val;
    return 0;
}

/**
 * Enhanced input function with timeout support (simplified implementation)
 * @param ch: Pointer to store the parsed integer value
 * @param timeout_ms: Timeout in milliseconds (-1 for no timeout)
 * @return: 0 on success, -1 on error/EOF, -2 on empty input, -3 on timeout
 */
int getinput_with_timeout(int *ch, int timeout_ms) {
    // For now, ignore timeout and just call regular getinput
    // TODO: Implement proper timeout functionality when input_manager is stable
    (void)timeout_ms; // Suppress unused parameter warning
    return getinput(ch);
}

/**
 * Get character input (simplified implementation)
 * @param prompt: User prompt message
 * @param allowed_chars: String of allowed characters (NULL for any)
 * @param timeout_ms: Timeout in milliseconds (-1 for no timeout)
 * @return: Character on success, -1 on error, -2 on timeout
 */
int getchar_input(const char* prompt, const char* allowed_chars, int timeout_ms) {
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    
    // Simple implementation: read one character
    int ch = getchar();
    if (ch == EOF) {
        return -1;
    }
    
    // Check allowed characters if specified
    if (allowed_chars && strchr(allowed_chars, ch) == NULL) {
        return -1; // Character not allowed
    }
    
    (void)timeout_ms; // Suppress unused parameter warning
    return ch;
}

/**
 * Get string input (simplified implementation)
 * @param prompt: User prompt message
 * @param buffer: Buffer to store the string
 * @param buffer_size: Size of the buffer
 * @param timeout_ms: Timeout in milliseconds (-1 for no timeout)
 * @return: 0 on success, -1 on error, -2 on timeout
 */
int getstring_input(const char* prompt, char* buffer, size_t buffer_size, int timeout_ms) {
    if (!buffer || buffer_size == 0) {
        return -1; // Invalid parameters
    }
    
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    
    if (fgets(buffer, buffer_size, stdin) == NULL) {
        return -1; // Error reading
    }
    
    // Remove trailing newline if present
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    }
    
    (void)timeout_ms; // Suppress unused parameter warning
    return 0;
}