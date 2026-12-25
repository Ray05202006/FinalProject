import { ME } from "./session.js";
import { cardLabel, cardText } from "./cards.js";

// Turns the legal values of a decision into what the player reads. Nothing here
// decides what is legal; the engine lists every value.

// What the actions of the menu are for, short enough for one row on a phone.
// Their names come from the engine.
const MENU = {
  0: "移除一張牌，結束回合",
  1: "對手要在射程 1 內",
  2: "用牌換防禦",
  3: "用牌換格數",
  4: "技能牌加一張基本牌",
  5: "打出一張必殺牌",
  6: "用能量買牌",
  7: "發動已解鎖的蛻變",
  8: "棄牌發動角色能力",
  9: "換 1 點能量",
  10: "棄掉手牌，抽 6 張",
  11: "棄一張技能牌來觸發",
  12: "棄牌，和隊友交換",
};
const END_TURN = 10;

// Actions that play a card whose text explains the decisions after it.
export const PLAYS_A_CARD = new Set([4, 5]);

// Choosing 0 in these leads back to the menu.
const WAYS_BACK = new Set(["FOCUS", "CHOOSE_SKILL", "PAY_BASIC", "CHOOSE_ULTIMATE", "BUY", "USE_POISON",
  "USE_METAMORPHOSIS", "USE_RELIC", "SWITCH_LANE"]);

// Here 0 is an answer like any other.
const TELLING_ZEROS = new Set(["AMOUNT", "YES_NO"]);

// Cards of one name in one place are the same choice.
const CARD_CHOICES = new Set(["CARD", "BASIC", "ENEMY_DISCARD", "OWN_DISCARD"]);

function titleOf(decision, option) {
  const { state, choice, started } = decision;
  if (state === "KEEP_REVEALED") return option.value ? "放回牌庫頂" : "棄掉";
  if (option.value !== 0 || choice === "MENU" || TELLING_ZEROS.has(choice)) return option.label;
  if (state === "PLAY_BASIC") return started ? "打出這些牌" : "返回";
  return WAYS_BACK.has(state) ? "返回" : "不選，繼續";
}

function detailOf(engine, decision, option) {
  if (decision.choice === "MENU") return MENU[option.value];
  if (decision.state === "PAY_BASIC") return "";  // a skill only takes the level of the card
  if (option.card) return cardText(engine.cards[option.card]);
  return "";
}

function order(decision, { value }) {
  if (decision.choice === "MENU") return value === END_TURN ? 100 : value === 0 ? 99 : value;
  if (value === 0 && !TELLING_ZEROS.has(decision.choice)) return decision.started ? -100 : 1000;
  if (decision.state === "BUY" && value < 0) return -20 - value;
  if (CARD_CHOICES.has(decision.choice) && value < 0) return 300 - value;
  return value;
}

export function readOptions(engine, view) {
  const { decision } = view;
  const groups = new Map();
  for (const option of decision.options) {
    const same = CARD_CHOICES.has(decision.choice) && option.card ? `${option.card} ${option.value < 0}` : option.value;
    if (groups.has(same)) groups.get(same).count++;
    else groups.set(same, { ...option, count: 1 });
  }
  return [...groups.values()]
    .sort((a, b) => order(decision, a) - order(decision, b))
    .map((option) => ({
      ...option,
      title: titleOf(decision, option),
      detail: detailOf(engine, decision, option),
      tag: option.card && decision.choice !== "MENU" ? cardLabel(engine.cards[option.card]) : "",
      layout: decision.choice === "MENU" ? "verb" : option.card ? "with-card" : "plain",
      back: option.value === 0 && decision.choice !== "MENU" && !TELLING_ZEROS.has(decision.choice),
      last: decision.choice === "MENU" && option.value === END_TURN,
    }));
}

const signed = (number) => (number > 0 ? `+${number}` : `−${-number}`);

export function readEffects(names, option) {
  return (option.effects ?? []).map((effect) => {
    const parts = [];
    if (effect.life) parts.push(`生命 ${signed(effect.life)}`);
    if (effect.defense) parts.push(`防禦 ${signed(effect.defense)}`);
    if (effect.energy) parts.push(`能量 ${signed(effect.energy)}`);
    if (effect.lane !== undefined) parts.push(`換到軌道 ${effect.lane + 1}`);
    if (effect.cell !== undefined) parts.push(`到第 ${effect.cell + 1} 格`);
    if (effect.tentacle !== undefined) parts.push(`觸手到第 ${effect.tentacle + 1} 格`);
    return { side: names[effect.pid].side, text: `${names[effect.pid].short}：${parts.join("、")}` };
  });
}

// Which cell of the board stands for which value, as far as that is unambiguous.
// Returns a map from "lane cell" to the value.
export function boardTargets(view) {
  const { decision, players } = view;
  const targets = new Map();
  if (!decision) return targets;
  const me = players[ME];
  const lanes = players.length > 2 ? [0, 1] : [0];
  const twice = new Set();
  const add = (lane, cell, value) => {
    const key = `${lane} ${cell}`;
    if (targets.has(key)) twice.add(key);
    targets.set(key, value);
  };
  for (const { value, effects = [] } of decision.options) {
    if (value === 0) continue;
    if (decision.choice === "CELL") add(me.lane, value - 1, value);
    else if (decision.choice === "RELIC") for (const lane of lanes) add(lane, value - 1, value);
    else if (decision.choice === "TENTACLE") add(me.lane, me.tentacles[value - 1], value);
    else if (["DISTANCE", "SIDE", "AMOUNT"].includes(decision.choice)) {
      const moved = effects.filter((effect) => effect.cell !== undefined || effect.tentacle !== undefined);
      if (moved.length === 1) add(players[moved[0].pid].lane, moved[0].cell ?? moved[0].tentacle, value);
    }
  }
  for (const key of twice) targets.delete(key);
  return targets;
}
