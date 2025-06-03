# 🔧 Help Screen 修正 - v1.2

## 🐛 **問題描述**
用戶按 'h' 鍵後，help screen 立即切換回來，沒有等待用戶按鍵確認。

## 🔍 **根本原因**
```c
timeout(100); // 設置了 100ms 非阻塞輸入
ch = getch(); // 受到 timeout 影響

// 當調用 display_help_screen() 時
getch(); // 也受到相同的 timeout 影響，100ms 後自動返回
```

## ✅ **修正方案**

### 1. **修正 `src/tui/tui_game_loop.c`**
```c
} else if (ch == 'h' || ch == 'H') {
    // 暫時禁用 timeout，切換到阻塞模式
    timeout(-1);
    display_help_screen(&game_state);  
    // 恢復 timeout 設置
    timeout(100);
}
```

### 2. **增強 `src/tui/tui_display.c` 中的 `display_help_screen()`**
- ✅ 新增詳細的遊戲操作說明
- ✅ 顯示當前遊戲狀態資訊
- ✅ 更清楚的返回提示
- ✅ 在返回前清理畫面

## 🎮 **修正後的行為**
1. 按 'h' 鍵 → 切換到 help screen
2. Help screen 顯示完整幫助資訊
3. 畫面底部顯示 "Press ANY KEY to return..."
4. **等待用戶按任意鍵** ⭐ (關鍵修正)
5. 按任意鍵 → 清理畫面並返回遊戲

## 📁 **修改的檔案**
- `src/tui/tui_game_loop.c` - timeout 處理邏輯
- `src/tui/tui_display.c` - help screen 實現增強

## 🧪 **測試方法**
```bash
./build_v1.2.sh
./tui_test
# 在遊戲中按 'h' 鍵測試
```

## 📋 **技術細節**
- `timeout(-1)`: 阻塞模式，getch() 等待用戶輸入
- `timeout(100)`: 非阻塞模式，100ms 後返回 ERR
- 正確的模式切換確保 help screen 行為符合預期

---
**修正版本**: v1.2  
**修正日期**: $(date)  
**狀態**: ✅ Help Screen 正常運作
