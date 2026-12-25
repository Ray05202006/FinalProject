# 架構

```
include/tf/        對外的介面：engine.h、bot.h，以及純資料的 game.h、cards.h、steps.h
src/engine/        一般規則，不提到任何角色
src/characters/    每個角色一個檔案
src/data/          由 tools/gen_cards.py 產生的卡牌表
src/ai/            bot，只使用 include/tf/ 的介面
src/ui/tui/        終端機畫面，只使用 include/tf/ 的介面
tests/             規則測試、畫面測試、對局測試
```

## game

`game` 是一局遊戲的全部狀態，連亂數也在裡面。它是純資料，沒有指標指向其他狀態，所以 `game copy = *g;` 就是完整的複本。引擎沒有全域變數，可以同時進行好幾局。bot 就是靠複本來試想結果。

所有編號都從 0 開始：玩家、格子（0 到 8）、牌堆裡的位置。牌庫和供應牌庫的頂端是最後一張。唯一的例外是「玩家輸入的值」，手牌從 1 數起，因為 0 代表不選。

## 步驟

引擎做的每件事都是一個步驟，排在 `game.steps` 這個堆疊裡，種類列在 `include/tf/steps.h`。

- 選擇（`TF_DECISIONS`）等玩家決定，由兩個函式組成：`tf_legal_xxx` 說哪些值合法，`tf_choose_xxx` 執行。合法性只寫在這一個地方，畫面、bot 和測試都用 `tf_legal_values` 問引擎。
- 自動步驟（`TF_AUTOMATIC`）只有 `tf_run_xxx`，會自己執行。

處理函式用 `tf_then` 排入接下來的步驟，寫的順序就是執行的順序。一個需要三個答案的效果就是三個選擇，中間沒有隱藏的狀態。

`tf_apply` 執行一個選擇之後，會一直跑到下一個需要決定的地方。只有一個合法值的選擇會自動執行，行動選單除外。

## 角色

`src/engine/rules.h` 的 `character_ops` 列出角色可以改變規則的所有地方，沒有填的欄位就照一般規則。引擎在對應的時機呼叫它，所以加上或修改一個角色不需要改引擎。

要新增一個效果：

1. 在 `src/characters/` 的角色檔案裡，從 `skill`、`ultimate` 或其他欄位開始寫。
2. 需要玩家決定時，在 `steps.h` 加一個 row，並寫出 `tf_legal_xxx` 和 `tf_choose_xxx`。
3. 在 `tests/rules/` 對照規則文件加上檢查。
4. 這會改變對局結果，所以執行 `make record-golden`，並在 commit message 說明。

## 卡牌

`assets/cardData.json` 是卡牌的唯一來源。改過之後執行 `make cards`，程式碼用 `CARD_ALICE_ULTIMATE_2` 這樣的名稱，不寫數字。

## 2v2

資料已經為 2v2 預留：玩家人數、隊伍、軌道、回合順序都在 `game` 裡，引擎用 `tf_enemy` 找對手，用隊伍判斷勝負，不假設只有兩個玩家。目前 `tf_new_game` 只接受 2 個玩家，還缺：

- 四個人的起始位置，以及隊友被擊敗之後的回合順序
- 轉換軌道的行動
- 跨軌道時 `tf_enemy` 和射程的處理
- 畫面和 bot 對四個玩家的支援

遺跡模式沒有任何實作。
