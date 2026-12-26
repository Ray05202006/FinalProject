# 網頁版

同一個 C 引擎編成 WebAssembly，整局都在瀏覽器裡進行，伺服器只提供檔案。

```
bridge/            給網頁呼叫的函式，把玩家看得到的部分寫成 JSON
public/            網站本身：HTML、CSS、JavaScript，沒有打包步驟
public/engine.wasm 由 make web 產生，不進 git
tests/             網頁的測試
wrangler.jsonc     Cloudflare Worker 的設定
publish.mjs        GitHub Actions 用來更新網站的指令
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
2. `tests/play.mjs`：用真的瀏覽器打完整局，每個角色一局一對一和一局 2v2，其中一部分有遺跡，再加一局從少見的選擇接著打。畫面大小輪流用電腦、平板和手機。每一步都檢查畫面列出的選擇和引擎的合法值一致，中途重新整理再繼續，最後把整局交給原生引擎重播，結束狀態必須相同。網頁自己寫文字的選擇每一種都要出現過。
3. `wrangler deploy --dry-run`：檢查部署設定。

已經有 Chromium 時，用環境變數 `CHROMIUM` 指定執行檔即可。

## 部署

https://twistedfable.ray-dev.stream 現在由組合語言版的 repo（twistedfable-asm）建置和更新，這個 repo 的 GitHub Actions 只測試，不會部署。兩個 repo 不能同時更新同一個 Worker，否則會互相覆蓋。下面是改回由這裡部署時的做法：先停掉另一邊的 `publish`，再還原拿掉這裡 `publish` 的那個 commit。

### 自動

commit 進到 `main`，而且 GitHub Actions 的 `playtest` 和 `web` 都通過之後，`publish` 會把那個 commit 放上網站。其他分支和 pull request 只測試，不會部署。

`publish` 執行 `make publish-web`：上傳新版本，再把流量全部切過去。它不會改網域和 DNS，所以權杖只需要能編輯 `twistedfable` 這一個 Worker。

設定一次就好：

1. Cloudflare 的 [Account API tokens](https://dash.cloudflare.com/?to=/:account/api-tokens)：建立權杖，範圍選 Specified Workers 的 `twistedfable`，角色選 Editor。
2. GitHub 的 Settings → Environments：建立 `production`，Deployment branches 選 Selected branches，只加入 `main`。這樣其他分支的 workflow 拿不到權杖。
3. 在 `production` 加入兩個 environment secret：`CLOUDFLARE_API_TOKEN` 和 `CLOUDFLARE_ACCOUNT_ID`。

要回到上一版，在 `web/` 執行 `npx wrangler rollback`，或在 `main` 還原那個 commit。

### 手動

只有第一次建立 Worker，或改了 `wrangler.jsonc` 的網域時才需要。

```sh
cd web && npm ci && npx wrangler login && cd ..   # 只有第一次需要
make deploy-web
```

設定在 `wrangler.jsonc`：Worker 的名稱是 `twistedfable`，網域是 `twistedfable.ray-dev.stream`，`workers.dev` 和預覽網址都關閉。第一次部署時 wrangler 會自動建立這個子網域的 DNS 記錄和憑證，不會動到其他 Worker。要換網域時改 `routes` 裡的 `pattern`。
