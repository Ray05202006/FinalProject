// Uses the instinct of Kaguya on the real page, on every size of screen and both tables: by
// carrying the opponent's piece or the card, by tapping and with the keyboard. One gesture has to
// do it, no touch may do it by accident, and the card has to say why it cannot be used.
//
// usage: instinct.mjs ENGINE_TEST_WASM
import { findHidden, made, middleOf, tryOut } from "./abilities.mjs";

const USES_METAMORPHOSIS = 7;

const readTable = () => ({
  choices: JSON.parse(localStorage.getItem("twistedfable.game")).choices,
  words: document.querySelector(".instinct .ability-words")?.textContent,
  pieces: Object.fromEntries([...document.querySelectorAll(".piece")].map((piece) => [piece.dataset.key, piece.closest(".cell").dataset.key])),
  movable: [...document.querySelectorAll(".piece.can")].map((piece) => piece.dataset.key),
  arrows: [...document.querySelectorAll(".cell:has(.push)")].map((cell) => cell.dataset.key),
});

const beside = (cell, distance) => cell.replace(/\d+$/, (number) => Number(number) + distance);
const noteOf = async (page) => (await page.locator(".loupe .note").allTextContents()).join();

// The opponent in the lane of the player, whose piece the instinct moves.
function targetOf({ pieces }) {
  const lane = pieces["piece:0"].split(":")[1];
  const ally = Object.keys(pieces).length > 2 ? "piece:2" : "";
  return Object.keys(pieces).find((piece) => !["piece:0", ally].includes(piece) && pieces[piece].split(":")[1] === lane);
}

const isUse = (choices, distance) => choices.length === 3 && choices[0] === USES_METAMORPHOSIS && choices[2] === distance;

async function carrying({ page, at, table, expect, carry, tap, chips }) {
  const start = await table();
  const foe = targetOf(start);
  const home = start.pieces[foe];
  for (const hidden of await page.evaluate(findHidden)) expect(false, hidden);
  expect(start.words === "可發動", `the card says ${start.words}`);
  expect(start.movable.join() === foe, `${start.movable} can be moved, not only ${foe}`);
  expect(start.arrows.sort().join() === [beside(home, -1), beside(home, 1)].sort().join(), `arrows in ${start.arrows} for a piece in ${home}`);

  const figure = at(foe).locator(".figure");
  const said = await carry(await middleOf(figure), await middleOf(at(beside(home, 1))));
  const moved = await table();
  expect(said.includes("靈性本能"), `over the next cell the page says "${said}"`);
  expect(isUse(made(start, moved), 1), `carrying the piece chooses ${made(start, moved)}`);
  expect(moved.pieces[foe] === beside(home, 1), "the piece does not lie where it was put");
  expect(moved.words === "本回合已用" && moved.arrows.length === 0 && moved.movable.length === 0, `once used, the card says ${moved.words}`);

  await carry(await middleOf(figure), await middleOf(at(home)));
  expect(made(moved, await table()).length === 0, "moves the piece twice in a turn");
  await tap(await middleOf(at("instinct")));
  expect((await noteOf(page)).includes("已經發動過"), "does not say that it was used in this turn");
  expect((await chips()).length === 0, `offers ${await chips()} after it was used`);
}

// A piece that is let go in its own cell stays there, also close to the next one, and a piece
// that is let go beside the board goes back.
async function lettingGo({ page, at, table, settle, expect, carry, hand }) {
  const start = await table();
  const foe = targetOf(start);
  const from = await middleOf(at(foe).locator(".figure"));
  const { left, right } = await at(start.pieces[foe]).evaluate((cell) => { const { left, right } = cell.getBoundingClientRect(); return { left, right }; });
  for (const x of [left + 4, right - 4]) {
    await hand.down(from);
    for (let step = 1; step <= 6; step++) await hand.move({ x: from.x + (x - from.x) * step / 6, y: from.y });
    await hand.up();
    await settle();
    expect(made(start, await table()).length === 0, `moves a piece that was let go ${Math.round(x - from.x)} pixels from its place in its cell`);
    await page.keyboard.press("Escape");
  }
  await carry(from, await middleOf(page.locator(".hand")));
  expect(made(start, await table()).length === 0, "moves a piece that was let go over the hand");
}

async function tapping({ page, at, table, settle, expect, tap, chips }) {
  const start = await table();
  const foe = targetOf(start);
  await tap(await middleOf(at(foe).locator(".figure")));
  const offered = await chips();
  expect(offered.length === 2 && offered.every((words) => words.startsWith("靈性本能")), `a tap on the piece offers ${offered}`);
  expect(made(start, await table()).length === 0, "a tap moves the piece");
  await tap(await middleOf(at(beside(start.pieces[foe], -1))));
  await settle();
  expect(isUse(made(start, await table()), -1), `a tap on the lit cell chooses ${made(start, await table())}`);
}

async function usingCard({ page, at, table, settle, expect, carry, tap, chips }) {
  const start = await table();
  const foe = targetOf(start);
  await tap(await middleOf(at("instinct")));
  expect((await chips()).length === 2 && (await noteOf(page)).includes("棋子"), `a tap on the card offers ${await chips()}`);
  await page.keyboard.press("Escape");
  await carry(await middleOf(at("instinct").locator(".card")), await middleOf(at(foe).locator(".figure")));
  expect((await chips()).length === 2 && made(start, await table()).length === 0, "the card on the piece does not ask where it goes");
  await page.keyboard.press("Escape");
  const said = await carry(await middleOf(at("instinct").locator(".card")), await middleOf(at(beside(start.pieces[foe], -1))));
  await settle();
  expect(said.includes("靈性本能") && isUse(made(start, await table()), -1), `carrying the card to a cell chooses ${made(start, await table())}`);
}

async function typing({ page, at, table, settle, expect }) {
  const start = await table();
  await at("instinct").focus();
  await page.keyboard.press("Enter");
  expect(made(start, await table()).length === 0, "one key uses the instinct");
  await page.keyboard.press("2");
  await settle();
  expect(isUse(made(start, await table()), 1), `the keyboard chooses ${made(start, await table())}`);
}

async function oneSide({ at, table, expect, carry }) {
  const start = await table();
  const foe = targetOf(start);
  expect(start.arrows.length === 1, `arrows in ${start.arrows} where only one side is free`);
  await carry(await middleOf(at(foe).locator(".figure")), await middleOf(at(start.arrows[0])));
  expect((await table()).pieces[foe] === start.arrows[0], "the piece does not go to the free side");
}

async function stuck({ at, table, expect, tap, chips }) {
  const start = await table();
  expect(start.words === "對手動不了" && start.movable.length === 0, `between a wall and the player the card says ${start.words}`);
  for (let times = 0; times < 2; times++) await tap(await middleOf(at("instinct")));
  expect(made(start, await table()).length === 0, "two taps waste the instinct");
  await tap(await middleOf(at("instinct")));
  expect((await chips()).join() === "發動，但對手不會動", `offers ${await chips()}`);
}

const tells = (words, reason) => async function reasons({ page, at, table, expect, tap, chips }) {
  const start = await table();
  for (const hidden of await page.evaluate(findHidden)) expect(false, hidden);
  expect(start.words === words, `the card says ${start.words}, not ${words}`);
  expect(start.movable.length === 0 && start.arrows.length === 0, `${start.movable} looks as if it could be moved`);
  await tap(await middleOf(at("instinct")));
  expect((await noteOf(page)).includes(reason) && (await chips()).length === 0, `does not say why it cannot be used but "${await noteOf(page)}"`);
};

async function nothing({ page, table, expect }) {
  const { movable, arrows } = await table();
  expect(await page.locator(".ability").count() === 0 && movable.length + arrows.length === 0, "shows an instinct that the player does not have");
}

const TESTS = [["instinct", carrying], ["2v2-instinct", carrying], ["instinct", lettingGo], ["2v2-instinct", lettingGo], ["instinct", tapping],
  ["2v2-instinct", tapping], ["instinct", usingCard], ["2v2-instinct", usingCard], ["instinct", typing], ["instinct-at-edge", oneSide], ["instinct-stuck", stuck],
  ["instinct-used", tells("本回合已用", "已經發動過")], ["instinct-too-weak", tells("防禦不夠高", "要高於對手")], ["instinct-alone", tells("沒有對手", "同軌道沒有對手")],
  ["instinct-locked", nothing], ["opponent's-instinct", nothing]];

await tryOut(process.argv[2], "the instinct", TESTS, readTable);
