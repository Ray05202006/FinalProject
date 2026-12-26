# 對局測試

`make verify` 做五件事，不需要終端機畫面。任何一項不符，結束碼都不是 0。

1. 確認卡牌表和 `assets/cardData.json` 一致。
2. `tests/rules/`：每個角色的規則逐條檢查，對照 `TwistedFables_Introduction.md`。`plans.c` 另外比對兩種列出合法值的寫法，以及 bot 試打用的複本和一般的複本。
3. `tests/tui_games.py`：透過虛擬終端機用隨機按鍵操作真正的遊戲畫面，每個角色用四個種子各打完一局一對一和一局有遺跡的 2v2，中途會改變視窗大小、打開說明和牌堆頁面。每個角色有一局一對一是從選單選神經網路當對手。
4. `tests/neural/`：神經網路 bot 自己對打 60 局，各種模式都有，每一步的選擇必須和 `golden/neural.txt` 相同；另外 60 局對上隨機亂打的對手，每一局都要在 1000 回合內贏。
5. `tests/playtest.c`：bot 對 bot 打完整局，從開局打到分出勝負。

| 完整對局 | 說明 |
| --- | --- |
| 對局 | 一對一：10 x 10 種角色組合。`fuzz` 每組 3 局，從所有合法輸入裡隨機選；`easy` 每組 2 局、`normal` 每組 1 局，由遊戲的 bot 操作 |
| 其他模式 | 2v2 160 局；遺跡模式只用原版的牌，一對一 200 局、2v2 80 局；加上自訂的牌再各打一次；角色由局數決定 |
| 失敗條件 | 當機、逾時、非法輸入、沒有任何合法輸入、超過回合上限、狀態不變量被破壞 |
| 不變量 | 生命、能量、防禦不超過上限，位置在場內且不重疊，每一步每一種卡牌的總數都不變 |
| 狀態隔離 | 每局同時跑一份複本，中間穿插另一局無關的遊戲，兩份狀態必須一致 |
| 覆蓋 | 每一種選擇和每一張卡牌都至少要在一局裡用到 |
| golden 檔 | `golden/games.txt` 每局一個 row，雜湊包含每一步的合法輸入、選擇和每回合的狀態；`golden/trace_0.txt` 到 `trace_9.txt` 是各角色的逐步紀錄，10 到 12 是 2v2，13 加上遺跡，14 再加上自訂的遺跡；`golden/neural.txt` 是神經網路 bot 的對局，每局一個 row |

## 每次 commit 的驗證

```sh
make install-hooks
```

執行一次即可。之後每次 `git commit` 都會把暫存區的內容放到暫存目錄編譯並跑完全部檢查，沒過就不會產生 commit。GitHub Actions 在 push 與 pull request 時跑同一個 target。

## 規則真的要改時

`make record-golden` 會重寫 golden 檔。只在刻意改變規則或神經網路的 commit 使用，並在 commit message 寫出原因。重構不應該讓 golden 檔出現差異。

## 除錯

```sh
make build/playtest
build/playtest game fuzz 3 7 1        # 印出單一局的逐步紀錄
build/playtest game easy teams relics 0 9 7 3 10
build/playtest replay FILE            # 重播紀錄並印出最終狀態
build/playtest --inject stuck check   # 確認測試真的會失敗
```

`--inject` 可用 `crash`、`illegal`、`endless`、`stuck`、`invariant`、`result`。
