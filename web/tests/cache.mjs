// Stores cards in the cache of Little Red Hood and takes them back on the real page, on every
// size of screen and both tables: by carrying the card, by tapping and with the keyboard. One
// gesture has to do it, and a slot that cannot be used has to say why.
//
// usage: cache.mjs ENGINE_TEST_WASM
import { chromium } from "playwright";
import { openHand, walk } from "./hand.mjs";
import { LOOKS, openScene, reachScenes, SIZES } from "./scenes.mjs";
import { serve } from "./serve.mjs";

const USES_METAMORPHOSIS = 7;
const problems = [];
let checks = 0;

const readTable = () => ({
  choices: JSON.parse(localStorage.getItem("twistedfable.game")).choices,
  hand: [...document.querySelectorAll(".hand .card")].map((card) => card.getAttribute("aria-label")),
  slots: [...document.querySelectorAll(".cache")].map((slot) => ({ card: slot.querySelector(".stored .card-name")?.textContent, words: slot.querySelector(".cache-words").textContent })),
});

// Whether each slot lies whole on the table and nothing covers it.
const findHidden = () => [...document.querySelectorAll(".cache")].flatMap((slot, index) => {
  const { left, right, top, bottom } = slot.getBoundingClientRect();
  const room = slot.closest(".room").getBoundingClientRect();
  if (left < room.left || right > room.right || top < room.top || bottom > room.bottom) return [`slot ${index + 1} runs off the table`];
  const points = [[0.2, 0.2], [0.8, 0.2], [0.5, 0.5], [0.2, 0.8], [0.8, 0.8]];
  const free = points.every(([x, y]) => slot.contains(document.elementFromPoint(left + (right - left) * x, top + (bottom - top) * y)));
  return free ? [] : [`slot ${index + 1} is covered`];
});

const middleOf = (locator) => locator.evaluate((element) => {
  const { left, top, width, height } = element.getBoundingClientRect();
  return { x: left + width / 2, y: top + height / 2 };
});

// Only the left edge of a card in the hand is free.
const edgeOf = (locator) => locator.evaluate((element) => {
  const { left, top, width, height } = element.querySelector(".card-corner").getBoundingClientRect();
  return { x: left + width / 2, y: top + height / 2 };
});

async function check(where, page, act) {
  const { touch } = page;
  const slot = (number) => page.locator(`[data-key="cache:${number}"]`);
  const card = (index) => page.locator(`[data-key="hand:${index}"]`);
  const table = () => page.evaluate(readTable);
  const settle = () => page.waitForTimeout(450);
  const expect = (condition, problem) => {
    checks++;
    if (!condition) problems.push(`${where}: ${problem}`);
  };
  // Carries something and returns what the page said that letting go would do.
  const carry = async (from, to) => {
    const hand = await openHand(page, touch);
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
  await act({ page, slot, card, table, settle, expect, carry, tap, chips });
}

const made = (before, after) => after.choices.slice(before.choices.length);

async function carrying({ page, slot, card, table, expect, carry, tap, chips }) {
  const start = await table();
  expect(start.slots.length === 2, `shows ${start.slots.length} slots for 2 copies of the cache`);
  if (start.slots.length !== 2) return;
  for (const hidden of await page.evaluate(findHidden)) expect(false, hidden);
  expect(start.slots[0].words.includes("取回") && start.slots[1].words.includes("存"), `the slots say ${start.slots.map(({ words }) => words)}`);

  const stored = start.hand[1];
  const said = await carry(await edgeOf(card(1)), await middleOf(slot(1)));
  const full = await table();
  expect(said.includes("存進緩存 2"), `over a free slot the page says "${said}"`);
  expect(made(start, full).length === 3 && made(start, full)[0] === USES_METAMORPHOSIS && made(start, full)[2] === 2, `carrying a card into a slot chooses ${made(start, full)}`);
  expect(full.slots[1].card === stored && full.hand.length === start.hand.length - 1, "the card does not lie in the slot");

  expect(full.slots[1].words.includes("下回合"), `a card stored in this turn says ${full.slots[1].words}`);
  await tap(await middleOf(slot(1)));
  expect((await page.locator(".loupe .note").allTextContents()).join().includes("這回合才存進來"), "does not say why the card cannot be taken back");
  expect((await chips()).length === 0, `offers ${await chips()} for a card that was stored in this turn`);
  await page.keyboard.press("Escape");
  await carry(await middleOf(slot(1)), await middleOf(page.locator(".hand")));
  expect(made(full, await table()).length === 0, "takes back a card in the turn in which it was stored");

  const answer = await carry(await middleOf(slot(0)), await middleOf(page.locator(".hand")));
  const taken = await table();
  expect(answer.includes("取回"), `over the hand the page says "${answer}"`);
  expect(made(full, taken).length === 2 && made(full, taken)[0] === USES_METAMORPHOSIS, `carrying the stored card to the hand chooses ${made(full, taken)}`);
  expect(taken.hand.includes(start.slots[0].card) && taken.hand.length === full.hand.length + 1 && !taken.slots[0].card, "the card does not come back to the hand");
}

async function tapping({ page, slot, card, table, settle, expect, tap, chips }) {
  const start = await table();
  if (start.slots.length !== 2) return;
  await tap(await middleOf(slot(0)));
  expect((await chips()).join() === "取回手上", `a tap on a stored card offers ${await chips()}`);
  await tap(await middleOf(slot(0)));
  await settle();
  const taken = await table();
  expect(made(start, taken).length === 2 && taken.hand.length === start.hand.length + 1, "a second tap does not take the card back");

  await tap(await edgeOf(card(0)));
  const offered = await chips();
  expect(offered.includes("存進緩存 1") && offered.includes("存進緩存 2"), `a tap on a card of the hand offers ${offered}`);
  await tap(await middleOf(page.locator(".loupe:not(.passive) .chip", { hasText: "存進緩存 2" })));
  await settle();
  const full = await table();
  expect(made(taken, full).length === 3 && full.slots[1].card === taken.hand[0], "a tap does not store the card");

  await tap(await middleOf(slot(0)));
  expect((await chips()).every((words) => words.startsWith("存「")) && (await chips()).length > 0, `a tap on a free slot offers ${await chips()}`);
}

async function typing({ page, slot, card, table, settle, expect }) {
  const start = await table();
  if (start.slots.length !== 2) return;
  await slot(0).focus();
  await page.keyboard.press("Enter");
  await page.keyboard.press("Enter");
  await settle();
  const taken = await table();
  expect(made(start, taken).length === 2 && !taken.slots[0].card, "the keyboard does not take the card back");
  await card(2).focus();
  await page.keyboard.press("Enter");
  const offered = await page.locator(".loupe:not(.passive) .chip strong").allTextContents();
  await page.keyboard.press(String(offered.indexOf("存進緩存 1") + 1));
  await settle();
  const full = await table();
  expect(made(taken, full).length === 3 && full.slots[0].card === taken.hand[2], "the keyboard does not store the card");
}

async function threeSlots({ page, table, expect }) {
  const { slots } = await table();
  expect(slots.length === 3, `shows ${slots.length} slots for 3 copies of the cache`);
  for (const hidden of await page.evaluate(findHidden)) expect(false, hidden);
}

async function locked({ page, table, expect }) {
  expect((await table()).slots.length === 0 && !(await page.locator(".table").innerText()).includes("緩存"), "shows the cache before it is unlocked");
}

async function opponent({ page, table, expect, tap }) {
  expect((await table()).slots.length === 0, "shows the cache of the opponent as if the player could use it");
  const heap = page.locator('[data-key="pile:cache:1"]');
  expect(await heap.count() === 1, "does not tell of the cache of the opponent");
  if (await heap.count() !== 1) return;
  const count = Number(await heap.locator("b").textContent());
  await tap(await middleOf(heap));
  await page.locator(".spread").waitFor();
  expect(count > 0 && await page.locator(".spread .card").count() === count, "does not show what the opponent has stored");
}

const TESTS = [["cache", carrying], ["cache", tapping], ["cache", typing], ["three-caches", threeSlots], ["menu", locked], ["opponent's-cache", opponent]];

const scenes = await reachScenes(process.argv[2], [...new Set(TESTS.map(([scene]) => scene))]);
const server = await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
await Promise.all(Object.keys(SIZES).map(async (size) => {
  for (const look of LOOKS) {
    for (const [scene, act] of TESTS) {
      const page = await openScene(browser, server.url, size, scenes[scene], look);
      page.touch = SIZES[size].touch;
      const where = `${size} ${look}, ${act.name}`;
      try {
        await check(where, page, act);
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
console.log(`${checks} checks of the cache, ${problems.length} problems`);
process.exitCode = checks === 0 || problems.length > 0 ? 1 : 0;
