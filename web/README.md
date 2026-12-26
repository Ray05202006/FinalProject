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

## 牌桌

桌上的每樣東西都有一個 key，例如 `hand:2`、`supply:-1`、`cell:0:4`。`ways.js` 把引擎的每個合法值對應到一樣東西，桌上沒有東西能代表的值（是非題、數量、不選、結束回合）才變成按鈕。所以新增一種選擇時，在 `ways.js` 的 `VERBS` 加一個 row 就能直接碰牌。

| 檔案 | 工作 |
| --- | --- |
| `ways.js` | 合法值對應到桌上的東西、能拖到哪裡、按鈕上的字 |
| `table.js`、`cards.js` | 畫牌桌，2D 和 3D 是同一份 HTML，只差在 `style.css` 的 `.view-3d` |
| `spread.js` | 需要攤開來選的牌：棄牌堆、展示的牌、必殺牌等等 |
| `touch.js` | 點、拖、滑、滑鼠停留和鍵盤 |
| `loupe.js` | 拿起來看的時候放大的說明 |

選單裡的行動會先往下看一步：橋接程式在複本上執行那個行動，如果引擎只是接著問要用哪張牌，就把那些合法值一起給網頁（`then`）。所以碰一張牌就知道它能攻擊、移動還是發動技能，送給引擎的仍然是兩個選擇，和舊的對局格式相同。

點一下只是拿起來看，不會打出去。確定的方式有三種：再點一下、按說明裡的按鈕，或拖到發亮的地方。還沒打出去的攻擊、防禦和移動可以收回，做法是從頭重打到那個行動之前。

3D 用 CSS 的 3D transform，沒有用 WebGL：不需要下載繪圖程式庫，中文字由瀏覽器排版所以清楚，點到哪張牌由瀏覽器判斷，鍵盤和螢幕閱讀器在兩種牌桌都能用。

## 在自己的電腦上執行

需要 make、python3（含 pip）和 Node.js 22 以上。

```sh
make serve-web
```

第一次會下載編譯器（zig）到 `build/`。網址加上 `?seed=42` 可以指定亂數種子，同樣的種子、設定和選擇會得到同一局。

## 保存的對局

進行中的對局存在瀏覽器裡：設定、每一步的選擇，以及最後一步之後桌面的樣子（每位玩家的生命、位置、牌數等數字）。打開網頁時重打一次，每一步都合法而且最後的樣子相同，才會出現「繼續上一局」。所以更新網頁不會丟掉對局，除非改變的規則真的影響到它，那時選角畫面會說明不能接著打。

加入神經網路電腦之前的網頁沒有記下桌面的樣子，而是引擎檔案的檢查碼。`session.js` 的 `PAGE_WITHOUT_LOOKS` 是其中最後一版，規則和現在相同，所以它的對局可以接著打。

## 測試

```sh
cd web && npm ci && npx playwright install chromium && cd ..
make verify-web
```

1. `tests/golden.mjs`：用 WebAssembly 版重打 `tests/golden/games.txt` 和 `neural.txt` 的每一局，雜湊必須和原生版完全相同。
2. `tests/ways.mjs`：不開瀏覽器，用幾萬個選擇檢查每個合法值都有東西可以碰，或有自己的按鈕。
3. `tests/play.mjs`：用真的瀏覽器打完整局，每個角色一局一對一和一局 2v2，四種電腦強度都有，其中一部分有遺跡，再加幾局從少見的選擇接著打。畫面大小輪流用電腦、平板和手機，後兩種用觸控，2D 和 3D 牌桌都有，中途也會切換。每一步隨機用點的、拖的、點發亮的地方、鍵盤或按鈕，每一種都要用到。每一步都檢查桌上能做的事和引擎的合法值完全一致，行動後面接著問的也要一致，要碰的東西不能被蓋住。中途重新整理再繼續，最後把整局交給原生引擎重播，結束狀態必須相同。網頁自己寫文字的選擇每一種都要出現過。最後檢查保存的對局，包括舊網頁留下的。
4. `wrangler deploy --dry-run`：檢查部署設定。

`make verify-web PICTURES=資料夾` 會另外拍下難排版的局面（`tests/look.mjs`）：五種畫面大小，2D 和 3D 都拍，並量拖牌時每秒畫幾次。每張圖都要讀得到價格、張數、格子編號、生命和每張手牌的名字，被蓋住、被切掉或太小就算失敗（`tests/readable.mjs`）。GitHub Actions 的 `web` 會把這些圖留七天。

`make speed-web` 在瀏覽器裡量四種電腦的速度和下載的大小，`PAGES="網址"` 可以量別的網頁。

已經有 Chromium 時，用環境變數 `CHROMIUM` 指定執行檔即可。

## 部署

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
