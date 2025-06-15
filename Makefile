# Makefile for Twisted Fables TUI Test

# Compiler and flags
CC = gcc
CFLAGS = -Wall -g -I./API -I./src/character -I./src/core -I./src/Interface -I./src/tui -I./src/testing -I./src/bot -DSTANDALONE_MODE
LDFLAGS = -lncursesw -lm

# Source files - organized by module
CHARACTER_SRCS = src/character/character_manager.c \
                 src/character/snowWhite_functions.c \
                 src/character/redHood_functions.c \
                 src/character/sleepingBeauty_functions.c \
                 src/character/alice_functions.c \
                 src/character/dorothy_functions.c \
                 src/character/kaguya_functions.c \
                 src/character/matchGirl_functions.c \
                 src/character/mermaid_functions.c \
                 src/character/mulan_functions.c \
                 src/character/scheherazade_functions.c


TUI_SRCS = src/tui/tui_main.c \
           src/tui/tui_display.c \
           src/tui/tui_input.c \
           src/tui/tui_validation.c \
           src/tui/tui_character.c \
           src/tui/tui_gamemode.c \
           src/tui/tui_game_loop.c \
           src/tui/getinput.c

BOT_SRCS = src/bot/bot.c \
           src/bot/bot_strategy.c \
           src/bot/character_strategies.c

CORE_SRCS = src/core/game_engine.c \
            src/core/card_effects.c \
            src/core/energy_system.c \
            src/core/validation.c \
            src/core/state_machine.c \
            src/core/persistent_effects.c \
            src/core/event_system.c

UTIL_SRCS = src/util/card.c \
            src/util/card_data.c \
            src/util/json_parser.c \
            src/Interface/interface.c

API_SRCS = API/vector.c

# All source files
SRCS = $(CHARACTER_SRCS) $(TUI_SRCS) $(BOT_SRCS) $(CORE_SRCS) $(UTIL_SRCS) $(API_SRCS)

# Object files directory
OBJDIR = obj

# Generate object file names
OBJS = $(OBJDIR)/tui_main.o \
       $(OBJDIR)/tui_display.o \
       $(OBJDIR)/tui_input.o \
       $(OBJDIR)/tui_log.o \
       $(OBJDIR)/tui_validation.o \
       $(OBJDIR)/tui_character.o \
       $(OBJDIR)/tui_gamemode.o \
       $(OBJDIR)/tui_game_loop.o \
       $(OBJDIR)/getinput.o \
       $(OBJDIR)/game_engine.o \
       $(OBJDIR)/state_machine.o \
       $(OBJDIR)/card_effects.o \
       $(OBJDIR)/energy_system.o \
       $(OBJDIR)/persistent_effects.o \
       $(OBJDIR)/validation.o \
       $(OBJDIR)/card.o \
       $(OBJDIR)/card_data.o \
       $(OBJDIR)/json_parser.o \
       $(OBJDIR)/character_manager.o \
       $(OBJDIR)/snowWhite_functions.o \
       $(OBJDIR)/redHood_functions.o \
       $(OBJDIR)/sleepingBeauty_functions.o \
       $(OBJDIR)/alice_functions.o \
       $(OBJDIR)/dorothy_functions.o \
       $(OBJDIR)/kaguya_functions.o \
       $(OBJDIR)/matchGirl_functions.o \
       $(OBJDIR)/mermaid_functions.o \
       $(OBJDIR)/mulan_functions.o \
       $(OBJDIR)/scheherazade_functions.o \
       $(OBJDIR)/bot.o \
       $(OBJDIR)/bot_strategy.o \
       $(OBJDIR)/character_strategies.o \
       $(OBJDIR)/interface.o \
       $(OBJDIR)/vector.o


# Executable names
TARGET = tui_test
TEST_TARGET = test_main
CLEANUP_TEST_TARGET = test_cleanup_system

# Testing source files
TEST_SRCS = src/testing/test_main.c src/testing/test_framework.c
TEST_OBJS = $(OBJDIR)/test_main.o $(OBJDIR)/test_framework.o

# Core objects needed for testing (excluding tui_main.o)
CORE_OBJS = $(filter-out $(OBJDIR)/tui_main.o, $(OBJS))

# Default target
all: $(TARGET)

# Rule to build the test executable
$(TEST_TARGET): $(TEST_OBJS) $(CORE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Rule to build the main executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Rule to build the cleanup system test
$(CLEANUP_TEST_TARGET): src/testing/test_cleanup_system.c $(CORE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Test targets
test: $(TEST_TARGET)
	./$(TEST_TARGET)

test-cleanup: $(CLEANUP_TEST_TARGET)
	./$(CLEANUP_TEST_TARGET)

# Custom scenario targets
test-custom: $(TEST_TARGET)
	./$(TEST_TARGET) custom --interactive

test-load-scenario: $(TEST_TARGET)
	@echo "Usage: make test-load-scenario SCENARIO=scenario_name"
	@if [ -n "$(SCENARIO)" ]; then \
		./$(TEST_TARGET) load-scenario --load $(SCENARIO) --interactive; \
	else \
		echo "Please specify SCENARIO=name"; \
	fi

# Build both executables
build-all: $(TARGET) $(TEST_TARGET)
	@echo "Built both tui_test and test_main successfully"

# Create object directory if it doesn't exist
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Pattern rules for compiling different source directories
$(OBJDIR)/%.o: src/tui/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: src/core/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: src/util/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: src/character/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: src/Interface/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: src/testing/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: API/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJDIR)/%.o: src/bot/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Clean up build files
clean:
	rm -f $(TARGET) $(TEST_TARGET) $(CLEANUP_TEST_TARGET) $(OBJDIR)/*.o
	rm -f launch_*.sh
	rm -rf scenarios/

# Show the current structure
info:
	@echo "Source files:"
	@echo "  Character: $(CHARACTER_SRCS)"
	@echo "  TUI: $(TUI_SRCS)"
	@echo "  Core: $(CORE_SRCS)"
	@echo "  Bot: $(BOT_SRCS)"
	@echo "  Utilities: $(UTIL_SRCS)"
	@echo "  API: $(API_SRCS)"
	@echo "Object files: $(OBJS)"
	@echo "Targets: $(TARGET) $(TEST_TARGET)"

# Phony targets
.PHONY: all clean info test test-cleanup test-custom test-load-scenario build-all