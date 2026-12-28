import { ME } from "./session.js";

// Lays the legal values of a decision onto the things on the table: which card, pile, cell
// or player can be touched for which value. Nothing here decides what is legal. The engine
// lists every value, and a value that nothing on the table stands for becomes a button.
//
// Things are named by keys: hand:2, discard:1:14 (player, place), supply:-1, cell:0:4 (lane,
// cell), relic:4, seat:0, pile:discard:0 and so on. A way is one thing to do:
//   path     the values to give to the engine, one after another
//   title    what it does, in a few words
//   to       where the thing can be dragged for it, the best place first
//   mover    the thing that goes to this cell, which can be dragged there as well
//   quiet    true for what nobody has to be reminded of

const FOCUS = 0;
const END_TURN = 10;

// The actions of the menu in words that fit on a card. Those without a word here take
// their name from the engine.
const ACTIONS = {
  0: { title: "專注：移除，結束回合", to: ["out"] },
  1: { title: "攻擊", to: ["foe"] },
  2: { title: "防禦", to: ["seat:0", "piece:0"] },
  3: { title: "移動", to: ["board"] },
  4: { title: "使用技能", to: ["play"] },
  5: { title: "使用必殺", to: ["play"] },
  6: { title: "購買", to: ["pile:discard:0", "hand", "seat:0"] },
  7: { title: "發動", to: ["play"] },
  8: { to: ["play"] },
  9: { title: "棄掉，換 1 點能量", to: ["pile:discard:0"] },
  11: { title: "棄掉，觸發遺跡", to: ["relic"] },
  12: { title: "棄掉，和隊友換軌道", to: ["ally"] },
};

const DISCARDS = { title: "棄掉", to: ["pile:discard:0"] };
const REMOVES = { title: "移除", to: ["out"] };
const TO_HAND = { title: "拿到手上", to: ["hand", "seat:0"] };
const TO_MY_DECK = { title: "洗入牌庫", to: ["pile:deck:0"] };
const FROM_CACHE = { title: "取回手上", to: ["hand", "seat:0"] };
const MOVES_NOBODY = { title: "發動，但對手不會動", quiet: true };
const TO_ENEMY_DECK = { title: "洗入對手牌庫", to: ["foe deck", "foe"] };

// What touching a card means in each decision about cards.
const VERBS = {
  FOCUS: ACTIONS[0],
  PLAY_BASIC: { title: "打出", to: ["play"] },
  CHOOSE_SKILL: ACTIONS[4],
  PAY_BASIC: { title: "搭配這張", to: ["play"] },
  CHOOSE_ULTIMATE: ACTIONS[5],
  TAKE_ULTIMATE: TO_HAND,
  BUY: ACTIONS[6],
  USE_POISON: ACTIONS[9],
  USE_METAMORPHOSIS: ACTIONS[7],
  DISCARD: DISCARDS,
  SWITCH_LANE: ACTIONS[12],
  PICK_RELIC: ACTIONS[11],
  USE_RELIC: ACTIONS[11],
  RELIC_REMOVE: REMOVES,
  RELIC_RECALL: TO_HAND,
  RETELL: TO_MY_DECK,
  TRIM: REMOVES,
  SEEK: TO_HAND,
  SELL: REMOVES,
  OVERLOAD: { title: "棄掉，增加傷害", to: ["pile:discard:0"] },
  SENSE: { title: "棄掉，增加射程", to: ["pile:discard:0"] },
  HOOD: { title: "棄掉，減少傷害", to: ["pile:discard:0"] },
  DEVOUR: { title: "拿這張", to: ["hand", "pile:discard:0", "seat:0"] },
  BURY_POISON: TO_ENEMY_DECK,
  BREW: TO_ENEMY_DECK,
  BLOOD_GIFT: TO_HAND,
  CHOOSE_IDENTITY: { title: "換成這個身份", to: ["seat:0"] },
  SHOW_CARD: { title: "展示", to: ["play"] },
  COPY_SHOWN: { title: "獲得一張一樣的", to: ["pile:discard:0", "hand"] },
  REMOVE_BASIC: REMOVES,
  GAIN_BASIC: { title: "獲得", to: ["pile:discard:0", "hand", "seat:0"] },
  SEND_CARD: TO_ENEMY_DECK,
  REDRAW: { title: "棄掉，再抽一張", to: ["pile:discard:0"] },
  KI_GUARD: { title: "棄掉，減少傷害", to: ["pile:discard:0"] },
  PURGE: { title: "失去 1 點生命來移除", to: ["out"] },
  RETALIATE: { title: "棄掉，反擊", to: ["foe", "pile:discard:0"] },
  STACK_REVEALED: { title: "放回牌庫頂", to: ["pile:deck:0"] },
  TENTACLE_FUEL: { title: "棄掉，移動觸手", to: ["pile:discard:0", "board"] },
  PACK_ULTIMATE: TO_MY_DECK,
  SWAP_BASIC: DISCARDS,
  EXECUTE: { title: "棄掉，移動對手", to: ["pile:discard:0", "foe"] },
  PLACE_TOKEN: { title: "把命運放在這裡", to: [] },
  FLIP_TOKEN: { title: "翻成紅色", to: [] },
  MOVE_TOKEN: { title: "移走這個命運", to: [] },
  ERASE_SUPPLY: { title: "選這個牌庫", to: [] },
};

// Which thing a value of a kind of choice stands for.
const THINGS = {
  CARD: (value) => (value > 0 ? `hand:${value - 1}` : `discard:0:${-value - 1}`),
  BASIC: (value) => (value > 0 ? `hand:${value - 1}` : "seat:0"),
  SUPPLY: (value) => `supply:${value}`,
  SKILL_SUPPLY: (value) => `supply:${-value}`,
  ENEMY_SUPPLY: (_, option) => placeKey(option),
  TOKEN: (_, option) => placeKey(option),
  OWN_DISCARD: (value) => `discard:0:${value - 1}`,
  ENEMY_DISCARD: (value, _, view) => `discard:${enemyOf(view)}:${value - 1}`,
  CARD_KIND: (value) => `kind:${value}`,
  ULTIMATE: (value) => `ultimate:${value - 1}`,
  METAMORPHOSIS: (value, _, view) => (slotOf(view, value - 1) >= 0 ? `cache:${slotOf(view, value - 1)}` : isInstinct(view, value - 1) ? "instinct" : `meta:${value - 1}`),
  SHOWN: (value) => `shown:${value - 1}`,
  REVEALED: (value) => `revealed:${value - 1}`,
  POISON: (value) => `poison:${value - 1}`,
  IDENTITY: (value) => `identity:${value}`,
  RELIC: (value) => `relic:${value - 1}`,
};

// Who moves in a decision about a side.
const MOVERS = { MOVE_DIRECTION: () => ME, STEP_BESIDE: () => ME, PULL_BESIDE: enemyOf };

// Choosing 0 in these leads back to the menu.
const WAYS_BACK = new Set(["FOCUS", "CHOOSE_SKILL", "PAY_BASIC", "CHOOSE_ULTIMATE", "BUY", "USE_POISON",
  "USE_METAMORPHOSIS", "USE_RELIC", "SWITCH_LANE"]);

// Here 0 is an answer like any other, and every value has a button.
const ANSWERED = new Set(["AMOUNT", "YES_NO", "EFFECT"]);

// Answers with words of their own, by value. The others use the engine's.
const ANSWERS = {
  MULLIGAN: (value) => (value ? "整手重抽" : "留下這手牌"),
  APPLY_EFFECT: (value, { decision }) => (decision.gained ? (value ? "加入手牌" : "留在棄牌堆") : value ? "發動" : "不發動"),
  DISCARD_AT_EDGE: (value) => (value ? "隨機棄掉一張" : "不棄"),
  HAND_OUT_POISON: (value) => (value ? `放 ${value} 張` : "不放"),
  BURY_POISON: (value) => value === 0 && "都放進棄牌堆",
  KEEP_REVEALED: (value) => (value ? "放回牌庫頂" : "棄掉"),
  STACK_REVEALED: (value, { revealed }) => value === 0 && (revealed.length > 1 ? `${revealed.length} 張都棄掉` : "棄掉"),
  REMOVE_BASIC: (value, { decision }) => value === 0 && (decision.done ? "夠了，去拿新的牌" : "不移除"),
  SWAP_BASIC: (value, { decision }) => value === 0 && (decision.done ? `夠了，抽 ${decision.done + 1} 張` : "不棄，也不抽牌"),
  PLAY_BASIC: (value, { decision }) => value === 0 && (decision.started ? "打出這些牌" : "返回"),
  END: () => "結束回合",
};

const EXPLANATIONS = {
  MULLIGAN: (value, { players }) => (value ? `全部洗回牌庫，再抽 ${players[ME].hand.length} 張，抽到的一定要留下` : ""),
};

// The slot of the cache that a metamorphosis card of the player is, or -1.
const slotOf = ({ players }, index) => players[ME].caches.findIndex(({ meta }) => meta === index);

const isInstinct = ({ players }, index) => players[ME].instinct?.meta === index;

// The places of the metamorphosis cards that the player has on the table and not in the pile.
export const metasOnTable = ({ caches, instinct }) => [...caches, ...(instinct ? [instinct] : [])].map(({ meta }) => meta);

const placeKey = ({ owner, supply }) => (owner < 0 ? `supply:${supply}` : `foeskill:${owner}:${supply}`);

// The opponent that the cards mean: the one in the same lane, or whoever is left.
export function enemyOf({ players }) {
  const me = players[ME];
  const foes = players.map((player, pid) => ({ ...player, pid })).filter(({ team, life }) => team !== me.team && life > 0);
  return (foes.find(({ lane }) => lane === me.lane) ?? foes[0])?.pid ?? 1;
}

export const allyOf = ({ players }) => players.findIndex((player, pid) => pid !== ME && player.team === players[ME].team);

// Turns the places of a way that depend on who plays into keys.
function placesOf(view, to, { cell = view.players[ME].cell, slot } = {}) {
  const foe = enemyOf(view);
  const ally = allyOf(view);
  const known = {
    foe: [`piece:${foe}`, `seat:${foe}`],
    "foe deck": [`pile:deck:${foe}`],
    relic: [`relic:${cell}`],
    cache: [`cache:${slot}`],
    ally: [`piece:${ally}`, `seat:${ally}`],
  };
  return to.flatMap((place) => known[place] ?? [place]);
}

function titleOfZero(state) {
  return WAYS_BACK.has(state) ? "返回" : "不選，繼續";
}

// `about` tells which relic or slot the decision is about.
function wayOf(view, path, option, { title, detail = "", to = [], quiet }, about) {
  return {
    path,
    title: title ?? option.label,
    detail,
    to: placesOf(view, to, about),
    effects: option.effects ?? [],
    ends: option.ends,
    answered: option.answered,
    quiet: quiet ?? (path.length > 1 && path[0] === FOCUS),
  };
}

// The cells that values stand for: where something goes, or stays when it has no room.
function cellWays(view) {
  const { decision, players } = view;
  const me = players[ME];
  const found = new Map();
  const add = (lane, cell, option, title, mover) => {
    const key = `cell:${lane}:${cell}`;
    found.set(key, [...(found.get(key) ?? []), { ...wayOf(view, [option.value], option, { title }), mover }]);
  };
  for (const option of decision.options) {
    const { value, effects, label } = option;
    if (value === 0) continue;
    if (decision.choice === "CELL") add(me.lane, value - 1, option, "放在這一格", `tentacle:${ME}:${me.tentacles.length}`);
    else if (decision.choice === "TENTACLE") {
      const rides = decision.state === "RIDE_TENTACLE";
      add(me.lane, me.tentacles[value - 1], option, rides ? "移到這個觸手" : "選這個觸手", rides && `piece:${ME}`);
    }
    else if (effects && ["DISTANCE", "SIDE", "AMOUNT"].includes(decision.choice)) {
      const moved = effects.filter((effect) => effect.cell !== undefined || effect.tentacle !== undefined);
      const [{ pid, cell, tentacle } = {}] = moved;
      if (moved.length === 1 && cell === undefined) add(players[pid].lane, tentacle, option, "觸手移到這裡", `tentacle:${pid}:${decision.tentacle}`);
      else if (moved.length === 1) add(players[pid].lane, cell, option, pid === ME ? "移到這裡" : "把對手移到這裡", `piece:${pid}`);
      else if (moved.length === 0 && MOVERS[decision.state]) {
        const mover = MOVERS[decision.state](view);
        add(players[mover].lane, players[mover].cell, option, `往${label}：沒有空位，留在這裡`, `piece:${mover}`);
      }
    }
  }
  return found;
}

// Everything the player can do now: `things` maps a key to its ways, `answers` holds the
// ways that have a button of their own.
export function readWays(engine, view) {
  const things = new Map();
  const answers = [];
  const { decision } = view;
  if (!decision) return { things, answers };
  const add = (key, way) => things.set(key, [...(things.get(key) ?? []), way]);
  const { state, choice, options } = decision;

  if (choice === "MENU") {
    for (const option of options) {
      if (option.value === END_TURN) answers.push({ ...wayOf(view, [END_TURN], option, { title: ANSWERS.END() }), last: true });
      else if (option.then) addFollowing(view, add, option, ACTIONS[option.value]);
      else add("seat:0", { ...wayOf(view, [option.value], option, {}), action: true });
    }
    return { things, answers };
  }

  const onCells = new Set();
  for (const [key, ways] of cellWays(view)) {
    for (const way of ways) {
      add(key, way);
      onCells.add(way.path[0]);
    }
  }
  for (const option of options) {
    const { value } = option;
    if (onCells.has(value)) continue;
    const words = ANSWERS[state]?.(value, view);
    const thing = THINGS[choice];
    if (["USE_METAMORPHOSIS", "PICK_RELIC"].includes(state) && option.then) addFollowing(view, add, option, VERBS[state]);
    else if (thing && value !== 0) {
      add(thing(value, option, view), describeThing(view, [value], option, state, decision));
    } else {
      const title = words || (value === 0 && !ANSWERED.has(choice) ? titleOfZero(state) : option.label);
      const back = value === 0 && WAYS_BACK.has(state);
      answers.push({ ...wayOf(view, [value], option, { title, detail: EXPLANATIONS[state]?.(value, view) }), back,
        amount: choice === "AMOUNT" && !words, main: state === "PLAY_BASIC" && decision.started });
    }
  }
  addCarried(view, add);
  if (ANSWERED.has(choice) && choice !== "AMOUNT") answers.sort((a, b) => b.path[0] - a.path[0]);
  addDoubles(view, add, answers);
  return { things, answers };
}

// What a card means that goes into the cache or comes out of it, and the instinct when the
// engine has nothing to ask about it.
function metaVerb(view, state, { value }, { slot }) {
  if (state === "USE_METAMORPHOSIS" && slotOf(view, value - 1) >= 0) return FROM_CACHE;
  if (state === "USE_METAMORPHOSIS" && isInstinct(view, value - 1)) return MOVES_NOBODY;
  return state === "STORE_CARD" ? { title: `存進${cacheName(view, slot)}`, to: ["cache"] } : null;
}

// Several copies of the cache are told apart by their numbers.
export const cacheName = ({ players }, slot) => `緩存${players[ME].caches.length > 1 ? ` ${slot + 1}` : ""}`;

function describeThing(view, path, option, state, decision) {
  const { value } = option;
  if (value < 0 && ["PLAY_BASIC", "PAY_BASIC"].includes(state)) return wayOf(view, path, option, { title: option.label, to: [] });
  return wayOf(view, path, option, metaVerb(view, state, option, decision) ?? VERBS[state] ?? {}, decision);
}

// The instinct of Kaguya moves the piece of the opponent, which can be carried for it just as
// the card can.
function addInstinct(view, add, path, option) {
  const foe = enemyOf(view);
  const cell = option.effects?.find(({ pid }) => pid === foe)?.cell;
  const way = wayOf(view, [...path, option.value], option, { title: `靈性本能：${option.label}`, to: cell === undefined ? [] : [`cell:${view.players[foe].lane}:${cell}`] });
  add("instinct", way);
  add(`piece:${foe}`, way);
}

// The cards that an action of the menu can be done with.
function addFollowing(view, add, option, action, before = []) {
  const path = [...before, option.value];
  const { state, choice, cell, slot, options } = option.then;
  const listed = new Set();
  for (const next of options) {
    if (next.value === 0) continue;
    if (next.then) {
      addFollowing(view, add, next, action, path);
      continue;
    }
    if (state === "MOVE_ENEMY") {
      addInstinct(view, add, path, next);
      continue;
    }
    const { title, to, quiet } = metaVerb(view, state, next, option.then) ?? action;
    const bleeds = choice === "BASIC" && next.value < 0;
    const words = bleeds ? `${title}：${next.label}` : title ?? option.label;
    const way = wayOf(view, [...path, next.value], next, { title: words, to: bleeds ? [] : to, quiet }, option.then);
    add(THINGS[choice](next.value, next, view), way);
    if (state === "USE_RELIC") add(`relic:${cell}`, { ...way, title: `棄掉「${next.label}」來觸發`, to: [] });
    if (state === "STORE_CARD" && !listed.has(next.card)) add(`cache:${slot}`, { ...way, title: `存「${next.label}」`, to: [] });
    listed.add(next.card);
  }
}

// Tokens and tentacles are carried to where they go. When the engine first asks which one,
// that is two choices at once.
function addCarried(view, add) {
  const { state, token, options } = view.decision;
  if (state === "PLACE_TOKEN") {
    for (const option of options) add(`token:${ME}:${token}`, wayOf(view, [option.value], option, { title: VERBS.PLACE_TOKEN.title, to: [placeKey(option)] }));
  }
  for (const { value, then } of options) {
    if (!then) continue;
    for (const next of then.options) {
      const path = [value, next.value];
      if (state === "MOVE_TOKEN") add(`token:${ME}:${value - 1}`, wayOf(view, path, next, { title: VERBS.PLACE_TOKEN.title, to: [placeKey(next)] }));
      const cell = next.effects?.find(({ tentacle }) => tentacle !== undefined)?.tentacle;
      if (state === "PICK_TENTACLE") add(`tentacle:${ME}:${value - 1}`, wayOf(view, path, next, { title: "觸手移到這裡", to: cell === undefined ? [] : [`cell:${view.players[ME].lane}:${cell}`] }));
    }
  }
}

// Buttons whose meaning also lies on the table.
function addDoubles(view, add, answers) {
  const { state, owner, subject } = view.decision;
  const way = (value) => answers.find(({ path }) => path[0] === value);
  if (state === "KEEP_REVEALED") {
    const card = `revealed:${view.revealed.length - 1}`;
    add(card, { ...way(1), to: [`pile:deck:${owner}`] });
    if (way(0)) add(card, { ...way(0), to: [`pile:discard:${owner}`] });
  } else if (state === "APPLY_EFFECT" && subject) {
    add("subject", { ...way(1), to: ["play"] });
  } else if (state === "PAY_BASIC") {
    add("played", { ...way(0), title: "拿回手上", to: ["hand"] });
  } else if (state === "MULLIGAN") {
    add("pile:deck:0", way(1));
  }
}

// A number stays on the line of its word.
const signed = (number) => (number > 0 ? `+${number}` : `−${-number}`);

// Lost life comes first, because it is what most choices are about.
export function readEffects(names, { effects }) {
  return [...effects].sort((a, b) => (a.life ?? 0) - (b.life ?? 0)).map((effect) => {
    const parts = [];
    if (effect.life) parts.push(`生命\u00a0${signed(effect.life)}`);
    if (effect.defense) parts.push(`防禦\u00a0${signed(effect.defense)}`);
    if (effect.energy) parts.push(`能量\u00a0${signed(effect.energy)}`);
    if (effect.lane !== undefined) parts.push(`換到軌道 ${effect.lane + 1}`);
    if (effect.cell !== undefined) parts.push(`到第\u00a0${effect.cell + 1}\u00a0格`);
    if (effect.tentacle !== undefined) parts.push(`觸手到第\u00a0${effect.tentacle + 1}\u00a0格`);
    return { side: names[effect.pid].side, text: `${names[effect.pid].short}：${parts.join("、")}` };
  });
}

// What a decision waits for, in the words of someone sitting at the table.
const HINTS = {
  MENU: "碰一張牌看能做什麼，或直接拖到桌上",
  PLAY_BASIC: "可以再加牌，拖回手上就是收回",
  PAY_BASIC: "把一張發亮的基本牌放到技能上",
  PLACE_TOKEN: "把命運拿到發亮的牌庫上，或直接碰牌庫",
  MOVE_TOKEN: "把命運拿到另一個牌庫，或先碰它的牌庫",
  PLACE_TENTACLE: "把觸手放到一個格子上，或直接碰格子",
  PICK_TENTACLE: "把觸手拿到另一個格子，或先碰它的格子",
};
const KIND_HINTS = {
  CARD: "碰發亮的牌", BASIC: "碰發亮的牌", OWN_DISCARD: "碰攤開的牌", ENEMY_DISCARD: "碰攤開的牌", CARD_KIND: "碰攤開的牌",
  ULTIMATE: "碰攤開的牌", REVEALED: "碰攤開的牌", SHOWN: "碰攤開的牌", POISON: "碰攤開的牌", IDENTITY: "碰攤開的牌", METAMORPHOSIS: "碰攤開的牌",
  SUPPLY: "碰發亮的牌庫", SKILL_SUPPLY: "碰發亮的牌庫", ENEMY_SUPPLY: "碰發亮的牌庫", TOKEN: "碰放著命運的牌庫",
  SIDE: "碰發亮的格子", DISTANCE: "碰發亮的格子", CELL: "碰發亮的格子", TENTACLE: "碰發亮的格子", RELIC: "碰發亮的遺跡",
};
export const hintOf = ({ state, choice, started }) => (state === "PLAY_BASIC" && !started ? KIND_HINTS.BASIC : HINTS[state] ?? KIND_HINTS[choice] ?? "");
