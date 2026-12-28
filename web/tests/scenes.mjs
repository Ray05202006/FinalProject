// Positions that are hard to lay out or to play, reached by the bot, and the sizes of screen on
// which look.mjs and follow.mjs open them.
import { openEngine } from "./inspect.mjs";

export const SIZES = {
  phone: { width: 390, height: 664, touch: true },
  turned: { width: 844, height: 390, touch: true },
  tablet: { width: 1024, height: 768, touch: true },
  upright: { width: 820, height: 1180, touch: true },
  computer: { width: 1440, height: 900, touch: false },
};
export const LOOKS = ["2d", "3d"];
const MAX_STEPS = 1500;
const MAX_GAMES = 40;

// Little Red Hood may act and has unlocked so many copies of her cache, of which so many hold
// a card that she can take back.
const hasCaches = ({ decision, players: [{ caches }] }, count, stored) => decision?.state === "MENU" && caches.length === count
  && caches.filter(({ card }) => card).length === stored && !caches.some(({ fresh }) => fresh) && caches[0].card > 0;

// Kaguya may act and has unlocked her instinct, which has so many ways to be used now: one for
// each direction, or a single one that moves nobody (`stuck`).
function hasInstinct({ decision, players: [{ instinct, hand }] }, directions, stuck = false) {
  if (decision?.state !== "MENU" || !instinct || hand.length < 3) return false;
  const uses = decision.options.find(({ value }) => value === 7)?.then.options.filter(({ value }) => value !== 0) ?? [];
  return stuck ? uses.length === 1 && !uses[0].then : uses.flatMap(({ then }) => then?.options ?? []).filter(({ value }) => value !== 0).length === directions && (directions > 0 || uses.length === 0);
}

const opponentOf = ({ players: [me, ...others] }) => others.find(({ team, lane, life }) => team !== me.team && lane === me.lane && life > 0);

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
  step: { setup: { characters: [7, 1], relics: false, seed: 3 }, when: ({ decision, turn }) => decision?.state === "MOVE_DIRECTION" && decision.options.length > 1 && turn > 2 },
  tentacle: { setup: { characters: [6, 3], relics: false, seed: 2 }, when: ({ decision }) => decision?.state === "PICK_TENTACLE" },
  offer: { setup: { characters: [3, 8], relics: false, seed: 106 }, when: ({ decision }) => decision?.state === "APPLY_EFFECT" },
  discard: { setup: { characters: [6, 0], relics: true, seed: 16 }, when: ({ decision, players }) => decision?.state === "TRIM" && players[0].discard.length > 5 },
  question: { setup: { characters: [3, 1], relics: true, seed: 1 }, when: ({ decision, players }) => decision?.state === "APPLY_EFFECT" && decision.gained && players[0].discard.length > 5 },
  amounts: { setup: { characters: [7, 2, 8, 6], relics: true, seed: 1 }, when: ({ decision }) => decision?.state === "BOOST" && decision.options.length > 3 },
  cache: { setup: { characters: [0, 1], relics: false, seed: 1 }, when: (view) => hasCaches(view, 2, 1) && view.players[0].hand.length > 3 },
  "three-caches": { setup: { characters: [0, 4, 5, 1], relics: true, seed: 3 }, when: (view) => hasCaches(view, 3, 1) && view.players[0].hand.length > 4 },
  instinct: { setup: { characters: [5, 1], relics: false, seed: 1 }, when: (view) => hasInstinct(view, 2) && view.players[0].metamorphosis.length > 1 },
  "2v2-instinct": { setup: { characters: [5, 6, 3, 2], relics: true, seed: 2 }, when: (view) => hasInstinct(view, 2) },
  "instinct-at-edge": { setup: { characters: [5, 0], relics: false, seed: 3 }, when: (view) => hasInstinct(view, 1) },
  "instinct-stuck": { setup: { characters: [5, 0], relics: false, seed: 4 }, when: (view) => hasInstinct(view, 0, true) },
  "instinct-used": { setup: { characters: [5, 1], relics: false, seed: 5 }, when: (view) => hasInstinct(view, 0) && view.players[0].instinct.used },
  "instinct-too-weak": { setup: { characters: [5, 0], relics: false, seed: 6 }, when: (view) => hasInstinct(view, 0) && !view.players[0].instinct.used && opponentOf(view) },
  "instinct-alone": { setup: { characters: [5, 6, 3, 2], relics: true, seed: 7 }, when: (view) => hasInstinct(view, 0) && !view.players[0].instinct.used && !opponentOf(view) },
  "instinct-locked": { setup: { characters: [5, 1], relics: false, seed: 8 }, when: ({ decision, turn, players }) => decision?.state === "MENU" && turn > 4 && !players[0].instinct },
  "opponent's-instinct": { setup: { characters: [1, 5], relics: false, seed: 9 }, when: ({ decision, players }) => decision?.state === "MENU" && players[1].instinct },
  "opponent's-cache": { setup: { characters: [1, 0], relics: false, seed: 1 }, when: ({ decision, players }) => decision?.state === "MENU" && players[1].caches.some(({ card }) => card) },
};

async function reach(wasm, { setup, when }) {
  const mirror = await openEngine(wasm);
  for (let seed = setup.seed; seed < setup.seed + 100 * MAX_GAMES; seed += 100) {
    const game = { customRelics: false, level: 1, ...setup, seed };
    const choices = [];
    mirror.startPage(game);
    for (let step = 0; step < MAX_STEPS; step++) {
      const view = mirror.view(0);
      if (view.over) break;
      if (when(view)) return { version: 2293222315, rules: mirror.rules, setup: game, choices, finished: false };
      const value = mirror.adviseOnPage(1, choices.length + 1);
      choices.push(value);
      mirror.chooseOnPage(value);
    }
  }
  throw new Error("the bot does not reach a scene");
}

// The saved game of each scene, by its name.
export const reachScenes = async (wasm, names = Object.keys(SCENES)) => Object.fromEntries(await Promise.all(names.map(async (name) => [name, await reach(wasm, SCENES[name])])));

// Opens the page as if the player came back to this game.
export async function openScene(browser, url, size, game, look, options = {}) {
  const { width, height, touch } = SIZES[size];
  const context = await browser.newContext({ viewport: { width, height }, hasTouch: touch, isMobile: touch, ...options });
  const page = await context.newPage();
  page.on("pageerror", (error) => { console.error(`${size}: ${error.message}`); process.exitCode = 1; });
  await page.goto(url);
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
