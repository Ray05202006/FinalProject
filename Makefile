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
NEURAL_SRCS := $(CORE_SRCS) $(wildcard tests/neural/*.c)

# The checks run instrumented, so an out-of-range access fails the game.
CORE_FLAGS = -std=c11 -D_GNU_SOURCE -Iinclude -Isrc -I$(BUILD) -Wall -Wextra -Wshadow
WERROR = -Werror
SANITIZE = -fsanitize=address,undefined -fno-sanitize-recover=all

all: tui_test

tui_test: $(TUI_SRCS:%.c=$(BUILD)/release/%.o)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/playtest: $(PLAYTEST_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/rules_test: $(RULES_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/neural_test: $(NEURAL_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^

$(BUILD)/tui_checked: $(TUI_SRCS:%.c=$(BUILD)/checked/%.o)
	$(CC) $(CHECK_CFLAGS) $(SANITIZE) -o $@ $^ $(LDLIBS)

# One bot against another, see tools/match.c.
$(BUILD)/match: $(CORE_SRCS:%.c=$(BUILD)/release/%.o) $(BUILD)/release/tools/match.o
	$(CC) $(CFLAGS) -o $@ $^ -lm -lpthread

$(BUILD)/release/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(CORE_FLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/checked/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CHECK_CFLAGS) $(CORE_FLAGS) $(WERROR) $(SANITIZE) -MMD -MP -c -o $@ $<

# The numbers of the neural bot, as a list that every C compiler can include.
NETWORK = $(BUILD)/neural_network.inc
$(NETWORK): src/data/neural_network.bin
	@mkdir -p $(@D)
	od -An -v -tu1 $< | sed 's/  *\([0-9]\)/\1/; s/  */,/g; s/$$/,/' > $@

$(BUILD)/release/src/ai/neural.o $(BUILD)/checked/src/ai/neural.o $(BUILD)/traced/src/ai/neural.o: $(NETWORK)

# The card table is generated, because the C code never reads the JSON file.
cards:
	python3 tools/gen_cards.py

check-cards:
	python3 tools/gen_cards.py --check

# The gate for every commit: the rules one by one, complete games through the
# terminal, then complete bot games against the golden results.
verify: tui_test check-cards $(BUILD)/rules_test $(BUILD)/neural_test $(BUILD)/tui_checked $(BUILD)/playtest
	$(BUILD)/rules_test
	$(BUILD)/neural_test check
	python3 tests/tui_games.py $(BUILD)/tui_checked
	$(BUILD)/playtest check

# Only for a commit that changes the rules or the neural bot on purpose. Explain the
# change in the commit message.
record-golden: $(BUILD)/playtest $(BUILD)/neural_test
	$(BUILD)/playtest record
	$(BUILD)/neural_test record

# ---------------------------------------------------------------- the specification

# The rules of the whole game in Lean, see spec/README.md. Linux only.
LEAN_VERSION = 4.37.1
LEAN_SHA256 = dd354d8f12414de3ca9c53290c70c38f4272bd6d6c9b659da24fd3438873bea1
LEAN = $(BUILD)/lean-$(LEAN_VERSION)
LEAN_URL = https://github.com/leanprover/lean4/releases/download/v$(LEAN_VERSION)/lean-$(LEAN_VERSION)-linux.tar.zst
LAKE = $(LEAN)/bin/lake
COMPARE = $(BUILD)/spec/bin/compare
SPEC_PARTS = 0 1 2 3 4 5 6 7

$(LEAN):
	@mkdir -p $@.part
	curl -sSfL --retry 3 -o $@.part/lean.tar.zst $(LEAN_URL)
	echo "$(LEAN_SHA256)  $@.part/lean.tar.zst" | sha256sum -c --quiet
	tar --zstd -xf $@.part/lean.tar.zst -C $@.part --strip-components=1
	rm $@.part/lean.tar.zst
	mv $@.part $@

$(BUILD)/traced/%.o: %.c
	@mkdir -p $(@D)
	$(CC) -O1 $(CORE_FLAGS) $(WERROR) -MMD -MP -c -o $@ $<

$(BUILD)/trace: $(CORE_SRCS:%.c=$(BUILD)/traced/%.o) $(BUILD)/traced/spec/trace.o
	$(CC) -o $@ $^

# Fails when a proof does not hold any more or is missing.
prove: | $(if $(filter $(LEAN)/%,$(LAKE)),$(LEAN))
	$(LAKE) --dir spec build

# Fails when the C engine does anything else than the specification says.
compare-%: prove $(BUILD)/trace
	$(BUILD)/trace $*00 100 | $(COMPARE) > $(BUILD)/seen-$*

# Fails also when a card or a decision has never turned up.
verify-spec: prove $(SPEC_PARTS:%=compare-%)
	$(COMPARE) total $(SPEC_PARTS:%=$(BUILD)/seen-%)

# ---------------------------------------------------------------- the web page

# Compiles C to WebAssembly on every system and needs nothing but Python.
ZIG_VERSION = 0.17.1
ZIG = $(BUILD)/zig-$(ZIG_VERSION)
WASM_CC = PYTHONPATH=$(ZIG) python3 -m ziglang cc --target=wasm32-wasi
WASM_FLAGS = -Os -s $(CORE_FLAGS) -Itests -mexec-model=reactor
BRIDGE_SRCS := $(CORE_SRCS) $(wildcard web/bridge/*.c)
HEADERS := $(wildcard include/tf/*.h src/engine/*.h src/ai/*.h web/bridge/*.h tests/*.h)

web: web/public/engine.wasm

$(ZIG):
	python3 -m pip install --quiet --target $@.part ziglang==$(ZIG_VERSION)
	mv $@.part $@

web/public/engine.wasm: $(BRIDGE_SRCS) $(HEADERS) $(NETWORK) | $(ZIG)
	$(WASM_CC) $(WASM_FLAGS) $(WERROR) -o $@ $(BRIDGE_SRCS)

$(BUILD)/engine_test.wasm: $(BRIDGE_SRCS) $(HEADERS) $(NETWORK) web/tests/inspect.c tests/dump.c | $(ZIG)
	$(WASM_CC) $(WASM_FLAGS) $(WERROR) -o $@ $(BRIDGE_SRCS) web/tests/inspect.c tests/dump.c

web/node_modules: web/package.json web/package-lock.json
	npm --prefix web ci
	touch $@

# The same rules in the browser as everywhere else, then complete games on the page.
# PICTURES=folder also takes screenshots, of chosen positions and of the games.
verify-web: web $(BUILD)/engine_test.wasm $(BUILD)/playtest web/node_modules
	node web/tests/golden.mjs $(BUILD)/engine_test.wasm
	node web/tests/ways.mjs $(BUILD)/engine_test.wasm
	node web/tests/moves.mjs $(BUILD)/engine_test.wasm
	node web/tests/cache.mjs $(BUILD)/engine_test.wasm
	node web/tests/instinct.mjs $(BUILD)/engine_test.wasm
	node web/tests/questions.mjs $(BUILD)/engine_test.wasm
	node web/tests/follow.mjs $(BUILD)/engine_test.wasm $(PICTURES)
	$(if $(PICTURES),node web/tests/look.mjs $(BUILD)/engine_test.wasm $(PICTURES))
	node web/tests/play.mjs $(BUILD)/engine_test.wasm $(BUILD)/playtest $(PICTURES)
	cd web && npx wrangler deploy --dry-run

# How fast the bots are and how large the page is, in the browser. PAGES="URL..." measures
# other pages.
speed-web: web web/node_modules
	node web/tests/speed.mjs $(PAGES)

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

.PHONY: all cards check-cards verify record-golden prove verify-spec web verify-web speed-web serve-web deploy-web publish-web install-hooks clean
