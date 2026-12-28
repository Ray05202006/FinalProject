// Checks without a browser that everything the engine allows can be done on the table: every
// legal value belongs to a card, pile, cell or player, or has a button of its own. What the
// table says about the instinct of Kaguya has to be true.
//
// usage: ways.mjs ENGINE_TEST_WASM
import { readInstinct } from "../public/js/table.js";
import { readWays } from "../public/js/ways.js";
import { openEngine } from "./inspect.mjs";

const GAMES = 300;
const WITH_KAGUYA = 80;  // more games, which reach everything that her instinct can say
const SAYINGS = 5;
const STEPS = 1200;
const ANSWERS_ONLY = new Set(["YES_NO", "EFFECT", "AMOUNT"]);

const engine = await openEngine(process.argv[2]);
const problems = new Set();
const states = new Set();
let decisions = 0;

// Every value behind an action of the menu, as a path of values. 0 leads back to the menu.
const pathsBehind = ({ options }, before) => options.filter(({ value }) => value !== 0)
  .flatMap(({ value, then }) => (then ? pathsBehind(then, [...before, value]) : [[...before, value].join("/")]));

function checkDecision(view) {
  const { state, choice, options } = view.decision;
  const { things, answers } = readWays({}, view);
  const ways = [...[...things.values()].flat(), ...answers];
  const legal = new Set(options.map(({ value }) => value));
  for (const value of legal) if (!ways.some(({ path }) => path[0] === value)) problems.add(`${state}: nothing stands for ${value}`);
  for (const { path, title } of ways) {
    if (!legal.has(path[0])) problems.add(`${state}: offers ${path}`);
    if (!title) problems.add(`${state}: no words for ${path}`);
  }
  const paths = new Set(ways.map(({ path }) => path.join("/")));
  for (const { value, then } of options) {
    if (then) for (const path of pathsBehind(then, [value])) if (!paths.has(path)) problems.add(`${state}: nothing stands for ${path}`);
  }
  // Buttons are only for what lies nowhere on the table: skipping, and answers.
  const needless = answers.filter(({ path }) => path[0] !== 0).length;
  if (needless > 0 && choice !== "MENU" && !ANSWERS_ONLY.has(choice)) missing.set(state, (missing.get(state) ?? 0) + 1);
}

const said = new Map();
function checkInstinct(view) {
  const [me] = view.players;
  if (!me.instinct || view.decision.choice !== "MENU") return;
  const foe = view.players.find(({ team, lane, life }) => team !== me.team && lane === me.lane && life > 0);
  const free = [-1, 1].some((side) => foe && foe.cell + side >= 0 && foe.cell + side < view.cells
    && !view.players.some(({ lane, cell, life }) => life > 0 && lane === foe.lane && cell === foe.cell + side));
  const truth = me.instinct.used ? "本回合已用" : !foe ? "沒有對手" : foe.defense >= me.defense ? "防禦不夠高" : free ? "可發動" : "對手動不了";
  const words = readInstinct({ view, names: view.players.map(() => ({ name: "" })), ...readWays({}, view) }).words.join("");
  said.set(words, (said.get(words) ?? 0) + 1);
  if (words !== truth) problems.add(`the instinct says ${words}, not ${truth}`);
}

const missing = new Map();
for (let number = 0; number < GAMES + WITH_KAGUYA; number++) {
  const characters = number >= GAMES ? [5, number % 5, 6 + number % 4, (number + 1) % 5] : [0, 3, 5, 7].map((distance) => (number + distance) % 10);
  engine.startPage({ characters: number % 2 ? characters : characters.slice(0, 2), relics: number % 3 === 0, customRelics: number % 6 === 0, seed: number + 1 });
  for (let step = 1; step <= STEPS; step++) {
    const view = engine.view(0);
    if (view.over) break;
    if (view.decision) {
      decisions++;
      states.add(view.decision.state);
      checkDecision(view);
      checkInstinct(view);
    }
    engine.chooseOnPage(engine.adviseOnPage(step % 3, step));
  }
}
for (const problem of problems) console.error(problem);
console.log(`${decisions} decisions of ${states.size} kinds laid onto the table, ${problems.size} problems`);
console.log(`choices that needed a button although they are about the table: ${[...missing].map(([state, count]) => `${state} ${count}`).join(", ") || "none"}`);
console.log(`what the table says about the instinct: ${[...said].map(([words, count]) => `${words} ${count}`).join(", ")}`);
process.exitCode = problems.size > 0 || said.size < SAYINGS ? 1 : 0;
