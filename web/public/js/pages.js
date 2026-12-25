import { cardList, CUSTOM_RELIC, cardText, cardType, typeIcon } from "./cards.js";
import { h, openDialog } from "./dom.js";
import { ME } from "./session.js";
import { isHeading, readEvent } from "./names.js";

const RULES = [
  ["目標", "把對手的生命降到 0。生命第一次降到必殺閥值或更低時，可以拿一張必殺牌到手上。"],
  ["開局", "先手抽 4 張牌，其他人抽 6 張。每個人可以把整手牌洗回牌庫重抽一次，重抽到的一定要留下。"],
  ["回合", "回合開始時防禦歸零。接著可以用任意順序做任意次行動。結束回合時能量歸零，棄掉手牌，抽 6 張新的手牌。"],
  ["攻擊、防禦、移動", "打出同類的基本牌，等級總和就是效果的強度，並得到同樣多的能量。通用牌可以當成任何一種，等級 1。移動可以越過對手，但不能停在同一格。"],
  ["技能", "打出一張技能牌，再搭配一張同類的基本牌。技能文字裡的 O 就是那張基本牌的等級，⬖ 是花費的覺醒 TOKEN 數量。"],
  ["可以和至多", "牌上寫「可以」的效果會先問你要不要用，寫「至多」的由你決定數量，也能選 0。用了不會有作用時就不會問。"],
  ["射程", "攻擊的射程是 1 格。對手不在射程內時，不能攻擊，也不能使用寫了射程的技能和必殺，所以選單裡不會出現。射程寫著 O 的技能，只能搭配等級夠高的基本牌。沒有寫射程的牌不受這個限制。"],
  ["傷害和失去生命", "傷害先扣防禦，再扣生命。「失去生命」直接扣生命。受傷的一方要等整張牌的效果都做完，才能用自己的能力回應。"],
  ["購買", "用能量從供應牌庫買牌，買來的牌進入棄牌堆，牌庫抽完時才會洗回來。基本牌每種每級在一對一時共 12 張，2v2 時共 18 張。技能牌庫裡藏有蛻變牌，翻到時就會解鎖，並持續有效。"],
  ["中毒牌和火柴", "中毒牌每次進入你的棄牌堆，都會讓你失去 0、1 或 2 點生命（等級 1、2、3），回合結束棄掉手牌時也算。火柴可以當作通用牌打出，也能代替通用牌棄掉，但是不會得到能量，也不能從遊戲中移除。"],
  ["2v2", "你和電腦隊友對抗兩個電腦對手，兩條軌道各有一對對手。打不到另一條軌道的對手，也看不到隊友的手牌。棄一張移動牌、通用牌或火柴可以和隊友交換軌道。"],
  ["遺跡模式", "每一格有一張遺跡牌。每回合一次，棄一張技能牌來觸發你那一格的遺跡，技能牌的等級就是效果裡的 X。"],
];

export function showRules() {
  openDialog("怎麼玩", h("dl", { class: "rules" }, RULES.map(([name, text]) => [h("dt", {}, name), h("dd", {}, text)])));
}

export function showCharacter(engine, character) {
  const { name, life, defense, gate } = engine.characters[character];
  const own = engine.cards.map((card, id) => ({ ...card, id })).filter((card) => card.owner === character);
  const kinds = [...new Set(own.map((card) => card.type))];
  openDialog(name,
    h("p", { class: "muted" }, `生命 ${life}　防禦上限 ${defense}　必殺閥值 ${gate}`),
    kinds.map((type) => {
      const cards = own.filter((card) => card.type === type);
      return h("section", {}, h("h3", {}, cardType(cards[0]).label), cardList(engine.cards, cards.map((card) => card.id).reverse()));
    }));
}

export function showPiles(engine, view, names, pid) {
  const player = view.players[pid];
  const { cards } = engine;
  const section = (title, pile) => h("section", {}, h("h3", {}, `${title}（${pile.length}）`), cardList(cards, pile));
  openDialog(`${names[pid].name}的牌`,
    section("蛻變牌", player.metamorphosis),
    player.lasting.length > 0 && section("持續中的效果", player.lasting),
    player.play.length > 0 && section("這回合打出的牌", player.play),
    section("棄牌堆", player.discard),
    pid === ME && player.ultimates.length > 0 && section(player.ultimateTaken ? "沒有選的必殺牌" : "必殺牌，生命降到閥值時選一張", player.ultimates));
}

export function showRelics(engine, view) {
  const custom = view.relics.some((id) => engine.cards[id].type === CUSTOM_RELIC);
  openDialog("場上的遺跡",
    custom && h("p", { class: "muted relic-note" }, "標明「自訂」的遺跡是我們自己設計的，不是原版的牌，場地上用星號表示。"),
    h("ol", { class: "card-list" }, view.relics.map((id, cell) => {
    const card = engine.cards[id];
    return h("li", { class: "card-row" }, h("span", { class: "cell-number" }, cell + 1),
      h("div", {}, h("strong", {}, card.name || "空"), h("p", {}, id ? cardText(card) : "回合結束時補上")));
  })));
}

export function marketView(engine, view) {
  const stand = ({ card, left, cost, supply, name }, title = name) => {
    const top = engine.cards[card || Math.max(supply, 0)];
    return h("li", { class: "stand", title: cardText(top) },
      typeIcon(top), h("span", {}, h("strong", {}, left > 0 ? top.name : title), supply < 0 && h("small", {}, cardText(top))),
      h("span", { class: "left" }, `剩 ${left}`), h("span", { class: "cost", "aria-label": `${cost} 能量` }, left > 0 ? cost : "–"));
  };
  const mine = [...view.players[ME].skills].reverse();
  return [
    h("h3", {}, "你的技能牌庫"), h("ul", { class: "stands skills" }, mine.map((supply) => stand(supply))),
    h("h3", {}, "基本牌庫"), h("ul", { class: "stands" }, view.basics.map((supply) => stand(supply))),
  ];
}

export function showMarket(engine, view) {
  openDialog("供應牌庫", h("div", { class: "market" }, marketView(engine, view)));
}

export function eventList(events, names) {
  return events.map((text) => h("li", { class: isHeading(text) && "heading" }, readEvent(names, text)));
}

export function showLog(events, names) {
  const dialog = openDialog("對局紀錄", h("ol", { class: "log" }, eventList(events, names)));
  const page = dialog.querySelector(".dialog-content");
  page.scrollTop = page.scrollHeight;
}
