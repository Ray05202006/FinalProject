# Makefile for Twisted Fables TUI Test

# Compiler and flags
CC = gcc
CFLAGS = -Wall -g -I./API -I./src/core -I./src/Interface -I./src/tui -DSTANDALONE_MODE # Added STANDALONE_MODE flag
LDFLAGS = -lncurses -lm # Added -lm for math library if vector.c or others need it

# Source files
# List all .c files needed for the tui_test executable
SRCS = src/tui/tui_main.c \
       src/tui/tui_display.c \
       src/tui/tui_input.c \
       src/tui/tui_character.c \
       src/tui/tui_gamemode.c \
       src/tui/tui_game_loop.c \
       src/Interface/interface.c \
       src/core/game_engine.c \
       src/character/character_manager.c \
       src/util/card.c \
       API/vector.c

# Object files directory
OBJDIR = obj

# Generate object file names by replacing .c with .o and prepending OBJDIR
# Ensure unique object file names based on the directory and filename
OBJS = $(OBJDIR)/tui_main.o \
       $(OBJDIR)/tui_display.o \
       $(OBJDIR)/tui_input.o \
       $(OBJDIR)/tui_character.o \
       $(OBJDIR)/tui_gamemode.o \
       $(OBJDIR)/tui_game_loop.o \
       $(OBJDIR)/interface_interface.o \
       $(OBJDIR)/core_game_engine.o \
       $(OBJDIR)/character_character_manager.o \
       $(OBJDIR)/util_card.o \
       $(OBJDIR)/api_vector.o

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
$(OBJDIR)/tui_%.o: src/tui/tui_%.c src/tui/tui.h API/architecture.h src/core/game_engine.h src/Interface/interface.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule for tui_game_loop.c (new file)
$(OBJDIR)/tui_game_loop.o: src/tui/tui_game_loop.c src/tui/tui.h API/architecture.h src/core/game_engine.h src/Interface/interface.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from src/Interface into .o files in OBJDIR
$(OBJDIR)/interface_%.o: src/Interface/%.c src/Interface/interface.h src/core/game_engine.h API/architecture.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from src/core into .o files in OBJDIR
$(OBJDIR)/core_%.o: src/core/%.c src/core/game_engine.h API/architecture.h API/vector.h src/character/character_manager.h src/util/card.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from API into .o files in OBJDIR
$(OBJDIR)/api_%.o: API/%.c API/vector.h API/architecture.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from src/character into .o files in OBJDIR
$(OBJDIR)/character_%.o: src/character/%.c src/character/character_manager.h API/architecture.h src/util/card.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Pattern rule to compile .c files from src/util into .o files in OBJDIR
$(OBJDIR)/util_%.o: src/util/%.c src/util/card.h API/architecture.h API/vector.h src/core/game_engine.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Clean up build files
clean:
	rm -f $(TARGET) $(OBJDIR)/*.o
	rmdir --ignore-fail-on-non-empty $(OBJDIR)

# Phony targets (targets that don't represent files)
.PHONY: all clean
