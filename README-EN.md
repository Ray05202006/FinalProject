# Twisted Fables

A card battle game written in C, played against the computer in a terminal. All ten fairy tale characters are playable, each with its own skills, ultimate cards, metamorphosis cards and mechanics.

The rules are in [TwistedFables_Introduction.md](TwistedFables_Introduction.md), and [docs/rules.md](docs/rules.md) lists how the engine reads the unclear ones (both in Chinese).

One against one is playable. For 2v2 only the data structures are prepared, and the relic mode is not implemented.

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

The screen only lists what is legal right now. The characters and the strength of the computer can also be given directly. Characters are numbered from 0 in the order of the menu:

```sh
./tui_test --character 3 --enemy 6 --level 2 --seed 42 --log game.log
```

The same `--seed` and the same choices give the same game.

## Develop

```sh
make verify          # rule tests, screen tests and 600 complete games, needs python3
make install-hooks   # from then on every commit runs make verify first
```

See [docs/architecture.md](docs/architecture.md) for the design and [tests/README.md](tests/README.md) for the tests (both in Chinese).

`log/` holds development notes about the old engine. They do not describe the current code.
