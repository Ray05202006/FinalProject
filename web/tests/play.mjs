// Plays complete games on the real page with a real browser and random choices.
//
// usage: play.mjs ENGINE_TEST_WASM PLAYTEST [SCREENSHOT_DIR]
//
// The test build of the engine follows every game step by step, so the page has
// to offer exactly the legal choices. The native engine replays each finished
// game and has to end in the same state. CHROMIUM names a browser to use in
// place of the one that Playwright installs.
import { execFile } from "node:child_process";
import { mkdtemp, rm, writeFile } from "node:fs/promises";
import { availableParallelism, tmpdir } from "node:os";
import { join } from "node:path";
import { promisify } from "node:util";
import { chromium } from "playwright";
import { openEngine } from "./inspect.mjs";
import { serve } from "./serve.mjs";

const [wasm, playtest, pictures] = process.argv.slice(2);
const run = promisify(execFile);
const SIZES = [{ width: 1440, height: 900 }, { width: 390, height: 844 }, { width: 1024, height: 768 }];
const CHARACTERS = 10;
const MAX_STEPS = 4000;
const INSTANT = 3;

// Decisions that the page words itself. The games have to reach all of them.
const WORDED = ["MULLIGAN", "APPLY_EFFECT", "DISCARD_AT_EDGE", "HAND_OUT_POISON", "BURY_POISON", "KEEP_REVEALED",
  "STACK_REVEALED", "REMOVE_BASIC", "GAIN_BASIC", "SWAP_BASIC"];

// Moves a game forward, while every action stays reachable.
const MENU_WEIGHTS = [1, 30, 10, 15, 30, 15, 12, 8, 8, 6, 10, 10, 6];

// As in web/public/js/session.js.
const PAGE_WITHOUT_LOOKS = 2293222315;
const LEVELS = ["簡單", "普通", "困難", "神經網路"];

const games = [];
for (let character = 0; character < CHARACTERS; character++) {
  const customRelics = character % 2 === 0;
  games.push({ character, level: character % 4, teams: false, relics: character % 3 === 0, customRelics });
  games.push({ character, level: (character + 2) % 4, teams: true, relics: character % 3 !== 0, customRelics });
}
// Too rare for random choices. The bot plays up to the decision and the page
// continues from there as from any saved game.
for (const [until, characters, seed] of [["APPLY_EFFECT", [2, 1], 105], ["DISCARD_AT_EDGE", [4, 2], 200], ["BURY_POISON", [1, 8], 497]]) {
  games.push({ character: characters[0], until, setup: { characters, relics: false, customRelics: false, level: 1, seed } });
}

function randomFrom(seed) {
  let state = seed;
  return (bound) => {
    state = (Math.imul(state, 1664525) + 1013904223) >>> 0;
    return Math.floor((state / 2 ** 32) * bound);
  };
}

function check(condition, message) {
  if (!condition) throw new Error(message);
}

// Everything the test reads from the page for one decision.
const readPage = () => ({
  record: JSON.parse(localStorage.getItem("twistedfable.game")),
  over: document.querySelector(".result h2")?.textContent,
  menu: document.querySelector(".option.verb") !== null,
  options: [...document.querySelectorAll(".option")].map((option) => ({
    value: Number(option.dataset.value),
    count: Number(option.querySelector(".count")?.textContent.match(/\d+/)[0] ?? 1),
  })),
  cells: document.querySelectorAll(".cell.target").length,
  cards: document.querySelectorAll(".card.usable").length,
  lives: [...document.querySelectorAll(".seat .number strong")].map((life) => Number(life.textContent)),
  wider: document.documentElement.scrollWidth - document.documentElement.clientWidth,
  higher: document.documentElement.scrollHeight - document.documentElement.clientHeight,
});

async function setUp(page, { character, level = 1, teams, relics, customRelics }, number) {
  await page.getByRole("radio").nth(character).click();
  await page.getByRole("group", { name: "電腦強度" }).getByRole("button", { name: LEVELS[level] }).click();
  if (teams) await page.getByRole("button", { name: "2v2" }).click();
  if (relics) await page.getByRole("group", { name: "遺跡模式" }).getByRole("button", { name: "開" }).click();
  if (relics && customRelics) await page.getByRole("group", { name: "自訂遺跡牌" }).getByRole("button", { name: "使用", exact: true }).click();
  if (pictures) await page.screenshot({ path: join(pictures, `setup-${number}.png`) });
  await page.getByRole("button", { name: "開始對戰" }).click();
}

async function continueFrom(page, mirror, { setup, until }) {
  const choices = [];
  mirror.start(setup);
  while (mirror.state() !== until || mirror.actor() !== 0) {
    const value = mirror.advise(0, BigInt(choices.length + 1));
    check(mirror.choose(value) && mirror.winner() < 0, `the bot does not reach ${until}`);
    choices.push(value);
  }
  await page.locator(".option").first().waitFor();
  await page.evaluate((game) => localStorage.setItem("twistedfable.game", JSON.stringify(game)),
    { version: PAGE_WITHOUT_LOOKS, setup, choices, finished: false });
  await page.reload();
  await page.getByRole("button", { name: "繼續上一局" }).click();
}

// Chooses in one of the ways a player can: the list, the hand, the board or a digit.
async function choose(page, state, random) {
  const { options, menu, cells, cards } = state;
  const way = random(10);
  if (way < 2 && cells > 0) return page.locator(".cell.target").nth(random(cells)).click();
  if (way < 4 && cards > 0) return page.locator(".card.usable").nth(random(cards)).click();
  let pick = random(options.length);
  if (menu) {
    let rest = random(options.reduce((total, { value }) => total + MENU_WEIGHTS[value], 0));
    pick = options.findIndex(({ value }) => (rest -= MENU_WEIGHTS[value]) < 0);
  }
  if (way === 4 && pick < 9) return page.keyboard.press(String(pick + 1));
  return page.locator(".option").nth(pick).click();
}

async function visitPages(page) {
  for (const name of ["供應", "紀錄", "遺跡", "規則"]) {
    const button = page.locator(".bar").getByRole("button", { name });
    if (!(await button.isVisible())) continue;
    await button.click();
    check((await page.locator("dialog").innerText()).length > 20, `the page ${name} is empty`);
    await page.keyboard.press("Escape");
    await page.locator("dialog").waitFor({ state: "detached" });
  }
  await page.locator(".seat .link").first().click();
  await page.getByRole("button", { name: "關閉" }).click();
}

async function play(browser, url, number) {
  const game = games[number];
  const random = randomFrom(number + 1);
  const mirror = await openEngine(wasm);
  const size = SIZES[number % SIZES.length];
  const page = await browser.newPage({ viewport: size, hasTouch: size.width < 500 });
  page.setDefaultTimeout(10000);
  const problems = [];
  page.on("pageerror", (error) => problems.push(error.message));
  page.on("console", (message) => message.type() === "error" && problems.push(message.text()));
  await page.goto(`${url}?seed=${number + 1}`);
  if (number > 0) await page.evaluate((speed) => localStorage.setItem("twistedfable.speed", speed), INSTANT);
  await setUp(page, game, number);
  if (game.until) await continueFrom(page, mirror, game);

  const trace = [];
  let followed = 0;
  let state;
  for (let step = 0; ; step++) {
    check(step < MAX_STEPS, "the game does not end");
    // The first game is watched at the usual speed for a while.
    if (number === 0 && step === 20) await page.getByLabel("電腦速度").last().selectOption(String(INSTANT));
    if (number === 0 && step < 20) {
      await page.locator(".option, .skip").first().waitFor();
      const skip = page.locator(".skip");
      if (await skip.isVisible()) await skip.click();
    }
    await page.locator(".option, .result").first().waitFor();
    state = await page.evaluate(readPage);
    const { setup, choices } = state.record;
    if (step === 0) {
      check(mirror.start(setup), "the page started a game that cannot be played");
      check(setup.level === (game.level ?? 1), `the computer plays at level ${setup.level}`);
    }
    for (; followed < choices.length; followed++) {
      trace.push(`${mirror.state()} ${choices[followed]}`);
      check(mirror.choose(choices[followed]), `illegal choice ${choices[followed]}`);
    }
    check(problems.length === 0, problems[0]);
    check(state.wider <= 0, `the page is ${state.wider} pixels too wide`);
    check(state.higher <= 0, `the page is ${state.higher} pixels too high`);
    if (state.over) break;

    const legal = mirror.legal();
    if (pictures && !decided.has(mirror.state())) await page.screenshot({ path: join(pictures, `${mirror.state()}.png`) });
    decided.add(mirror.state());
    check(state.options.every(({ value }) => legal.includes(value)), `offers an illegal value in ${mirror.state()}`);
    const offered = state.options.reduce((total, { count }) => total + count, 0);
    check(offered === legal.length, `offers ${offered} of ${legal.length} choices in ${mirror.state()}`);
    if (step === 30) await visitPages(page);
    if (step === 40) {
      await page.reload();
      await page.getByRole("button", { name: "繼續上一局" }).click();
      await page.locator(".option").first().waitFor();
      const again = await page.evaluate(readPage);
      check(JSON.stringify(again) === JSON.stringify(state), "the game is different after a reload");
    }
    if (pictures && [25, 90].includes(step)) await page.screenshot({ path: join(pictures, `game-${number}-${step}.png`) });
    await choose(page, state, random);
  }

  const lives = [...mirror.dump().matchAll(/life=(\d+)/g)].map((match) => Number(match[1]));
  check(lives.sort().join() === state.lives.sort().join(), `shows lives ${state.lives}, not ${lives}`);
  check((mirror.winner() === 0) === (state.over === "你贏了"), "announces the wrong winner");
  if (pictures) await page.screenshot({ path: join(pictures, `game-${number}-end.png`) });
  await page.getByRole("button", { name: "同樣的角色再打一局" }).click();
  await page.locator(".option").first().waitFor();
  await page.close();
  await replay(state.record.setup, trace, mirror.dump(), number);
  return { game, steps: trace.length, turns: mirror.turn() };
}

async function replay({ characters, relics, customRelics, seed }, trace, expected, number) {
  const mode = `${characters.length > 2 ? "teams " : ""}${relics ? "relics " : ""}${customRelics ? "custom " : ""}`;
  const file = join(folder, `game-${number}.txt`);
  await writeFile(file, `game ${mode}${characters.join(" ")} ${seed}\n${trace.join("\n")}\n`);
  const { stdout } = await run(playtest, ["replay", file]);
  check(stdout === `${trace.length} steps replayed\n${expected}`, "the native engine ends in a different state");
}

// Saved games go on when their choices lead to the same table today, or when they come from
// the last page that did not write down how the table looked. Others are dropped with a word
// about it.
async function checkSaves(browser, url) {
  const mirror = await openEngine(wasm);
  const setup = { characters: [6, 9, 3, 1], relics: true, customRelics: false, level: 3, seed: 4711 };
  const choices = [];
  mirror.start(setup);
  while (choices.length < 120 || mirror.actor() !== 0) {
    choices.push(mirror.advise(1, BigInt(choices.length + 1)));
    check(mirror.choose(choices.at(-1)) && mirror.winner() < 0, "the saved game is over too soon");
  }
  const page = await browser.newPage();
  const open = async (game) => {
    await page.goto(url);
    await page.evaluate((saved) => localStorage.setItem("twistedfable.game", JSON.stringify(saved)), { setup, choices, finished: false, ...game });
    await page.reload();
    await page.getByRole("button", { name: "開始對戰" }).waitFor();
    return page.getByRole("button", { name: "繼續上一局" }).isVisible();
  };
  check(await open({ version: PAGE_WITHOUT_LOOKS }), "drops a game of the page before this one");
  await page.getByRole("button", { name: "繼續上一局" }).click();
  await page.locator(".option").first().waitFor();
  const state = await page.evaluate(readPage);
  const lives = [...mirror.dump().matchAll(/life=(\d+)/g)].map((match) => Number(match[1]));
  check(lives.sort().join() === state.lives.sort().join(), "the saved game goes on differently");
  check(state.options.every(({ value }) => mirror.legal().includes(value)), "the saved game offers something else");
  await page.locator(".option").first().click();
  await page.locator(".option, .result").first().waitFor();
  const { record } = await page.evaluate(readPage);
  check(record.look && await open(record), "the game is lost after one more choice");
  const others = [{ version: 12345 }, { ...record, look: record.look.replace(/\d+$/, "99") }, { ...record, choices: [...record.choices, 9999] }];
  for (const game of others) {
    check(!(await open(game)), "goes on with a game of other rules");
    check(await page.getByText("上一局是在規則更新之前開始的").isVisible(), "drops a saved game without a word");
  }
  if (pictures) await page.screenshot({ path: join(pictures, "outdated.png") });
  await page.close();
}

const folder = await mkdtemp(join(tmpdir(), "twistedfable-"));
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
let next = 0;
let steps = 0;
let failures = 0;
const decided = new Set();
await Promise.all(Array.from({ length: Math.min(availableParallelism(), 6) }, async () => {
  while (next < games.length) {
    const number = next++;
    try {
      steps += (await play(browser, server.url, number)).steps;
    } catch (error) {
      failures++;
      console.error(`game ${number} ${JSON.stringify(games[number])}: ${error.message}`);
    }
  }
}));
try {
  await checkSaves(browser, server.url);
} catch (error) {
  failures++;
  console.error(`saved games: ${error.message}`);
}
await browser.close();
server.close();
await rm(folder, { recursive: true });
console.log(`${games.length} games on the page, ${failures} failed, ${steps} steps, ${decided.size} kinds of decisions`);
const missed = WORDED.filter((state) => !decided.has(state));
if (missed.length > 0) console.error(`never asked on the page: ${missed.join(", ")}`);
process.exitCode = failures > 0 || missed.length > 0 ? 1 : 0;
