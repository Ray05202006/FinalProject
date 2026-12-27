// Carries things over the real page and measures how well they follow the hand: how far the
// point that was taken is from the pointer in every picture that the browser draws, how far the
// pointer goes before the thing follows, and what still moves after letting go. Everything on
// the table is tried, also what cannot be used now, on every kind of screen and both tables.
//
// usage: follow.mjs ENGINE_TEST_WASM [SCREENSHOT_DIR]
import { mkdir } from "node:fs/promises";
import { join } from "node:path";
import { chromium } from "playwright";
import { openHand, walk } from "./hand.mjs";
import { LOOKS, openScene, reachScenes, SIZES } from "./scenes.mjs";
import { serve } from "./serve.mjs";

const [wasm, folder] = process.argv.slice(2);
const FARTHEST = 1.5;      // pixels between the pointer and the point that was taken
const SETTLED = 400;       // milliseconds after which nothing moves any more
const FIRST_STEP = 3;      // pixels, less than any tap may wander
const FILMED = { "phone 3d": ["skill"], "computer 3d": ["skill", "piece"], "phone 2d": ["skill"] };

// What is carried in each scene, one after another. `to` tells where it goes: to the middle of
// the table, to the first lit place, to the place with this name, or nowhere (it is let go beside everything).
const CARRIES = {
  menu: [
    { name: "supply", thing: '[data-key="supply:1"]' },
    { name: "deck", thing: '[data-key="pile:deck:0"]', secret: true },
    { name: "discard pile", thing: '[data-key="pile:discard:0"]' },
    { name: "piece that cannot move", thing: '[data-key="piece:0"]' },
    { name: "opponent's piece", thing: '[data-key="piece:1"]' },
    { name: "card over the place for removed cards", thing: ".hand .card.can", over: "[data-zone=out]" },
    { name: "card, then a cancelled touch", thing: ".hand .card.can", cancelled: true },
    { name: "skill", thing: '.hand .card[data-does*="4/"]', to: "middle", ends: ".played .card" },
  ],
  attack: [{ name: "card that was played", thing: '[data-key="played"]', to: "lit" }],
  step: [{ name: "piece", thing: '[data-key="piece:0"]', to: "lit", ends: '[data-key="piece:0"]' }],
  "2v2-relics": [{ name: "relic", thing: '.relic[data-key="relic:1"]' }, { name: "partner's piece", thing: '[data-key="piece:2"]' }],
  discard: [{ name: "spread card", thing: ".spread .card.can", to: "lit" }],
  fates: [{ name: "token", thing: ".token.can", to: "lit" }],
  tentacle: [{ name: "tentacle", thing: ".tentacle.can", to: "lit" }],
  instinct: [
    { name: "opponent's piece in its cell", thing: ".piece.can" },
    { name: "opponent's piece", thing: ".piece.can", to: "lit", ends: ".piece.foe" },
    { name: "card that was used", thing: '[data-key="instinct"]' },
  ],
  "2v2-instinct": [{ name: "card for the opponent's piece", thing: '[data-key="instinct"]', to: "lit", ends: '[data-key="instinct"]' }],
  cache: [
    { name: "card for the cache", thing: ".hand .card.can", to: '[data-key="cache:1"]', ends: '[data-key="cache:1"] .stored' },
    { name: "card stored in this turn", thing: '[data-key="cache:1"]' },
    { name: "stored card", thing: '[data-key="cache:0"]', to: "[data-zone=hand]", ends: ".hand .card:last-child" },
  ],
};

const problems = [];
const rows = [];

// Runs on the page: notes in every picture where the pointer is and where the marked point of
// the thing, in the hand or on the table.
function watch([thing, ends]) {
  const middle = (element) => {
    const { left, top, width, height } = element.getBoundingClientRect();
    return { x: left + width / 2, y: top + height / 2 };
  };
  const markOf = (element) => element.querySelector(".mark") ?? element;
  const wholeOf = (element) => (element.matches(".pile, .ability") ? element.querySelector(".stored, .card") : element.querySelector(".figure") ?? element);
  const choices = () => localStorage.getItem("twistedfable.game");
  const log = window.watched = { frames: [], moves: [], pointer: null, marked: false, before: choices(), acted: null, going: true, words: new Set() };
  const find = () => {
    // Something else may move at the same time, like the piece that a card is used for.
    const ghosts = [...document.querySelectorAll(".ghost")];
    const carried = ghosts.find((ghost) => ghost.querySelector(".mark"));
    log.marked ||= Boolean(carried);
    return carried ?? (log.marked ? null : ghosts.at(-1)) ?? [...document.querySelectorAll(log.released && ends ? ends : thing)].at(log.released ? -1 : 0);
  };
  const onMove = ({ clientX: x, clientY: y }) => {
    log.pointer = { x, y };
    log.moves.push({ time: performance.now(), x, y });
  };
  addEventListener("pointermove", onMove, true);
  addEventListener("pointerup", () => {
    log.acted = choices() !== log.before;
    log.released = performance.now();
  }, { once: true });
  // The words beside the places where the thing can go: whole, on the screen, each inside its
  // place or above the thing, and not over each other.
  const readWords = () => {
    const words = [...document.querySelectorAll(".zone-words")].filter((element) => getComputedStyle(element).visibility === "visible" && element.getClientRects().length > 0)
      .map((element) => ({ text: element.textContent, rect: element.getBoundingClientRect(), zone: element.closest(".zone")?.getBoundingClientRect() }));
    const inside = (a, b) => a.left >= b.left - 1 && a.right <= b.right + 1 && a.top >= b.top - 1 && a.bottom <= b.bottom + 1;
    const screen = { left: 0, top: 0, right: innerWidth, bottom: innerHeight };
    const complain = (text, problem) => log.words.add(`"${text}" ${problem}`);
    for (const { text, rect, zone } of words) {
      if (!inside(rect, screen)) complain(text, "runs off the screen");
      if (zone && !inside(rect, zone)) complain(text, "covers what lies beside its place");
    }
    const held = document.querySelector(".ghost.held, .ghost.dragged")?.getBoundingClientRect();
    if (document.querySelector(".zone.hot") && held && !words.some(({ rect }) => rect.bottom <= held.top || rect.top >= held.bottom)) complain("the lit place", "is not named where the hand does not hide it");
  };
  const draw = () => {
    if (!log.released) readWords();
    const element = find();
    if (element) log.frames.push({ time: performance.now(), pointer: log.pointer, mark: middle(markOf(element)), whole: middle(wholeOf(element)), held: Boolean(document.querySelector(".ghost")) });
    if (log.going) requestAnimationFrame(draw);
    else removeEventListener("pointermove", onMove, true);
  };
  requestAnimationFrame(draw);
}

// Marks a point of the thing, which its picture in the hand has as well, and tells where it is.
// Of a card in a fan only the left edge shows.
const markPoint = (element) => {
  let mark = element.querySelector(".mark");
  if (!mark) {
    const whole = element.matches(".pile") ? element.querySelector(".top > .card") : element.matches(".cache") ? element.querySelector(".stored") : element.querySelector(".figure, .card") ?? element;
    mark = document.createElement("i");
    mark.className = "mark";
    mark.style.cssText = `position: absolute; width: 0; height: 0; ${whole.matches(".card") ? "left: 14%; top: 40%" : "left: 50%; top: 50%"}`;
    if (getComputedStyle(whole).position === "static") whole.style.position = "relative";
    whole.append(mark);
  }
  const { left: x, top: y } = mark.getBoundingClientRect();
  return { x, y };
};

const distance = (a, b) => Math.hypot(a.x - b.x, a.y - b.y);

function judge(where, carry, log, start, chosen) {
  const { frames, moves, released, acted } = log;
  const first = moves.find((move) => distance(move, start) > 0.5);
  const held = frames.filter(({ time, pointer }) => pointer && first && time >= first.time && time < released);
  const origin = frames[0].mark;
  const following = held.find(({ mark, pointer }) => distance(mark, origin) > distance(pointer, start) / 2);
  const farthest = Math.max(...held.map(({ mark, pointer }) => distance(mark, pointer)));
  const last = held.at(-1);
  const after = frames.filter(({ time }) => time >= released);
  const rest = after.at(-1);
  const strays = Math.max(0, ...after.map(({ whole }) => distance(whole, rest.whole) - distance(last.whole, rest.whole)));
  const moving = after.findLast(({ whole }) => distance(whole, rest.whole) > 1);
  const row = { where, name: carry.name, farthest, wait: following ? following.time - first.time : Infinity, before: following ? distance(following.pointer, start) : Infinity,
    settled: moving ? moving.time - released : 0, slip: distance(last.whole, rest.whole), strays };
  rows.push(row);
  const complain = (text) => problems.push(`${where}, ${carry.name}: ${text}`);
  if (!(farthest <= FARTHEST)) complain(`the hand is ${farthest.toFixed(1)} pixels from where it took the thing`);
  if (!(row.before <= FIRST_STEP + 1)) complain(`it follows only after ${row.before.toFixed(0)} pixels`);
  if (row.settled > SETTLED) complain(`it still moves ${row.settled.toFixed(0)} ms after it was let go`);
  if (strays > 2) complain(`after it was let go it goes ${strays.toFixed(0)} pixels away from its place`);
  if (carry.to && !acted) complain("nothing happens at the moment when it is let go");
  if (!carry.to && chosen) complain("it changes the game although it was let go beside everything");
}

async function carryThing(page, where, carry, touch, film) {
  const thing = page.locator(carry.thing).filter({ visible: true }).first();
  if (await thing.count() === 0) {
    problems.push(`${where}: there is no ${carry.name}`);
    return;
  }
  const hand = await openHand(page, touch);
  await thing.evaluate((element) => element.closest(".spread-cards") && element.scrollIntoView({ block: "nearest", inline: "center" }));
  const start = await thing.evaluate(markPoint);
  const saved = () => page.evaluate(() => localStorage.getItem("twistedfable.game"));
  const before = await saved();
  if (!touch) {
    await page.mouse.move(start.x, start.y);
    await page.waitForTimeout(250);  // until a card has come up to the pointer
    Object.assign(start, await thing.evaluate(markPoint));
  }
  await page.evaluate(watch, [carry.thing, carry.ends]);
  await hand.down(start);
  await page.waitForTimeout(60);
  if (film) await film();
  const up = { x: start.x, y: start.y - FIRST_STEP };
  await hand.move(up);
  await page.waitForTimeout(60);
  const out = { x: start.x + 6, y: start.y - 60 };
  await walk(page, hand, up, out, 14, film);
  if (carry.secret) {
    const shown = await page.evaluate(() => [...document.querySelectorAll(".ghost, .below")].map((element) => element.textContent + (element.dataset.card ?? "")).join(""));
    if (shown) problems.push(`${where}: the ${carry.name} shows "${shown}"`);
  }
  if (carry.over) {
    const place = await page.locator(carry.over).boundingBox();
    const above = { x: place.x + place.width / 2, y: place.y + place.height / 2 };
    await walk(page, hand, out, above, 16, film);
    await page.waitForTimeout(60);
    if (await page.locator(".zone.hot").count() === 0) problems.push(`${where}, ${carry.name}: the place is not lit`);
    if (film) await film();
    Object.assign(out, above);
  }
  let goal = { x: 4, y: 4 };
  if (carry.to === "lit") {
    const zone = await page.locator("div.zone").first().boundingBox();
    if (zone) goal = { x: zone.x + zone.width / 2, y: zone.y + zone.height / 2 };
  } else if (carry.to === "middle") {
    const area = await page.locator("[data-zone=play]").boundingBox();
    goal = { x: area.x + area.width * 0.3, y: area.y + area.height * 0.5 };
  } else if (carry.to) {
    const place = await page.locator(carry.to).boundingBox();
    goal = { x: place.x + place.width / 2, y: place.y + place.height / 2 };
  }
  await walk(page, hand, out, goal, 24, film);
  await page.waitForTimeout(60);
  if (carry.cancelled && touch) await hand.cancel();
  else await hand.up();
  if (film) await film();
  await page.waitForTimeout(500);
  const after = await saved();
  const log = await page.evaluate(() => { window.watched.going = false; return { ...window.watched, words: [...window.watched.words] }; });
  if (film) await film();
  for (const words of log.words) problems.push(`${where}, ${carry.name}: ${words}`);
  if (carry.cancelled && touch) {
    if (after !== before) problems.push(`${where}: a cancelled touch changes the game`);
  } else judge(where, carry, log, start, after !== before);
  if (await page.locator(".ghost, .below, .shade").count() > 0) problems.push(`${where}, ${carry.name}: something still floats over the table`);
  if (!touch) await page.mouse.move(1, 1);
}

// A finger that slides along a large hand has one card after another, and always one that it
// holds where it took it.
async function slideAlongHand(page, where) {
  const hand = await openHand(page, true);
  const cards = page.locator(".hand .card");
  const start = await cards.first().evaluate(markPoint);
  const end = await cards.last().evaluate(markPoint);
  const before = await page.evaluate(() => localStorage.getItem("twistedfable.game"));
  await page.evaluate(() => {
    const read = window.read = { names: new Set(), farthest: 0, frames: 0 };
    let grip = null;
    addEventListener("pointermove", ({ clientX: x, clientY: y }) => { read.pointer = { x, y }; }, true);
    addEventListener("pointerup", () => { read.over = true; }, true);
    const draw = () => {
      const ghosts = document.querySelectorAll(".ghost");
      const ghost = read.over ? null : document.querySelector(".ghost.held") ?? ghosts[ghosts.length - 1];
      const title = document.querySelector(".loupe h3")?.textContent;
      if (title) read.names.add(title);
      if (read.pointer && ghost) {
        const { left, top } = ghost.querySelector(".card-corner").getBoundingClientRect();
        const now = { x: left - read.pointer.x, y: top - read.pointer.y };
        // The card grows for a moment after it was taken, so only a later grip counts.
        if (grip?.ghost !== ghost) grip = { ghost, since: performance.now() };
        else if (performance.now() - grip.since > 200) {
          grip.at ??= now;
          read.frames++;
          read.farthest = Math.max(read.farthest, Math.hypot(now.x - grip.at.x, now.y - grip.at.y));
        }
      } else if (read.pointer) grip = null;
      if (!read.done) requestAnimationFrame(draw);
    };
    requestAnimationFrame(draw);
  });
  await hand.down(start);
  const steps = 90;
  for (let step = 1; step <= steps; step++) {
    await hand.move({ x: start.x + (end.x - start.x) * step / steps, y: start.y });
    await page.waitForTimeout(24);
  }
  await hand.up();
  await page.waitForTimeout(300);
  const read = await page.evaluate(() => { window.read.done = true; return { ...window.read, names: [...window.read.names] }; });
  const count = new Set(await cards.evaluateAll((all) => all.map((card) => card.getAttribute("aria-label")))).size;
  rows.push({ where, name: `sliding along ${await cards.count()} cards`, farthest: read.farthest, wait: 0, before: 0, settled: 0, slip: 0, strays: 0 });
  if (read.names.length < count) problems.push(`${where}: sliding along the hand shows ${read.names.length} of ${count} different cards`);
  if (read.frames === 0 || read.farthest > FARTHEST) problems.push(`${where}: a card slips ${read.farthest.toFixed(1)} pixels while the finger slides along the hand`);
  if (await page.evaluate(() => localStorage.getItem("twistedfable.game")) !== before) problems.push(`${where}: sliding along the hand changes the game`);
}

// A row of cards that is longer than the screen goes along with the finger.
async function pullRow(page, where) {
  const row = page.locator(".spread-cards");
  if (await row.evaluate((element) => element.scrollWidth <= element.clientWidth + 100)) return;
  const hand = await openHand(page, true);
  const start = await page.locator(".spread .card").nth(1).evaluate(markPoint);
  await hand.down(start);
  await walk(page, hand, start, { x: start.x - 80, y: start.y }, 20);
  const scrolled = await row.evaluate((element) => element.scrollLeft);
  await hand.up();
  await page.waitForTimeout(400);
  if (Math.abs(scrolled - 80) > 2) problems.push(`${where}: a row of cards goes ${scrolled} pixels with a finger that goes 80`);
  if (await page.locator(".loupe:not(.passive)").count() > 0) problems.push(`${where}: pulling a row of cards picks one up`);
}

// The empty table turns with the hand at once and stays as it was let go.
async function turnTable(page, where, touch) {
  const hand = await openHand(page, touch);
  const area = await page.locator("[data-zone=play]").boundingBox();
  const start = { x: area.x + area.width * 0.2, y: area.y + area.height * 0.7 };
  const lies = () => page.evaluate(() => new Promise((resolve) => requestAnimationFrame(() => requestAnimationFrame(() => resolve(getComputedStyle(document.querySelector(".plane")).transform)))));
  const before = await lies();
  await hand.down(start);
  await hand.move({ x: start.x + 3, y: start.y });
  const first = await lies();
  await walk(page, hand, start, { x: start.x + 50, y: start.y - 30 }, 10);
  const last = await lies();
  await hand.up();
  await page.waitForTimeout(500);
  if (first === before) problems.push(`${where}: the table does not turn with the first movement`);
  if (await lies() !== last) problems.push(`${where}: the table still turns after the hand has stopped`);
}

// What the computer moves is seen on its way, and the table changes when it has arrived.
async function watchComputer(page, where) {
  await page.evaluate(() => {
    const seen = window.seen = { trips: 0, changes: 0, late: 0 };
    let table = null;
    let flying = false;
    const draw = () => {
      const now = document.querySelector(".table:not(.coming)");
      const ghosts = document.querySelectorAll(".ghost").length;
      if (table && now !== table && !now.dataset.state) {
        seen.changes++;
        if (ghosts > 0) seen.late++;
      }
      if (ghosts > 0 && !flying) seen.trips++;
      flying = ghosts > 0;
      table = now;
      if (!seen.over) requestAnimationFrame(draw);
    };
    requestAnimationFrame(draw);
  });
  const end = page.locator(".answer.last");
  await end.dispatchEvent("click");
  if (await end.evaluate((element) => element.classList.contains("armed"))) await end.dispatchEvent("click");
  await page.waitForTimeout(4500);
  const { trips, changes, late } = await page.evaluate(() => { window.seen.over = true; return window.seen; });
  console.log(`${where}: the computer changes the table ${changes} times and is seen to move things ${trips} times`);
  if (trips < 2) problems.push(`${where}: nobody sees what the computer moves`);
  // The first change is the end of the turn of the player.
  if (late > 1) problems.push(`${where}: ${late} times something moves after the table has changed`);
}

if (folder) await mkdir(folder, { recursive: true });
const scenes = await reachScenes(wasm, [...Object.keys(CARRIES), "large-hand"]);
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
await Promise.all(["phone", "tablet", "computer"].map(async (size) => {
  const { touch } = SIZES[size];
  for (const look of LOOKS) {
    const where = `${size} ${look}`;
    for (const [scene, carries] of Object.entries(CARRIES)) {
      const page = await openScene(browser, server.url, size, scenes[scene], look);
      if (scene === "discard" && touch) await pullRow(page, where);
      for (const carry of carries) {
        let number = 0;
        const film = folder && FILMED[where]?.includes(carry.name)
          && (() => page.screenshot({ path: join(folder, `carry-${size}-${look}-${carry.name}-${String(number++).padStart(2, "0")}.jpg`), type: "jpeg", quality: 70 }));
        try {
          await carryThing(page, where, carry, touch, film);
        } catch (error) {
          problems.push(`${where}, ${carry.name}: ${error.message.split("\n")[0]}`);
        }
      }
      if (scene === "2v2-relics") {
        if (look === "3d") await turnTable(page, where, touch);
        await watchComputer(page, where);
      }
      await page.context().close();
    }
    if (touch) {
      const page = await openScene(browser, server.url, size, scenes["large-hand"], look);
      await slideAlongHand(page, where);
      await page.context().close();
    }
  }
}));
await browser.close();
server.close();

const digits = (number) => (Number.isFinite(number) ? number.toFixed(1) : "never");
for (const { where, name, ...numbers } of rows) {
  const { farthest, wait, before, settled, slip, strays } = Object.fromEntries(Object.entries(numbers).map(([key, value]) => [key, digits(value)]));
  console.log(`${where}, ${name}: ${farthest} px from the hand, follows after ${before} px and ${wait} ms, at rest ${settled} ms after and ${slip} px from where it was let go, strays ${strays} px`);
}
for (const problem of problems) console.error(problem);
console.log(`${rows.length} things carried, ${problems.length} problems`);
if (rows.length === 0 || problems.length > 0) process.exitCode = 1;
