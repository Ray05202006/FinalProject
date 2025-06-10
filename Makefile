# Makefile for Twisted Fables TUI Test

# Compiler and flags
CC = gcc
CFLAGS = -Wall -g -I./API -I./src/core -I./src/Interface -I./src/tui -DSTANDALONE_MODE
LDFLAGS = -lncursesw -lm

# Source files - organized by module
TUI_SRCS = src/tui/tui_main.c \
           src/tui/tui_display.c \
           src/tui/tui_input.c \
           src/tui/tui_validation.c \
           src/tui/tui_character.c \
           src/tui/tui_gamemode.c \
           src/tui/tui_game_loop.c

CORE_SRCS = src/core/game_engine.c \
            src/core/card_effects.c \
            src/core/validation.c

UTIL_SRCS = src/util/card.c \
            src/util/card_data.c \
            src/character/character_manager.c \
            src/Interface/interface.c

API_SRCS = API/vector.c

# All source files
SRCS = $(TUI_SRCS) $(CORE_SRCS) $(UTIL_SRCS) $(API_SRCS)

# Object files directory
OBJDIR = obj

# Generate object file names
OBJS = $(OBJDIR)/tui_main.o \
       $(OBJDIR)/tui_display.o \
       $(OBJDIR)/tui_input.o \
       $(OBJDIR)/tui_validation.o \
       $(OBJDIR)/tui_character.o \
       $(OBJDIR)/tui_gamemode.o \
       $(OBJDIR)/tui_game_loop.o \
       $(OBJDIR)/game_engine.o \
       $(OBJDIR)/card_effects.o \
       $(OBJDIR)/validation.o \
       $(OBJDIR)/card.o \
       $(OBJDIR)/card_data.o \
       $(OBJDIR)/character_manager.o \
       $(OBJDIR)/interface.o \
       $(OBJDIR)/vector.o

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

# Specific compilation rules for different source directories
$(OBJDIR)/tui_main.o: src/tui/tui_main.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/tui_display.o: src/tui/tui_display.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/tui_input.o: src/tui/tui_input.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/tui_validation.o: src/tui/tui_validation.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/tui_character.o: src/tui/tui_character.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/tui_gamemode.o: src/tui/tui_gamemode.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/tui_game_loop.o: src/tui/tui_game_loop.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/game_engine.o: src/core/game_engine.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/card_effects.o: src/core/card_effects.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/validation.o: src/core/validation.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/card.o: src/util/card.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/card_data.o: src/util/card_data.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/character_manager.o: src/character/character_manager.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/interface.o: src/Interface/interface.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/vector.o: API/vector.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Clean up build files
clean:
	rm -f $(TARGET) $(OBJDIR)/*.o
	rmdir --ignore-fail-on-non-empty $(OBJDIR)

# Show the current structure
info:
	@echo "Source files:"
	@echo "  TUI: $(TUI_SRCS)"
	@echo "  Core: $(CORE_SRCS)"
	@echo "  Utilities: $(UTIL_SRCS)"
	@echo "  API: $(API_SRCS)"
	@echo "Object files: $(OBJS)"
	@echo "Target: $(TARGET)"

# Phony targets
.PHONY: all clean info