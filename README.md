# 扭曲寓言 (Twisted Fables)

用 C 寫的卡牌對戰遊戲，在終端機裡和電腦對打，可以一對一或 2v2，也可以加上遺跡模式。十個童話角色都可以選，每個角色有自己的技能、必殺牌、蛻變牌和特殊機制。

遊戲規則在 [TwistedFables_Introduction.md](TwistedFables_Introduction.md)，引擎對規則的解讀在 [docs/rules.md](docs/rules.md)，各角色的打法在 [docs/strategy.md](docs/strategy.md)。

2v2 由電腦操作你的隊友和兩個對手。遺跡牌是原版的十種，共 50 張。另外有十種自訂的牌可以開關，預設關閉，名稱後面會標明「（自訂）」，詳見 [docs/rules.md](docs/rules.md)。

## 開始遊戲

需要 C 編譯器、make 和 ncurses。Ubuntu / Debian：

```sh
sudo apt-get install build-essential libncurses-dev
make
./tui_test
```

視窗至少要 80 x 24。

| 按鍵 | 作用 |
| --- | --- |
| 上、下 | 移動選擇 |
| Enter、空白鍵 | 確定 |
| Esc | 返回上一步 |
| p | 查看棄牌、蛻變牌和供應牌庫 |
| h | 說明 |
| q | 離開 |

畫面只列出目前合法的選擇。電腦行動時按任意鍵可以加快。模式、角色和電腦強度也可以直接指定，角色編號依選單順序從 0 開始，強度 0 到 3 是簡單、普通、困難和[神經網路](docs/neural.md)：

```sh
./tui_test --character 3 --enemy 6 --level 2 --seed 42 --log game.log
./tui_test --teams 1 --relics 1 --custom-relics 0 --character 3 --partner 4
```

同樣的 `--seed` 和同樣的選擇會得到同一局。

## 在瀏覽器裡玩

```sh
make serve-web       # 需要 python3 和 Node.js 22 以上，網址是 http://127.0.0.1:8080/
```

網頁使用同一個引擎，部署到 Cloudflare 的方法在 [web/README.md](web/README.md)。

## 開發

```sh
make verify          # 規則測試、神經網路、畫面測試、1320 局完整對局，需要 python3
make verify-web      # 網頁的測試，需要 Node.js 和 Chromium
make install-hooks   # 之後每次 commit 都會先跑 make verify
```

架構和加入新效果的步驟在 [docs/architecture.md](docs/architecture.md)，測試的說明在 [tests/README.md](tests/README.md)。

`log/` 是舊引擎的開發紀錄，內容和現在的程式碼不符，只留作參考。
