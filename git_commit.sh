# Git提交腳本 - 修正編譯錯誤

# 查看當前狀態
echo "=== Current Git Status ==="
git status

echo -e "\n=== Adding modified files ==="
git add .

echo -e "\n=== Committing fixes ==="
git commit -m "fix: resolve compilation errors

- Replace receive_in with receive in tui_main.c
- Remove duplicate run_tui function from tui_main.c 
- Fix removeVector to eraseVector in game_engine.c
- Add missing headers in tui_game_loop.c (stdbool.h, stdlib.h, stdio.h)
- Improve random seeding in card.c to avoid unused function warning
- Create debug build script for better error diagnosis

Compilation issues fixed:
- Multiple definition of run_tui
- Undefined reference to removeVector  
- Undefined reference to receive_in
- Missing type definitions for bool"

echo -e "\n=== Commit completed ==="
