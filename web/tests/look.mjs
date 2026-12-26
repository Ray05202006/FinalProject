// Takes pictures of positions that are hard to lay out, in both tables and on every size of
// screen, checks that the numbers on it can be read (see readable.mjs) and measures how smoothly
// the table moves.
//
// usage: look.mjs ENGINE_TEST_WASM FOLDER
import { mkdir } from "node:fs/promises";
import { join } from "node:path";
import { chromium } from "playwright";
import { openEngine } from "./inspect.mjs";
import { findUnreadable } from "./readable.mjs";
import { serve } from "./serve.mjs";

const [wasm, folder] = process.argv.slice(2);
const SIZES = {
  phone: { width: 390, height: 664, touch: true },
  turned: { width: 844, height: 390, touch: true },
  tablet: { width: 1024, height: 768, touch: true },
  upright: { width: 820, height: 1180, touch: true },
  computer: { width: 1440, height: 900, touch: false },
};
const LOOKS = ["2d", "3d"];
const MAX_STEPS = 1500;
const MAX_GAMES = 40;

// The first position of a game played by the bot in which the page has to show this.
const SCENES = {
  menu: { setup: { characters: [0, 1], relics: false, seed: 5 }, when: ({ decision, turn, players }) => decision?.state === "MENU" && turn > 8 && players[0].hand.length > 5 },
  "large-hand": { setup: { characters: [4, 9], relics: true, seed: 64 }, when: ({ decision, players }) => decision?.state === "MENU" && players[0].hand.length > 9 },
  "2v2-relics": { setup: { characters: [9, 6, 3, 2], relics: true, seed: 12 }, when: ({ decision, turn, players }) => decision?.state === "MENU" && turn > 24 && players[0].hand.length > 4 },
  attack: { setup: { characters: [2, 0], relics: false, seed: 7 }, when: ({ decision, turn }) => decision?.state === "PLAY_BASIC" && decision.started && turn > 6 },
  revealed: { setup: { characters: [5, 6], relics: false, seed: 5 }, when: ({ decision, revealed }) => decision?.state === "STACK_REVEALED" && revealed.length > 1 },
  response: { setup: { characters: [0, 4], relics: false, seed: 9 }, when: ({ decision, turnPlayer }) => decision?.state === "HOOD" && turnPlayer !== 0 },
  move: { setup: { characters: [6, 3], relics: false, seed: 2 }, when: ({ decision }) => decision?.state === "MOVE_TENTACLE" || decision?.state === "GLIDE" },
  fates: { setup: { characters: [9, 1], relics: false, seed: 4 }, when: ({ decision, turn }) => decision?.state === "PLACE_TOKEN" && turn > 4 },
  offer: { setup: { characters: [3, 8], relics: false, seed: 6 }, when: ({ decision }) => decision?.state === "APPLY_EFFECT" },
  discard: { setup: { characters: [6, 0], relics: true, seed: 16 }, when: ({ decision, players }) => decision?.state === "TRIM" && players[0].discard.length > 5 },
};

async function reach({ setup, when }) {
  const mirror = await openEngine(wasm);
  for (let seed = setup.seed; seed < setup.seed + 100 * MAX_GAMES; seed += 100) {
    const game = { customRelics: false, level: 1, ...setup, seed };
    const choices = [];
    mirror.startPage(game);
    for (let step = 0; step < MAX_STEPS; step++) {
      const view = mirror.view(0);
      if (view.over) break;
      if (when(view)) return { version: 2293222315, setup: game, choices, finished: false };
      const value = mirror.adviseOnPage(1, choices.length + 1);
      choices.push(value);
      mirror.chooseOnPage(value);
    }
  }
  throw new Error("the bot does not reach a scene");
}

// Pictures drawn in a second while a card is dragged, on a processor that is slowed down to
// about that of a phone where the screen is one.
async function countFrames(page, size, look) {
  const session = await page.context().newCDPSession(page);
  await session.send("Emulation.setCPUThrottlingRate", { rate: SIZES[size].touch ? 4 : 1 });
  const count = page.evaluate(() => new Promise((resolve) => {
    const start = performance.now();
    let frames = 0;
    let longest = 0;
    let last = start;
    const next = (now) => {
      frames++;
      longest = Math.max(longest, now - last);
      last = now;
      if (now - start < 1500) requestAnimationFrame(next);
      else resolve({ rate: Math.round(frames / ((now - start) / 1000)), longest: Math.round(longest) });
    };
    requestAnimationFrame(next);
  }));
  const card = await page.locator(".hand .card").first().boundingBox();
  await page.mouse.move(card.x + 12, card.y + 30);
  await page.mouse.down();
  for (let step = 0; step < 60; step++) await page.mouse.move(card.x + 12 + step * 3, card.y - step * 4);
  const { rate, longest } = await count;
  await page.mouse.up();
  await page.keyboard.press("Escape");
  await session.detach();
  console.log(`frames while dragging, ${size} ${look}: ${rate} in a second, the longest took ${longest} ms`);
}

await mkdir(folder, { recursive: true });
const scenes = await Promise.all(Object.entries(SCENES).map(async ([name, scene]) => [name, await reach(scene)]));
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });

async function openScene(size, game, look) {
  const { width, height, touch } = SIZES[size];
  const context = await browser.newContext({ viewport: { width, height }, hasTouch: touch, isMobile: touch });
  const page = await context.newPage();
  page.on("pageerror", (error) => { console.error(`${size}: ${error.message}`); process.exitCode = 1; });
  await page.goto(server.url);
  await page.evaluate(([saved, value]) => {
    localStorage.setItem("twistedfable.game", JSON.stringify(saved));
    localStorage.setItem("twistedfable.look", JSON.stringify(value));
  }, [game, look]);
  await page.reload();
  await page.getByRole("button", { name: "繼續上一局" }).click();
  await page.mouse.move(1, 1);  // away from the cards, which show themselves to a mouse
  await page.waitForTimeout(500);
  return page;
}

const shoot = (page, name) => page.screenshot({ path: join(folder, `${name}.jpg`), type: "jpeg", quality: 82 });

let read = 0;
let unreadable = 0;
await Promise.all(Object.keys(SIZES).map(async (size) => {
  for (const [name, game] of scenes) {
    for (const look of LOOKS) {
      const page = await openScene(size, game, look);
      await shoot(page, `${size}-${name}-${look}`);
      // Cards that are spread out to choose from lie over the table on purpose.
      if (await page.locator(".spread").count() === 0) {
        const problems = await findUnreadable(page);
        for (const problem of problems) console.error(`${size} ${name} ${look}: ${problem}`);
        unreadable += problems.length;
        read++;
      }
      if (["menu", "2v2-relics"].includes(name)) {
        await page.locator(".hand .card.can").first().dispatchEvent("click");
        await page.waitForTimeout(150);
        await shoot(page, `${size}-${name}-${look}-picked`);
      }
      await page.context().close();
    }
  }
}));
console.log(`${read} tables read, ${unreadable} numbers or names that cannot be read`);
if (read === 0 || unreadable > 0) process.exitCode = 1;
// One after another, so that they do not slow each other down.
for (const size of ["phone", "computer"]) {
  for (const look of LOOKS) {
    const page = await openScene(size, scenes[0][1], look);
    await countFrames(page, size, look);
    await page.context().close();
  }
}
await browser.close();
server.close();
