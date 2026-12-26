#!/usr/bin/env python3
"""Play complete games with every character through the real terminal interface:
duels, and games of four with relics. In some duels the opponent is the neural bot,
chosen in the menu.

usage: tui_games.py PROGRAM

Random keys reach the program through a pseudo terminal, together with the help
and pile pages and with changes of the window size. A game counts only when the
program reports a winner in its log and exits by itself without an error.
"""
import fcntl
import os
import pathlib
import pty
import random
import select
import struct
import sys
import tempfile
import termios
import time

CHARACTERS, SEEDS = 10, 4
TIMEOUT = 50
DOWN, UP, ENTER, ESCAPE = b"\x1bOB", b"\x1bOA", b"\n", b"\x1b"
SIZES = [(24, 80), (32, 100), (50, 160), (10, 40)]


def resize(terminal, size):
    fcntl.ioctl(terminal, termios.TIOCSWINSZ, struct.pack("HHHH", *size, 0, 0))


def keys(chance):
    pressed = [chance.choice([DOWN, UP]) * chance.randrange(8) + ENTER for _ in range(20)]
    pressed += [b"p" + DOWN * chance.randrange(30) + ENTER, b"h" + DOWN + ENTER, b"xyz"]
    chance.shuffle(pressed)
    return b"".join(pressed)


def play(program, character, seed, teams, log):
    """Returns what went wrong, or an empty string."""
    chance = random.Random((seed * CHARACTERS + character) * 2 + teams)
    neural = not teams and seed == SEEDS - 1
    child, terminal = pty.fork()
    if child == 0:
        os.environ.update(TERM="xterm-256color", LC_ALL="C.UTF-8")
        os.execv(program, [program, "--character", str(character), "--enemy", str((character + 1) % CHARACTERS),
                           "--teams", str(teams), "--relics", str(teams), "--custom-relics", str(seed % 2),
                           *([] if neural else ["--level", "0"]), "--delay", "0", "--seed", str(seed), "--log", log])
    resize(terminal, SIZES[1])
    # The menu for the level is the only question that is left, and the neural bot its last answer.
    screen, waiting, started = b"", DOWN * 3 + ENTER if neural else b"", time.monotonic()
    while time.monotonic() - started < TIMEOUT:
        waiting = waiting or keys(chance)
        readable, writable, _ = select.select([terminal], [terminal], [], 1)
        try:
            if readable:
                screen = (screen + os.read(terminal, 65536))[-600:]
            elif writable:
                waiting = waiting[os.write(terminal, waiting[:64]):]
                if chance.random() < 0.02:
                    resize(terminal, chance.choice(SIZES))
        except OSError:  # the program has closed the terminal
            break
    else:
        os.kill(child, 9)
    status = os.waitpid(child, 0)[1]
    if status != 0:
        return f"exit status {status}, last output {screen!r}"
    path = pathlib.Path(log)
    text = path.read_text(encoding="utf-8") if path.exists() else ""
    return "" if "你贏了" in text or "你輸了" in text else "the game has no winner"


def main():
    program = os.path.abspath(sys.argv[1])
    failures = 0
    with tempfile.TemporaryDirectory() as folder:
        players = []
        for number in range(CHARACTERS * SEEDS * 2):
            seed, character, teams = number // 2 // CHARACTERS, number // 2 % CHARACTERS, number % 2
            player = os.fork()
            if player == 0:
                problem = play(program, character, seed, teams, f"{folder}/{number}.log")
                if problem:
                    print(f"character {character}, seed {seed}, teams {teams}: {problem}", file=sys.stderr, flush=True)
                os._exit(1 if problem else 0)
            players.append(player)
        for player in players:
            failures += os.waitpid(player, 0)[1] != 0
    print(f"{CHARACTERS * SEEDS * 2} games through the terminal, {failures} failed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
