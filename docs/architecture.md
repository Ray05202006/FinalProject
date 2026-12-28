# 架構

```
include/tf/        對外的介面：engine.h、bot.h，以及純資料的 game.h、cards.h、steps.h
src/engine/        一般規則，不提到任何角色
src/characters/    每個角色一個檔案
src/data/          由 tools/gen_cards.py 產生的卡牌表，以及神經網路的數字
src/ai/            bot，只使用 include/tf/ 的介面。學來的部分在 neural.c，見 docs/neural.md
src/ui/tui/        終端機畫面，只使用 include/tf/ 的介面
web/               網頁，同一個引擎編成 WebAssembly，見 web/README.md
tests/             規則測試、畫面測試、對局測試
spec/              整個遊戲的 Lean 規格與證明，見 spec/README.md
```

## game

`game` 是一局遊戲的全部狀態，連亂數也在裡面。它是純資料，沒有指標指向其他狀態，所以 `game copy = *g;` 就是完整的複本。引擎沒有全域變數，可以同時進行好幾局。bot 就是靠複本來試想結果。

所有編號都從 0 開始：玩家、格子（0 到 8）、牌堆裡的位置。牌庫和供應牌庫的頂端是最後一張。唯一的例外是「玩家輸入的值」，手牌從 1 數起，因為 0 代表不選。

## 步驟

引擎做的每件事都是一個步驟，排在 `game.steps` 這個堆疊裡，種類列在 `include/tf/steps.h`。

- 選擇（`TF_DECISIONS`）等玩家決定，由兩個函式組成：`tf_legal_xxx` 說哪些值合法，`tf_choose_xxx` 執行。合法性只寫在這一個地方，畫面、bot 和測試都用 `tf_legal_values` 問引擎。常見的選擇另外有集合的寫法，見「速度」。
- 自動步驟（`TF_AUTOMATIC`）只有 `tf_run_xxx`，會自己執行。

處理函式用 `tf_then` 排入接下來的步驟，寫的順序就是執行的順序。一張牌的傷害（`tf_strike`、`tf_damage`）寫在其他效果後面，因為對手要等整張牌做完才能反應。一個需要三個答案的效果就是三個選擇，中間沒有隱藏的狀態。

`tf_apply` 執行一個選擇之後，會一直跑到下一個需要決定的地方。只有一個合法值的選擇會自動執行，行動選單除外。`engine.c` 的 `always_waits` 列出一定有得選的選擇：選單只提供做得到的事，所以跟在後面的選擇不必再檢查有沒有第二個合法值。把這種選擇排到別的地方之前，要先確認這一點仍然成立。

## 角色

`src/engine/rules.h` 的 `character_ops` 列出角色可以改變規則的所有地方，沒有填的欄位就照一般規則。引擎在對應的時機呼叫它，所以加上或修改一個角色不需要改引擎。

要新增一個效果：

1. 在 `src/characters/` 的角色檔案裡，從 `skill`、`ultimate` 或其他欄位開始寫。
2. 需要玩家決定時，在 `steps.h` 加一個 row，並寫出 `tf_legal_xxx` 和 `tf_choose_xxx`。選一張某些種類的手牌、或是不選，用 `TF_LEGAL_HAND_CARD` 一行寫完，再把它加進 `TF_SET_DECISIONS`。只問一張牌「可以」做的事要不要做時，用 `tf_offer`，再填 `can_apply` 和 `apply`。
3. 在 `tests/rules/` 對照規則文件加上檢查。
4. 這會改變對局結果，所以執行 `make record-golden`，並在 commit message 說明。

不管怎麼回答都一樣的問題就不要問。原本會問、現在不問時，把 `TF_RULES` 加一，並用 `tf_leaves_out` 寫出條件：一局遊戲從頭到尾照開始時的編號（`game.rules`）問問題，網頁保存的舊對局才能接著打。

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

## 速度

bot 每決定一步都要試打很多次，所以引擎的時間幾乎都花在試打上。下面的寫法都是為了它，結果和一步一步問完全相同，`tests/rules/plans.c` 會檢查。

**種類**：一張牌的種類是類型加等級，`tf_card_traits` 用一個 bit 表示一個種類。`tf_kinds` 是種類的集合，所以「手上有沒有能當攻擊打出的牌」是一次 AND。角色用 `more_basics` 說自己還能把哪些類型當基本牌，不是一張一張回答。

**合法值的集合**：`TF_SET_DECISIONS` 裡的選擇除了 `tf_legal_xxx`，還有 `tf_legal_set_xxx`，一次給出全部合法值，bit n 代表 `n + TF_SET_FIRST`。兩者必須一致。其餘的選擇還是逐一詢問。手牌通常不超過八張，所以固定看完八個位置，比跑到最後一張就停的迴圈快，因為處理器猜不到迴圈何時結束。

**試打用的複本**：`tf_plan` 複製一局，並把看不到的牌換掉；`tf_copy` 只複製用到的部分。牌堆很少超過 20 張，`game` 和 `player` 因此把小的欄位放前面、牌堆放後面。`tf_advance` 執行已知合法的值，不再檢查。

**還沒排好的牌庫**：複本裡洗過的牌庫只記下亂數的位置，抽到哪一張才排到哪一張（`tf_pile` 的 `loose` 和 `rng`）。洗牌從頂端開始決定，所以抽到的牌和整副洗完時一樣。`tf_take` 和 `tf_take_top` 會自己處理；直接讀 `deck.at` 的程式要先呼叫 `tf_settle`。真正的對局永遠是排好的。

**bot 的權重**：四個權重放在一個 64 位元整數裡，乘一次就得到累計的和，抽籤時不需要分支。

發行版用 `-O3` 和 LTO 編譯，並關掉堆疊保護這類檢查；`make verify` 用另一組旗標（`CHECK_CFLAGS`）加上 sanitizer，越界仍然會讓測試失敗。
