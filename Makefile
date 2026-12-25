# Twisted Fables

CC ?= gcc
CFLAGS ?= -g -O1
CFLAGS += -Wall
LDLIBS = -lncursesw -lm

BUILD = build
ENGINE_SRCS := $(filter-out src/tui/tui_main.c, $(wildcard src/core/*.c src/character/*.c src/util/*.c \
                 src/Interface/*.c src/bot/*.c src/tui/*.c)) API/vector.c
GAME_SRCS := $(ENGINE_SRCS) src/tui/tui_main.c
SCENARIO_SRCS := $(ENGINE_SRCS) src/testing/test_main.c src/testing/test_framework.c
CORE_SRCS := $(wildcard src/engine/*.c src/engine/states/*.c src/data/*.c)
PLAYTEST_SRCS := $(ENGINE_SRCS) tests/playtest.c tests/engine_port.c

# The play-test runs instrumented, so an out-of-range access fails the game.
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all

all: tui_test

tui_test: $(GAME_SRCS:%.c=$(BUILD)/release/%.o)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

test_main: $(SCENARIO_SRCS:%.c=$(BUILD)/release/%.o)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/playtest: $(PLAYTEST_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CFLAGS) $(SANITIZE) -o $@ $^ $(LDLIBS)

CORE_FLAGS = -std=c11 -D_GNU_SOURCE -Iinclude -Isrc -Wextra -Wshadow -Werror
$(CORE_SRCS:%.c=$(BUILD)/checked/%.o): CFLAGS += $(CORE_FLAGS)

$(BUILD)/release/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/checked/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(SANITIZE) -MMD -MP -c -o $@ $<

build-all: tui_test test_main

# The card table is generated, because the C code never reads the JSON file.
cards:
	python3 tools/gen_cards.py

check-cards:
	python3 tools/gen_cards.py --check

# The gate for every commit: complete bot games against the golden results.
verify: build-all check-cards $(CORE_SRCS:%.c=$(BUILD)/checked/%.o) $(BUILD)/playtest
	$(BUILD)/playtest check

# Only for a commit that changes the rules on purpose. Explain the change in
# the commit message.
record-golden: $(BUILD)/playtest
	$(BUILD)/playtest record

install-hooks:
	git config core.hooksPath tools/hooks

clean:
	rm -rf $(BUILD) tui_test test_main

-include $(wildcard $(BUILD)/*/*.d $(BUILD)/*/*/*.d $(BUILD)/*/*/*/*.d)

.PHONY: all build-all cards check-cards verify record-golden install-hooks clean
