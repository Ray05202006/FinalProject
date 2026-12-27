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
| `touch.js` | 點、拿、滑、滑鼠停留和鍵盤代表什麼選擇 |
| `motion.js` | 拿在手上的東西跟著手走、放回原位，其他東西從舊位置移到新位置 |
| `pose.js` | 東西在 3D 空間裡的位置和角度，2D 牌桌是眼睛在無限遠的特例 |
| `moves.js` | 比較前後兩個局面，找出哪些牌、棋子、觸手和命運換了位置 |
| `loupe.js` | 拿起來看的時候放大的說明 |

選單裡的行動會先往下看一步：橋接程式在複本上執行那個行動，如果引擎只是接著問要用哪張牌，就把那些合法值一起給網頁（`then`）。所以碰一張牌就知道它能攻擊、移動還是發動技能，送給引擎的仍然是兩個選擇，和舊的對局格式相同。命運和觸手也一樣，可以一次拿到新的位置，不必先選是哪一個。

### 拿在手上

碰到桌上的東西就是拿起來，從第一個像素就跟著手走，碰到的那一點一直在手指或滑鼠下面。現在用不到的東西也拿得起來。這次觸碰的意思到放開時才決定：

- 幾乎沒有移動：點一下，放大說明。
- 放在發亮的地方：做那件事。引擎在放開的同一個事件裡就收到選擇，東西從放開的位置沉進它的位置，不會重播手已經做過的移動。放在桌子中間的牌留在放開的地方。
- 放在別的地方，或觸碰被系統取消：回到原位，對局不變。

手指在手牌上左右滑時，手上的牌會換成手指下面那一張，往上拉 24 px 之後才固定是這一張。攤開的牌比畫面長時，左右移動會帶著整排走，上下移動才抽出一張。Chrome 會先扣住手指最初的移動，直到確定不是點一下，所以 `touchstart` 要用 `preventDefault` 取消。

`pose.js` 只需要知道拿的是哪一點、指標在哪裡，就能算出 `transform`。在 3D 牌桌上，牌從手上到桌面會漸漸躺平，影子落在桌面上。拿起牌堆最上面的牌時，下面露出的牌只有大家都知道時才是正面，否則是牌背。

電腦的動作沒有手可以跟，所以先在原來的牌桌上移動，到了才換成新的牌桌，數字和紀錄在那時才變。用點的或鍵盤做選擇時，選擇立刻生效，東西同時從舊位置移到新位置。開啟「減少動態效果」時東西還是跟著手，其他移動都直接完成。

點一下只是拿起來看，不會打出去。確定的方式有三種：再點一下、按說明裡的按鈕，或拿到發亮的地方放開。還沒打出去的攻擊、防禦和移動可以收回，做法是從頭重打到那個行動之前。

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
3. `tests/moves.mjs`：不開瀏覽器，檢查幾萬步裡每張移動的牌原來真的在那裡，現在也真的在這裡。
4. `tests/follow.mjs`：在手機、平板和電腦大小的 2D 和 3D 牌桌上，把每一種東西拿起來走一段再放開，用瀏覽器畫出來的每一格畫面量：碰到的那一點離指標多遠（最多 1.5 px）、指標走多遠東西才開始跟（第一次移動就要跟上）、放開的事件裡選擇有沒有生效、放開之後有沒有再往別的地方跑。也檢查取消的觸碰、滑過手牌、拉動一排牌、轉動桌面，以及電腦移動的東西到了之後牌桌才改變。
5. `tests/play.mjs`：用真的瀏覽器打完整局，每個角色一局一對一和一局 2v2，四種電腦強度都有，其中一部分有遺跡，再加幾局從少見的選擇接著打，和六局能用拿的就用拿的。畫面大小輪流用電腦、平板和手機，後兩種用觸控，2D 和 3D 牌桌都有，中途也會切換。每一步隨機用點的、拖的、點發亮的地方、鍵盤或按鈕，每一種都要用到。每一步都檢查桌上能做的事和引擎的合法值完全一致，行動後面接著問的也要一致，要碰的東西不能被蓋住。中途重新整理再繼續，最後把整局交給原生引擎重播，結束狀態必須相同。網頁自己寫文字的選擇每一種都要出現過。最後檢查保存的對局，包括舊網頁留下的。
6. `wrangler deploy --dry-run`：檢查部署設定。

`make verify-web PICTURES=資料夾` 會另外拍下難排版的局面（`tests/look.mjs`，局面在 `tests/scenes.mjs`）和拿著牌走的過程：五種畫面大小，2D 和 3D 都拍，並量拖牌時每秒畫幾次。每張圖都要讀得到價格、張數、格子編號、生命和每張手牌的名字，被蓋住、被切掉或太小就算失敗（`tests/readable.mjs`）。GitHub Actions 的 `web` 會把這些圖留七天。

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
