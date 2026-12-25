# 對局測試

`make verify` 會讓 bot 對 bot 打完整局，從開局打到分出勝負，不需要終端機畫面。

| 內容 | 說明 |
| --- | --- |
| 對局 | 10 x 10 種角色組合。`fuzz` 每組 3 局，從引擎接受的所有輸入裡抽選；`ai` 每組 1 局，兩邊都由遊戲的 AI 操作 |
| 檢查 | 當機、逾時、AI 送出非法輸入、沒有任何合法輸入、超過回合上限，以及每一步的狀態不變量 |
| 不變量 | 生命、能量、防禦不超過上限，位置在場內且不重疊，牌堆裡只有存在的卡牌，沒有任何卡牌被複製 |
| golden 檔 | `golden/games.txt` 每局一個 row，雜湊包含每一步的合法輸入清單、選擇與完整狀態；`golden/trace_N.txt` 是角色 N 的逐步紀錄 |

任何一項不符，結束碼都不是 0。

## 每次 commit 的驗證

```sh
make install-hooks
```

執行一次即可。之後每次 `git commit` 都會把暫存區的內容放到暫存目錄編譯並跑完全部對局，沒過就不會產生 commit。GitHub Actions 在 push 與 pull request 時跑同一個 target。

## 規則真的要改時

`make record-golden` 會重寫 golden 檔。只在刻意改變規則的 commit 使用，並在 commit message 寫出原因。重構不應該讓 golden 檔出現差異。

## 除錯

```sh
make build/playtest
build/playtest game fuzz 3 7 1        # 印出單一局的逐步紀錄
build/playtest replay FILE            # 重播紀錄並印出最終狀態
build/playtest --inject stuck check   # 確認測試真的會失敗
```

`--inject` 可用 `crash`、`illegal`、`endless`、`stuck`、`invariant`、`result`。
