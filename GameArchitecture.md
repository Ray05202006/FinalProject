\
# Twisted Fables - Game Architecture

## 1. 總覽 (Overview)

本遊戲採用客戶端-伺服器 (Client-Server) 模型，即使在單機版中也是如此。遊戲引擎 (`Game Engine`) 作為伺服器，而文字使用者介面 (`TUI`，供人類玩家使用) 和 AI 機器人 (`AI Bot`) 作為客戶端。

**核心設計原則**：所有客戶端 (TUI 和 AI Bot) 與遊戲引擎之間的通訊，都必須嚴格透過 `API/client.c` 中定義的 `send_data()` 和 `receive()` 函數進行。這確保了無論是單機遊玩還是未來參與競賽，通訊協議和介面都是一致的。

## 2. 組件 (Components)

### 2.1. 遊戲引擎 (Game Engine)
*   **路徑**: `src/core/game_engine.c`
*   **職責**:
    *   管理主遊戲循環 (Game Loop)。
    *   維護完整的遊戲狀態 (Game State)，包括玩家資訊、角色、卡牌、場地、遊戲階段等。
    *   執行遊戲規則和邏輯。
    *   處理從客戶端接收到的行動 (Actions)。
    *   計算行動的結果並更新遊戲狀態。
    *   控制回合流程 (Turn Management)。
    *   準備好遊戲狀態數據，供客戶端的 `receive()` 函數讀取。
    *   接收來自客戶端 `send()` 函數的行動數據。
*   **介面**: 遊戲引擎內部需要實現一個機制來處理 `API/client.c` 的 `send()` 請求（例如，透過消息隊列、回調或共享內存），並將更新後的遊戲狀態提供給 `API/client.c` 的 `receive()` 函數。

### 2.2. 客戶端 API (Client API)
*   **路徑**: `API/`
*   **包含文件**:
    *   `client.c` / `client.h`:
        *   `int init_client()`: 初始化客戶端與遊戲引擎的連接。在單機版中，這可能意味著初始化本地的 IPC (Inter-Process Communication) 機制或數據交換結構。對於競賽，則會初始化網絡連接。
        *   `int send(void *data, size_t size)`: 客戶端使用此函數將玩家的行動數據（其結構由 `architecture.h` 定義）發送給遊戲引擎。
        *   `int receive(game *game_status)`: 客戶端使用此函數從遊戲引擎接收當前的遊戲狀態（`game` 結構由 `architecture.h` 定義）。
        *   `void destroy_client()`: 關閉與遊戲引擎的連接並釋放相關資源。
    *   `architecture.h`:
        *   **極其重要**: 此文件定義了客戶端和遊戲引擎之間的通訊協定。
        *   定義 `game` 結構，用於 `receive()` 函數中的 `game_status`，包含所有遊戲狀態信息。
        *   定義所有客戶端可以發送給引擎的行動數據結構 (Action Data Structures)。
        *   定義遊戲中使用的各種枚舉類型 (Enums)，如遊戲階段、卡牌類型、角色ID、行動類型等。
    *   `vector.c` / `vector.h`: 提供基礎的動態數組/向量數據結構。

### 2.3. 文字使用者介面客戶端 (TUI Client)
*   **路徑**: `src/tui/`
*   **職責**:
    *   為人類玩家提供基於 ncurses 的文字使用者介面。
    *   顯示從遊戲引擎接收到的遊戲狀態。
    *   處理玩家的輸入（例如，選擇卡牌、指定目標）。
    *   將玩家的輸入轉換為 `architecture.h` 中定義的行動數據結構。
*   **互動**: 完全透過 `Client API` (`init_client`, `send`, `receive`, `destroy_client`) 與遊戲引擎通訊。

### 2.4. AI 機器人客戶端 (AI Bot Client)
*   **路徑**: `src/ai/`
*   **職責**:
    *   實現電腦玩家的遊戲邏輯。
    *   分析從遊戲引擎接收到的遊戲狀態。
    *   根據 AI 策略決定要執行的行動。
    *   將決定的行動轉換為 `architecture.h` 中定義的行動數據結構。
    *   **競賽要求**: 在開始時發送一個 10 字節的數據，表示其實現的角色。
*   **互動**: 完全透過 `Client API` (`init_client`, `send`, `receive`, `destroy_client`) 與遊戲引擎通訊。

### 2.5. 遊戲數據 (Game Data)
*   **路徑**: `src/data/` (或 `assets/` 如 `cardNumber.json`)
*   **職責**: 存儲遊戲的靜態數據，例如：
    *   角色定義 (能力、初始屬性等)。
    *   卡牌定義 (效果、類型、消耗等)。
    *   遊戲資源配置。
    *   `cardNumber.json` 可能用於映射卡牌 ID 到具體信息。

### 2.6. 網路層 (Network Layer - 主要用於競賽)
*   **路徑**: `src/net/`
*   **職責**:
    *   **競賽模式**: `API/client.c` 中的 `send()` 和 `receive()` 函數將使用此層的代碼來進行實際的網路通訊 (例如，使用 TCP/IP Sockets)。
    *   **單機模式**: 此目錄可能不直接使用，或者 `API/client.c` 會模擬一個極簡的本地通訊層，以保持介面一致性。

## 3. 通訊流程 (Typical Game Turn)

一個典型的遊戲回合通訊流程如下：

1.  **客戶端 (TUI 或 AI)**: 調用 `init_client()` (如果尚未初始化)。
2.  **客戶端**: 調用 `receive(game_status)` 從遊戲引擎獲取當前的完整遊戲狀態。
3.  **客戶端處理狀態**:
    *   **TUI**: 將 `game_status` 渲染到螢幕上，等待人類玩家輸入。
    *   **AI Bot**: 分析 `game_status`，根據其內部邏輯決定下一步行動。
4.  **客戶端準備行動**: 將選擇的行動（例如，出牌、使用技能、結束回合）封裝成 `architecture.h` 中定義的相應數據結構。
5.  **客戶端**: 調用 `send(action_data, size)` 將行動數據發送給遊戲引擎。
6.  **遊戲引擎**:
    *   透過其內部機制接收到 `action_data`。
    *   驗證行動的合法性。
    *   執行行動，更新內部遊戲狀態。
7.  循環回到步驟 2，直到遊戲結束。
8.  **客戶端**: 遊戲結束後調用 `destroy_client()`。

## 4. `API/client.c` 的單機版與競賽版實現差異

*   **單機版 (Standalone Mode)**:
    *   `init_client()`: 可能會設置一些本地的數據緩衝區、消息隊列或回調函數，用於與同一進程或本地進程的遊戲引擎交換數據。
    *   `send()`: 將數據寫入該本地機制。
    *   `receive()`: 從該本地機制讀取數據。
    *   目標是讓 `src/tui/` 和 `src/ai/` 的代碼感受不到這是本地通訊還是網路通訊，它們只調用 `Client API`。

*   **競賽版 (Competition Mode)**:
    *   `init_client()`: 建立到競賽伺服器的網路連接 (TCP/IP)。
    *   `send()`: 將數據透過網路發送到競賽伺服器。
    *   `receive()`: 從競賽伺服器接收網路數據。
    *   這部分的 `client.c` 可能由競賽方提供，或者需要我們基於競賽方的 `architecture.h` 和通訊協議自行實現網路部分。

## 5. 關鍵數據結構 (Key Data Structures in `architecture.h`)

`architecture.h` 是整個系統的基石，定義了以下內容：
### 5.1. 玩家結構體 (Player Structure)

`struct _player` 包含一名玩家的所有資訊：
- 基本屬性：團隊 ID、位置、角色 ID、生命值、防禦值、能量等
- 卡牌集合：手牌、牌庫、使用過的卡牌、墓地、變身牌等
- 技能牌組：攻擊技能、防禦技能、移動技能、特殊牌組
- 角色特定資料：為每個角色（小紅帽、白雪公主、睡美人等）提供特定的數據結構

### 5.2. 遊戲狀態列舉 (Game State Enumeration)

`enum state` 定義了遊戲中所有可能的狀態：
- 選擇身份 (CHOOSE_IDENTITY)
- 選擇觸手位置 (CHOOSE_TENTACLE_LOCATION)
- 選擇特殊卡牌 (CHOOSE_SPECIAL_CARD)
- 添加命運標記 (APPEND_DESTINY_TOKEN)
- 選擇移動 (CHOOSE_MOVE)
- 購買卡牌類型 (BUY_CARD_TYPE)
- 使用攻擊/防禦/移動卡牌 (USE_ATK/USE_DEF/USE_MOV)
- 等超過 50 種不同的遊戲狀態

### 5.3. 遊戲結構體 (Game Structure)

`struct _game` 代表整個遊戲的狀態：
- 玩家陣列：最多可容納 4 名玩家
- 遊戲模式設定：1v1 或 2v2 模式
- 遺物系統：遺物牌組和墓地
- 基本卡牌購買牌組：攻擊、防禦、移動和通用牌組，每種有 3 個等級
- 當前遊戲狀態：追蹤當前回合的玩家和遊戲階段
- 元數據：當前使用的攻擊值、防禦值、移動值和卡牌 ID
- 特殊標記：例如美人魚的觸手標記位置

### 5.4. 回傳值機制 (Return Value System)

各種遊戲狀態的回傳值類型和含義都有詳細說明，例如：
- `CHOOSE_IDENTITY` 返回 `int8_t`，表示選擇的身份（1:紅心皇后，2:瘋帽子，3:柴郡貓）
- `CHOOSE_MOVE` 返回 `int32_t`，表示選擇的移動（0:專注，1:攻擊，2:防禦，3:移動等）
- `USE_ATK/USE_DEF/USE_MOV` 返回 `int32_t`，表示從手牌中選擇的卡牌索引（從 1 開始，0 表示停止使用）

## 6. 目錄結構與職責 (Reiteration)

*   `API/`: 客戶端通訊 API (合約)。
*   `src/core/`: 遊戲引擎核心邏輯。
*   `src/tui/`: 人類玩家的文字介面客戶端。
*   `src/ai/`: AI 機器人客戶端。
*   `src/data/` (or `assets/`): 遊戲靜態數據。
*   `src/net/`: (可選) 網路通訊實現，主要供競賽版 `client.c` 使用。

這個架構旨在提供一個模組化、可擴展且易於維護的基礎，同時滿足單機版和競賽的需求。
