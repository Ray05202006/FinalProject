# Makefile for Twisted Fables TUI Test

# Compiler and flags
CC = gcc
CFLAGS = -Wall -g -I./API -I./src/core -I./src/Interface -I./src/tui # Added include paths
LDFLAGS = -lncurses -lm # Added -lm for math library if vector.c or others need it

# Source files
# List all .c files needed for the tui_test executable
SRCS = src/tui/tui.c \
       src/Interface/interface.c \
       src/core/game_engine.c \
       API/vector.c

# Object files directory
OBJDIR = obj

# Generate object file names by replacing .c with .o and prepending OBJDIR
# Ensure unique object file names if source files in different dirs have the same name (not an issue here)
OBJS = $(patsubst src/tui/%.c,$(OBJDIR)/tui_%.o,$(filter src/tui/%.c,$(SRCS))) \
       $(patsubst src/Interface/%.c,$(OBJDIR)/interface_%.o,$(filter src/Interface/%.c,$(SRCS))) \
       $(patsubst src/core/%.c,$(OBJDIR)/core_%.o,$(filter src/core/%.c,$(SRCS))) \
       $(patsubst API/%.c,$(OBJDIR)/api_%.o,$(filter API/%.c,$(SRCS)))

# Executable name
TARGET = tui_test

# Default target
all: $(TARGET)

# Rule to build the executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Create object directory if it doesn't exist
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Pattern rule to compile .c files from src/tui into .o files in OBJDIR
$(OBJDIR)/tui_%.o: src/tui/%.c src/tui/tui.h API/architecture.h src/core/game_engine.h src/Interface/interface.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from src/Interface into .o files in OBJDIR
$(OBJDIR)/interface_%.o: src/Interface/%.c src/Interface/interface.h src/core/game_engine.h API/architecture.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from src/core into .o files in OBJDIR
$(OBJDIR)/core_%.o: src/core/%.c src/core/game_engine.h API/architecture.h API/vector.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from API into .o files in OBJDIR
$(OBJDIR)/api_%.o: API/%.c API/vector.h API/architecture.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Clean up build files
clean:
	rm -f $(TARGET) $(OBJDIR)/*.o
	rmdir --ignore-fail-on-non-empty $(OBJDIR)

# Phony targets (targets that don't represent files)
.PHONY: all clean
