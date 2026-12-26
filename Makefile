# Twisted Fables

CC ?= gcc
CFLAGS ?= -g -O3 -mtune=native -fno-tree-vectorize -flto=auto -fno-stack-protector -fcf-protection=none -U_FORTIFY_SOURCE
CHECK_CFLAGS ?= -g -O1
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
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/rules_test: $(RULES_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/tui_checked: $(TUI_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^ $(LDLIBS)

$(BUILD)/release/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(CORE_FLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/checked/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CHECK_CFLAGS) $(CORE_FLAGS) $(WERROR) $(SANITIZE) -MMD -MP -c -o $@ $<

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

# ---------------------------------------------------------------- the web page

# Compiles C to WebAssembly on every system and needs nothing but Python.
ZIG_VERSION = 0.17.1
ZIG = $(BUILD)/zig-$(ZIG_VERSION)
WASM_CC = PYTHONPATH=$(ZIG) python3 -m ziglang cc --target=wasm32-wasi
WASM_FLAGS = -Os -s $(CORE_FLAGS) -Itests -mexec-model=reactor
BRIDGE_SRCS := $(CORE_SRCS) $(wildcard web/bridge/*.c)
HEADERS := $(wildcard include/tf/*.h src/engine/*.h web/bridge/*.h tests/*.h)

web: web/public/engine.wasm

$(ZIG):
	python3 -m pip install --quiet --target $@.part ziglang==$(ZIG_VERSION)
	mv $@.part $@

web/public/engine.wasm: $(BRIDGE_SRCS) $(HEADERS) | $(ZIG)
	$(WASM_CC) $(WASM_FLAGS) $(WERROR) -o $@ $(BRIDGE_SRCS)

$(BUILD)/engine_test.wasm: $(BRIDGE_SRCS) $(HEADERS) web/tests/inspect.c tests/dump.c | $(ZIG)
	$(WASM_CC) $(WASM_FLAGS) $(WERROR) -o $@ $(BRIDGE_SRCS) web/tests/inspect.c tests/dump.c

web/node_modules: web/package.json web/package-lock.json
	npm --prefix web ci
	touch $@

# The same rules in the browser as everywhere else, then complete games on the page.
verify-web: web $(BUILD)/engine_test.wasm $(BUILD)/playtest web/node_modules
	node web/tests/golden.mjs $(BUILD)/engine_test.wasm
	node web/tests/play.mjs $(BUILD)/engine_test.wasm $(BUILD)/playtest
	cd web && npx wrangler deploy --dry-run

serve-web: web
	node web/tests/serve.mjs

# By hand: also creates the Worker and its domain.
deploy-web: web web/node_modules
	cd web && npx wrangler deploy

# In GitHub Actions: only a new version of the Worker.
publish-web: web web/node_modules
	node web/publish.mjs

# ---------------------------------------------------------------- housekeeping

install-hooks:
	git config core.hooksPath tools/hooks

clean:
	rm -rf $(BUILD) tui_test web/public/engine.wasm

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)

.PHONY: all cards check-cards verify record-golden web verify-web serve-web deploy-web publish-web install-hooks clean
