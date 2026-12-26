# Twisted Fables

A card battle game written in C, played against the computer in a terminal, one against one or 2v2, with or without the relic mode. All ten fairy tale characters are playable, each with its own skills, ultimate cards, metamorphosis cards and mechanics.

The rules are in [TwistedFables_Introduction.md](TwistedFables_Introduction.md), and [docs/rules.md](docs/rules.md) lists how the engine reads the unclear ones (both in Chinese).

In 2v2 the computer plays your partner and both opponents. The relic deck has the ten kinds of the printed game, 50 cards. Ten relics of our own can be switched on. They are off by default and marked 「（自訂）」.

## Play

You need a C compiler, make and ncurses. On Ubuntu or Debian:

```sh
sudo apt-get install build-essential libncurses-dev
make
./tui_test
```

The window has to be at least 80 x 24.

| Key | What it does |
| --- | --- |
| Up, Down | move the selection |
| Enter, Space | confirm |
| Esc | go back |
| p | look at discard piles, metamorphosis cards and supplies |
| h | help |
| q | quit |

The screen only lists what is legal right now. Any key skips the wait during the computer's turn. The mode, the characters and the strength of the computer can also be given directly. Characters are numbered from 0 in the order of the menu, and the levels 0 to 3 are easy, normal, hard and the neural network, see [docs/neural.md](docs/neural.md) (in Chinese):

```sh
./tui_test --character 3 --enemy 6 --level 2 --seed 42 --log game.log
./tui_test --teams 1 --relics 1 --custom-relics 0 --character 3 --partner 4
```

The same `--seed` and the same choices give the same game.

## Develop

```sh
make verify          # rule tests, the neural bot, screen tests and 1320 complete games, needs python3
make install-hooks   # from then on every commit runs make verify first
```

See [docs/architecture.md](docs/architecture.md) for the design and [tests/README.md](tests/README.md) for the tests (both in Chinese).

`log/` holds development notes about the old engine. They do not describe the current code.
