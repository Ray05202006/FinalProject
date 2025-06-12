# Twisted Fables 狀態系統完整分析

基於對 [`API/architecture.h`](API/architecture.h:1) 、[`GameArchitecture.md`](GameArchitecture.md:1) 和 [`StateChange.md`](StateChange.md:1) 的詳細分析，以下是 Twisted Fables 遊戲狀態系統的完整概述：

## 1. 狀態系統架構概述

### 1.1 狀態機制設計
- **狀態枚舉**: [`enum state`](API/architecture.h:97) 定義了 56 個不同的遊戲狀態
- **狀態處理器**: [`state_handler`](src/core/game_engine.h:33) 結構體包含驗證、處理和轉換函數
- **狀態管理**: 透過 [`get_current_state()`](src/core/game_engine.h:41) 和 [`set_game_state()`](src/core/game_engine.h:42) 管理狀態轉換

### 1.2 核心遊戲狀態
- **遊戲狀態**: 存儲在 [`game.status`](API/architecture.h:238) 中
- **當前回合玩家**: [`game.now_turn_player_id`](API/architecture.h:227) 追蹤當前行動玩家
- **元數據**: [`nowATK`](API/architecture.h:240)、[`nowDEF`](API/architecture.h:241)、[`nowMOV`](API/architecture.h:242) 等追蹤當前操作數值

## 2. 所有可用的遊戲狀態類型

### 2.1 初始化和身份選擇狀態
```c
CHOOSE_IDENTITY              // 愛麗絲選擇身份 (1:紅心皇后 2:瘋帽子 3:柴郡貓)
CHOOSE_TENTACLE_LOCATION     // 美人魚放置觸手位置
CHOOSE_SPECIAL_CARD          // 選擇必殺牌 (當生命≤必殺閾值)
```

### 2.2 主要行動狀態
```c
CHOOSE_MOVE                  // 主要行動選擇 (0:專注 1-3:基本牌 4:技能 5:必殺 6:購買 7:蛻變 8:特殊 9:毒藥 10:結束)
BUY_CARD_TYPE               // 購買卡牌類型選擇
```

### 2.3 基本牌使用狀態
```c
USE_ATK                     // 使用攻擊牌 (手牌索引，1-based，0=停止)
USE_DEF                     // 使用防禦牌
USE_MOV                     // 使用移動牌
CHOOSE_MOVING_DIR           // 選擇移動方向 (0:左 1:右)
```

### 2.4 技能和特殊能力狀態
```c
USE_SKILL                   // 使用技能牌
USEBASIC                    // 技能配合基本牌使用
TRIGGER_COMBO               // 桃樂絲連擊觸發 (0:否 1:是)
USE_METAMORPHOSIS           // 使用蛻變牌 (蛻變索引，0-based)
```

### 2.5 角色專屬狀態

#### 白雪公主 (角色 1)
```c
USE_POSION                  // 使用毒藥牌
SHUFFLE_POSION_TO_DECK      // 毒藥洗入牌庫選擇 (1:是 0:否)
PUT_TARGET_POSITION         // 放置毒藥到目標牌庫的數量
```

#### 睡美人 (角色 2)
```c
SLEEP_ATK_HERTSELF          // 攻擊技能自傷
USE_AWAKEN_TOKEN            // 使用覺醒TOKEN (最多3個)
LOST_LIFE_FOR_USESKILL      // 蛻變失去生命 (0/2/4/6)
RECYCLE_CARD                // 回收墓地卡牌 (0=不觸發，1-based)
```

#### 愛麗絲 (角色 3)
```c
CHANGE_IDENTITY             // 變換身份選擇 (0:否 1:是)
CHOOSECARDS                 // 選擇展示牌 (返回卡牌ID)
TAKE_TO_HAND                // 拿取到手牌 (0:否 1:是)
```

#### 花木蘭 (角色 4)
```c
GET_KI                      // 棄防禦/通用牌獲得氣 (卡牌索引，0=不使用)
SPEND_KI_FOR_ATK            // 花費氣強化攻擊
SPEND_KI_FOR_DRAW           // 花費氣抽牌
SPEND_KI_FOR_MOV            // 花費氣強化移動
```

#### 輝夜姬 (角色 5)
```c
LOST_LIFE_FOR_REMOVECARD    // 失去生命移除卡牌 (1:失去 0:否)
KAGUYA_MOVE_TARGET          // 輝夜姬移動目標 (-n:左 n:右)
KEEP_OR_BACK                // 保留或棄掉卡牌 (1:保留 0:棄掉)
```

#### 美人魚 (角色 6)
```c
MOVE_TO_TANTACLE            // 移動到觸手位置
CHOOSE_TANTACLE             // 選擇觸手
MOVE_TANTACLE               // 移動觸手位置
DROPCARD_MOVE_TANTACLE      // 棄移動牌移動觸手
```

#### 火柴女孩 (角色 7)
```c
SPEND_ENERGY                // 花費能量提升攻擊 (0=不使用)
SPEND_LIFE                  // 花費生命抽牌 (0=不使用)
RECYCLE_MATCH               // 回收火柴
```

#### 桃樂絲 (角色 8)
```c
SPEND_COMBO                 // 花費連擊TOKEN使用必殺技
```

#### 山魯佐德 (角色 9)
```c
APPEND_DESTINY_TOKEN        // 放置命運TOKEN (-1,-2,-3:技能 1-10:基本)
FLIP_TOKEN_TO_RED           // 翻轉TOKEN為紅色 (0=不翻轉)
CHOOSE_TOKEN                // 選擇命運TOKEN (索引，-1=放棄)
TOKEN_GOAL                  // TOKEN移動目標
```

### 2.6 通用操作狀態
```c
REMOVE_HG                   // 移除手牌/墓地牌 (負數:墓地 正數:手牌，1-based)
DROP_H                      // 棄手牌
DROP_CARD                   // 棄牌/保存 (小紅帽專用)
SEND_CARD                   // 發送卡牌 (負數:墓地 正數:手牌，0=停止)
CHOOSE_CARD_BACK            // 從墓地洗回卡牌 (0=取消，1-based)
DROP_ONE_DRAW_ONE           // 棄一抽一 (0=不執行)
```

### 2.7 戰鬥和移動相關狀態
```c
KNOCKBACK                   // 擊退距離
MOVE_TARGET                 // 移動目標 (移動後位置)
SET_TARGET_LOCATE_TO_NEARBY // 設定目標位置到附近 (1-9)
CHOOSE_MOVE_DIS             // 選擇移動距離
CHOOSE_MOVE_NEARBY          // 移動到目標附近 (-1:左 1:右 0:不移動)
PUT_TO_ANOTHER_SIDE         // 移動到另一側
```

### 2.8 特殊狀態
```c
GET_ULTRA                   // 選擇必殺牌到手牌 (當生命首次低於閾值)
```

## 3. 狀態轉換規則和條件

### 3.1 核心轉換規則
1. **中心狀態**: [`CHOOSE_MOVE`](API/architecture.h:103) 是主要的行動選擇狀態，大部分狀態最終都會回到此狀態
2. **連鎖效果**: 技能使用可能觸發多個中間狀態
3. **條件觸發**: 某些狀態只在特定條件下出現 (如生命值、特定角色等)
4. **輸入0規則**: 大多數狀態中輸入0表示取消或結束當前操作

### 3.2 狀態轉換流程圖

```mermaid
graph TD
    A[遊戲開始] --> B[CHOOSE_IDENTITY]
    B --> C[CHOOSE_TENTACLE_LOCATION]
    C --> D[CHOOSE_SPECIAL_CARD]
    D --> E[CHOOSE_MOVE]
    
    E --> F[專注 0]
    E --> G[攻擊 1]
    E --> H[防禦 2]
    E --> I[移動 3]
    E --> J[技能 4]
    E --> K[必殺 5]
    E --> L[購買 6]
    E --> M[蛻變 7]
    E --> N[特殊 8]
    E --> O[毒藥 9]
    E --> P[結束 10]
    
    F --> F1[REMOVE_HG] --> E
    G --> G1[USE_ATK] --> G2[KNOCKBACK?] --> E
    H --> H1[USE_DEF] --> E
    I --> I1[USE_MOV] --> I2[CHOOSE_MOVING_DIR?] --> E
    J --> J1[USE_SKILL] --> J2[後續效果] --> E
    K --> D
    L --> L1[BUY_CARD_TYPE] --> E
    M --> M1[USE_METAMORPHOSIS] --> E
    O --> O1[USE_POSION] --> O2[SHUFFLE_POSION_TO_DECK] --> E
    P --> Q[下一玩家]
```

### 3.3 角色專屬轉換條件
- **愛麗絲**: [`CHOOSE_IDENTITY`](API/architecture.h:98) 僅在遊戲開始時觸發
- **美人魚**: [`CHOOSE_TENTACLE_LOCATION`](API/architecture.h:99) 在初始化時觸發
- **白雪公主**: [`USE_POSION`](API/architecture.h:110) 只有在選擇毒藥行動時觸發
- **睡美人**: 覺醒/沉睡狀態影響可用行動

## 4. 狀態對角色行為和遊戲流程的影響

### 4.1 角色專屬狀態影響

#### 愛麗絲身份系統
- [`alice.identity`](API/architecture.h:55): 影響可用技能和行為模式
- 身份變換觸發 [`CHANGE_IDENTITY`](API/architecture.h:126) 狀態

#### 睡美人覺醒系統
- [`sleepingBeauty.AWAKEN`](API/architecture.h:46): 覺醒(1)或沉睡(0)狀態
- [`sleepingBeauty.AWAKEN_TOKEN`](API/architecture.h:45): 覺醒TOKEN數量
- 影響技能使用和攻擊力加成

#### 花木蘭氣系統
- [`mulan.KI_TOKEN`](API/architecture.h:63): 氣TOKEN數量
- 影響攻擊力、抽牌和移動能力的強化

#### 桃樂絲連擊系統
- [`dorothy.COMBO_TOKEN`](API/architecture.h:86): 連擊TOKEN
- [`dorothy.canCombo`](API/architecture.h:87): 是否可連擊
- 觸發 [`TRIGGER_COMBO`](API/architecture.h:113) 狀態鏈

### 4.2 遊戲流程控制
1. **回合管理**: [`game.now_turn_player_id`](API/architecture.h:227) 控制當前行動玩家
2. **模式控制**: [`game.playerMode`](API/architecture.h:228) 決定1v1或2v2模式
3. **階段控制**: 每個狀態對應特定的遊戲階段和可執行行動

## 5. 特殊狀態處理機制

### 5.1 狀態處理器架構
```c
typedef struct {
    enum state current_state;
    bool (*validate_input)(game* g, void* input_data);
    void (*process_action)(game* g, void* input_data);
    enum state (*get_next_state)(game* g, void* input_data);
} state_handler;
```

### 5.2 特殊處理機制
1. **輸入驗證**: 每個狀態都有對應的驗證函數
2. **行動處理**: 狀態特定的處理邏輯
3. **動態轉換**: 根據遊戲狀態和輸入決定下一個狀態
4. **錯誤處理**: 非法輸入的處理和狀態恢復

### 5.3 元數據追蹤
- [`nowUsingCardID`](API/architecture.h:243): 當前使用的卡牌ID
- [`nowShowingCards`](API/architecture.h:244): 當前展示的卡牌
- [`totalDamage`](API/architecture.h:245): 總傷害累計

### 5.4 TOKEN和標記系統
- **命運TOKEN**: [`scheherazade.destiny_TOKEN_locate`](API/architecture.h:92)、[`destiny_TOKEN_type`](API/architecture.h:93)
- **觸手TOKEN**: [`tentacle_TOKEN_locate`](API/architecture.h:231)
- **各種角色專屬TOKEN**: 覺醒、氣、連擊、火柴等

## 6. 實作建議

### 6.1 十隻角色專屬功能實作重點
1. **狀態專屬驗證**: 確保只有對應角色可以進入特定狀態
2. **TOKEN管理**: 實作各角色的TOKEN獲得、消耗和效果
3. **狀態鏈處理**: 正確處理複雜的狀態轉換鏈
4. **技能牌效果**: 基於狀態系統實作技能牌的複雜效果
5. **蛻變牌效果**: 利用 [`USE_METAMORPHOSIS`](API/architecture.h:152) 狀態實作蛻變系統

### 6.2 狀態系統擴展性
- 模組化設計允許輕鬆添加新狀態
- 角色專屬結構體支援新角色的特殊機制
- 統一的狀態處理框架確保一致性

這個狀態系統為 Twisted Fables 提供了強大且靈活的基礎架構，支援復雜的角色技能、連鎖效果和遊戲機制的實現。