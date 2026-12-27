// Draws every kind of question that the bot meets, about every card, on every size of screen and
// both tables, and checks that the player can still read how many cards are in the deck and in
// the discard pile. Then does the same on the real page while the table turns.
//
// usage: questions.mjs ENGINE_TEST_WASM
import { chromium } from "playwright";
import { openEngine } from "./inspect.mjs";
import { LOOKS, openScene, reachScenes, SIZES } from "./scenes.mjs";
import { serve } from "./serve.mjs";

const [wasm] = process.argv.slice(2);
const GAMES = 60;
const MAX_STEPS = 1500;
const CHARACTERS = 10;
const LEAST_QUESTIONS = 300;
// What the screen of a size becomes when it is turned.
const TURNED = { phone: "turned", turned: "phone", tablet: "upright", upright: "tablet" };

// The longest question of each kind, by what is asked and the card that it is about.
async function meetQuestions() {
  const mirror = await openEngine(wasm);
  const found = new Map();
  for (let game = 0; game < GAMES; game++) {
    const others = Array.from({ length: CHARACTERS - 1 }, (_, index) => (game + 1 + (index + Math.floor(game / CHARACTERS)) % (CHARACTERS - 1)) % CHARACTERS);
    const setup = { characters: [game % CHARACTERS, ...others.slice(0, game % 3 === 2 ? 3 : 1)], relics: game % 2 === 1, customRelics: false, seed: 1000 + game };
    const choices = [];
    mirror.startPage(setup);
    for (let step = 0; step < MAX_STEPS; step++) {
      const { over, decision, use } = mirror.view(0);
      if (over) break;
      if (decision && decision.choice !== "MENU") {
        const key = [decision.state, decision.subject || use.card, setup.characters.length].join();
        const length = JSON.stringify(decision.options).length;
        if (!(found.get(key)?.length >= length)) found.set(key, { key, length, setup, choices: [...choices] });
      }
      const value = mirror.adviseOnPage(1, choices.length + 1);
      choices.push(value);
      mirror.chooseOnPage(value);
    }
  }
  return [...found.values()];
}

// The counts that cannot be read, because something lies over them or they are cut off. Cards
// that are spread out to choose from lie over the piles on purpose and can be put aside.
const findHiddenCounts = () => ["pile:deck:0", "pile:discard:0"].filter((key) => {
  const count = document.querySelector(`.table [data-key="${key}"] .pile-count`);
  const { left, top, width, height } = count.querySelector("b").getBoundingClientRect();
  // Not the corners, since on the table in 3D the number leans within its box.
  return [[0.5, 0.5], [0.1, 0.5], [0.9, 0.5], [0.5, 0.2], [0.5, 0.8]].some(([x, y]) => {
    const hit = document.elementFromPoint(left + width * x, top + height * y);
    return !hit?.closest(".spread") && !count.contains(hit);
  });
});

// Runs in the page: draws each question with the page's own modules, as main.js does.
async function drawQuestions([questions, looks]) {
  const [{ h }, { loadEngine }, { seatNames }, { Session }, { decisionSpread }, { drawTable, fitDecision }, { readWays }] = await Promise.all(
    ["dom", "engine", "names", "session", "spread", "table", "ways"].map((name) => import(`/js/${name}.js`)));
  const engine = await loadEngine();
  const app = document.getElementById("app");
  const problems = [];
  for (const { key, setup, choices } of questions) {
    const session = new Session(engine, setup);
    // Only the last steps need everything that a session remembers.
    const start = Math.max(0, choices.length - 40);
    for (const value of choices.slice(0, start)) engine.choose(value);
    session.refresh();
    for (const value of choices.slice(start)) session.apply(value);
    const { view, staged, laid } = session;
    for (const look of looks) {
      const context = { engine, session, view, staged, laid, look, names: seatNames(engine, view), before: null, rests: new Map(), result: null, ...readWays(engine, view) };
      context.spread = decisionSpread(context);
      context.bar = h("header", { class: "bar" }, h("button", {}, look));
      const table = drawTable(context);
      app.replaceChildren(table);
      fitDecision(table);
      problems.push(...window.findHiddenCounts().map((pile) => `${key} ${look}: ${pile}`));
    }
  }
  return problems;
}

const questions = await meetQuestions();
console.log(`${questions.length} questions`);
const scenes = await reachScenes(wasm, ["question", "amounts"]);
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
const problems = [];

async function turnTable(size, name) {
  const page = await openScene(browser, server.url, size, scenes[name], "2d");
  const check = async (when) => problems.push(...(await page.evaluate(findHiddenCounts)).map((pile) => `${size}: ${pile} of ${name} ${when}`));
  // Longer than the table takes to turn.
  const switchTo = async (look) => { await page.locator(`.looks button[value="${look}"]`).click(); await page.waitForTimeout(700); };
  await check("in 2D");
  await switchTo("3d");
  await check("after the change to 3D");
  await switchTo("2d");
  await check("after the change back to 2D");
  const { width, height } = SIZES[TURNED[size]];
  await page.setViewportSize({ width, height });
  await page.waitForTimeout(100);
  await check("after the screen was turned");
  await page.context().close();
}

await Promise.all(Object.entries(SIZES).map(async ([size, { width, height, touch }]) => {
  const context = await browser.newContext({ viewport: { width, height }, hasTouch: touch, isMobile: touch });
  const page = await context.newPage();
  await page.goto(server.url);
  await page.evaluate(`window.findHiddenCounts = ${findHiddenCounts}`);
  problems.push(...(await page.evaluate(drawQuestions, [questions, LOOKS])).map((problem) => `${size} ${problem}`));
  await context.close();
  if (!TURNED[size]) return;
  for (const name of Object.keys(scenes)) await turnTable(size, name);
}));
await browser.close();
server.close();

for (const problem of problems) console.error(`${problem} cannot be read`);
console.log(`${questions.length} questions on ${Object.keys(SIZES).length * LOOKS.length} tables, ${problems.length} counts that cannot be read`);
if (questions.length < LEAST_QUESTIONS || problems.length > 0) process.exitCode = 1;
