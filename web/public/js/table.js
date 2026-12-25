import { cardFace, CUSTOM_RELIC, relicMark, showCard, ULTIMATE } from "./cards.js";
import { CHARACTERS } from "./characters.js";
import { h, icon } from "./dom.js";
import { readEvent } from "./names.js";
import { boardTargets, PLAYS_ULTIMATE, readEffects, readOptions } from "./options.js";
import { eventList, marketView, showLog, showPiles, showRelics } from "./pages.js";
import { ME } from "./session.js";

const NEWS_ROWS = 3;

// Draws the whole table from what the engine shows the player. `before` is the
// view drawn last, so that changes can be pointed out.
export function drawTable({ engine, session, names, before, act, skip, bar, result }) {
  const { view } = session;
  const legal = new Set(view.decision?.options.map((option) => option.value));
  const context = { engine, session, view, names, before, act, skip, legal };
  const others = view.players.map((_, pid) => pid).filter((pid) => pid !== ME);
  const relevant = others.sort((a, b) => names[a].side.localeCompare(names[b].side) * -1);
  return h("div", { class: `table players-${view.players.length}` },
    bar,
    h("div", { class: "scene" },
      h("div", { class: "seats others" }, relevant.map((pid) => drawSeat(context, pid))),
      drawBoard(context),
      h("div", { class: "seats" }, drawSeat(context, ME)),
      drawHand(context)),
    h("section", { class: "market", "aria-label": "供應牌庫" }, marketView(engine, view)),
    h("section", { class: "dock", "aria-label": "你的選擇" }, result ?? (view.decision ? drawDecision(context) : drawWaiting(context))),
    h("section", { class: "journal", "aria-label": "對局紀錄" },
      h("h3", {}, "對局紀錄"), h("ol", { class: "log" }, eventList(session.events, names))));
}

// ---------------------------------------------------------------- players

function changed(context, pid, key) {
  const old = context.before?.players[pid];
  const difference = old ? context.view.players[pid][key] - old[key] : 0;
  if (difference === 0) return null;
  return h("span", { class: `change ${difference < 0 ? "down" : "up"}` }, difference < 0 ? `−${-difference}` : `+${difference}`);
}

function drawSeat(context, pid) {
  const { engine, view, names } = context;
  const player = view.players[pid];
  const { name, side, role } = names[pid];
  const { color } = CHARACTERS[player.character];
  const active = !view.over && view.turn > 0 && view.turnPlayer === pid;
  const open = () => showPiles(engine, view, names, pid);
  const gate = !player.ultimateTaken && player.life > 0;
  return h("article", { class: `seat ${side} ${active ? "active" : ""} ${player.life === 0 ? "defeated" : ""}`, vars: { own: color } },
    h("div", { class: "portrait" }, icon(`character-${player.character}`)),
    h("header", {}, h("strong", {}, name), h("span", { class: "role" }, role), active && h("span", { class: "turn" }, "回合中")),
    h("div", { class: "life" },
      icon("life", "生命"),
      h("div", { class: "meter" },
        h("i", { vars: { part: player.life / player.maxLife } }),
        gate && h("b", { vars: { part: player.gate / player.maxLife }, title: `必殺閥值 ${player.gate}` })),
      h("span", { class: "number" }, h("strong", {}, player.life), `/${player.maxLife}`, changed(context, pid, "life"))),
    h("div", { class: "numbers" },
      h("span", { class: "defense" }, icon("defense", "防禦"), h("strong", {}, player.defense), `/${player.maxDefense}`, changed(context, pid, "defense")),
      h("span", { class: "energy" }, icon("energy", "能量"), h("strong", {}, player.energy), changed(context, pid, "energy")),
      pid !== ME && h("span", { class: "plain" }, "手牌 ", h("strong", {}, player.handSize)),
      h("span", { class: "plain deck" }, "牌庫 ", h("strong", {}, player.deckSize)),
      h("button", { class: "link", type: "button", onclick: open }, `棄牌 ${player.discard.length}`),
      player.metamorphosis.length > 0 && h("button", { class: "link", type: "button", onclick: open }, `蛻變 ${player.metamorphosis.length}`)),
    (player.status || player.lasting.length > 0) && h("p", { class: "status" }, readEvent(names, player.status),
      player.lasting.length > 0 && h("span", {}, "持續：", player.lasting.map((id) => engine.cards[id].name).join("、"))));
}

function drawHand(context) {
  const { engine, view, act, legal } = context;
  const { hand } = view.players[ME];
  const choosing = ["CARD", "BASIC"].includes(view.decision?.choice);
  return h("section", { class: "hand", "aria-label": "手牌" },
    hand.length === 0 && h("p", { class: "muted" }, "沒有手牌"),
    hand.map((id, index) => {
      const usable = choosing && legal.has(index + 1);
      return cardFace(engine.cards[id], {
        class: usable ? "usable" : choosing ? "unusable" : "",
        onclick: (event) => (usable ? act(index + 1, event) : showCard(engine.cards[id])),
      });
    }));
}

// ---------------------------------------------------------------- the board

function drawBoard(context) {
  const { engine, view, names, act } = context;
  const lanes = view.players.length > 2 ? [0, 1] : [0];
  const targets = boardTargets(view);
  const me = view.players[ME];
  const numbers = Array.from({ length: view.cells }, (_, cell) => h("span", { class: "cell-number" }, cell + 1));

  const cellOf = (lane, cell) => {
    const key = `${lane} ${cell}`;
    const target = targets.has(key);
    const people = view.players.map((player, pid) => ({ player, pid }))
      .filter(({ player }) => player.life > 0 && player.lane === lane && player.cell === cell);
    const tentacles = view.players.flatMap((player) => (player.lane === lane && player.life > 0 ? player.tentacles : []))
      .filter((at) => at === cell).length;
    return h(target ? "button" : "div",
      { class: `cell ${target ? "target" : ""}`, type: target && "button", onclick: target && ((event) => act(targets.get(key), event)),
        "aria-label": target && `選擇第 ${cell + 1} 格` },
      tentacles > 0 && h("span", { class: "tentacle", title: "觸手" }, icon("character-6", "觸手"), tentacles > 1 && tentacles),
      people.map(({ player, pid }) => h("span", { class: `piece ${names[pid].side}`, vars: { own: CHARACTERS[player.character].color } },
        icon(`character-${player.character}`, names[pid].short))));
  };
  const laneRow = (lane) => h("div", { class: `lane ${lanes.length > 1 && me.lane === lane ? "own" : ""}` },
    Array.from({ length: view.cells }, (_, cell) => cellOf(lane, cell)));
  const relicRow = view.relics && h("div", { class: "relics" }, view.relics.map((id, cell) => {
    const card = engine.cards[id];
    return h("button", { class: `relic ${me.cell === cell ? "here" : ""}`, type: "button", title: card.name && `${card.name}：${card.text}`,
      onclick: () => showRelics(engine, view) },
      relicMark(card) || "–", card.type === CUSTOM_RELIC && h("sup", {}, "*"));
  }));

  const foe = view.players.find((player) => player.team !== me.team && player.lane === me.lane && player.life > 0);
  return h("section", { class: "stage", "aria-label": "場地", vars: { cells: view.cells } },
    h("div", { class: "cell-numbers" }, numbers),
    laneRow(0), relicRow, lanes.length > 1 && laneRow(1),
    h("p", { class: "distance" }, view.over ? "對戰結束" : me.life === 0 ? "你已被擊敗，隊友繼續作戰"
      : foe ? `你和${view.players.length > 2 ? "同軌道的" : ""}對手相距 ${Math.abs(foe.cell - me.cell)} 格` : "同軌道沒有對手"));
}

// ---------------------------------------------------------------- the decision

function drawNews({ session, names }) {
  const news = session.news;
  if (news.length === 0) return null;
  return h("div", { class: "news" },
    h("ol", { class: "log" }, eventList(news.slice(-NEWS_ROWS), names)),
    news.length > NEWS_ROWS && h("button", { class: "link", type: "button", onclick: () => showLog(session.events, names) }, `剛才共 ${news.length} 件事，看全部`));
}

function drawContext({ engine, session, view }) {
  const { decision, use, incoming } = view;
  if (["HOOD", "KI_GUARD"].includes(decision.state)) return h("p", { class: "context" }, `即將受到 ${incoming} 點傷害`);
  if (decision.state === "PLAY_BASIC" && decision.started) return h("p", { class: "context" }, `目前等級總和 ${use.o}，可以繼續加牌`);
  if (decision.subject) return drawCardText(engine.cards[decision.subject]);
  const playing = decision.choice !== "MENU" && use.card && use.player === view.actor
    && (use.running || session.action === PLAYS_ULTIMATE);
  return playing ? drawCardText(engine.cards[use.card], use.o) : null;
}

const PROGRESS = { REMOVE_BASIC: "最多還能移除", GAIN_BASIC: "還要拿", SWAP_BASIC: "最多還能棄" };

function drawDetails({ engine, view: { decision } }) {
  const words = decision.gained ? `剛拿到的牌：${engine.cards[decision.gained].name}`
    : PROGRESS[decision.state] && `${PROGRESS[decision.state]} ${decision.left} 張`;
  return words && h("p", { class: "context" }, h("strong", {}, words));
}

const drawCardText = (card, o) => h("p", { class: "context" }, h("strong", {}, card.name),
  `　${card.text}${o !== undefined && card.type < ULTIMATE ? `（O＝${o}）` : ""}`);

function drawOption(context, option, index) {
  const { names, act } = context;
  const effects = readEffects(names, option);
  return h("button", {
    class: `option ${option.layout} ${option.back ? "back" : ""} ${option.last ? "last" : ""}`,
    type: "button",
    "data-value": option.value,
    onclick: (event) => act(option.value, event),
  },
  h("span", { class: "option-title" }, h("strong", {}, option.title),
    option.count > 1 && h("span", { class: "count" }, `有 ${option.count} 張`),
    option.tag && h("small", {}, option.tag),
    index < 9 && h("kbd", {}, index + 1)),
  option.detail && h("span", { class: "option-detail" }, option.detail),
  option.ends && h("span", { class: `effect ${option.ends === "win" ? "me" : "foe"}` }, option.ends === "win" ? "這一步就會獲勝" : "這一步就會落敗"),
  effects.map(({ side, text }) => h("span", { class: `effect ${side}` }, text)),
  option.answered && h("span", { class: "option-detail" }, "接著由對手決定，結果可能再變"));
}

function drawDecision(context) {
  const { engine, view, names } = context;
  const { decision } = view;
  const options = readOptions(engine, view);
  const title = decision.choice === "MENU" ? "輪到你了" : decision.prompt;
  return [
    drawNews(context),
    h("h2", { class: "prompt" }, view.turn > 0 && view.turnPlayer !== ME && h("small", {}, `${names[view.turnPlayer].name}的回合，你要回應`), title),
    drawContext(context),
    drawDetails(context),
    h("div", { class: `options ${options.every((option) => option.layout !== "with-card") ? "short" : ""}` },
      options.map((option, index) => drawOption(context, option, index))),
  ];
}

function drawWaiting(context) {
  const { view, names, session } = context;
  return [
    h("h2", { class: "prompt waiting" }, `${names[view.actor].name}${view.turn === 0 ? "正在看起手牌" : view.actor === view.turnPlayer ? "行動中" : "回應中"}`),
    h("ol", { class: "log" }, eventList(session.news.slice(-6), names)),
    h("button", { class: "skip", type: "button", onclick: context.skip }, "直接跳到我的選擇"),
  ];
}
