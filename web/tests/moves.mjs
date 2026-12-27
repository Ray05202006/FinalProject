// Checks without a browser that what is seen to move on the table has moved in the game: every
// card goes from where it lay to where it lies now, and nothing hidden is named.
//
// usage: moves.mjs ENGINE_TEST_WASM
import { movesBetween } from "../public/js/moves.js";
import { openEngine } from "./inspect.mjs";

const GAMES = 200;
const AGAINST_RED_HOOD = 40;  // more games, in which the computer plays her cache
const STEPS = 500;
const KNOWN = { hand: (view) => view.players[0].hand, ultimate: (view) => view.players[0].ultimates, revealed: (view) => view.revealed,
  play: (view, pid) => view.players[pid].play, meta: (view, pid) => view.players[pid].metamorphosis, discard: (view, pid) => view.players[pid].discard,
  lasting: (view, pid) => view.players[pid].lasting, cache: (view, pid) => view.players[pid].caches.map(({ card }) => card || undefined) };

// The card on a spot, or undefined when nobody can tell it.
function cardOn(view, spot) {
  const parts = spot.split(":");
  const cards = KNOWN[parts[0]]?.(view, parts[1]);
  return cards?.[Number(parts.at(-1))];
}

const engine = await openEngine(process.argv[2]);
const problems = new Map();
const kinds = new Map();
let steps = 0;
let count = 0;
const report = (text) => problems.set(text, (problems.get(text) ?? 0) + 1);

for (let number = 0; number < GAMES + AGAINST_RED_HOOD; number++) {
  const characters = [0, 3, 5, 7].map((distance) => (number + distance) % 10);
  engine.startPage({ characters: number >= GAMES ? [number % 9 + 1, 0] : number % 2 ? characters : characters.slice(0, 2), relics: number % 3 === 0, customRelics: number % 6 === 0, seed: number + 1 });
  let before = { view: engine.view(0), laid: -1 };
  for (let step = 1; step <= STEPS && !before.view.over; step++) {
    const choice = engine.adviseOnPage(step % 3, step);
    engine.chooseOnPage(choice);
    const view = engine.view(0);
    const after = { view, laid: view.decision?.state === "PAY_BASIC" ? choice - 1 : -1 };
    const { moves, stay } = movesBetween(before, after);
    for (const { from, to, card } of [...moves, ...stay]) {
      const kind = `${from.split(":")[0]} to ${to.split(":")[0]}`;
      const [then, now] = [cardOn(before.view, from), cardOn(after.view, to)];
      if (then !== undefined && then !== card) report(`${kind}: another card lay there`);
      if (now !== undefined && now !== card) report(`${kind}: another card lies there`);
      if (KNOWN[from.split(":")[0]] && then === undefined) report(`${kind}: nothing lay there`);
      if (KNOWN[to.split(":")[0]] && now === undefined) report(`${kind}: nothing lies there`);
    }
    for (const { from, to } of moves) {
      const kind = `${from.split(":")[0]} to ${to.split(":")[0]}`;
      kinds.set(kind, (kinds.get(kind) ?? 0) + 1);
    }
    count += moves.length;
    steps++;
    before = after;
  }
}
for (const [problem, times] of problems) console.error(`${problem} (${times})`);
console.log(`${count} moves in ${steps} steps, ${problems.size} problems`);
console.log([...kinds].sort((a, b) => b[1] - a[1]).map(([kind, times]) => `${kind} ${times}`).join(", "));
process.exitCode = problems.size > 0 || count === 0 ? 1 : 0;
