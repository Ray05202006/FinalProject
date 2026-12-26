import { fill, h, openDialog } from "./dom.js";
import { loadEngine } from "./engine.js";
import { seatNames } from "./names.js";
import { showLog, showRelics, showRules } from "./pages.js";
import { ME, newSeed, Session } from "./session.js";
import { drawSetup } from "./setup.js";
import { decisionSpread, pileSpread } from "./spread.js";
import { load, save } from "./storage.js";
import { drawTable } from "./table.js";
import { createTouch } from "./touch.js";
import { readWays } from "./ways.js";

const SPEEDS = [["慢", 1000], ["普通", 500], ["快", 150], ["立即", 0]];
const LOOKS = [["2d", "2D"], ["3d", "3D"]];

const app = document.getElementById("app");
const announcer = h("p", { class: "announcer", role: "status" });
const still = matchMedia("(prefers-reduced-motion: reduce)");

const pause = (time) => new Promise((resolve) => setTimeout(resolve, time));

// The touches of the player go to the game that is on the table.
let game = null;
const touch = createTouch({
  app,
  act: (...values) => game.act(...values),
  takeBack: (byKeyboard) => game.takeBack(byKeyboard),
  openPile: (key) => game.openPile(key),
  closeSpread: () => game.closeSpread(),
  openLog: () => game.openLog(),
  skip: () => game.skip(),
  switchLook: () => game.switchLook(),
});

function readSeed() {
  const text = new URLSearchParams(location.search).get("seed");
  return text !== null && /^\d{1,9}$/.test(text) ? Number(text) : undefined;
}

function openSetup(engine) {
  touch.stop();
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

// A piece slides from the cell where it stood before.
function slidePieces(table, before, view) {
  if (!before || still.matches) return;
  const cell = ({ lane, cell: at }) => table.querySelector(`[data-key="cell:${lane}:${at}"]`);
  view.players.forEach((player, pid) => {
    const old = before.players[pid];
    if (player.life === 0 || (old.lane === player.lane && old.cell === player.cell)) return;
    const [from, to] = [cell(old), cell(player)];
    const y = from.offsetTop + from.parentElement.offsetTop - to.offsetTop - to.parentElement.offsetTop;
    table.querySelector(`[data-key="piece:${pid}"]`)?.animate(
      [{ translate: `${from.offsetLeft - to.offsetLeft}px ${y}px` }, { translate: "0 0" }], { duration: 320, easing: "ease-out" });
  });
}

function play(engine, session) {
  const names = seatNames(engine, session.view);
  let speed = load("speed") ?? 1;
  let look = load("look") === "3d" ? "3d" : "2d";
  let hurrying = false;
  let left = false;
  let before = null;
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

  function draw(byKeyboard = false) {
    const { view } = session;
    const scrolled = app.querySelector(".spread-cards")?.scrollLeft;
    const context = { engine, session, view, names, before, look, ...readWays(engine, view), staged: session.staged, laid: session.laid };
    context.spread = opened ? pileSpread(context, opened) : closed ? null : decisionSpread(context);
    context.bar = drawBar();
    context.result = view.over ? drawResult() : null;
    const table = drawTable(context);
    app.replaceChildren(table);
    if (scrolled) app.querySelector(".spread-cards")?.scrollTo(scrolled, 0);
    const journal = table.querySelector(".journal .log");
    journal.scrollTop = journal.scrollHeight;
    slidePieces(table, before, view);
    before = view;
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
    },
    act(path, byKeyboard) {
      opened = null;
      closed = false;
      session.choose(path);
      run(byKeyboard);
    },
    takeBack(byKeyboard) {
      session.takeBack();
      draw(byKeyboard);
    },
  };

  // Lets the computer play until the player has to decide or the game ends.
  async function run(byKeyboard) {
    hurrying = false;
    while (!left && !session.view.over && !session.waitsForMe) {
      const time = hurrying ? 0 : SPEEDS[speed][1];
      if (time > 0) {
        draw();
        for (const end = Date.now() + time; touch.holding || (Date.now() < end && !hurrying);) await pause(20);
        if (left) return;
      }
      session.playComputer();
    }
    if (!left) draw(byKeyboard);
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
