// Tries what a player does with the metamorphosis cards on the table on the real page, on every
// size of screen and both tables. cache.mjs and instinct.mjs say what.
import { chromium } from "playwright";
import { openHand, walk } from "./hand.mjs";
import { LOOKS, openScene, reachScenes, SIZES } from "./scenes.mjs";
import { serve } from "./serve.mjs";

const problems = [];
let checks = 0;

// Which metamorphosis cards on the table do not lie whole on it, or are covered.
export const findHidden = () => [...document.querySelectorAll(".ability")].flatMap((slot, index) => {
  const { left, right, top, bottom } = slot.getBoundingClientRect();
  const room = slot.closest(".room").getBoundingClientRect();
  if (left < room.left || right > room.right || top < room.top || bottom > room.bottom) return [`card ${index + 1} runs off the table`];
  const points = [[0.2, 0.2], [0.8, 0.2], [0.5, 0.5], [0.2, 0.8], [0.8, 0.8]];
  const free = points.every(([x, y]) => slot.contains(document.elementFromPoint(left + (right - left) * x, top + (bottom - top) * y)));
  return free ? [] : [`card ${index + 1} is covered`];
});

export const middleOf = (locator) => locator.evaluate((element) => {
  const { left, top, width, height } = element.getBoundingClientRect();
  return { x: left + width / 2, y: top + height / 2 };
});

// Only the left edge of a card in the hand is free.
export const edgeOf = (locator) => locator.evaluate((element) => {
  const { left, top, width, height } = element.querySelector(".card-corner").getBoundingClientRect();
  return { x: left + width / 2, y: top + height / 2 };
});

async function check(where, page, act, readTable) {
  const { touch } = page;
  const at = (key) => page.locator(`[data-key="${key}"]`);
  const table = () => page.evaluate(readTable);
  const settle = () => page.waitForTimeout(450);
  const expect = (condition, problem) => {
    checks++;
    if (!condition) problems.push(`${where}: ${problem}`);
  };
  const hand = await openHand(page, touch);
  // Carries something and returns what the page said that letting go would do.
  const carry = async (from, to) => {
    await hand.down(from);
    await walk(page, hand, from, { x: from.x, y: from.y - 40 }, 6);
    await walk(page, hand, { x: from.x, y: from.y - 40 }, to, 12);
    const said = await page.locator(".caption").allTextContents();
    await hand.up();
    await settle();
    if (!touch) await page.mouse.move(1, 1);
    return said.join();
  };
  const tap = async ({ x, y }) => {
    await (touch ? page.touchscreen.tap(x, y) : page.mouse.click(x, y));
    await page.waitForTimeout(150);
  };
  const chips = () => page.locator(".loupe:not(.passive) .chip strong").allTextContents();
  await act({ page, hand, at, table, settle, expect, carry, tap, chips });
}

// The choices that were made between two readings of the table.
export const made = (before, after) => after.choices.slice(before.choices.length);

// `tests` pairs the name of a scene with what to do there.
export async function tryOut(wasm, name, tests, readTable) {
  const scenes = await reachScenes(wasm, [...new Set(tests.map(([scene]) => scene))]);
  const server = await serve();
  const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
  await Promise.all(Object.keys(SIZES).map(async (size) => {
    for (const look of LOOKS) {
      for (const [scene, act] of tests) {
        const page = await openScene(browser, server.url, size, scenes[scene], look);
        page.touch = SIZES[size].touch;
        page.setDefaultTimeout(5000);
        const where = `${size} ${look}, ${act.name} ${scene}`;
        try {
          await check(where, page, act, readTable);
        } catch (error) {
          problems.push(`${where}: ${error.message.split("\n")[0]}`);
        }
        await page.context().close();
      }
    }
  }));
  await browser.close();
  server.close();
  for (const problem of problems) console.error(problem);
  console.log(`${checks} checks of ${name}, ${problems.length} problems`);
  process.exitCode = checks === 0 || problems.length > 0 ? 1 : 0;
}
