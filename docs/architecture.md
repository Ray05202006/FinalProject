# 架構

```
include/tf/        對外的介面：engine.h、bot.h，以及純資料的 game.h、cards.h、steps.h
src/engine/        一般規則，不提到任何角色
src/characters/    每個角色一個檔案
src/data/          由 tools/gen_cards.py 產生的卡牌表
src/ai/            bot，只使用 include/tf/ 的介面
src/ui/tui/        終端機畫面，只使用 include/tf/ 的介面
web/               網頁，同一個引擎編成 WebAssembly，見 web/README.md
tests/             規則測試、畫面測試、對局測試
spec/              移動和傷害的 Lean 規格與證明，見 spec/README.md
```

## game

`game` 是一局遊戲的全部狀態，連亂數也在裡面。它是純資料，沒有指標指向其他狀態，所以 `game copy = *g;` 就是完整的複本。引擎沒有全域變數，可以同時進行好幾局。bot 就是靠複本來試想結果。

所有編號都從 0 開始：玩家、格子（0 到 8）、牌堆裡的位置。牌庫和供應牌庫的頂端是最後一張。唯一的例外是「玩家輸入的值」，手牌從 1 數起，因為 0 代表不選。

## 步驟

引擎做的每件事都是一個步驟，排在 `game.steps` 這個堆疊裡，種類列在 `include/tf/steps.h`。

- 選擇（`TF_DECISIONS`）等玩家決定，由兩個函式組成：`tf_legal_xxx` 說哪些值合法，`tf_choose_xxx` 執行。合法性只寫在這一個地方，畫面、bot 和測試都用 `tf_legal_values` 問引擎。
- 自動步驟（`TF_AUTOMATIC`）只有 `tf_run_xxx`，會自己執行。

處理函式用 `tf_then` 排入接下來的步驟，寫的順序就是執行的順序。一張牌的傷害（`tf_strike`、`tf_damage`）寫在其他效果後面，因為對手要等整張牌做完才能反應。一個需要三個答案的效果就是三個選擇，中間沒有隱藏的狀態。

`tf_apply` 執行一個選擇之後，會一直跑到下一個需要決定的地方。只有一個合法值的選擇會自動執行，行動選單除外。

## 角色

`src/engine/rules.h` 的 `character_ops` 列出角色可以改變規則的所有地方，沒有填的欄位就照一般規則。引擎在對應的時機呼叫它，所以加上或修改一個角色不需要改引擎。

要新增一個效果：

1. 在 `src/characters/` 的角色檔案裡，從 `skill`、`ultimate` 或其他欄位開始寫。
2. 需要玩家決定時，在 `steps.h` 加一個 row，並寫出 `tf_legal_xxx` 和 `tf_choose_xxx`。只問一張牌「可以」做的事要不要做時，用 `tf_offer`，再填 `can_apply` 和 `apply`。
3. 在 `tests/rules/` 對照規則文件加上檢查。
4. 這會改變對局結果，所以執行 `make record-golden`，並在 commit message 說明。

## 卡牌

`assets/cardData.json` 是卡牌的唯一來源。改過之後執行 `make cards`，程式碼用 `CARD_ALICE_ULTIMATE_2` 這樣的名稱，不寫數字。

`range` 是牌上寫的射程，沒有寫就不填。射程要加上基本牌的數值時，再加一個 `"range_adds_basic": true`。引擎用它判斷技能和必殺現在能不能用。

## 2v2

玩家 0、2 對玩家 1、3，`team` 和 `lane` 決定誰遇到誰。`g->cells` 是場地長度，一對一是 9，2v2 是 11。

- `tf_enemy` 是卡牌所說的「對手」：同一條軌道的對手，沒有的話就是另一個還在場上的對手。它只在兩張牌之間更新，所以打倒對手的那張牌，剩下的效果不會跳到另一個人身上。
- 影響位置的效果要先確認 `tf_same_lane`；`tf_in_range` 已經包含這個檢查。
- 會對所有對手生效的事件，用 `tf_opposes` 走訪每個玩家。
- 被擊敗的玩家的步驟會被引擎跳過，他的牌留在原處但不再使用。角色用 `defeated` 和 `enemy_defeated` 收回自己的東西，例如中毒牌和火柴。
- 雙方各剩一人而且在不同軌道時，引擎在下一次選單之前插入 `REGROUP`。

## 遺跡模式

`src/engine/relics.c` 有完整的流程和每張牌的效果，名稱、說明和張數在 `assets/relicData.json`，分成 `original`（原版）和 `custom`（自訂）兩組。要加牌：改 JSON、執行 `make cards`、在 `trigger` 裡寫效果，再更新 `tests/rules/relics.c` 和 golden 檔。

`tf_setup` 的 `relics` 開啟遺跡模式，`custom_relics` 決定要不要把自訂的牌洗進去，預設都是關閉。遺跡牌比場地格數少時，`tf_new_game` 回傳 false。自訂的牌類型是 `TF_CARD_CUSTOM_RELIC`，名稱由 `tools/gen_cards.py` 加上「（自訂）」，所以每個介面和紀錄都會顯示。
