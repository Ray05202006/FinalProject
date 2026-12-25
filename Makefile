# Twisted Fables

CC ?= gcc
CFLAGS ?= -g -O1
LDLIBS = -lncursesw
BUILD = build

CORE_SRCS := $(wildcard src/engine/*.c src/engine/states/*.c src/characters/*.c src/data/*.c src/ai/*.c)
TUI_SRCS := $(CORE_SRCS) $(wildcard src/ui/tui/*.c)
PLAYTEST_SRCS := $(CORE_SRCS) $(wildcard tests/*.c)
RULES_SRCS := $(CORE_SRCS) $(wildcard tests/rules/*.c)

# The checks run instrumented, so an out-of-range access fails the game.
CORE_FLAGS = -std=c11 -D_GNU_SOURCE -Iinclude -Isrc -Wall -Wextra -Wshadow
WERROR = -Werror
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all

all: tui_test

tui_test: $(TUI_SRCS:%.c=$(BUILD)/release/%.o)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/playtest: $(PLAYTEST_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/rules_test: $(RULES_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/tui_checked: $(TUI_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CFLAGS) $(SANITIZE) -o $@ $^ $(LDLIBS)

$(BUILD)/release/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(CORE_FLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/checked/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(CORE_FLAGS) $(WERROR) $(SANITIZE) -MMD -MP -c -o $@ $<

# The card table is generated, because the C code never reads the JSON file.
cards:
	python3 tools/gen_cards.py

check-cards:
	python3 tools/gen_cards.py --check

# The gate for every commit: the rules one by one, complete games through the
# terminal, then complete bot games against the golden results.
verify: tui_test check-cards $(BUILD)/rules_test $(BUILD)/tui_checked $(BUILD)/playtest
	$(BUILD)/rules_test
	python3 tests/tui_games.py $(BUILD)/tui_checked
	$(BUILD)/playtest check

# Only for a commit that changes the rules on purpose. Explain the change in
# the commit message.
record-golden: $(BUILD)/playtest
	$(BUILD)/playtest record

install-hooks:
	git config core.hooksPath tools/hooks

clean:
	rm -rf $(BUILD) tui_test

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)

.PHONY: all cards check-cards verify record-golden install-hooks clean
