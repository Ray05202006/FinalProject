// Stores cards in the cache of Little Red Hood and takes them back on the real page, on every
// size of screen and both tables: by carrying the card, by tapping and with the keyboard. One
// gesture has to do it, and a slot that cannot be used has to say why.
//
// usage: cache.mjs ENGINE_TEST_WASM
import { edgeOf, findHidden, made, middleOf, tryOut } from "./abilities.mjs";

const USES_METAMORPHOSIS = 7;

const readTable = () => ({
  choices: JSON.parse(localStorage.getItem("twistedfable.game")).choices,
  hand: [...document.querySelectorAll(".hand .card")].map((card) => card.getAttribute("aria-label")),
  slots: [...document.querySelectorAll(".cache")].map((slot) => ({ card: slot.querySelector(".stored .card-name")?.textContent, words: slot.querySelector(".ability-words").textContent })),
});

async function carrying({ page, at, table, expect, carry, tap, chips }) {
  const start = await table();
  expect(start.slots.length === 2, `shows ${start.slots.length} slots for 2 copies of the cache`);
  if (start.slots.length !== 2) return;
  for (const hidden of await page.evaluate(findHidden)) expect(false, hidden);
  expect(start.slots[0].words.includes("取回") && start.slots[1].words.includes("存"), `the slots say ${start.slots.map(({ words }) => words)}`);

  const stored = start.hand[1];
  const said = await carry(await edgeOf(at("hand:1")), await middleOf(at("cache:1")));
  const full = await table();
  expect(said.includes("存進緩存 2"), `over a free slot the page says "${said}"`);
  expect(made(start, full).length === 3 && made(start, full)[0] === USES_METAMORPHOSIS && made(start, full)[2] === 2, `carrying a card into a slot chooses ${made(start, full)}`);
  expect(full.slots[1].card === stored && full.hand.length === start.hand.length - 1, "the card does not lie in the slot");

  expect(full.slots[1].words.includes("下回合"), `a card stored in this turn says ${full.slots[1].words}`);
  await tap(await middleOf(at("cache:1")));
  expect((await page.locator(".loupe .note").allTextContents()).join().includes("這回合才存進來"), "does not say why the card cannot be taken back");
  expect((await chips()).length === 0, `offers ${await chips()} for a card that was stored in this turn`);
  await page.keyboard.press("Escape");
  await carry(await middleOf(at("cache:1")), await middleOf(page.locator(".hand")));
  expect(made(full, await table()).length === 0, "takes back a card in the turn in which it was stored");

  const answer = await carry(await middleOf(at("cache:0")), await middleOf(page.locator(".hand")));
  const taken = await table();
  expect(answer.includes("取回"), `over the hand the page says "${answer}"`);
  expect(made(full, taken).length === 2 && made(full, taken)[0] === USES_METAMORPHOSIS, `carrying the stored card to the hand chooses ${made(full, taken)}`);
  expect(taken.hand.includes(start.slots[0].card) && taken.hand.length === full.hand.length + 1 && !taken.slots[0].card, "the card does not come back to the hand");
}

async function tapping({ page, at, table, settle, expect, tap, chips }) {
  const start = await table();
  if (start.slots.length !== 2) return;
  await tap(await middleOf(at("cache:0")));
  expect((await chips()).join() === "取回手上", `a tap on a stored card offers ${await chips()}`);
  await tap(await middleOf(at("cache:0")));
  await settle();
  const taken = await table();
  expect(made(start, taken).length === 2 && taken.hand.length === start.hand.length + 1, "a second tap does not take the card back");

  await tap(await edgeOf(at("hand:0")));
  const offered = await chips();
  expect(offered.includes("存進緩存 1") && offered.includes("存進緩存 2"), `a tap on a card of the hand offers ${offered}`);
  await tap(await middleOf(page.locator(".loupe:not(.passive) .chip", { hasText: "存進緩存 2" })));
  await settle();
  const full = await table();
  expect(made(taken, full).length === 3 && full.slots[1].card === taken.hand[0], "a tap does not store the card");

  await tap(await middleOf(at("cache:0")));
  expect((await chips()).every((words) => words.startsWith("存「")) && (await chips()).length > 0, `a tap on a free slot offers ${await chips()}`);
}

async function typing({ page, at, table, settle, expect }) {
  const start = await table();
  if (start.slots.length !== 2) return;
  await at("cache:0").focus();
  await page.keyboard.press("Enter");
  await page.keyboard.press("Enter");
  await settle();
  const taken = await table();
  expect(made(start, taken).length === 2 && !taken.slots[0].card, "the keyboard does not take the card back");
  await at("hand:2").focus();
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

await tryOut(process.argv[2], "the cache", TESTS, readTable);
