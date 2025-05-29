#!/bin/bash
# Simple build script for Twisted Fables

echo "=== Building Twisted Fables ==="

# Clean and prepare
rm -f tui_test
rm -rf obj/
mkdir -p obj

# Compile flags
CFLAGS="-Wall -g -I./API -I./src/core -I./src/Interface -I./src/tui -DSTANDALONE_MODE"
LDFLAGS="-lncurses -lm"

# Compile all source files
echo "Compiling source files..."

gcc $CFLAGS -c -o obj/vector.o API/vector.c && \
gcc $CFLAGS -c -o obj/card.o src/util/card.c && \
gcc $CFLAGS -c -o obj/interface.o src/Interface/interface.c && \
gcc $CFLAGS -c -o obj/character_manager.o src/character/character_manager.c && \
gcc $CFLAGS -c -o obj/game_engine.o src/core/game_engine.c && \
gcc $CFLAGS -c -o obj/tui_display.o src/tui/tui_display.c && \
gcc $CFLAGS -c -o obj/tui_input.o src/tui/tui_input.c && \
gcc $CFLAGS -c -o obj/tui_character.o src/tui/tui_character.c && \
gcc $CFLAGS -c -o obj/tui_gamemode.o src/tui/tui_gamemode.c && \
gcc $CFLAGS -c -o obj/tui_game_loop.o src/tui/tui_game_loop.c && \
gcc $CFLAGS -c -o obj/tui_main.o src/tui/tui_main.c

if [ $? -eq 0 ]; then
    echo "Compilation successful. Linking..."
    gcc $CFLAGS -o tui_test obj/*.o $LDFLAGS
    
    if [ $? -eq 0 ]; then
        echo "=== Build Successful! ==="
        echo "Run: ./tui_test"
        ls -la tui_test
    else
        echo "=== Linking Failed! ==="
    fi
else
    echo "=== Compilation Failed! ==="
fi
