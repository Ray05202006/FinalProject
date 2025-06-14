# 小紅帽角色狀態流程文檔 (基於實作)

## 實作狀況總覽
- ✅ **已完整實作**: 救援卡系統、基本技能、蛻變效果、系統入侵、兜帽系統
- ⚠️ **需要狀態機集成**: 蛻變觸發邏輯、必殺牌選擇
- ❌ **尚未實作**: TUI 介面整合、AI 策略支援

## 小紅帽核心狀態流程

### 主要行動狀態轉換 (CHOOSE_MOVE)

```
CHOOSE_MOVE → 根據選擇(0-10)轉換到：
├─ 0: 專注 → REMOVE_HG → 下一玩家回合
├─ 1-3: 購買技能牌 → BUY_CARD_TYPE → CHOOSE_MOVE
├─ 4: 使用技能牌 → USE_SKILL → CHOOSE_MOVE
├─ 5: 使用必殺牌 (直接觸發效果，除非是桃樂絲)
│       └─ 桃樂絲 → CHOOSE_SPECIAL_CARD
├─ 6: 使用基本牌 → USEBASIC → CHOOSE_MOVE
├─ 7: 蛻變 → USE_METAMORPHOSIS
├─ 8-10: 其他行動
```

### 小紅帽技能使用流程 (✅ 已實作)

```
USE_SKILL → 選擇技能牌
├─ 攻擊技能 (card_id 11-13) [✅ 已實作]
│   ├─ 快速射擊 (11): 射程1, 傷害1+O
│   ├─ 精準射擊 (12): 射程2, 傷害2+O  
│   └─ 致命狙擊 (13): 射程3, 傷害3+O
├─ 防禦技能 (card_id 14-16) [✅ 已實作]
│   ├─ 能量護盾 (14): 射程1, 傷害1, 防禦O + 持續效果
│   ├─ 電流護盾 (15): 射程2, 傷害2, 防禦O + 持續效果
│   └─ 終極護盾 (16): 射程3, 傷害3, 防禦O + 持續效果
├─ 移動技能 (card_id 17-19) [✅ 已實作] -> KNOCKBACK (將對手擊退至多O格, 可選擇擊退距離)
│   ├─ 彈道噴射 (17): 射程1, 傷害1, 擊退O格
│   ├─ 火力噴射 (18): 射程2, 傷害2, 擊退O格 (記錄行動)
│   └─ 暴怒噴射 (19): 射程3, 傷害3, 擊退O格
└─ 特殊技能 (card_id 20-22)
    ├─ 餓狼吞噬 (20): 從技能供應牌庫獲得2張牌 [❌ 需UI支援]
    ├─ 系統入侵 (21): 複製本回合最後一個行動 [✅ 已實作]
    └─ 復仇之雨 (22): 射程3, 傷害3, 擊退3格, 棄3張手牌 [✅ 已實作]

→ 所有技能使用後 → CHOOSE_MOVE
```

### 基本牌使用流程 (✅ 已實作)

```
USEBASIC → 選擇基本牌配合技能
├─ 觸發蛻變牌效果檢查 → USE_METAMORPHOSIS (如果有)
├─ 需要擊退效果 → KNOCKBACK
└─ 完成後 → CHOOSE_MOVE
```

### 小紅帽蛻變系統流程 (✅ 核心邏輯已實作)

```
USE_METAMORPHOSIS → 選擇蛻變牌 (記錄是否該行動觸發過蛻變)
├─ 板載緩存 (card_id 138) [✅ 邏輯已實作]
│   ├─ 檢查已儲存卡片 → 取出到手牌 → CHOOSE_MOVE
│   └─ 無儲存卡片 → DROP_CARD (選擇手牌儲存) → CHOOSE_MOVE
│       └─ 仍可觸發其他蛻變 → USE_METAMORPHOSIS
├─ 過載燃燒 (card_id 135) [✅ 被動效果已實作]
│   ├─ 選擇技能牌 → DROP_CARD → 獲得傷害+X → CHOOSE_MOVE
│   └─ 選擇0(不使用) → CHOOSE_MOVE
├─ 變異感應 (card_id 137) [✅ 被動效果已實作]  
│   ├─ 選擇技能牌 → DROP_CARD → 獲得射程+X → CHOOSE_MOVE
│   └─ 選擇0(不使用) → CHOOSE_MOVE
└─ 兜帽系統 (card_id 136) [✅ 完整實作]
    └─ 被動效果：受傷時可捨棄技能牌減少傷害
```

### 兜帽系統防禦流程 (✅ 已實作)

```
受到傷害時自動觸發：
if (小紅帽 && 有兜帽系統 && 有技能牌 && 傷害 > 0)
├─ 設置待處理傷害 → DROP_CARD (選擇技能牌)
│   ├─ 選擇技能牌 → 傷害減少X (X=技能牌等級)
│   └─ 選擇0 → 正常承受傷害
└─ 應用最終傷害 → 繼續原狀態
```

### 系統入侵複製機制 (✅ 已實作)

```
系統入侵執行時：
├─ 檢查最後行動記錄
│   ├─ 無有效行動 → 失敗
│   └─ 有效行動 → 複製效果
├─ 驗證射程限制 (如適用)
├─ 複製傷害效果
├─ 複製防禦效果  
├─ 複製擊退效果
└─ 不消耗額外能量 → 完成
```

### 必殺牌觸發流程

#### 通用必殺牌機制
```
當生命 ≤ 必殺閾值時：
└─ GET_ULTRA → 選擇必殺牌加入手牌 → CHOOSE_MOVE

CHOOSE_MOVE 中選擇使用必殺牌：
├─ 一般角色: 直接觸發必殺牌效果 → CHOOSE_MOVE
└─ 桃樂絲特例: 可能有多張必殺牌 → CHOOSE_SPECIAL_CARD
```

#### 桃樂絲特殊機制說明
桃樂絲在遊戲設置時從三張必殺牌中選擇一張洗入牌庫，因此可能同時擁有兩張必殺牌，需要額外的選擇步驟。其他角色在任何時候都只可能有一張必殺牌。

## 重要實作細節

### 救援卡系統 (redHood.saveCard[3])
- 提供3個救援卡槽位
- 影響攻擊傷害加成、連續射擊次數、治療效果
- 板載緩存蛻變卡與此系統整合

### O值計算系統
- 統一通過 `calculate_o_value(cardID)` 計算
- 所有技能傷害公式：基礎傷害 + O值
- 已整合到所有攻擊和防禦技能中

### 行動追蹤系統
- 記錄每個玩家的最後行動 (last_actions[4])
- 支援系統入侵的複製機制
- 包含傷害、防禦、擊退等完整效果

### 緩存映射系統
- 管理板載緩存的槽位分配 (cache_mapping[4][3])
- 支援多個蛻變索引對應不同緩存槽位
- 處理DROP_CARD狀態的卡片儲存邏輯

## 待完成事項

### 狀態機整合 (需要實作)
1. TUI介面中的蛻變選擇邏輯
2. DROP_CARD狀態的具體處理流程
3. 餓狼吞噬的技能牌庫選擇介面

### AI支援 (需要實作)  
1. 蛻變牌使用時機判斷
2. 救援卡儲存策略
3. 系統入侵的目標選擇邏輯

### 測試覆蓋 (需加強)
1. 蛻變效果的組合測試
2. 兜帽系統的邊界情況測試
3. 系統入侵的複雜場景測試

---

**注意**: 此文檔基於 `src/character/redHood_functions.c` 的實際實作撰寫，所有標記為「已實作」的功能都有對應的程式碼支援。未來修改實作時請同步更新此文檔。

USE_SKILL → 選擇技能牌
├─ 需要基本牌配合 → USEBASIC → CHOOSE_MOVE
│   └─ 睡美人攻擊技能 → SLEEP_ATK_HERTSELF (0-X)
│       └─ 選擇自傷數值 (0-X) → 確認後 → CHOOSE_MOVE



根據 architecture.h 和遊戲文檔，我將列出所有的狀態轉換：

## Twisted Fables 完整狀態轉換圖

### 一、遊戲初始化狀態轉換

```
遊戲開始
    ↓
CHOOSE_TENTACLE_LOCATION (美人魚專用，將一個觸手放置到你的格子)
    ↓ (放置觸手後)
CHOOSE_IDENTITY (愛麗絲專用，在愛麗絲的第一個回合開始時選擇身份)
    ↓ (選擇身份後)
GET_ULTRA (選擇必殺牌，限桃樂絲)
    ↓
CHOOSE_MOVE (主要行動選擇狀態)
```

### 二、主要行動狀態轉換 (CHOOSE_MOVE)

```
CHOOSE_MOVE → 根據選擇(0-10)轉換到：
├─ 0: 專注 → REMOVE_HG (移除手牌或墓地牌) → 下一玩家的 CHOOSE_MOVE
├─ 1: 使用攻擊牌 → USE_ATK
├─ 2: 使用防禦牌 → USE_DEF  
├─ 3: 使用移動牌 → USE_MOV
├─ 4: 使用技能牌 → USE_SKILL
├─ 5: 使用必殺牌 (直接觸發必殺牌效果，除非是桃樂絲)
|       └─ 桃樂絲 → CHOOSE_SPECIAL_CARD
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
└─ 選擇0 → 結算攻擊
    ├─ 有擊退效果 → KNOCKBACK → CHOOSE_MOVE
    └─ 無擊退效果 → CHOOSE_MOVE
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
├─ 需要基本牌配合 → USEBASIC → CHOOSE_MOVE
│   ├─ 需要放置毒藥
│   │   └─ 選擇將其中1張中毒牌洗入他的牌庫 → SHUFFLE_POSION_TO_DECK 
│   │       ├─ 選擇洗入(1) → CHOOSE_MOVE
│   │       └─ 選擇棄掉(0) → CHOOSE_MOVE
│   ├─ 觸發蛻變牌 → USE_METAMORPHOSIS
│   ├─ 睡美人覺醒技能 → USE_AWAKEN_TOKEN
│   ├─ 需要擊退 → KNOCKBACK
│   └─ 睡美人攻擊技能 → SLEEP_ATK_HERTSELF (0-X)
│       └─ 選擇自傷數值 (0-X) → 確認後 → CHOOSE_MOVE
├─ 直接使用技能後：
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
└─ 購買完成 → CHOOSE_MOVE (當購買技能牌庫之後出現蛻變牌會自動解瑣至蛻變牌區域)
    └─ 解瑣暗潮湧動 → CHOOSE_TENTACLE_LOCATION → CHOOSE_MOVE
        └─ 放到你的角色卡上 → CHOOSE_MOVE (如果必殺牌"遠古甦醒"正在生效，則將觸手放到你的角色卡上)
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
└─ 選擇後 → TAKE_TO_HAND仙境降臨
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
USE_SKILL → 選擇技能牌
├─ 需要基本牌配合 → USEBASIC
│   ├─ 美人魚攻擊技能 → 放置觸手 -> CHOOSE_TENTACLE_LOCATION (選擇觸手位置 0-8)
│   │   └─ 技能處理完 -> CHOOSE_MOVE
│   ├─ 美人魚防禦技能 → 移動到觸手位置 -> MOVE_TO_TANTACLE (選擇目標位置，必須是觸手位置或當前位置)
│   │   └─ 技能處理完 -> CHOOSE_MOVE
│   └─ 美人魚移動技能 → 操控觸手移動 -> CHOOSE_TANTACLE (選擇要操控的觸手)
│       └─ 選擇觸手後 -> MOVE_TANTACLE (移動觸手到新位置)
│           └─ 技能處理完 -> CHOOSE_MOVE

USE_METAMORPHOSIS → 選擇蛻變牌
├─ 深海呼喚: 棄一張牌移動觸手 -> DROPCARD_MOVE_TANTACLE (選擇要棄的牌，1 base，0結束)
│   ├─ 選擇牌 → 觸手自動移動一格
│   └─ 選擇0 → CHOOSE_MOVE
├─ 潮汐掌控: 可以在觸手間瞬移 -> MOVE_TO_TANTACLE (teleport)
│   └─ 瞬移完成 -> CHOOSE_MOVE
└─ 深淵領域: 所有觸手位置視為相鄰 (passive effect)
    └─ 效果啟動 -> CHOOSE_MOVE

觸手系統規則：
- 每個觸手佔據一個格子位置 (0-8)
- 觸手不能與玩家或其他觸手重疊
- 美人魚可以透過技能在觸手間移動
- 觸手可以透過技能重新定位
- 最多同時存在3個觸手 (根據實作限制)

特殊狀態說明：
CHOOSE_TENTACLE_LOCATION  - 選擇新觸手的放置位置
MOVE_TO_TANTACLE         - 移動到指定觸手位置或當前位置
CHOOSE_TANTACLE          - 選擇要操作的特定觸手
MOVE_TANTACLE           - 移動選中的觸手到新位置
DROPCARD_MOVE_TANTACLE  - 棄牌以移動觸手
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

USE_METAMORPHOSIS → 選擇蛻變牌 (要紀錄是否該行動是否觸發過蛻變)
├─ 板載緩存
|   ├─ 取出已儲存卡片
|   └─ 未儲存卡片 → DROP_CARD → CHOOSE_MOVE
|       └─還有可觸發 -> USE_METAMORPHOSIS
├─ 過載燃燒
|   ├─ 選擇技能牌 → DROP_CARD → CHOOSE_MOVE (捨棄一張技能牌獲得傷害X，X為你捨棄的技能牌等級)
|   └─ 選擇0(不使用) → CHOOSE_MOVE
└─ 變異感應
    ├─ 選擇技能牌 → DROP_CARD → CHOOSE_MOVE (捨棄一張技能牌獲得射程+X，X為你捨棄的技能牌等級)
    └─ 選擇0(不使用) → CHOOSE_MOVE
```

### 八、特殊情況處理

```
當生命≤必殺閥值
└─ GET_ULTRA → 選擇必殺牌加入手牌 → CHOOSE_MOVE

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

睡美人角色狀態轉換系統：

```
USE_SKILL → 技能牌選擇階段
├─ 放血療法 LOST_LIFE_FOR_USESKILL (每回合限制一次，選擇失去生命值：0/2/4/6)
│   ├─ 選擇0點生命 → USEBASIC (不觸發特殊效果)
│   ├─ 選擇2/4/6點生命值 → 觸發對應等級效果
│   ├─ 覺醒技能分支 USE_AWAKEN_TOKEN (覺醒狀態才會觸發)
│   │   ├─ 防禦技能 → 精神屏障被動效果
│   │   └─ 移動技能 → 強制移動對手O格位置
│   │       └─ 精神屏障觸發：獲得X點防禦值 (X=技能等級) (沉睡狀態、覺醒狀態都會觸發)
│   │           └─ 移動限制：不可穿越玩家位置，不消耗對手移動行動
│   └─ 攻擊技能分支 → SLEEP_ATK_HERTSELF (自我傷害0-X點，X≤技能等級)
│       └─ CHOOSE_MOVE (選擇移動階段)

血祭之禮被動技能觸發機制：
├─ 觸發條件：每回合限一次，對對手造成傷害≥2/4/6點
├─ 效果等級：Lv1(2傷害)/Lv2(4傷害)/Lv3(6傷害)
├─ 回收限制：從棄牌堆選擇攻擊牌，等級≤對應上限，排除通用牌
└─ 觸發檢測：透過totalDamage累積值自動判定
```


愛麗絲相關狀態轉換：

```
USE_SKILL → 選擇技能牌
├─ 需要基本牌配合 → USEBASIC
│   ├─ 愛麗絲防禦技能 -> REMOVE_HG (選擇移除的牌)
│   |   ├─ 每移除一張牌，將一張等級不高於O的基本牌從基本牌庫放入棄牌堆
│   |   └─ 仙境降臨 -> TAKE_TO_HAND (get card instead put it from graveyards (return 0 or 1))
│   |       ├─ 選擇加入手牌(1) -> CHOOSE_MOVE
│   |       └─ 選擇棄掉(0) -> CHOOSE_MOVE
│   ├─ 愛麗絲攻擊技能 → 對手展示3/4/5張基本牌 -> CHOOSECARDS (choose a card from nowShowingCards(return card id))
    └─ 技能處理完 -> CHANGE_IDENTITY (攻擊: 紅心皇后, 防禦: 瘋帽子, 移動: 柴郡貓)

CHANGE_IDENTITY → 選擇是否變換身份(0/1)
└─ 選擇後 → CHOOSE_MOVE

開始我的表演: 當你在回合結束階段抽取卡牌時，額外抽取一張牌，這張蛻變牌可以疊加

遊戲盡在掌控: 將你的手牌和/或棄牌堆中的至多5張基本牌洗入對手的牌庫
└─ SEND_CARD(negtive:graveyard, positive:hand, value:index of card, **1 base**, 0 is stop sending)
    ├─ 選擇牌 → 繼續 SEND_CARD
    └─ 選擇0 → CHOOSE_MOVE

```
     
花木蘭相關狀態轉換：

```
氣慣全身:當你使用一個攻擊行動或是攻擊技能時，你可以花費X點氣來獲得傷害+X(X至多為3)

USE_MOV
└─ 選擇移動牌 -> SPEND_KI_FOR_MOV (有長驅直入才能使用)
   └─ 輸入使用的氣數量 (0-X, X至多為該卡level)

USE_ATK
└─ 選擇移動牌 -> SPEND_KI_FOR_ATK (有長驅直入才能使用)
   └─ 輸入使用的氣數量 (0-X, X至多為該卡level)

USE_SKILL → 選擇技能牌
├─ 需要基本牌配合 → USEBASIC
│   ├─ 花木蘭攻擊技能 -> SPEND_KI_FOR_ATK (有氣慣全身才能使用)
│   │   └─ 輸入使用的氣數量 (0-X, X至多為該卡level) → PUT_TO_ANOTHER_SIDE (是否移到另一側相鄰)
│   │       └─ 選擇(0/1) -> CHOOSE_MOVE
│   ├─ 花木蘭移動技能 -> 處理擊退 -> CHOOSE_MOVE_NEARBY (一定要移動)
│   |   └─ 選擇移動到目標旁邊(-1/1) -> CHOOSE_MOVE
│   └─ 花木蘭防禦技能 -> SPEND_KI_FOR_DRAW

主宰命運: 在你回合結束階段抽取卡牌之後，你可以棄掉1張手牌，之後再抽取1張牌
└─ 回合結束階段抽取卡牌之後 → DROP_ONE_DRAW_ONE 
    ├─ 選擇棄掉的牌 → 抽一張牌 → CHOOSE_MOVE
    └─ 選擇0(不執行) → CHOOSE_MOVE

直面混沌: 將你放置到一個與對手相鄰的格子並立即獲得3點氣 -> CHOOSE_MOVE_NEARBY
└─ 選擇移動到目標旁邊(-1/1) -> CHOOSE_MOVE

在你對手的回合每當他對你造成傷害時（包含0點傷害）-> GET_KI
└─ 選擇棄掉的防禦/通用牌
    ├─ 選擇卡牌 → 傷害減少X並獲得X點氣(X等於這張棄掉的牌的等級)
    └─ 選擇0 → CHOOSE_MOVE
```


輝夜姬相關狀態轉換：

```
CHOOSE_MOVE → 根據選擇(0-10)轉換到：
├─ 0: 專注 → REMOVE_HG → 下一玩家回合
...
├─ 7: metamorphosis → USE_METAMORPHOSIS


USE_SKILL → 選擇技能牌
├─ 需要基本牌配合 → USEBASIC
│   └─ 輝夜姬防禦技能
│       ├─ 如果是一張防禦牌 -> 加入手牌
│       └─ 如果不是一張防禦牌 -> KEEP_OR_BACK (選擇放回牌庫頂或是棄掉)
└─ 輝夜姬移動技能 → LOST_LIFE_FOR_REMOVECARD

LOST_LIFE_FOR_REMOVECARD → 選擇是否失去生命(0/1)
└─ 選擇 0
└─ 選擇 1 → REMOVE_HG

USE_METAMORPHOSIS → 選擇蛻變牌 (只能選擇靈性本能)
└─ KAGUYA_MOVE_TARGET (每個自己的行動回合限一次：如果對手防禦低於你的防禦，你可已將他向任意方向移動一格)

月下沉思: 在你回合結束時 獲得防禦2 (可疊加)

躁動的血性 -> CHOOSE_MOVE_NEARBY (一定要移動)
    └─持續：在你下個回合的開始階段 -> CHOOSE_MOVE_NEARBY(-1/1, 你可以將對手放置到一個與你相鄰的格子並對他造成3點傷害)

在你的生命因承受來自對手的傷害（不是失去生命）而減少時 -> DROP_ONE_DRAW_ONE (你可以從手牌捨棄至多1張攻擊牌（或是通用牌）來對對手造成X點傷害之後抽取1張牌, X等於這張棄掉的牌的等級)

```





snowwhite的move skill使用後(USE_SKILL -> USEBASIC -> )要進入CHOOSE_MOVE_NEARBY讓玩家選擇與對手相鄰的格子(一定要移動)
CHOOSE_MOVE_NEARBY            int8_t       move to the locate next to target(-1:left, 1:right, 0:no move)