### TODO List
2025/06/09
# 這個TODO List是用來記錄目前的開發進度和未來的計畫

## Priority 1
- [x] 恢復因為測試而更動的地方(如：初始位置、遊戲開始的初始牌庫等)
- [x] 遊戲開始的初始牌庫中的1階移動攻擊防禦各3張應該從basicBuyDeck中取得
- [x] 設計一個測試用的程式，能針對要測試的不同功能修改各種牌庫或數據
- [x] 玩家錯誤的輸入要在客戶端就被擋下
- [x] 擋下玩家錯誤的輸入後，應該要有提示訊息顯示在TUI上
- [x] 擋下玩家錯誤的輸入後，應該要把牌庫中的牌還原到原本出牌前的狀態(把被擋下的牌還回到手牌中)
- [x] 修正: 打出手牌index為雙位數時，會被遊戲刷新給覆蓋掉的問題

## Priority 2
- [x] 攻擊牌的攻擊範圍應該要能夠顯示在TUI上(透過改變地圖上格子的顏色或其他方式)
- [x] 應該要在輸入每個攻擊牌時就自動檢查攻擊範圍內是否有敵人
- [x] TUI中應該要有對方的血量、防禦力、攻擊力等資訊(與ATK:%d DEF:%d MOV:%d同一行)
- [x] TUI要能透過card id來顯示牌的名字，並加入功能，如：選擇特定牌可以顯示該牌的詳細描述(在TwistedFables_Introduction.md中有描述)

## Priority 3
- [ ] 能瀏覽技能供應牌庫，並且選擇特定技能牌可以顯示該牌的詳細描述
- [ ] Implement missing state handlers (USE_SKILL, CHOOSE_TARGET, etc.)
- [ ] Test and verify all game states work correctly with new display