#ifndef GETINPUT_H
#define GETINPUT_H

#include <stddef.h>

// === 向後兼容的輸入函數 ===

/**
 * Get integer input from user (backward compatible)
 * Now supports negative numbers via unified input manager
 * @param ch: Pointer to store the parsed integer value
 * @return: 0 on success, -1 on error/EOF, -2 on empty input
 */
int getinput(int *ch);

/**
 * Get integer input with timeout support
 * @param ch: Pointer to store the parsed integer value
 * @param timeout_ms: Timeout in milliseconds (-1 for no timeout)
 * @return: 0 on success, -1 on error/EOF, -2 on empty input, -3 on timeout
 */
int getinput_with_timeout(int *ch, int timeout_ms);

// === 新的統一輸入函數 ===

/**
 * Get character input using unified input manager
 * @param prompt: User prompt message
 * @param allowed_chars: String of allowed characters (NULL for any)
 * @param timeout_ms: Timeout in milliseconds (-1 for no timeout)
 * @return: Character on success, -1 on error, -2 on timeout
 */
int getchar_input(const char* prompt, const char* allowed_chars, int timeout_ms);

/**
 * Get string input using unified input manager
 * @param prompt: User prompt message
 * @param buffer: Buffer to store the string
 * @param buffer_size: Size of the buffer
 * @param timeout_ms: Timeout in milliseconds (-1 for no timeout)
 * @return: 0 on success, -1 on error, -2 on timeout
 */
int getstring_input(const char* prompt, char* buffer, size_t buffer_size, int timeout_ms);

// === 系統初始化函數 ===

/**
 * Initialize the global input system (call once at startup)
 */
void init_input_system(void);

/**
 * Cleanup the global input system (call at shutdown)
 */
void cleanup_input_system(void);

#endif // GETINPUT_H