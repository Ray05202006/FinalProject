# 扭曲童話卡牌遊戲 (Twisted Fables)

## 專案簡介
扭曲童話是一款卡牌遊戲實作，featuring 重新想像的童話角色，如火柴女孩、美人魚和愛麗絲。遊戲包含角色特定的卡牌效果、狀態轉換和被動能力，以回合制策略形式呈現。

本專案實作了遊戲的核心引擎、角色能力、卡牌系統、狀態管理以及基於文字的使用者介面 (TUI) 供遊戲使用。

## 系統需求

### 基本需求
- Linux 作業系統
- GCC 編譯器 (建議版本 9.0 或更高)
- Make 建構系統
- Bash shell

### 相依性
- 標準 C 函式庫
- JSON 解析能力 (用於卡牌數據)

## 安裝指南

1. 複製儲存庫:
```bash
git clone <repository-url>
cd FinalProject
```

2. 確保您安裝了必要的相依性:
```bash
# 對於 Ubuntu/Debian 系統
sudo apt-get update
sudo apt-get install build-essential
```

## 編譯指南

### 使用 Makefile
專案包含一個 Makefile 以便於編譯:

```bash
# 編譯整個專案
make all

# 編譯特定測試
make test_match_girl_phase3_4
make simple_match_girl_test
make minimal_real_test
```

### 手動編譯
您也可以使用 GCC 手動編譯個別檔案:

```bash
gcc -g src/<file>.c -o <output_name>
```

### 執行測試
包含多個測試腳本以驗證功能:

```bash
# 執行卡牌數據測試
./run_carddata_tests.sh

# 執行特定測試執行檔
./simple_match_girl_test
./test_match_girl_phase3_4
./minimal_real_test
```

## 使用指南

### 遊戲結構
遊戲遵循回合制結構，包含以下階段:
1. 抽牌階段
2. 主要階段
3. 攻擊階段
4. 結束階段

每個角色都有獨特的能力和被動效果，可以在這些階段影響遊戲進行。

### 遊戲操作
1. 通過執行編譯後的執行檔啟動遊戲:
```bash
./tui_test
```

2. 使用鍵盤指令導航文字介面:
   - 使用方向鍵進行導航
   - Enter/Space 選擇卡牌或行動
   - Q 強制結束遊戲
   - ESC 返回上一個選單

3. 在您的回合中:
   - 在抽牌階段抽取卡牌
   - 在主要階段從手牌中使用卡牌
   - 在攻擊階段攻擊對手的角色或直接攻擊
   - 結束您的回合以進行對手的回合

### 偵錯和日誌
遊戲產生幾個日誌檔案，對偵錯有用:
- `engine.log` - 核心遊戲引擎日誌
- `card_debug.log` - 卡牌互動詳細資訊
- `hand_debug.log` - 手牌管理操作
- `tui.log` - 介面事件

## 專案架構

程式碼組織為幾個關鍵組件:
- `API/` - 核心介面和資料結構
- `src/` - 遊戲機制的主要原始碼
- `assets/` - 遊戲資料檔案，包括卡牌資訊

有關遊戲實作的詳細技術資訊，請參考 `log/` 目錄中的文件檔案。

## 貢獻
請參閱 `log/` 目錄中的開發路線圖和實作計劃，了解正在進行的開發和未來計劃的資訊。

## 授權
[授權資訊]
