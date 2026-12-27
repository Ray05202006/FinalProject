import { h, icon } from "./dom.js";

// In the order of enum tf_card_type.
const TYPES = [
  { icon: "general", label: "" },
  { icon: "attack", label: "攻擊" },
  { icon: "defense", label: "防禦" },
  { icon: "move", label: "移動" },
  { icon: "general", label: "通用" },
  { icon: "attack", label: "攻擊技能" },
  { icon: "defense", label: "防禦技能" },
  { icon: "move", label: "移動技能" },
  { icon: "ultimate", label: "必殺" },
  { icon: "metamorphosis", label: "蛻變" },
  { icon: "poison", label: "中毒" },
  { icon: "match", label: "火柴" },
  { icon: "relic", label: "遺跡" },
  { icon: "relic", label: "自訂遺跡" },
];

export const ULTIMATE = 8;
export const CUSTOM_RELIC = 13;

const BASIC_TEXTS = {
  1: "當作攻擊打出：傷害和能量都等於等級",
  2: "當作防禦打出：防禦和能量都等於等級",
  3: "當作移動打出：格數和能量都等於等級",
  4: "可以當作任何一種 LV1 基本牌",
};

export const cardType = (card) => TYPES[card.type];
export const isSkill = (card) => cardType(card).label.endsWith("技能");
export const cardText = (card) => card.text || BASIC_TEXTS[card.type] || "";

export function cardLabel(card) {
  const type = cardType(card).label;
  return card.level > 0 ? `${type} LV${card.level}` : type;
}

// Two characters that tell the relics on the board apart, in Chinese where the
// card has only a translation behind its English name.
export function relicMark(card) {
  const translation = /^[ -~]+（(.+)）/.exec(card.name);
  return (translation?.[1] ?? card.name).slice(0, 2);
}

export function typeIcon(card) {
  const mark = icon(cardType(card).icon);
  mark.classList.add(`kind-${cardType(card).icon}`);
  return mark;
}

// The front of a card. The corner tells the level and the kind, so that a card can be told in
// a fan, where the name goes down its left edge, one Chinese character below the other. Its
// text shows when it is picked up, see loupe.js.
export function cardFace(card, { fanned, ...properties } = {}) {
  const kind = cardType(card).icon;
  return h(properties.tag ?? "div", { "data-card": card.id, ...properties, tag: null, class: `card kind-${kind} ${fanned ? "fanned" : ""} ${properties.class ?? ""}` },
    h("span", { class: "card-corner" }, card.level > 0 && h("b", {}, card.level), icon(kind)),
    h("span", { class: "card-art" }, icon(card.owner >= 0 ? `character-${card.owner}` : kind)),
    h("strong", { class: "card-name" }, (fanned ? card.name.match(/[ -~]+|[^ -~]/g) : [card.name]).map((part) => h("span", {}, part))));
}

export const cardBack = (properties = {}) => h("div", { ...properties, class: `card back ${properties.class ?? ""}` });

export function cardRow(card, count = 1) {
  return h("li", { class: "card-row" },
    typeIcon(card),
    h("div", {},
      h("strong", {}, card.name, count > 1 && h("span", { class: "count" }, `×${count}`)),
      h("span", { class: "muted" }, cardLabel(card)),
      h("p", {}, cardText(card))));
}

// Rows for a pile. The same card appears once with its count.
export function cardList(cards, pile, empty = "沒有牌") {
  if (pile.length === 0) return h("p", { class: "muted" }, empty);
  const counts = new Map();
  for (const id of [...pile].reverse()) counts.set(id, (counts.get(id) ?? 0) + 1);
  return h("ul", { class: "card-list" }, [...counts].map(([id, count]) => cardRow(cards[id], count)));
}
