# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

這是一個 C 語言實作的《扭曲寓言 Twisted Fables》卡牌對戰遊戲，支援 TUI 介面、AI 對戰和完整的遊戲引擎。遊戲支援 10 個童話角色，每個角色有獨特的技能系統和特殊機制。

## Build and Development Commands

### Build Commands
```bash
# Build main TUI executable
make

# Build test executable
make test_main

# Build both targets
make all

# Clean build artifacts
rm -f tui_test test_main obj/*.o
```

### Test Commands
```bash
# Run unit tests
./test_main

# Run specific test scenarios
./test_focus_rules     # Focus rules tests
./test_energy_system   # Energy system tests
./test_card_debug      # Card debug tests

# Run combat tests
./test_combat.sh

# Test specific functionality
./test_highlight_fix.sh
./test_enter_behavior.sh
```

### Development Utilities
```bash
# View build information
make info

# Check current directory structure
ls -la

# Monitor logs during development
tail -f engine.log
tail -f tui.log
```

## Architecture Overview

### Core System Architecture
- **Game Engine** (`src/core/`): 狀態機驅動的遊戲核心，包含 56 個不同的遊戲狀態
- **Character System** (`src/character/`): 10 個角色的專屬技能實作
- **Energy System** (`src/core/energy_system.c`): 統一的能量管理系統
- **TUI Interface** (`src/tui/`): ncurses 基礎的終端使用者介面
- **AI System** (`src/bot/`): 電腦對手的策略實作

### State Machine System
遊戲使用複雜的狀態機系統，定義在 `API/architecture.h` 的 `enum state`：
- 56 個不同的遊戲狀態處理各種遊戲情況
- 角色專屬狀態支援特殊技能和機制
- 統一的狀態處理架構透過 `state_handler` 結構體

### Character-Specific Systems
每個角色都有獨特的機制：
- **愛麗絲**: 身份變換系統 (紅心皇后/瘋帽子/柴郡貓)
- **睡美人**: 覺醒/沉睡TOKEN系統
- **花木蘭**: 氣TOKEN系統
- **白雪公主**: 毒藥牌機制
- **美人魚**: 觸手TOKEN系統
- **火柴女孩**: 火柴牌回收機制
- **桃樂絲**: 連擊TOKEN系統
- **山魯佐德**: 命運TOKEN系統

## Code Organization

### Module Structure
```
src/
├── core/          # Game engine, energy system, validation
├── character/     # Character-specific implementations
├── tui/          # Terminal user interface
├── bot/          # AI system
├── util/         # Utilities (cards, JSON parsing)
├── testing/      # Test framework
└── Interface/    # API interfaces
```

### Key Files
- `API/architecture.h`: 核心資料結構和狀態定義
- `src/core/game_engine.h`: 遊戲引擎核心函數
- `src/core/energy_system.h`: 能量系統API
- `Makefile`: 編譯配置，模組化結構

## Development Guidelines

### Character Implementation Status
目前實作的角色：
- ✅ 小紅帽 (`redHood_functions.c`)
- ✅ 白雪公主 (`snowWhite_functions.c`) 
- ✅ 睡美人 (`sleepingBeauty_functions.c`)
- ❌ 其他角色功能檔案在 Makefile 中被註釋掉

### Adding New Characters
1. 在 `src/character/` 創建角色功能檔案
2. 實作角色專屬的狀態處理函數
3. 在 `Makefile` 中取消註釋對應的編譯目標
4. 在 `character_manager.c` 中註冊角色函數

### Energy System Integration
使用統一的 O 值計算系統：
- 所有卡牌效果透過 `calculate_o_value()` 計算
- 能量消耗透過 `consume_skill_card_energy_cost()` 處理
- 角色特殊能量效果需要專門實作

### State Machine Development
- 所有新狀態必須在 `enum state` 中定義
- 實作對應的驗證、處理和轉換函數
- 使用 `process_state_input()` 處理狀態轉換

### Testing Framework
- 使用 `src/testing/test_framework.h` 建立測試場景
- 支援自訂牌庫、玩家狀態和AI行為
- 所有新功能都應該有對應的單元測試

## Important Notes

### Memory Management
- 使用 `init_client()` 和 `destroy_client()` 管理遊戲狀態
- 所有動態分配的記憶體都要正確釋放
- 卡牌和TOKEN系統需要小心管理生命週期

### ncurses Dependencies
- TUI 系統依賴 `ncursesw` 函式庫
- 使用 UTF-8 支援顯示中文字符
- 所有 TUI 相關的錯誤處理都要考慮終端狀態復原

### JSON Integration
- 卡牌資料透過 `assets/cardData.json` 載入
- 使用自定義的 JSON 解析器 (`src/util/json_parser.c`)
- 卡牌ID映射定義在 `assets/cardNumber.json`

### Logging System
- 引擎日誌: `engine.log`
- TUI 日誌: `tui.log`
- 使用 `log_engine()` 函數記錄engine重要事件
- 使用 `log_tui()` 函數記錄tui重要事件

### rules

- 禁止更動`API/architecture.h`
- 蔡測試前請把要測試的功能加進`test_main.c`
