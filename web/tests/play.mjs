// Plays complete games on the real page with a real browser and random choices, by touching,
// dragging and the keyboard, on the flat table and the one in 3D.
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
const SIZES = [{ width: 1440, height: 900 }, { width: 390, height: 664, touch: true }, { width: 1024, height: 768, touch: true }];
const LOOKS = ["2d", "3d"];
const CHARACTERS = 10;
const MAX_STEPS = 4000;
const INSTANT = 3;

// Decisions that the page words itself. The games have to reach all of them.
const WORDED = ["MULLIGAN", "APPLY_EFFECT", "DISCARD_AT_EDGE", "HAND_OUT_POISON", "BURY_POISON", "KEEP_REVEALED",
  "STACK_REVEALED", "REMOVE_BASIC", "GAIN_BASIC", "SWAP_BASIC"];

const WAYS = ["button", "tap", "second tap", "place", "drag", "keyboard", "taken back"];

// Moves a game forward, while every action stays reachable.
const MENU_WEIGHTS = [1, 30, 10, 15, 30, 15, 12, 8, 8, 6, 10, 10, 6];

// As in web/public/js/session.js.
const PAGE_WITHOUT_LOOKS = 2293222315;
const RULES = 2;
const USES_METAMORPHOSIS = 7;
const LEVELS = ["簡單", "普通", "困難", "神經網路"];

const games = [];
for (let character = 0; character < CHARACTERS; character++) {
  const customRelics = character % 2 === 0;
  games.push({ character, level: character % 4, teams: false, relics: character % 3 === 0, customRelics });
  games.push({ character, level: (character + 2) % 4, teams: true, relics: character % 3 !== 0, customRelics });
}
// Too rare for random choices. The bot plays up to the decision and the page
// continues from there as from any saved game.
for (const [until, characters, seed] of [["APPLY_EFFECT", [2, 1], 105], ["DISCARD_AT_EDGE", [4, 2], 200], ["BURY_POISON", [1, 8], 497],
  ["KEEP_REVEALED", [9, 4], 59]]) {
  games.push({ character: characters[0], until, setup: { characters, relics: false, customRelics: false, level: 1, seed } });
}
// Whole games in which everything that can be carried is carried, on every size of screen and
// both tables, with the characters who have tentacles and tokens to carry.
for (const character of [6, 9, 0, 9, 6, 4]) games.push({ character, level: 1, teams: character === 4, relics: true, customRelics: false, carrying: true });
// Little Red Hood unlocks her cache late, so these games begin when the bot stores a card.
for (const [seed, ...characters] of [[11, 0, 1], [34, 0, 1], [3, 0, 3], [26, 0, 3], [17, 0, 8], [4, 0, 4, 5, 1]]) {
  games.push({ character: 0, until: "STORE_CARD", carrying: true, setup: { characters, relics: false, customRelics: false, level: 1, seed } });
}

// The same for the instinct of Kaguya, from the first time that the bot uses it.
for (const [seed, ...characters] of [[24, 5, 1], [23, 5, 0], [23, 5, 3], [40, 5, 8], [33, 5, 0, 4, 1], [31, 5, 7, 6, 9]]) {
  games.push({ character: 5, until: "MOVE_ENEMY", carrying: true, setup: { characters, relics: false, customRelics: false, level: 1, seed } });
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

// Everything the test reads from the page for one decision: what every thing on the table
// can be used for, as paths of values, and what the closed piles hold.
const readPage = () => {
  const paths = (name) => [...document.querySelectorAll(`.table [data-${name}]`)].flatMap((element) => element.dataset[name].split(" "));
  return {
    record: JSON.parse(localStorage.getItem("twistedfable.game")),
    over: document.querySelector(".result h2")?.textContent,
    state: document.querySelector(".table").dataset.state,
    look: document.querySelector(".table").className.match(/view-(\S+)/)[1],
    does: [...new Set(paths("does"))].sort(),
    holds: [...new Set(paths("holds"))].sort(),
    lives: [...document.querySelectorAll(".seat .number strong")].map((life) => Number(life.textContent)),
    wider: document.documentElement.scrollWidth - document.documentElement.clientWidth,
    higher: document.documentElement.scrollHeight - document.documentElement.clientHeight,
  };
};

// Remembers the last touches, to tell what went wrong.
const listen = () => {
  window.heard = [];
  for (const type of ["pointerdown", "pointerup", "pointercancel", "click", "keydown"]) {
    addEventListener(type, ({ target, clientX, clientY, pointerType, key, detail }) => {
      const thing = target.closest?.("[data-way], [data-path], [data-key]");
      window.heard.push(`${type} ${pointerType ?? key ?? ""} ${detail} ${Math.round(clientX)},${Math.round(clientY)} on ${thing ? JSON.stringify({ ...thing.dataset }).slice(0, 80) : target.className}`);
      if (window.heard.length > 8) window.heard.shift();
    }, true);
  }
};

// The paths of a decision, as far as they begin with the values in `before`.
const nextValues = (paths, before) => [...new Set(paths.map((path) => path.split("/").map(Number))
  .filter((path) => path.length > before.length && before.every((value, at) => path[at] === value)).map((path) => path[before.length]))].sort((a, b) => a - b);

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
  await page.locator(".table[data-state]").waitFor();
  await page.evaluate((game) => localStorage.setItem("twistedfable.game", JSON.stringify(game)),
    { version: PAGE_WITHOUT_LOOKS, rules: RULES, setup, choices, finished: false });
  await page.reload();
  await page.getByRole("button", { name: "繼續上一局" }).click();
}

// A point of the element that nothing covers, or null.
const findPoint = (element) => {
  element.closest(".spread-cards")?.contains(element) && element.scrollIntoView({ block: "nearest", inline: "center" });
  const rect = element.getBoundingClientRect();
  const own = element.closest("[data-key], [data-way], .chip, .zone");
  // A tap goes through figures that cannot move.
  const topAt = (x, y) => document.elementsFromPoint(x, y).find((one) => (one.closest(".piece:not(.movable)") ?? own) === own);
  for (const y of [0.5, 0.25, 0.75, 0.1, 0.9]) {
    for (const x of [0.5, 0.25, 0.75, 0.08, 0.92, 0.15]) {
      const point = { x: rect.left + rect.width * x, y: rect.top + rect.height * y };
      if (topAt(point.x, point.y)?.closest("[data-key], [data-way], .chip, .zone") === own) return point;
    }
  }
  return null;
};

// A mouse, or a finger on the screens that have touch.
async function openPointer(page, touch) {
  if (!touch) {
    return { tap: (x, y) => page.mouse.click(x, y), down: async (x, y) => { await page.mouse.move(x, y); await page.mouse.down(); },
      move: (x, y) => page.mouse.move(x, y), up: () => page.mouse.up() };
  }
  const session = await page.context().newCDPSession(page);
  const send = (type, points) => session.send("Input.dispatchTouchEvent", { type, touchPoints: points });
  return { tap: (x, y) => page.touchscreen.tap(x, y), down: (x, y) => send("touchStart", [{ x, y }]),
    move: (x, y) => send("touchMove", [{ x, y }]), up: () => send("touchEnd", []) };
}

async function tap(page, pointer, locator, what) {
  const point = await locator.evaluate(findPoint);
  check(point, `${what} is covered`);
  await pointer.tap(point.x, point.y);
}

const middle = ({ x, y, width, height }) => [x + width / 2, y + height / 2];

const waitForRest = (page) => page.waitForFunction(() => !document.querySelector(".ghost"));

// Drops the thing on a place that is lit for it. Returns false when there is none.
async function drag(page, pointer, thing, path) {
  const from = await thing.evaluate(findPoint);
  check(from, "what should be dragged is covered");
  await pointer.down(from.x, from.y);
  await pointer.move(from.x + 1, from.y - 14);
  await pointer.move(from.x + 2, from.y - 40);
  const zone = page.locator(`div.zone[data-path="${path}"]`).first();
  if (await zone.count() === 0) {
    await pointer.move(3, 3);
    await pointer.up();
    await waitForRest(page);
    return false;
  }
  const [x, y] = middle(await zone.boundingBox());
  await pointer.move((from.x + x) / 2, (from.y + y) / 2);
  await pointer.move(x, y);
  // Another place may lie on top of this one, like a piece on the board.
  if (await page.locator(".zone.hot").getAttribute("data-path") !== path) {
    await pointer.move(3, 3);
    await pointer.up();
    await waitForRest(page);
    return false;
  }
  await pointer.up();
  return true;
}

// Chooses in one of the ways a player can: a tap and what it offers, a second tap, a drag or
// the keyboard. Returns the way.
async function choose(page, pointer, state, random, carrying = false) {
  const { does, holds } = state;
  let paths = [...does, ...holds];
  if (state.state === "MENU") {
    const actions = nextValues(paths, []);
    let rest = random(actions.reduce((total, action) => total + MENU_WEIGHTS[action], 0));
    const action = actions.find((value) => (rest -= MENU_WEIGHTS[value]) < 0);
    paths = paths.filter((path) => path.split("/")[0] === String(action));
  }
  let path = paths[random(paths.length)];
  if (!does.includes(path)) {
    const pile = page.locator(`[data-holds~="${path}"]`).filter({ visible: true }).first();
    await tap(page, pointer, pile, "a pile");
    await page.locator(".spread").waitFor();
  }
  const button = page.locator(`[data-way="${path}"]`);
  if (await button.count() > 0 && (random(3) > 0 || await page.locator(`[data-key][data-does~="${path}"]`).count() === 0)) {
    const last = page.locator(".answer.last");
    await tap(page, pointer, button.first(), "a button");
    if (state.state === "MENU" && await last.count() > 0 && await last.evaluate((element) => element.classList.contains("armed"))) await tap(page, pointer, last, "the end of the turn");
    return "button";
  }
  const things = page.locator(`[data-key][data-does~="${path}"]`);
  const thing = things.nth(random(await things.count()));
  const way = random(4);
  if (carrying && await thing.evaluate((element) => element.matches(".cell"))) {
    const movers = page.locator(".piece.movable, .tentacle.can").filter({ visible: true });
    for (let index = 0; index < await movers.count(); index++) if (await drag(page, pointer, movers.nth(index), path)) return "drag";
  }
  // Tokens and tentacles are only carried. A tap means the pile or the cell where they lie.
  const small = await thing.evaluate((element) => element.matches(".token, .tentacle"));
  if ((way === 0 || carrying || small) && await drag(page, pointer, thing, path)) return "drag";
  if (small) return choose(page, pointer, state, random);
  if (way === 1) {
    await thing.evaluate((element) => (element.matches(".seat") ? element.querySelector(".seat-main") : element).focus());
    await page.keyboard.press("Enter");
  } else {
    await tap(page, pointer, thing, "a thing");
  }
  await page.locator(".loupe:not(.passive)").waitFor();
  const chips = page.locator(".chip");
  let chip = page.locator(`.chip[data-path="${path}"]`);
  if (await chip.count() === 0) chip = chips.first();  // equal cards lie on each other
  path = await chip.first().getAttribute("data-path");
  const zone = page.locator(`button.zone[data-path="${path}"]`).first();
  if (way === 1) {
    const index = Number(await chip.first().getAttribute("data-chip"));
    await page.keyboard.press(index === 0 ? "Enter" : String(index + 1));
    return "keyboard";
  }
  if (way === 2 && await zone.count() > 0) {
    const point = await zone.evaluate(findPoint);
    if (point) {
      await pointer.tap(point.x, point.y);
      return "place";
    }
  }
  if (await chips.count() === 1 && !path.startsWith("0/") && await thing.evaluate(findPoint)) {
    await tap(page, pointer, thing, "a thing");
    return "second tap";
  }
  await tap(page, pointer, chip.first(), "what a card can do");
  return "tap";
}

// Cards that were laid down for an attack, a defense or a move go back to the hand.
async function takeBack(page, pointer, carrying) {
  const laid = page.locator('[data-key="played"]');
  if (await laid.count() === 0) return false;
  if (carrying && await drag(page, pointer, laid, "")) return true;
  await tap(page, pointer, laid, "what was laid down");
  const chip = page.locator('.chip[data-path=""]');
  if (await chip.count() === 0) {
    await page.keyboard.press("Escape");
    return false;
  }
  await tap(page, pointer, chip, "what was laid down");
  return true;
}

async function visitPages(page, size) {
  for (const name of ["紀錄", "遺跡", "規則"]) {
    let button = page.locator(".bar").getByRole("button", { name });
    if (size.width < 640) {
      await page.getByRole("button", { name: "選單" }).click();
      button = page.locator("dialog").getByRole("button", { name });
    }
    if (await button.isVisible()) {
      await button.click();
      check((await page.locator("dialog").last().innerText()).length > 20, `the page ${name} is empty`);
    }
    if (await page.locator("dialog").count() > 0) await page.keyboard.press("Escape");
    await page.waitForFunction(() => !document.querySelector("dialog"));
  }
  // Every card can be read without playing it.
  const card = page.locator(".hand .card").first();
  if (await card.count() > 0) {
    await card.focus();
    await page.keyboard.press("Enter");
    check((await page.locator(".loupe .loupe-words").innerText()).length > 8, "a card cannot be read");
    await page.keyboard.press("Escape");
    await page.locator(".loupe").waitFor({ state: "detached" });
  }
}

async function play(browser, url, number) {
  const context = { page: null };
  try {
    return await playGame(browser, url, number, context);
  } catch (error) {
    const heard = await context.page?.evaluate(() => window.heard.join("\n  ")).catch(() => "");
    error.message += `\n  ${[...context.problems ?? [], heard].join("\n  ")}`;
    if (pictures) await context.page?.screenshot({ path: join(pictures, `game-${number}-failed.png`) }).catch(() => {});
    throw error;
  }
}

async function playGame(browser, url, number, context) {
  const game = games[number];
  const random = randomFrom(number + 1);
  const mirror = await openEngine(wasm);
  const size = SIZES[number % SIZES.length];
  const moving = number % 5 === 0 || game.carrying;
  const look = LOOKS[Math.floor(number / SIZES.length) % 2];
  const page = await browser.newPage({ viewport: { width: size.width, height: size.height }, hasTouch: size.touch, reducedMotion: moving ? "no-preference" : "reduce" });
  context.page = page;
  const pointer = await openPointer(page, size.touch);
  page.setDefaultTimeout(10000);
  const problems = context.problems = [];
  page.on("pageerror", (error) => problems.push(error.message));
  page.on("console", (message) => message.type() === "error" && problems.push(message.text()));
  await page.addInitScript(listen);
  await page.goto(`${url}?seed=${number + 1}`);
  if (number > 0) await page.evaluate((speed) => localStorage.setItem("twistedfable.speed", speed), INSTANT);
  await page.evaluate((value) => localStorage.setItem("twistedfable.look", JSON.stringify(value)), look);
  await setUp(page, game, number);
  if (game.until) await continueFrom(page, mirror, game);

  const trace = [];
  let followed = 0;
  let state;
  let offered = [];
  let path = [];
  for (let step = 0; ; step++) {
    check(step < MAX_STEPS, "the game does not end");
    // The first game is watched at the usual speed for a while.
    if (number === 0 && step === 20) await page.getByLabel("電腦速度").last().selectOption(String(INSTANT));
    if (number === 0 && step < 20) {
      await page.locator(".table[data-state], .skip").first().waitFor();
      await page.evaluate(() => document.querySelector(".skip")?.click());  // unless the computer is done by now
    }
    await page.locator(".table[data-state], .result").first().waitFor();
    // Cards that close up in the hand cover each other on the way.
    if (moving) await page.waitForFunction(() => document.getAnimations().every(({ effect, playState }) => playState === "finished" || effect.getTiming().iterations === Infinity || effect.target?.matches(".change")));
    state = await page.evaluate(readPage);
    const { setup, choices } = state.record;
    if (step === 0) {
      check(mirror.start(setup), "the page started a game that cannot be played");
      check(setup.level === (game.level ?? 1), `the computer plays at level ${setup.level}`);
    }
    if (choices.length < followed) {
      check(mirror.start(setup), "the game cannot be played again");
      trace.length = followed = 0;
    }
    path = [];
    const first = followed;
    for (; followed < choices.length; followed++) {
      // What the page offered behind an action has to be what the engine asks then.
      const inPath = offered.length > 0 && followed === first + path.length && (path.length === 0 || nextValues(offered, path).length > 0);
      if (inPath && path.length > 0) {
        const legal = mirror.legal().filter((value) => value !== 0);
        check(nextValues(offered, path).join() === legal.join(), `offers ${nextValues(offered, path)} of ${legal} behind ${path} in ${mirror.state()}`);
      }
      if (inPath) path.push(choices[followed]);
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
    offered = [...state.does, ...state.holds];
    check(nextValues(offered, []).join() === legal.join(), `offers ${nextValues(offered, [])} of ${legal} in ${mirror.state()}`);
    if (step === 30) await visitPages(page, size);
    if (step === 60) {
      await page.locator(".looks button[aria-pressed=false]").click();
      check((await page.evaluate(readPage)).look !== state.look, "the table does not change");
      if (number % 5 === 0) await page.waitForTimeout(600);  // until it has come to rest
    }
    if (step === 40) {
      await page.reload();
      await page.getByRole("button", { name: "繼續上一局" }).click();
      await page.locator(".table[data-state]").waitFor();
      const again = await page.evaluate(readPage);
      check(JSON.stringify(again) === JSON.stringify(state), "the game is different after a reload");
    }
    if (pictures && [25, 90].includes(step)) await page.screenshot({ path: join(pictures, `game-${number}-${step}.png`) });
    if (path[0] === USES_METAMORPHOSIS && game.character === 0) cached.set(path.length, (cached.get(path.length) ?? 0) + 1);
    if (path[0] === USES_METAMORPHOSIS && game.character === 5) instincts++;
    const back = state.state === "PLAY_BASIC" && random(6) === 0 && await takeBack(page, pointer, game.carrying);
    const way = back ? "taken back" : await choose(page, pointer, state, random, game.carrying);
    ways.set(way, (ways.get(way) ?? 0) + 1);
    if (back) offered = [];
    await page.waitForFunction((count) => JSON.parse(localStorage.getItem("twistedfable.game")).choices.length !== count, choices.length)
      .catch(() => { throw new Error(`nothing happens after a ${way} in ${mirror.state()}`); });
  }

  const lives = [...mirror.dump().matchAll(/life=(\d+)/g)].map((match) => Number(match[1]));
  check(lives.sort().join() === state.lives.sort().join(), `shows lives ${state.lives}, not ${lives}`);
  check((mirror.winner() === 0) === (state.over === "你贏了"), "announces the wrong winner");
  if (pictures) await page.screenshot({ path: join(pictures, `game-${number}-end.png`) });
  await page.getByRole("button", { name: "同樣的角色再打一局" }).click();
  await page.locator(".table[data-state]").waitFor();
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
// about it. An answer that nobody asks for any more is left out when it did nothing.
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
  await page.locator(".table[data-state]").waitFor();
  const state = await page.evaluate(readPage);
  const lives = [...mirror.dump().matchAll(/life=(\d+)/g)].map((match) => Number(match[1]));
  check(lives.sort().join() === state.lives.sort().join(), "the saved game goes on differently");
  check(nextValues([...state.does, ...state.holds], []).join() === mirror.legal().join(), "the saved game offers something else");
  await choose(page, await openPointer(page, false), state, randomFrom(1));
  await page.waitForFunction((count) => JSON.parse(localStorage.getItem("twistedfable.game")).choices.length !== count, choices.length);
  await page.locator(".table[data-state], .result").first().waitFor();
  const { record } = await page.evaluate(readPage);
  check(record.look && await open(record), "the game is lost after one more choice");
  const others = [{ version: 12345 }, { ...record, look: record.look.replace(/\d+$/, "99") }, { ...record, choices: [...record.choices, 9999] }];
  for (const game of others) {
    check(!(await open(game)), "goes on with a game of other rules");
    check(await page.getByText("上一局是在規則更新之前開始的").isVisible(), "drops a saved game without a word");
  }
  if (pictures) await page.screenshot({ path: join(pictures, "outdated.png") });

  // Dorothy waits for the question after damage of 0. The first rules asked Little Red Hood
  // before that, and what she answered is the last choice.
  const before = { setup: { characters: [8, 0], relics: false, customRelics: false, level: 1, seed: 1473 }, version: PAGE_WITHOUT_LOOKS };
  const answers = [];
  mirror.start(before.setup);
  while (answers.length < 71) {
    answers.push(mirror.advise(0, BigInt(answers.length + 1)));
    mirror.choose(answers.at(-1));
  }
  check(mirror.state() === "EXECUTE" && mirror.actor() === 0, "the game before the change does not come to the question");
  check(await open({ ...before, choices: [...answers, 0] }), "drops a game because of an answer that did nothing");
  await page.getByRole("button", { name: "繼續上一局" }).click();
  await page.locator(".table[data-state]").waitFor();
  check((await page.evaluate(readPage)).state === "EXECUTE", "takes an answer of Little Red Hood for one of Dorothy");
  check(!(await open({ ...before, choices: [...answers, 5] })), "goes on although a card has been discarded against damage of 0");
  await page.close();
}

const folder = await mkdtemp(join(tmpdir(), "twistedfable-"));
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
let next = 0;
let steps = 0;
let failures = 0;
const decided = new Set();
const ways = new Map();
let instincts = 0;  // how often the page has used the instinct
const cached = new Map();  // how often the page has stored a card (3 choices) or taken one back (2)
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
console.log(`cards stored in the cache ${cached.get(3) ?? 0}, taken back ${cached.get(2) ?? 0}`);
console.log(`the instinct used ${instincts} times`);
console.log(`chosen by ${[...ways].map(([way, count]) => `${way} ${count}`).join(", ")}`);
console.log(`${games.length} games on the page, ${failures} failed, ${steps} steps, ${decided.size} kinds of decisions`);
const missed = [...WORDED.filter((state) => !decided.has(state)), ...WAYS.filter((way) => !ways.has(way)),
  ...[[3, "storing in the cache"], [2, "taking back from the cache"]].filter(([length]) => !cached.has(length)).map(([, words]) => words), ...(instincts > 0 ? [] : ["the instinct"])];
if (missed.length > 0) console.error(`never happened on the page: ${missed.join(", ")}`);
process.exitCode = failures > 0 || missed.length > 0 ? 1 : 0;
