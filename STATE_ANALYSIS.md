# 狀態處理器實作分析報告

## 概述
遊戲引擎定義了56個狀態，目前已實作18個狀態處理器 (32%)。本報告詳細分析每個狀態的實作狀況，並記錄了最新的實作進度。

**最新更新**: 已完成所有高優先級和中優先級狀態的實作，包括被主選單引用的關鍵狀態以及核心遊戲機制狀態。

## 已實作的狀態處理器 (18/56)

### 1. CHOOSE_MOVE (0) ✅
- **功能**: 主選單，選擇玩家動作
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (0-10的選項)
- **轉換**: 根據選項轉換到對應狀態

### 2. USE_ATK (7) ✅
- **功能**: 使用攻擊卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示停止)
- **轉換**: 繼續使用攻擊卡或返回主選單

### 3. USE_DEF (8) ✅
- **功能**: 使用防禦卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示停止)
- **轉換**: 繼續使用防禦卡或返回主選單

### 4. USE_MOV (9) ✅
- **功能**: 使用移動卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示停止)
- **轉換**: 繼續使用移動卡或進入選擇移動方向

### 5. USE_SKILL (12) ✅
- **功能**: 使用技能卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示停止)
- **轉換**: 轉到USEBASIC或返回主選單

### 6. BUY_CARD_TYPE (5) ✅
- **功能**: 購買卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片類型，-3到10，0表示取消)
- **轉換**: 購買後返回主選單

### 7. REMOVE_HG (6) ✅
- **功能**: 聚焦動作，移除手牌或棄牌堆中的卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (正數表示手牌索引，負數表示棄牌堆索引)
- **轉換**: 執行後結束回合

### 8. CHOOSE_MOVING_DIR (11) ✅
- **功能**: 選擇移動方向
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int8_t (0表示左，1表示右)
- **轉換**: 移動後返回主選單

### 9. USEBASIC (14) ✅
- **功能**: 使用基礎卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引)
- **轉換**: 使用後返回主選單

### 10. USE_METAMORPHOSIS (53) ⚠️
- **功能**: 變身動作
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 空殼實作，只有基本框架
- **輸入**: 無特定輸入驗證
- **轉換**: 直接返回主選單

### 11. USE_POSION (10) ✅
- **功能**: 使用中毒卡片（白雪公主專屬）
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示停止)
- **轉換**: 繼續使用中毒卡或轉到SHUFFLE_POSION_TO_DECK

### 12. CHOOSE_SPECIAL_CARD (2) ✅
- **功能**: 選擇特殊卡片
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示取消)
- **轉換**: 選擇後返回主選單

### 13. SHUFFLE_POSION_TO_DECK (18) ✅
- **功能**: 將中毒卡片洗入對手牌庫
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (0取消，1確認)
- **轉換**: 執行後返回主選單

### 14. DROP_H (7) ✅
- **功能**: 丟棄手牌
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (卡片索引，0表示完成)
- **轉換**: 繼續丟棄或返回主選單

### 15. KNOCKBACK (15) ✅
- **功能**: 擊退目標
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int8_t (方向：0左，1右，-1取消)
- **轉換**: 執行後返回主選單

### 16. MOVE_TARGET (16) ✅
- **功能**: 移動目標
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int8_t (方向：0左，1右，-1取消)
- **轉換**: 執行後返回主選單

### 17. PUT_TARGET_POSITION (17) ✅
- **功能**: 將目標放置到指定位置
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 完整實作
- **輸入**: int32_t (位置1-9，0表示取消)
- **轉換**: 執行後返回主選單

### 18. USE_METAMORPHOSIS (53) ⚠️
- **功能**: 變身動作
- **實作檔案**: `src/core/state_machine.c`
- **狀態**: 基本實作但功能簡化
- **輸入**: 無特定輸入驗證
- **轉換**: 直接返回主選單

## 完全缺失的狀態處理器 (38/56)

### 高優先級狀態（被現有程式碼引用）

✅ **已完成**: CHOOSE_SPECIAL_CARD 和 USE_POSION 已實作

### 角色專屬狀態（依角色分類）

#### 愛麗絲專屬狀態
- **CHOOSE_IDENTITY (0)**: 選擇身份變換
- **CHANGE_IDENTITY (26)**: 改變身份

#### 美人魚專屬狀態  
- **CHOOSE_TENTACLE_LOCATION (1)**: 選擇觸手位置
- **MOVE_TO_TANTACLE (39)**: 移動到觸手
- **CHOOSE_TANTACLE (40)**: 選擇觸手
- **MOVE_TANTACLE (41)**: 移動觸手
- **DROPCARD_MOVE_TANTACLE (42)**: 丟棄卡片移動觸手

#### 山魯佐德專屬狀態
- **APPEND_DESTINY_TOKEN (3)**: 添加命運TOKEN
- **CHOOSE_TOKEN (49)**: 選擇TOKEN
- **TOKEN_GOAL (50)**: TOKEN目標
- **FLIP_TOKEN_TO_RED (48)**: 翻轉TOKEN為紅色

#### 睡美人專屬狀態
- **SLEEP_ATK_HERTSELF (20)**: 攻擊自己進入睡眠
- **USE_AWAKEN_TOKEN (21)**: 使用覺醒TOKEN

#### 花木蘭專屬狀態
- **GET_KI (29)**: 獲得氣TOKEN
- **SPEND_KI_FOR_ATK (30)**: 消耗氣進行攻擊
- **SPEND_KI_FOR_DRAW (31)**: 消耗氣進行抽牌
- **SPEND_KI_FOR_MOV (32)**: 消耗氣進行移動

#### 輝夜姬專屬狀態
- **KAGUYA_MOVE_TARGET (38)**: 輝夜移動目標

#### 桃樂絲專屬狀態
- **TRIGGER_COMBO (13)**: 觸發連擊
- **SPEND_COMBO (47)**: 消耗連擊

#### 火柴女孩專屬狀態
- **RECYCLE_MATCH (45)**: 回收火柴

### 通用機制狀態

#### 卡片處理狀態
- **DROP_H (7)**: 丟棄手牌
- **CHOOSE_CARD_BACK (19)**: 選擇卡背
- **CHOOSECARDS (24)**: 選擇卡片
- **TAKE_TO_HAND (25)**: 拿到手牌
- **SEND_CARD (28)**: 送出卡片
- **DROP_CARD (46)**: 丟棄卡片
- **RECYCLE_CARD (23)**: 回收卡片

#### 位置移動狀態
- **SET_TARGET_LOCATE_TO_NEARBY (4)**: 設定目標到附近
- **KNOCKBACK (15)**: 擊退
- **MOVE_TARGET (16)**: 移動目標
- **PUT_TARGET_POSITION (17)**: 放置目標位置
- **CHOOSE_MOVE_DIS (27)**: 選擇移動距離
- **CHOOSE_MOVE_NEARBY (35)**: 選擇移動到附近
- **PUT_TO_ANOTHER_SIDE (34)**: 放到另一邊

#### 資源消耗狀態
- **SPEND_ENERGY (43)**: 消耗能量
- **SPEND_LIFE (44)**: 消耗生命
- **LOST_LIFE_FOR_USESKILL (22)**: 為使用技能失去生命
- **LOST_LIFE_FOR_REMOVECARD (37)**: 為移除卡片失去生命

#### 特殊處理狀態
- **SHUFFLE_POSION_TO_DECK (18)**: 中毒牌洗入牌庫
- **DROP_ONE_DRAW_ONE (33)**: 丟一張抽一張
- **KEEP_OR_BACK (36)**: 保留或退回
- **GET_ULTRA (51)**: 獲得超級效果

## 實作優先級建議

### 第一優先級（立即實作）
1. **USE_POSION** - 被主選單引用
2. **CHOOSE_SPECIAL_CARD** - 被主選單引用

### 第二優先級（核心機制）
1. **DROP_H** - 基本卡片處理
2. **KNOCKBACK** - 戰鬥機制
3. **MOVE_TARGET** - 位置系統
4. **PUT_TARGET_POSITION** - 位置系統

### 第三優先級（角色專屬）
1. **CHOOSE_IDENTITY** - 愛麗絲核心機制
2. **CHANGE_IDENTITY** - 愛麗絲變身
3. **USE_AWAKEN_TOKEN** - 睡美人核心機制
4. **GET_KI** - 花木蘭核心機制

### 第四優先級（進階功能）
- 其餘角色專屬和特殊狀態

## 實作進度總結

### 當前狀態 (2025/06/13)
- **已實作狀態**: 18/56 (32%)
- **完全缺失狀態**: 38/56 (68%)

### 已完成的重要里程碑

#### ✅ 第一優先級 (已完成)
1. **USE_POSION** - 白雪公主中毒卡系統
2. **CHOOSE_SPECIAL_CARD** - 特殊卡片選擇機制

#### ✅ 第二優先級 (已完成)  
1. **DROP_H** - 手牌丟棄機制
2. **KNOCKBACK** - 擊退戰鬥機制
3. **MOVE_TARGET** - 目標移動機制
4. **PUT_TARGET_POSITION** - 目標位置設定

#### ✅ 補充實作
1. **SHUFFLE_POSION_TO_DECK** - 中毒卡洗牌機制（支援USE_POSION）

### 架構改進
- 所有新狀態都遵循統一的三函數架構 (validate, process, get_next_state)
- 完整的狀態註冊和初始化機制
- 詳細的日誌記錄系統
- 錯誤處理和邊界檢查

### 剩餘工作 (38個狀態)

#### 第三優先級（角色專屬核心機制）
- **CHOOSE_IDENTITY** - 愛麗絲身份變換
- **CHANGE_IDENTITY** - 愛麗絲身份切換
- **USE_AWAKEN_TOKEN** - 睡美人覺醒系統
- **GET_KI** - 花木蘭氣TOKEN系統
- **TRIGGER_COMBO** - 桃樂絲連擊系統

#### 第四優先級（進階角色機制）
- 美人魚觸手系統 (5個狀態)
- 山魯佐德命運TOKEN系統 (4個狀態)  
- 花木蘭進階氣系統 (3個狀態)
- 其他角色專屬狀態 (26個狀態)

## 結論
狀態機系統已完成32%的實作，所有高優先級和中優先級狀態已實作完成。剩餘的38個狀態主要是角色專屬機制，可以依照角色實作的需求分階段進行。目前的架構已經為後續的狀態實作建立了穩固的基礎。