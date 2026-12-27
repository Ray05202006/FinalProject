// Takes pictures of positions that are hard to lay out, in both tables and on every size of
// screen, checks that the numbers on it can be read (see readable.mjs) and measures how smoothly
// the table moves.
//
// usage: look.mjs ENGINE_TEST_WASM FOLDER
import { mkdir } from "node:fs/promises";
import { join } from "node:path";
import { chromium } from "playwright";
import { findUnreadable } from "./readable.mjs";
import { LOOKS, openScene, reachScenes, SIZES } from "./scenes.mjs";
import { serve } from "./serve.mjs";

const [wasm, folder] = process.argv.slice(2);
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
const scenes = await reachScenes(wasm);
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });

const shoot = (page, name) => page.screenshot({ path: join(folder, `${name}.jpg`), type: "jpeg", quality: 82 });

let read = 0;
let unreadable = 0;
await Promise.all(Object.keys(SIZES).map(async (size) => {
  for (const [name, game] of Object.entries(scenes)) {
    for (const look of LOOKS) {
      const page = await openScene(browser, server.url, size, game, look);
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
    const page = await openScene(browser, server.url, size, scenes.menu, look);
    await countFrames(page, size, look);
    await page.context().close();
  }
}
await browser.close();
server.close();
