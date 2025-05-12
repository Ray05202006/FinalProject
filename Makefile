# Plugin shared libraries directory
PLUGIN_DIR = characters/plugins
# All character plugin sources (exclude factory)
PLUGIN_SRCS = $(filter-out src/characters/character_factory.c,$(wildcard src/characters/*.c))
# Corresponding .so targets
PLUGINS = $(patsubst src/characters/%.c,$(PLUGIN_DIR)/%.so,$(PLUGIN_SRCS))

# Main build
all: test $(PLUGINS)

# Plugin build rule
$(PLUGIN_DIR)/%.so: src/characters/%.c
	@mkdir -p $(PLUGIN_DIR)
	$(CC) $(CFLAGS) -fPIC -shared $< -o $@

# Rest of the Makefile...
