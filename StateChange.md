根據 architecture.h 和遊戲文檔，我將列出所有的狀態轉換：

## Twisted Fables 完整狀態轉換圖

### 一、遊戲初始化狀態轉換

```
遊戲開始
    ↓
CHOOSE_IDENTITY (愛麗絲專用)
    ↓ (選擇身份後)
CHOOSE_TENTACLE_LOCATION (美人魚專用)
    ↓ (放置觸手後)
CHOOSE_SPECIAL_CARD (選擇必殺牌，當生命≤必殺閥值)
    ↓
CHOOSE_MOVE (主要行動選擇狀態)
```

### 二、主要行動狀態轉換 (CHOOSE_MOVE)

```
CHOOSE_MOVE → 根據選擇(0-10)轉換到：
├─ 0: 專注 → REMOVE_HG (移除手牌或墓地牌) → CHOOSE_MOVE
├─ 1: 使用攻擊牌 → USE_ATK
├─ 2: 使用防禦牌 → USE_DEF  
├─ 3: 使用移動牌 → USE_MOV
├─ 4: 使用技能牌 → USE_SKILL
├─ 5: 使用必殺牌 → CHOOSE_SPECIAL_CARD
├─ 6: 購買卡牌 → BUY_CARD_TYPE
├─ 7: 蛻變 → USE_METAMORPHOSIS
├─ 8: 角色特殊行動 → (根據角色不同)
├─ 9: 使用毒藥 → USE_POSION (白雪公主)
└─ 10: 結束回合 → 下一玩家的 CHOOSE_MOVE
```

### 三、基本牌使用狀態轉換

#### 3.1 攻擊牌使用
```
USE_ATK 
├─ 選擇卡牌(1-n) → 繼續 USE_ATK
├─ 選擇0 → 結算攻擊
│   ├─ 有擊退效果 → KNOCKBACK → CHOOSE_MOVE
│   └─ 無擊退效果 → CHOOSE_MOVE
└─ 特殊情況：
    └─ 睡美人攻擊技能 → SLEEP_ATK_HERTSELF → CHOOSE_MOVE
```

#### 3.2 防禦牌使用
```
USE_DEF
├─ 選擇卡牌(1-n) → 繼續 USE_DEF
└─ 選擇0 → CHOOSE_MOVE
```

#### 3.3 移動牌使用
```
USE_MOV
├─ 選擇卡牌(1-n) → 繼續 USE_MOV
├─ 選擇0 → 檢查是否需要選擇方向
│   ├─ 需要 → CHOOSE_MOVING_DIR → CHOOSE_MOVE
│   └─ 不需要 → CHOOSE_MOVE
└─ 特殊移動技能：
    ├─ 需要移動目標 → MOVE_TARGET → CHOOSE_MOVE
    └─ 輝夜姬移動目標 → KAGUYA_MOVE_TARGET → CHOOSE_MOVE
```

### 四、技能牌使用狀態轉換

```
USE_SKILL → 選擇技能牌
├─ 需要基本牌配合 → USEBASIC
├─ 直接使用技能後：
│   ├─ 睡美人覺醒技能 → USE_AWAKEN_TOKEN
│   ├─ 需要擊退 → KNOCKBACK
│   ├─ 需要放置毒藥 → PUT_TARGET_POSITION
│   ├─ 需要移動目標 → MOVE_TARGET
│   ├─ 需要選擇移動距離 → CHOOSE_MOVE_DIS
│   └─ 其他效果處理完 → CHOOSE_MOVE
└─ 桃樂絲連擊系統 → TRIGGER_COMBO
    ├─ 選擇繼續連擊(1) → USE_SKILL (不需基本牌)
    └─ 選擇不連擊(0) → CHOOSE_MOVE
```

### 五、購買卡牌狀態轉換

```
BUY_CARD_TYPE → 選擇卡牌類型(-3到10)
└─ 購買完成 → CHOOSE_MOVE
```

### 六、角色特定狀態轉換

#### 6.1 白雪公主
```
USE_POSION → 選擇毒藥牌
└─ 使用後 → SHUFFLE_POSION_TO_DECK
    ├─ 選擇洗入(1) → CHOOSE_MOVE
    └─ 選擇棄掉(0) → CHOOSE_MOVE
```

#### 6.2 睡美人
```
SLEEP_ATK_HERTSELF → 選擇自傷數值
└─ 確認後 → CHOOSE_MOVE

LOST_LIFE_FOR_USESKILL → 選擇失去生命(0/2/4/6)
├─ 選擇0 → CHOOSE_MOVE
└─ 選擇2/4/6 → RECYCLE_CARD
    ├─ 選擇卡牌 → CHOOSE_MOVE
    └─ 選擇0(不回收) → CHOOSE_MOVE
```

#### 6.3 愛麗絲
```
CHANGE_IDENTITY → 選擇是否變換身份(0/1)
└─ 選擇後 → CHOOSE_MOVE

遊戲中展示牌：
CHOOSECARDS → 選擇一張展示的牌
└─ 選擇後 → TAKE_TO_HAND
    ├─ 選擇拿取(1) → CHOOSE_MOVE
    └─ 選擇棄掉(0) → CHOOSE_MOVE
```

#### 6.4 花木蘭
```
GET_KI → 選擇棄掉的防禦/通用牌獲得氣
├─ 選擇卡牌 → 繼續 GET_KI
└─ 選擇0 → CHOOSE_MOVE

SPEND_KI_FOR_ATK → 輸入使用的氣數量 → CHOOSE_MOVE
SPEND_KI_FOR_DRAW → 輸入使用的氣數量 → CHOOSE_MOVE
SPEND_KI_FOR_MOV → 輸入使用的氣數量 → CHOOSE_MOVE
```

#### 6.5 輝夜姬
```
LOST_LIFE_FOR_REMOVECARD → 選擇是否失去生命(0/1)
└─ 選擇後 → CHOOSE_MOVE

KEEP_OR_BACK → 選擇保留或棄掉展示的牌(0/1)
└─ 選擇後 → CHOOSE_MOVE
```

#### 6.6 美人魚
```
MOVE_TO_TANTACLE → 選擇移動到的位置
└─ 選擇後 → CHOOSE_MOVE

CHOOSE_TANTACLE → 選擇一個觸手
└─ 選擇後 → MOVE_TANTACLE
    └─ 選擇新位置 → CHOOSE_MOVE

DROPCARD_MOVE_TANTACLE → 選擇棄掉的移動牌
└─ 選擇後 → MOVE_TANTACLE (觸手移動)
```

#### 6.7 火柴女孩
```
SPEND_ENERGY → 輸入花費的能量數
└─ 確認後 → CHOOSE_MOVE

SPEND_LIFE → 輸入失去的生命數
└─ 確認後 → CHOOSE_MOVE

RECYCLE_MATCH → 輸入回收的火柴數
└─ 確認後 → CHOOSE_MOVE
```

#### 6.8 桃樂絲
```
SPEND_COMBO → 輸入使用的連擊TOKEN數
└─ 確認後 → CHOOSE_MOVE
```

#### 6.9 山魯佐德
```
APPEND_DESTINY_TOKEN → 選擇放置的命運TOKEN類型
└─ 選擇後 → CHOOSE_MOVE

FLIP_TOKEN_TO_RED → 選擇翻轉的TOKEN
├─ 選擇TOKEN → 繼續選擇
└─ 選擇0 → CHOOSE_MOVE

CHOOSE_TOKEN → 選擇一個命運TOKEN
├─ 選擇TOKEN → TOKEN_GOAL
└─ 選擇-1(放棄) → CHOOSE_MOVE

TOKEN_GOAL → 選擇TOKEN移動目標
└─ 選擇後 → CHOOSE_MOVE
```

### 七、通用狀態轉換

```
DROP_H → 選擇棄掉的手牌
└─ 選擇後 → CHOOSE_MOVE

DROP_ONE_DRAW_ONE → 選擇棄掉的牌
├─ 選擇牌 → 抽一張 → CHOOSE_MOVE
└─ 選擇0(不執行) → CHOOSE_MOVE

SEND_CARD → 選擇發送的牌(正數=手牌,負數=墓地)
├─ 選擇牌 → 繼續 SEND_CARD
└─ 選擇0 → CHOOSE_MOVE

CHOOSE_CARD_BACK → 選擇從墓地洗回的牌
├─ 選擇牌 → CHOOSE_MOVE
└─ 選擇0(取消) → CHOOSE_MOVE

DROP_CARD → 選擇棄掉/保存的牌(小紅帽專用)
├─ 選擇牌 → 繼續 DROP_CARD
└─ 選擇0 → CHOOSE_MOVE

GET_ULTRA → 選擇一張必殺牌
└─ 選擇後 → CHOOSE_MOVE
```

### 八、特殊情況處理

```
SET_TARGET_LOCATE_TO_NEARBY → 設定目標位置
└─ 選擇位置(1-9) → 繼續當前效果處理

PUT_TO_ANOTHER_SIDE → 選擇是否移到另一側
└─ 選擇(0/1) → CHOOSE_MOVE

CHOOSE_MOVE_NEARBY → 選擇移動到目標旁邊(-1/0/1)
└─ 選擇後 → CHOOSE_MOVE
```

### 九、狀態轉換規則總結

1. **大部分狀態最終都會返回 CHOOSE_MOVE**
2. **連鎖效果可能會經過多個中間狀態**
3. **某些狀態是角色專屬的（如 CHOOSE_IDENTITY 僅限愛麗絲）**
4. **輸入 0 通常表示取消或結束當前操作**
5. **技能使用可能觸發多個後續狀態**