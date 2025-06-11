#!/bin/bash

echo "=== 技能牌庫高亮顯示修正測試 ==="
echo ""
echo "此測試將驗證以下修正："
echo "1. 技能牌庫區域(玩家和對手)的高亮顯示"
echo "2. Skill type mode 中 ATK/DEF/MOV 的高亮顯示"
echo ""
echo "修正內容："
echo "- 修正了 BOX_PLAYER_SKILLS 高亮邏輯"
echo "- 增強了 SELECT_KIND_SKILL_MODE 下的視覺效果"
echo "- 添加了閃爍效果來突出當前選中的技能類型"
echo "- 改善了底部狀態列的技能類型顯示"
echo ""
echo "測試步驟："
echo "1. 導航到玩家技能牌庫 → 確認外框高亮"
echo "2. 導航到對手技能牌庫 → 確認外框高亮"
echo "3. 在技能牌庫按 Enter → 進入 skill type mode"
echo "4. 使用 ←→ 切換 ATK/DEF/MOV → 確認高亮和閃爍效果"
echo "5. 檢查底部狀態列顯示當前選中的技能類型"
echo ""
echo "修正的檔案："
echo "- src/tui/tui_display.c"
echo ""
echo "請按任意鍵啟動遊戲進行測試..."
read -n 1 -s

./tui_test