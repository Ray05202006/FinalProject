import { fill, h, openDialog } from "./dom.js";
import { loadEngine } from "./engine.js";
import { createMotion, isCarried } from "./motion.js";
import { movesBetween } from "./moves.js";
import { seatNames } from "./names.js";
import { showLog, showRelics, showRules } from "./pages.js";
import { ME, newSeed, Session } from "./session.js";
import { drawSetup } from "./setup.js";
import { decisionSpread, pileSpread } from "./spread.js";
import { load, save } from "./storage.js";
import { drawTable, fitDecision } from "./table.js";
import { createTouch } from "./touch.js";
import { readWays } from "./ways.js";

const SPEEDS = [["慢", 1000], ["普通", 500], ["快", 150], ["立即", 0]];
const LOOKS = [["2d", "2D"], ["3d", "3D"]];
// The part of its time in which the computer moves things, and the most milliseconds for that.
const MOVING = 0.6;
const LONGEST_MOVE = 420;

const app = document.getElementById("app");
const announcer = h("p", { class: "announcer", role: "status" });
const motion = createMotion();

const pause = (time) => new Promise((resolve) => setTimeout(resolve, time));

// The touches of the player go to the game that is on the table.
let game = null;
const touch = createTouch({
  app,
  motion,
  act: (...values) => game.act(...values),
  takeBack: (...values) => game.takeBack(...values),
  openPile: (key) => game.openPile(key),
  closeSpread: () => game.closeSpread(),
  openLog: () => game.openLog(),
  skip: () => game.skip(),
  switchLook: () => game.switchLook(),
  turned: fitWhenStill,
});
addEventListener("resize", fitWhenStill);

// The decision keeps off the piles, so it is fitted again when they have come to rest elsewhere.
async function fitWhenStill() {
  const table = app.querySelector(".table");
  if (!table) return;
  await Promise.allSettled(table.querySelector(".plane").getAnimations().map(({ finished }) => finished));
  if (table.isConnected) fitDecision(table);
}

function readSeed() {
  const text = new URLSearchParams(location.search).get("seed");
  return text !== null && /^\d{1,9}$/.test(text) ? Number(text) : undefined;
}

function openSetup(engine) {
  touch.stop();
  motion.finish();
  const unfinished = Session.hasSaved();
  const saved = unfinished ? Session.resume(engine) : null;
  const resume = saved && (() => play(engine, saved));
  const start = (setup) => {
    const session = new Session(engine, setup);
    session.store();
    play(engine, session);
  };
  app.replaceChildren(drawSetup({ engine, start, resume, outdated: unfinished && !saved, seed: readSeed() }));
  scrollTo(0, 0);
}

function play(engine, session) {
  const names = seatNames(engine, session.view);
  let speed = load("speed") ?? 1;
  let look = load("look") === "3d" ? "3d" : "2d";
  let hurrying = false;
  let left = false;
  let shown = null;  // what the table on the screen shows
  let drawings = 0;
  let rests = new Map();  // where the cards lie that a hand has put down in the middle, by spot
  let opened = null;  // the pile that the player looks through
  let closed = false;  // whether the cards of the decision were put aside

  const leave = () => {
    left = true;
    openSetup(engine);
  };
  const again = () => {
    left = true;
    const next = new Session(engine, { ...session.setup, seed: newSeed() });
    next.store();
    play(engine, next);
  };
  const askToLeave = () => {
    if (session.view.over) {
      leave();
      return;
    }
    const dialog = openDialog("回到選角？", h("p", {}, "這一局會保留在這台裝置上，下次可以繼續。"),
      h("div", { class: "dialog-answers" },
        h("button", { type: "button", onclick: () => dialog.close() }, "繼續打"),
        h("button", { type: "button", class: "primary", onclick: () => { dialog.close(); leave(); } }, "回到選角")));
  };
  const openLog = () => showLog(session.events, names);

  // The table stays as it is, so that the player sees it tilt.
  const switchLook = () => {
    look = look === "3d" ? "2d" : "3d";
    save("look", look);
    touch.clear();
    app.querySelector(".table").classList.replace(look === "3d" ? "view-2d" : "view-3d", `view-${look}`);
    for (const button of app.querySelectorAll(".looks button")) button.setAttribute("aria-pressed", String(button.value === look));
    fitWhenStill();
  };

  const drawSpeed = () => h("label", { class: "speed" }, h("span", {}, "電腦速度"),
    h("select", { "aria-label": "電腦速度", onchange: (event) => save("speed", (speed = Number(event.target.value))) },
      SPEEDS.map(([name], index) => h("option", { value: index, selected: index === speed }, name))));

  const drawPages = (close = () => {}) => [
    [["紀錄", openLog, "log-page"], session.view.relics && ["遺跡", () => showRelics(engine, session.view)], ["規則", showRules]].filter(Boolean)
      .map(([name, open, kind]) => h("button", { class: `quiet ${kind ?? ""}`, type: "button", onclick: () => { close(); open(); } }, name)),
    drawSpeed(),
    h("button", { class: "quiet", type: "button", onclick: () => { close(); askToLeave(); } }, "離開"),
  ];
  const openMenu = () => {
    const dialog = openDialog("選單", h("div", { class: "menu-page" }, drawPages(() => dialog.close())));
  };

  const drawBar = () => h("header", { class: "bar" },
    h("strong", { class: "bar-title" }, session.view.turn > 0 ? `第 ${session.view.turn} 回合` : "開局"),
    h("div", { class: "looks", role: "group", "aria-label": "牌桌" }, LOOKS.map(([value, name]) => h("button",
      { type: "button", value, "aria-pressed": String(value === look), onclick: () => value !== look && switchLook() }, name))),
    h("div", { class: "bar-pages" }, drawPages()),
    h("button", { class: "quiet bar-menu", type: "button", onclick: openMenu }, "選單"));

  const drawResult = () => {
    const { view } = session;
    const won = view.winner === view.players[ME].team;
    return h("div", { class: `result ${won ? "won" : "lost"}` },
      h("h2", {}, won ? "你贏了" : "你輸了"),
      h("p", {}, `一共打了 ${view.turn} 回合。`),
      h("button", { class: "primary", type: "button", onclick: again }, "同樣的角色再打一局"),
      h("button", { type: "button", onclick: leave }, "回到選角"),
      h("button", { class: "link", type: "button", onclick: openLog }, "看整局紀錄"));
  };

  // Cards that a hand has put down stay there until they leave the middle.
  function keepRests(table, now, { moves, stay }, held) {
    const kept = new Map();
    const inMiddle = (spot) => spot === "laid" || spot.startsWith(`play:${ME}:`);
    for (const move of [...stay, ...moves]) {
      if (!inMiddle(move.to)) continue;
      const joins = now.staged > 1;  // it goes to the cards that were laid down before it
      const rest = held?.rest && !joins && moves.includes(move) && isCarried(held, move) ? held.rest : rests.get(move.from);
      if (rest) kept.set(move.to, rest);
    }
    // Cards that lay side by side for an action keep their places when it is carried out.
    const { play } = shown.view.players[ME];
    if (shown.staged > 1 && now.staged === 0 && rests.has(`play:${ME}:${play.length - shown.staged}`)) {
      for (const { from, to } of stay) if (inMiddle(to) && Number(from.split(":")[2]) >= play.length - shown.staged) kept.set(to, motion.restOf(table, from));
    }
    rests = kept;
  }

  // Shows the table as it is now. What has been moved goes there from its old place, or from
  // the hand that held it. With `time` that is how it happens: the table changes when things
  // have arrived.
  async function draw({ byKeyboard = false, held = null, time = 0 } = {}) {
    const drawing = ++drawings;
    motion.finish();
    app.querySelector(".coming")?.remove();
    const last = shown && app.querySelector(".table");
    const { view } = session;
    const now = { view, staged: session.staged, laid: session.laid };
    const moved = last ? movesBetween(shown, now) : null;
    if (moved) keepRests(last, now, moved, held);

    const scrolled = app.querySelector(".spread-cards")?.scrollLeft;
    const context = { engine, session, names, before: shown?.view, look, rests, ...now, ...readWays(engine, view) };
    context.spread = opened ? pileSpread(context, opened) : closed ? null : decisionSpread(context);
    context.bar = drawBar();
    context.result = view.over ? drawResult() : null;
    const table = drawTable(context);
    touch.applyCamera(table.querySelector(".view"));
    if (last) app.append(table);
    else app.replaceChildren(table);
    fitDecision(table);
    if (scrolled) table.querySelector(".spread-cards")?.scrollTo(scrolled, 0);
    const journal = table.querySelector(".journal .log");
    journal.scrollTop = journal.scrollHeight;

    if (last) {
      table.classList.add("coming");
      const { arrived, close } = motion.travel(last, table, moved, { held, cards: engine.cards, ...(time > 0 && { time }) });
      if (time > 0) {
        await arrived;
        while (touch.holding && !left) await pause(20);
        if (left || drawing !== drawings) return;
      }
      last.remove();
      table.classList.remove("coming");
      close();
    }
    shown = now;
    announcer.textContent = table.querySelector(view.over ? ".result h2" : ".prompt").textContent;
    touch.refresh(context, byKeyboard && !document.querySelector("dialog"));
  }

  game = {
    openLog,
    switchLook,
    openPile(key) {
      opened = opened === key ? null : key;
      closed = opened === null;
      draw();
    },
    closeSpread() {
      if (!app.querySelector(".spread")) return;
      opened = null;
      closed = true;
      draw();
    },
    skip() {
      hurrying = true;
      motion.finish();
    },
    act(path, byKeyboard, held) {
      opened = null;
      closed = false;
      session.choose(path);
      run(byKeyboard, held);
    },
    takeBack(byKeyboard, held) {
      session.takeBack();
      draw({ byKeyboard, held });
    },
  };

  // Lets the computer play until the player has to decide or the game ends. Without time for
  // its moves only the end of them is shown.
  async function run(byKeyboard, held) {
    hurrying = false;
    const playing = () => !left && !session.view.over && !session.waitsForMe;
    const paceOf = () => (hurrying ? 0 : SPEEDS[speed][1]);
    let drawn = !playing() || paceOf() > 0;
    if (drawn) draw({ byKeyboard, held });
    while (playing()) {
      const time = paceOf();
      const moving = Math.min(time * MOVING, LONGEST_MOVE);
      if (time > 0) {
        for (const end = Date.now() + time - moving; touch.holding || (Date.now() < end && !hurrying);) await pause(20);
        if (left) return;
      }
      session.playComputer();
      drawn = paceOf() > 0;
      if (drawn) await draw({ byKeyboard: byKeyboard && session.waitsForMe, time: moving });
    }
    if (!left && !drawn) draw({ byKeyboard, held });
  }

  run();
}

try {
  document.body.append(announcer);
  openSetup(await loadEngine());
} catch (error) {
  console.error(error);
  fill(app, h("p", { class: "loading" }, "遊戲沒有載入成功，請重新整理頁面。"));
}
