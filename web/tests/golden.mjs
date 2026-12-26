// Plays every game of tests/golden/games.txt and tests/golden/neural.txt with the
// WebAssembly build and expects the hashes that the native build has to reach as well.
//
// usage: golden.mjs ENGINE_TEST_WASM
import { readFile } from "node:fs/promises";
import { availableParallelism } from "node:os";
import { isMainThread, parentPort, Worker, workerData } from "node:worker_threads";
import { openEngine } from "./inspect.mjs";

const GOLDEN = ["games.txt", "neural.txt"].map((name) => new URL(`../../tests/golden/${name}`, import.meta.url));
const POLICIES = ["fuzz", "easy", "normal", "hard"];
const NEURAL = 3;
const CHARACTERS = 10;

// The choices of tests/playtest.c.
const MENU_WEIGHTS = [1, 30, 10, 15, 30, 15, 12, 8, 8, 6, 10, 10, 6];

class Random {
  constructor(seed) {
    this.state = BigInt(seed);
  }
  next(bound) {
    this.state = BigInt.asUintN(64, this.state * 6364136223846793005n + 1442695040888963407n);
    return Number(((this.state >> 33n) * BigInt(bound)) >> 31n);
  }
}

function fuzz(engine, legal, random) {
  if (!engine.isMenu()) return legal[random.next(legal.length)];
  let pick = random.next(legal.reduce((total, value) => total + MENU_WEIGHTS[value], 0));
  return legal.find((value) => (pick -= MENU_WEIGHTS[value]) < 0);
}

// 64 bit FNV-1a in two halves, because BigInt is too slow for this many bytes.
class Hash {
  low = 0x84222325;
  high = 0xcbf29ce4;
  add(bytes) {
    for (const byte of bytes) {
      const mixed = (this.low ^ byte) >>> 0;
      const product = mixed * 0x1b3;
      this.high = (this.high * 0x1b3 + Math.floor(product / 2 ** 32) + ((mixed << 8) >>> 0)) >>> 0;
      this.low = product >>> 0;
    }
  }
  toString() {
    return [this.high, this.low].map((half) => half.toString(16).padStart(8, "0")).join("");
  }
}

function play(engine, line) {
  const key = line.slice(0, line.indexOf(" winner="));
  const words = key.split(" ");
  const numbers = words.filter((word) => /^\d+$/.test(word)).map(Number);
  const characters = numbers.slice(0, -1);
  const seed = numbers.at(-1);
  const policy = POLICIES.indexOf(words[0]);
  if (!engine.start({ characters, relics: words.includes("relics"), customRelics: words.includes("custom"), seed })) return `${key} cannot start`;

  const random = new Random(seed * 1000003 + characters[0] * 10 + characters[1]);
  const hash = new Hash();
  const encoder = new TextEncoder();
  let steps = 0;
  while (engine.winner() < 0) {
    const legal = engine.legal();
    const turn = engine.turn();
    let choice;
    if (policy === 0) {
      choice = fuzz(engine, legal, random);
    } else {
      random.next(2);
      choice = engine.advise(policy - 1, random.state);
    }
    if (!engine.choose(choice)) return `${key} rejects ${choice} at step ${steps}`;
    steps++;
    hash.add(encoder.encode(`${legal.join(",")},:${choice}>`));
    if (engine.turn() !== turn || engine.winner() >= 0) hash.add(engine.dumpBytes());
  }
  return `${key} winner=${engine.winner()} turns=${engine.turn()} steps=${steps} hash=${hash}`;
}

// A game of tests/neural/games.c.
function playNeural(engine, line) {
  const number = Number(line.split(" ")[1]);
  const drawn = new Random(number * 7919);
  const left = Array.from({ length: CHARACTERS }, (_, character) => character);
  const characters = Array.from({ length: number % 2 ? 4 : 2 }, (_, seat) => {
    const pick = seat + drawn.next(CHARACTERS - seat);
    const character = left[pick];
    left[pick] = left[seat];
    return character;
  });
  const relics = Math.floor(number / 2) % 3;
  engine.start({ characters, relics: relics > 0, customRelics: relics > 1, seed: number + 1 });

  const random = new Random(number);
  let hash = 14695981039346656037n;
  let decisions = 0;
  while (engine.winner() < 0 && engine.turn() < 1000) {
    random.next(2);
    const choice = engine.advise(NEURAL, random.state);
    if (!engine.choose(choice)) return `game ${number} rejects ${choice} at decision ${decisions}`;
    hash = BigInt.asUintN(64, (hash ^ BigInt(choice >>> 0)) * 1099511628211n);
    decisions++;
  }
  return `game ${number} winner=${engine.winner()} turns=${engine.turn()} decisions=${decisions} hash=${hash.toString(16).padStart(16, "0")}`;
}

if (isMainThread) {
  const texts = await Promise.all(GOLDEN.map((file) => readFile(file, "utf8")));
  const lines = texts.flatMap((text) => text.trimEnd().split("\n"));
  const count = Math.min(availableParallelism(), 8);
  const results = await Promise.all(
    Array.from({ length: count }, (_, part) => new Promise((resolve, reject) => {
      const own = lines.filter((_, index) => index % count === part);
      new Worker(new URL(import.meta.url), { workerData: { path: process.argv[2], lines: own } })
        .on("message", resolve).on("error", reject);
    })),
  );
  const wrong = results.flat();
  for (const { expected, actual } of wrong.slice(0, 10)) console.error(`expected ${expected}\nactual   ${actual}`);
  console.log(`${lines.length} golden games in WebAssembly, ${wrong.length} differ from the native engine`);
  process.exitCode = wrong.length > 0 ? 1 : 0;
} else {
  const engine = await openEngine(workerData.path);
  parentPort.postMessage(
    workerData.lines.map((expected) => ({ expected, actual: (expected.startsWith("game ") ? playNeural : play)(engine, expected) }))
      .filter(({ expected, actual }) => expected !== actual),
  );
}
