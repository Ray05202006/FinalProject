# 扭曲寓言 (Twisted Fables)

用 C 寫的卡牌對戰遊戲，在終端機裡和電腦對打。十個童話角色都可以選，每個角色有自己的技能、必殺牌、蛻變牌和特殊機制。

遊戲規則在 [TwistedFables_Introduction.md](TwistedFables_Introduction.md)，引擎對規則的解讀在 [docs/rules.md](docs/rules.md)，各角色的打法在 [docs/strategy.md](docs/strategy.md)。

目前可以玩一對一。2v2 只在資料結構上預留，遺跡模式還沒有實作。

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

畫面只列出目前合法的選擇。角色和電腦強度也可以直接指定，角色編號依選單順序從 0 開始：

```sh
./tui_test --character 3 --enemy 6 --level 2 --seed 42 --log game.log
```

同樣的 `--seed` 和同樣的選擇會得到同一局。

## 開發

```sh
make verify          # 規則測試、畫面測試、600 局完整對局，需要 python3
make install-hooks   # 之後每次 commit 都會先跑 make verify
```

架構和加入新效果的步驟在 [docs/architecture.md](docs/architecture.md)，測試的說明在 [tests/README.md](tests/README.md)。

`log/` 是舊引擎的開發紀錄，內容和現在的程式碼不符，只留作參考。
