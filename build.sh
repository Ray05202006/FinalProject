# 清理和準備
cd /home/raylinux/CP113-2/FinalProject
rm -f tui_test && rm -rf obj/ && mkdir -p obj

# 編譯標誌
CFLAGS="-Wall -g -I./API -I./src/core -I./src/Interface -I./src/tui -DSTANDALONE_MODE"
LDFLAGS="-lncurses -lm"

# 逐個編譯源文件
gcc $CFLAGS -c -o obj/vector.o API/vector.c
gcc $CFLAGS -c -o obj/card.o src/util/card.c
gcc $CFLAGS -c -o obj/interface.o src/Interface/interface.c
gcc $CFLAGS -c -o obj/character_manager.o src/character/character_manager.c
gcc $CFLAGS -c -o obj/game_engine.o src/core/game_engine.c
gcc $CFLAGS -c -o obj/tui_display.o src/tui/tui_display.c
gcc $CFLAGS -c -o obj/tui_input.o src/tui/tui_input.c
gcc $CFLAGS -c -o obj/tui_character.o src/tui/tui_character.c
gcc $CFLAGS -c -o obj/tui_gamemode.o src/tui/tui_gamemode.c
gcc $CFLAGS -c -o obj/tui_game_loop.o src/tui/tui_game_loop.c
gcc $CFLAGS -c -o obj/tui_main.o src/tui/tui_main.c

# 鏈接可執行文件
gcc $CFLAGS -o tui_test obj/*.o $LDFLAGS

# 執行測試
./tui_test