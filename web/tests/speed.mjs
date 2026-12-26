// How fast and how large the engine of a page is, in a real browser.
//
// usage: speed.mjs [URL...]     without one, the page in public/
//
// Every page plays the same games, so the numbers can be compared. The checksum behind a
// level is the same when the bots chose the same.
import { chromium } from "playwright";
import { serve } from "./serve.mjs";

const GAMES = 30;
const LEVELS = ["easy", "normal", "hard", "neural"];

// Runs on the page.
async function measure({ games, levels }) {
  const { loadEngine } = await import(new URL("js/engine.js", location.href));
  const start = performance.now();
  const engine = await loadEngine();
  const loading = performance.now() - start;
  const rows = [];
  for (let level = 0; level < levels; level++) {
    let best = Infinity;
    let decisions = 0;
    let sum = 0;
    for (let round = 0; round < 3; round++) {
      decisions = sum = 0;
      const from = performance.now();
      for (let number = 0; number < games; number++) {
        engine.start({ characters: [number % 10, (number * 7 + 3) % 10], relics: number % 2 === 1, customRelics: false, seed: 5000 + number });
        for (let step = 1; step <= 60; step++) {
          const choice = engine.advise(level, step);
          sum = (Math.imul(sum, 31) + choice) | 0;
          decisions++;
          engine.choose(choice);
        }
      }
      best = Math.min(best, performance.now() - from);
    }
    rows.push({ level, time: (best / decisions) * 1000, decisions, sum });
  }
  engine.start({ characters: [0, 1], relics: true, customRelics: false, seed: 1 });
  let views = 0;
  const from = performance.now();
  while (performance.now() - from < 500) {
    engine.view(0);
    engine.view(1);
    views += 2;
  }
  return { version: engine.version, loading, rows, view: ((performance.now() - from) / views) * 1000 };
}

const local = process.argv.length > 2 ? null : await serve();
const browser = await chromium.launch({ executablePath: process.env.CHROMIUM, args: process.env.CHROMIUM ? ["--no-sandbox"] : [] });
for (const url of local ? [local.url] : process.argv.slice(2)) {
  const page = await browser.newPage();
  const sizes = new Map();
  page.on("requestfinished", async (request) => {
    const { responseBodySize } = await request.sizes();
    sizes.set(new URL(request.url()).pathname, responseBodySize);
  });
  await page.goto(url);
  await page.getByRole("button", { name: "開始對戰" }).waitFor();
  const levels = await page.getByRole("group", { name: "電腦強度" }).getByRole("button").count();
  await page.waitForLoadState("networkidle");
  const total = [...sizes.values()].reduce((sum, size) => sum + size, 0);
  console.log(`${url}: ${sizes.get("/engine.wasm")} bytes of engine and ${total} bytes in all came over the network`);
  const { version, loading, rows, view } = await page.evaluate(measure, { games: GAMES, levels });
  console.log(`  build ${version}, ready after ${loading.toFixed(0)} ms, a view takes ${view.toFixed(0)} microseconds`);
  for (const { level, time, decisions, sum } of rows) {
    console.log(`  ${LEVELS[level]}: ${time.toFixed(1)} microseconds for each of ${decisions} decisions, checksum ${sum}`);
  }
  await page.close();
}
await browser.close();
local?.close();
