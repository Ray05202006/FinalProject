import { cardFace, cardLabel, cardText } from "./cards.js";
import { h, icon } from "./dom.js";
import { readEvent } from "./names.js";
import { ME } from "./session.js";
import { drawOutcome, readCache, readInstinct } from "./table.js";

// What a thing on the table is, large enough to read, together with everything that can be
// done with it now.

function cardOf({ view, engine, spread }, key) {
  const [kind, a, b] = key.split(":");
  const me = view.players[ME];
  const id = {
    hand: () => me.hand[a],
    play: () => view.players[a].play[b],
    subject: () => view.decision.subject,
    about: () => view.decision.subject || view.use.card,
    relic: () => view.relics[a],
    cache: () => me.caches[a].card || me.metamorphosis[me.caches[a].meta],
    instinct: () => me.metamorphosis[me.instinct.meta],
    played: () => (view.decision?.state === "PAY_BASIC" ? view.decision.subject : view.players[view.turnPlayer].play.at(-1)),
  }[kind]?.();
  if (id !== undefined) return engine.cards[id];
  return spread?.items.find((item) => item.key === key)?.card;
}

function supplyOf({ view }, key) {
  const [kind, a, b] = key.split(":");
  if (kind === "foeskill") return view.players[a].skills.find(({ supply }) => supply === Number(b));
  if (kind !== "supply") return null;
  return (a > 0 ? view.basics : view.players[ME].skills).find(({ supply }) => supply === Number(a));
}

const PILES = { discard: "棄牌堆", meta: "蛻變牌", ultimate: "必殺牌", cache: "板載緩存" };

// { title, label, text, note, card } or null when there is nothing to say about it.
export function describe(context, key) {
  const { engine, view, names } = context;
  const [kind, a] = key.split(":");
  const supply = supplyOf(context, key);
  if (supply) {
    const card = engine.cards[supply.card || Math.max(supply.supply, 0)];
    if (supply.left === 0) return { title: supply.name, label: "供應牌庫", text: "已經沒有牌了" };
    return { title: card.name, label: `${cardLabel(card)}　費用 ${supply.cost}　剩 ${supply.left} 張`, text: cardText(card), card };
  }
  const card = cardOf(context, key);
  if (kind === "cache") {
    const stored = view.players[ME].caches[a].card > 0;
    return { title: card.name, label: `${cardLabel(card)}${stored ? "　存在板載緩存裡" : ""}`, text: cardText(card), note: readCache(context, a).note, card };
  }
  if (kind === "instinct") return { title: card.name, label: cardLabel(card), text: cardText(card), note: readInstinct(context).note, card };
  if (card) return { title: card.name || "空的遺跡", label: cardLabel(card), text: card.name ? cardText(card) : "回合結束時補上", card: card.name ? card : null };
  if (kind === "seat" || kind === "piece") {
    const player = view.players[a];
    return { title: names[a].name, label: names[a].role, person: player.character,
      text: [`生命 ${player.life}/${player.maxLife}，防禦 ${player.defense}/${player.maxDefense}，能量 ${player.energy}。`,
        player.ultimateTaken ? "已經拿過必殺牌。" : `生命降到 ${player.gate} 時可以拿一張必殺牌。`, readEvent(names, player.status),
        player.lasting.length > 0 ? `持續中：${player.lasting.map((id) => engine.cards[id].name).join("、")}。` : ""].filter(Boolean).join(" ") };
  }
  if (kind === "pile") {
    const pid = key.split(":")[2];
    if (a !== "deck") return { title: PILES[a], label: "", text: "碰一下就攤開來看。" };
    return { title: `${pid === "0" ? "你" : names[pid].name}的牌庫`, label: `${view.players[pid].deckSize} 張`, text: "蓋著的牌，看不到內容和順序。抽完時會把棄牌堆洗回來。" };
  }
  if (kind === "cell") return { title: `第 ${Number(key.split(":")[2]) + 1} 格`, label: "", text: "" };
  return null;
}

export function drawLoupe(context, about, ways, passive) {
  const { names } = context;
  return h("div", { class: `loupe ${passive ? "passive" : ""} ${about.card || about.person !== undefined ? "" : "bare"}`, role: "group", "aria-label": about.title },
    about.card && cardFace(about.card, { "aria-hidden": "true" }),
    about.person !== undefined && h("div", { class: "person" }, icon(`character-${about.person}`)),
    h("div", { class: "loupe-words" },
      h("h3", {}, about.title), about.label && h("p", { class: "label" }, about.label), about.text && h("p", {}, about.text), about.note && h("p", { class: "note" }, about.note)),
    ways.length > 0 && h("div", { class: "chips" }, ways.map((way, index) => h("button", { type: "button", class: `chip ${way.quiet ? "quiet-chip" : ""}`,
      "data-chip": index, "data-path": way.path.join("/") },
    h("strong", {}, way.title), drawOutcome(names, way), !passive && index < 9 && h("kbd", {}, index + 1)))));
}
