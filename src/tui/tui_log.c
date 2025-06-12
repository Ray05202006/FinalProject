#include <time.h>
#include <stdarg.h>
#include <stdio.h>
#include "tui.h"

// ========== Logging System Implementation ==========
static FILE* tui_log_file = NULL;

void init_tui_logging() {
    tui_log_file = fopen("tui.log", "w");
    if (tui_log_file) {
        // Write initial message directly to avoid circular dependency
        fprintf(tui_log_file, "[INIT] tui logging initialized\n");
        fflush(tui_log_file);
        printf("[tui] tui logging initialized\n");
    } else {
        printf("[tui] Warning: Could not open tui.log for writing\n");
    }
}

void close_tui_logging() {
    if (tui_log_file) {
        fprintf(tui_log_file, "[CLOSE] tui logging closed\n");
        fflush(tui_log_file);
        printf("[tui] tui logging closed\n");
        fclose(tui_log_file);
        tui_log_file = NULL;
    }
}

void log_tui(const char* format, ...) {
    va_list args;
    time_t now;
    struct tm* timeinfo;
    char timestamp[32];
    
    // Get current time
    time(&now);
    timeinfo = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);
    
    // Write to log file
    if (tui_log_file) {
        fprintf(tui_log_file, "[%s] ", timestamp);
        va_start(args, format);
        vfprintf(tui_log_file, format, args);
        va_end(args);
        fprintf(tui_log_file, "\n");
        fflush(tui_log_file); // Ensure immediate write
    }
    
    // Also write to console for debugging
    printf("[tui] ");
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}