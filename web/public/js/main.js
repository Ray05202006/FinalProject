import { h, openDialog } from "./dom.js";
import { loadEngine } from "./engine.js";
import { seatNames } from "./names.js";
import { showLog, showMarket, showRelics, showRules } from "./pages.js";
import { ME, newSeed, Session } from "./session.js";
import { drawSetup } from "./setup.js";
import { load, save } from "./storage.js";
import { drawTable } from "./table.js";

const SPEEDS = [["慢", 1000], ["普通", 500], ["快", 150], ["立即", 0]];

const app = document.getElementById("app");
const announcer = h("p", { class: "announcer", role: "status" });

const SCROLLING = [".scene", ".hand", ".table > .market"];

const pause = (time) => new Promise((resolve) => setTimeout(resolve, time));

// While a button is being pressed the page must not replace it.
let pressing = false;
document.addEventListener("pointerdown", () => { pressing = true; }, true);
for (const type of ["pointerup", "pointercancel"]) document.addEventListener(type, () => setTimeout(() => { pressing = false; }), true);

function readSeed() {
  const text = new URLSearchParams(location.search).get("seed");
  return text !== null && /^\d{1,9}$/.test(text) ? Number(text) : undefined;
}

function openSetup(engine) {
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
  let hurrying = false;
  let left = false;
  let before = null;
  let byKeyboard = false;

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
      h("div", { class: "answers" },
        h("button", { type: "button", onclick: () => dialog.close() }, "繼續打"),
        h("button", { type: "button", class: "primary", onclick: () => { dialog.close(); leave(); } }, "回到選角")));
  };

  const drawBar = () => {
    const { view } = session;
    return h("header", { class: "bar" },
      h("strong", { class: "bar-title" }, view.turn > 0 ? `第 ${view.turn} 回合` : "開局"),
      h("button", { class: "quiet only-narrow", type: "button", onclick: () => showMarket(engine, view) }, "供應"),
      h("button", { class: "quiet only-narrow", type: "button", onclick: () => showLog(session.events, names) }, "紀錄"),
      view.relics && h("button", { class: "quiet", type: "button", onclick: () => showRelics(engine, view) }, "遺跡"),
      h("button", { class: "quiet", type: "button", onclick: showRules }, "規則"),
      h("label", { class: "speed" }, h("span", {}, "電腦速度"),
        h("select", { "aria-label": "電腦速度", onchange: (event) => save("speed", (speed = Number(event.target.value))) },
          SPEEDS.map(([name], index) => h("option", { value: index, selected: index === speed }, name)))),
      h("button", { class: "quiet", type: "button", onclick: askToLeave }, "離開"));
  };

  const drawResult = () => {
    const { view } = session;
    const won = view.winner === view.players[ME].team;
    return h("div", { class: `result ${won ? "won" : "lost"}` },
      h("h2", {}, won ? "你贏了" : "你輸了"),
      h("p", {}, `一共打了 ${view.turn} 回合。`),
      h("button", { class: "primary", type: "button", onclick: again }, "同樣的角色再打一局"),
      h("button", { type: "button", onclick: leave }, "回到選角"),
      h("button", { class: "link", type: "button", onclick: () => showLog(session.events, names) }, "看整局紀錄"));
  };

  function draw() {
    const { view } = session;
    const scrolled = SCROLLING.map((part) => app.querySelector(part)).map((part) => part && [part.scrollLeft, part.scrollTop]);
    const table = drawTable({ engine, session, names, before, act, skip, bar: drawBar(), result: view.over ? drawResult() : null });
    app.replaceChildren(table);
    SCROLLING.forEach((part, index) => scrolled[index] && app.querySelector(part).scrollTo(...scrolled[index]));
    const journal = table.querySelector(".journal .log");
    journal.scrollTop = journal.scrollHeight;
    before = view;
    announcer.textContent = view.over ? table.querySelector(".result h2").textContent : view.decision ? table.querySelector(".prompt").textContent : "";
    if (byKeyboard && !document.querySelector("dialog")) table.querySelector(".dock button.option, .result button")?.focus({ preventScroll: true });
  }

  function act(value, event) {
    byKeyboard = event.detail === 0;
    session.choose(value);
    run();
  }

  function skip() {
    hurrying = true;
  }

  // Lets the computer play until the player has to decide or the game ends.
  async function run() {
    hurrying = false;
    while (!left && !session.view.over && !session.waitsForMe) {
      const time = hurrying ? 0 : SPEEDS[speed][1];
      if (time > 0) {
        draw();
        for (const end = Date.now() + time; pressing || (Date.now() < end && !hurrying);) await pause(20);
        if (left) return;
      }
      session.playComputer();
    }
    if (!left) draw();
  }

  run();
}

// The digits choose from the list while the player has to decide.
document.addEventListener("keydown", (event) => {
  if (event.ctrlKey || event.metaKey || event.altKey || document.querySelector("dialog") || event.target.closest?.("select")) return;
  if (/^[1-9]$/.test(event.key)) app.querySelectorAll(".dock button.option")[event.key - 1]?.click();
});

try {
  document.body.append(announcer);
  openSetup(await loadEngine());
} catch (error) {
  console.error(error);
  app.replaceChildren(h("p", { class: "loading" }, "遊戲沒有載入成功，請重新整理頁面。"));
}
