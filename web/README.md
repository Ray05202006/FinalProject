# 網頁版

同一個 C 引擎編成 WebAssembly，整局都在瀏覽器裡進行，伺服器只提供檔案。

```
bridge/            給網頁呼叫的函式，把玩家看得到的部分寫成 JSON
public/            網站本身：HTML、CSS、JavaScript，沒有打包步驟
public/engine.wasm 由 make web 產生，不進 git
tests/             網頁的測試
wrangler.jsonc     Cloudflare Worker 的設定
```

規則只在引擎裡。網頁列出 `tf_legal_values` 給的選擇，卡牌和遺跡的名稱、說明也都從引擎讀出來，所以新增卡牌不需要改網頁。看不到的手牌和牌庫不會出現在 JSON 裡。

每個選擇下面的預測（例如「對手：生命 −3」）是在複本上先試一次的結果。引擎會把玩家看不到的牌換成幾種不同的排列各試一次，結果都相同才顯示，所以不會洩漏隱藏的牌。

## 在自己的電腦上執行

需要 make、python3（含 pip）和 Node.js 22 以上。

```sh
make serve-web
```

第一次會下載編譯器（zig）到 `build/`。網址加上 `?seed=42` 可以指定亂數種子，同樣的種子、設定和選擇會得到同一局。

## 測試

```sh
cd web && npm ci && npx playwright install chromium && cd ..
make verify-web
```

1. `tests/golden.mjs`：用 WebAssembly 版重打 `tests/golden/games.txt` 的每一局，雜湊必須和原生版完全相同。
2. `tests/play.mjs`：用真的瀏覽器打完整局，每個角色一局一對一和一局 2v2，其中一部分有遺跡，畫面大小輪流用電腦、平板和手機。每一步都檢查畫面列出的選擇和引擎的合法值一致，中途重新整理再繼續，最後把整局交給原生引擎重播，結束狀態必須相同。
3. `wrangler deploy --dry-run`：檢查部署設定。

已經有 Chromium 時，用環境變數 `CHROMIUM` 指定執行檔即可。

## 部署

```sh
cd web && npm ci && npx wrangler login && cd ..   # 只有第一次需要
make deploy-web
```

設定在 `wrangler.jsonc`：Worker 的名稱是 `twistedfable`，網域是 `twistedfable.ray-dev.stream`，`workers.dev` 和預覽網址都關閉。第一次部署時 wrangler 會自動建立這個子網域的 DNS 記錄和憑證，不會動到其他 Worker。要換網域時改 `routes` 裡的 `pattern`。
