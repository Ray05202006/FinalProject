import { cardBack, cardFace, CUSTOM_RELIC, relicMark, ULTIMATE } from "./cards.js";
import { CHARACTERS } from "./characters.js";
import { h, icon } from "./dom.js";
import { isHeading, readEvent } from "./names.js";
import { eventList } from "./pages.js";
import { ME } from "./session.js";
import { cacheName, hintOf, metasOnTable, readEffects } from "./ways.js";

// Draws the table from what the engine shows the player. Everything that can be touched
// carries its key (data-key, see ways.js) and what it can be used for (data-does), every
// place where something can be dropped its name (data-zone), and every place where one thing
// lies its spot (data-spot, see moves.js).

const NEWS_ROWS = 3;
const MOST_PLAYED = 7;  // cards that stay visible in the middle
const PILE_LAYERS = 14;
const PILE_GAP = 6;  // pixels between the piles of the player and the decision

// Where the piles lie: column and row on a narrow table, then on a wide one.
const PLACES = {
  1: [1, 1, 1, 1], 2: [2, 1, 1, 2], 3: [3, 1, 1, 3],
  4: [1, 2, 2, 1], 5: [2, 2, 2, 2], 6: [3, 2, 2, 3],
  7: [4, 1, 3, 1], 8: [5, 1, 3, 2], 9: [6, 1, 3, 3],
  10: [7, 1, 2, 4],
  "-1": [4, 2, 1, 1], "-2": [5, 2, 2, 1], "-3": [6, 2, 3, 1],
  out: [7, 2, 1, 2], deck: [8, 1, 2, 2], discard: [8, 2, 3, 2],
};

const pathsOf = (ways) => ways.map(({ path }) => path.join("/")).join(" ");
const isBright = (ways) => ways.some(({ quiet }) => !quiet);

// What a thing on the table needs to be touched: its key and its ways.
export function touchable(context, key, { aliases = [], label, ...properties } = {}) {
  const ways = [key, ...aliases].flatMap((name) => context.things.get(name) ?? []);
  return { "data-key": key, "data-spot": [key, ...aliases].join(" "), "data-does": ways.length > 0 && pathsOf(ways), "aria-label": label,
    ...properties, class: `${properties.class ?? ""} ${ways.length > 0 ? (isBright(ways) ? "can" : "could") : ""}`.trim() };
}

export function drawTable(context) {
  const { view, session, names, bar, result, spread } = context;
  const others = view.players.map((_, pid) => pid).filter((pid) => pid !== ME)
    .sort((a, b) => names[b].side.localeCompare(names[a].side));
  return h("div", { class: `table players-${view.players.length} view-${context.look}`, "data-state": view.decision?.state },
    bar,
    h("div", { class: "seats others" }, others.map((pid) => drawSeat(context, pid))),
    h("div", { class: "room" },
      h("div", { class: "view" },
        h("div", { class: "plane" }, drawBoard(context), drawPlayed(context), drawAbilities(context), drawSupplies(context))),
      spread && drawSpread(context)),
    h("div", { class: "seats own" }, drawSeat(context, ME)),
    h("section", { class: "dock", "aria-label": "你的選擇" },
      h("div", { class: "dock-page" }, result ?? (view.decision ? drawDecision(context) : drawWaiting(context)))),
    drawHand(context),
    h("section", { class: "journal", "aria-label": "對局紀錄" },
      h("h3", {}, "對局紀錄"), h("ol", { class: "log" }, eventList(session.events, names))));
}

// ---------------------------------------------------------------- players

function changed({ before, view }, pid, key) {
  const old = before?.players[pid];
  const difference = old ? view.players[pid][key] - old[key] : 0;
  if (difference === 0) return null;
  return h("span", { class: `change ${difference < 0 ? "down" : "up"}` }, difference < 0 ? `−${-difference}` : `+${difference}`);
}

function drawSeat(context, pid) {
  const { engine, view, names, things } = context;
  const player = view.players[pid];
  const { name, side, role } = names[pid];
  const active = !view.over && view.turn > 0 && view.turnPlayer === pid;
  const gate = !player.ultimateTaken && player.life > 0;
  const actions = (things.get(`seat:${pid}`) ?? []).filter(({ action }) => action);
  const stored = player.caches.filter(({ card }) => card);
  const heap = (kind, word, count, shown = count > 0, names = []) => {
    const holds = inside(context, kind, pid);
    return shown && h("button",
      { type: "button", ...touchable(context, `pile:${kind}:${pid}`, { ...holds, label: `${name}的${word}，${count} 張`, class: `heap ${holds.class ?? ""}` }) },
      word, h("b", {}, count), names.length > 0 && h("span", { class: "heap-names" }, names.join("、")));
  };
  return h("article", { ...touchable(context, `seat:${pid}`, { class: `seat ${side} ${active ? "active" : ""} ${player.life === 0 ? "defeated" : ""}` }),
    vars: { own: CHARACTERS[player.character].color } },
    h("button", { class: "seat-main", type: "button", "aria-label": `${role}${name}，生命 ${player.life}，防禦 ${player.defense}，能量 ${player.energy}` },
      h("span", { class: "portrait" }, icon(`character-${player.character}`)),
      h("span", { class: "who" }, h("strong", {}, name), h("span", { class: "role" }, role), active && h("span", { class: "turn" }, "回合中")),
      h("span", { class: "life" },
        icon("life"),
        h("span", { class: "meter" },
          h("i", { vars: { part: player.life / player.maxLife } }),
          gate && h("b", { vars: { part: player.gate / player.maxLife }, title: `必殺閥值 ${player.gate}` })),
        h("span", { class: "number" }, h("strong", {}, player.life), `/${player.maxLife}`, changed(context, pid, "life"))),
      h("span", { class: "numbers" },
        h("span", { class: "defense" }, icon("defense"), h("strong", {}, player.defense), `/${player.maxDefense}`, changed(context, pid, "defense")),
        h("span", { class: "energy" }, icon("energy"), h("strong", {}, player.energy), changed(context, pid, "energy")))),
    h("div", { class: "heaps" },
      pid !== ME && h("span", { class: "heap still", "data-spot": `foehand:${pid}` }, "手牌", h("b", {}, player.handSize)),
      pid !== ME && h("button", { type: "button", ...touchable(context, `pile:deck:${pid}`, { class: "heap deck-heap" }) }, "牌庫", h("b", {}, player.deckSize)),
      pid !== ME && heap("discard", "棄牌", player.discard.length),
      heap("meta", "蛻變", player.metamorphosis.length - (pid === ME ? metasOnTable(player).length : 0)),
      pid !== ME && heap("cache", "緩存", stored.length, player.caches.length > 0, stored.map(({ card }) => engine.cards[card].name)),
      pid === ME && heap("ultimate", "必殺", player.ultimates.length),
      actions.map((way) => h("button", { type: "button", class: "heap action", "data-way": way.path.join("/"), "data-does": way.path.join("/") }, way.title)),
      (player.status || player.lasting.length > 0) && h("span", { class: "status" }, [readEvent(names, player.status),
        player.lasting.length > 0 && `持續：${player.lasting.map((id) => engine.cards[id].name).join("、")}`].filter(Boolean).join("　"))));
}

// A closed pile shows on its outside that something in it can be used.
function inside({ things }, kind, pid) {
  if (kind !== "discard" && pid !== ME) return {};
  const start = kind === "discard" ? `discard:${pid}:` : `${kind}:`;
  const ways = [...things].flatMap(([key, found]) => (key.startsWith(start) ? found : []));
  return ways.length === 0 ? {} : { "data-holds": pathsOf(ways), class: isBright(ways) ? "can" : "could" };
}

// ---------------------------------------------------------------- the hand

function drawHand(context) {
  const { engine, view, things, laid } = context;
  const { hand } = view.players[ME];
  const choosing = view.decision && [...things].some(([key, ways]) => key.startsWith("hand:") && isBright(ways));
  return h("section", { class: `hand ${choosing ? "choosing" : ""}`, "data-zone": "hand", "aria-label": `手牌 ${hand.length} 張`, vars: { n: hand.length } },
    hand.length === 0 && h("p", { class: "muted" }, "沒有手牌"),
    hand.map((id, index) => cardFace(engine.cards[id], { tag: "button", type: "button", fanned: true,
      ...touchable(context, `hand:${index}`, { label: engine.cards[id].name, ...(index === laid && { class: "laid", "data-spot": null }) }),
      vars: { i: index, d: index - (hand.length - 1) / 2 } })));
}

// ---------------------------------------------------------------- piles on the table

function drawPile(context, key, place, { count, word, price, aliases, class: kind = "", tokens = [], ...properties }, top) {
  const [column, row, wideColumn, wideRow] = PLACES[place];
  return h("div", { ...touchable(context, key, { aliases, class: `pile ${kind} ${count === 0 ? "empty" : ""}`, role: "button", tabindex: 0, ...properties }),
    vars: { c: column, r: row, wc: wideColumn, wr: wideRow, h: Math.min(count, PILE_LAYERS) } },
    h("div", { class: "top" }, top,
      h("span", { class: "pile-count" }, word && h("span", {}, word), h("b", {}, count)),
      price !== undefined && h("span", { class: "price", "aria-hidden": "true" }, price),
      tokens.length > 0 && h("span", { class: "tokens" }, tokens.map((token) => drawToken(context, token)))));
}

const drawToken = (context, { pid, token, red }) => h("i", touchable(context, `token:${pid}:${token}`, { class: `token ${red ? "red" : "blue"}` }));

// The fates of Scheherazade on a supply of the player, or of `owner`.
export const tokensOn = ({ players }, supply, owner = ME) => players.flatMap(({ tokens }, pid) => tokens.map((token) => ({ pid, ...token })))
  .filter((token) => token.supply === supply && (supply > 0 || token.owner === owner));

// What shows on a pile when its top card has been lifted: the next card if everyone knows it.
export function drawBelow({ engine, view }, key) {
  const [kind, name, number] = key.split(":");
  const supply = kind === "supply" && [...view.basics, ...view.players[ME].skills].find((pile) => pile.supply === Number(name));
  const count = name === "deck" ? view.players[number].deckSize : name === "discard" ? view.players[number].discard.length
    : (supply || view.players[name].skills.find((pile) => pile.supply === Number(number))).left;
  if (count < 2) return h("div", { class: "card none" });
  if (name === "discard") return cardFace(engine.cards[view.players[number].discard.at(-2)]);
  return supply.supply > 0 ? cardFace(engine.cards[supply.card]) : cardBack();
}

export function drawSupply(context, { card, left, cost, supply, name }, key = `supply:${supply}`, tokens = tokensOn(context.view, supply)) {
  const top = context.engine.cards[card || Math.max(supply, 0)];
  return drawPile(context, key, supply, { count: left, price: left > 0 ? cost : undefined, tokens,
    label: `${left > 0 ? top.name : name}，${cost} 能量，剩 ${left} 張` },
    left > 0 ? cardFace(top) : h("div", { class: "card none" }));
}

function drawSupplies(context) {
  const { engine, view } = context;
  const me = view.players[ME];
  const last = me.discard.at(-1);
  return h("section", { class: "supplies" },
    h("div", { class: "basics", "aria-label": "基本牌庫" }, view.basics.map((supply) => drawSupply(context, supply))),
    h("div", { class: "own-piles", "aria-label": "你的牌庫" },
      me.skills.map((supply) => drawSupply(context, supply)),
      h("div", { class: "out", "data-zone": "out", vars: { c: 7, r: 2, wc: 1, wr: 2 } }, h("span", {}, "移出遊戲")),
      drawPile(context, "pile:deck:0", "deck", { count: me.deckSize, word: "牌庫", label: `你的牌庫，${me.deckSize} 張` },
        me.deckSize > 0 ? cardBack() : h("div", { class: "card none" })),
      drawPile(context, "pile:discard:0", "discard",
        { count: me.discard.length, word: "棄牌", ...inside(context, "discard", ME), label: `你的棄牌堆，${me.discard.length} 張` },
        last === undefined ? h("div", { class: "card none" }) : cardFace(engine.cards[last]))));
}

// ---------------------------------------------------------------- metamorphosis cards on the table

// What a slot of the cache can do now: in a few words, and in a sentence that also gives the
// reason when it can do nothing.
export function readCache({ view, things }, slot) {
  const { card, fresh } = view.players[ME].caches[slot];
  if (things.has(`cache:${slot}`)) {
    return card ? { words: ["可取回"], note: "拿回手牌就是取回。" } : { words: ["可存牌"], note: "把一張手牌放到這裡就會存起來。" };
  }
  if (fresh) return { words: ["下回合", "取回"], note: "這張牌這回合才存進來，要到你的下個回合才能取回。" };
  if (card) return { words: ["已存牌"], note: "輪到你行動時可以取回。" };
  return { words: ["空"], note: view.decision?.choice === "MENU" ? "沒有手牌可以存。" : "輪到你行動時可以存一張手牌。" };
}

// The same for the instinct of Kaguya. The engine decides whether it can be used, and what is
// left when it was not used and has an opponent to move is that opponent's defense.
export function readInstinct({ view, things, names }) {
  const me = view.players[ME];
  const ways = things.get("instinct");
  if (ways) {
    return isBright(ways) ? { words: ["可發動"], note: "把對手的棋子拿到旁邊發亮的格子，就會移動他。" }
      : { words: ["對手", "動不了"], note: "對手的兩邊都沒有空位，發動也沒有作用。" };
  }
  if (view.turnPlayer !== ME) return { words: ["等你的", "回合"], note: "只能在你的回合發動，每回合一次。" };
  if (me.instinct.used) return { words: ["本回合", "已用"], note: "這回合已經發動過了，下個回合可以再用。" };
  if (view.decision?.choice !== "MENU") return { words: ["未使用"], note: "這回合還沒發動過，輪到你行動時再看能不能用。" };
  const foe = opponentOf(view);
  if (!foe) return { words: ["沒有", "對手"], note: "同軌道沒有對手，所以不能發動。" };
  return { words: ["防禦", "不夠高"], note: `你的防禦要高於對手才能發動。現在你是 ${me.defense}，${names[view.players.indexOf(foe)].name}是 ${foe.defense}。` };
}

// Metamorphosis cards that the player uses lie on the table: every unlocked copy of the cache,
// with the card that is stored on it, and the instinct.
function drawAbilities(context) {
  const { engine, view } = context;
  const { caches, instinct, metamorphosis } = view.players[ME];
  const drawAbility = (key, meta, { kind, name, words, number, stored }) => h("div",
    touchable(context, key, { class: `ability ${kind}`, role: "button", tabindex: 0, "data-spot": null, label: `${name}：${words.join("")}` }),
    cardFace(engine.cards[metamorphosis[meta]], { "data-spot": `meta:${ME}:${meta}` }),
    stored,
    h("span", { class: "ability-words" }, number && h("b", {}, number), words.flatMap((part, index) => [index > 0 && h("wbr"), part])));
  const slots = caches.map(({ meta, card }, slot) => drawAbility(`cache:${slot}`, meta, { ...readCache(context, slot), kind: `cache ${card ? "full" : ""}`,
    name: `${cacheName(view, slot)}${card ? `，${engine.cards[card].name}` : ""}`, number: caches.length > 1 && slot + 1,
    stored: card > 0 && cardFace(engine.cards[card], { class: "stored", "data-spot": `cache:${ME}:${slot}` }) }));
  if (instinct) slots.push(drawAbility("instinct", instinct.meta, { ...readInstinct(context), kind: "instinct", name: "靈性本能" }));
  const title = instinct ? "靈性本能" : "板載緩存";
  return slots.length > 0 && h("section", { class: "abilities", "aria-label": title }, h("h3", {}, title), slots);
}

// ---------------------------------------------------------------- cards in the middle

// A card that a hand has put down here stays where it was let go (`rests`), the others lie in
// a row.
function drawPlayed(context) {
  const { engine, view, names, staged, rests } = context;
  const owner = view.turn > 0 ? view.turnPlayer : ME;
  const { play } = view.players[owner];
  const { decision } = view;
  const pending = staged ? play.length - staged : play.length;
  const first = Math.max(0, pending - MOST_PLAYED);
  const restOf = (spot) => { const rest = rests.get(spot); return rest && { class: "rests", vars: { u: rest.u, v: rest.v } }; };
  const lying = play.slice(first, pending).map((id, index) => {
    const spot = `play:${owner}:${first + index}`;
    return { rests: rests.has(spot), card: cardFace(engine.cards[id], { tag: "button", type: "button", ...touchable(context, spot, restOf(spot)) }) };
  });
  const row = lying.filter((one) => !one.rests).map(({ card }) => card);
  const laid = decision?.state === "PAY_BASIC" ? [{ id: decision.subject, spot: "laid" }]
    : play.slice(pending).map((id, index) => ({ id, spot: `play:${owner}:${pending + index}` }));
  const place = laid.map(({ spot }) => restOf(spot)).find(Boolean);
  const offered = decision?.state === "APPLY_EFFECT" && decision.subject;
  const token = !context.spread && isNewToken(view);
  const nothing = lying.length + laid.length === 0 && !offered && !token && decision?.state !== "PLACE_TENTACLE";
  return h("section", { class: "played", "data-zone": "play", "aria-label": "打出的牌" },
    row.length > 0 && h("div", { class: "row lying" }, row),
    lying.filter((one) => one.rests).map(({ card }) => card),
    laid.length > 0 && h("div", { ...touchable(context, "played", { class: `row laid-out ${place?.class ?? ""}`, role: "button", tabindex: 0, label: "剛放上桌的牌" }), vars: place?.vars },
      laid.map(({ id, spot }) => cardFace(engine.cards[id], { "data-spot": spot })),
      staged > 0 && h("span", { class: "sum" }, "等級 ", h("b", {}, view.use.o))),
    offered && h("div", { class: "row" }, cardFace(engine.cards[offered], { tag: "button", type: "button", ...touchable(context, "subject") })),
    token && drawToken(context, { pid: ME, token: decision.token }),
    decision?.state === "PLACE_TENTACLE" && drawTentacle(context, ME, view.players[ME].tentacles.length),
    nothing && h("p", { class: "nothing" }, owner === ME ? "把牌放到這裡" : `${names[owner].name}打出的牌會放在這裡`));
}

// A token that lies nowhere yet waits next to the piles that it can go to.
const isNewToken = ({ players, decision }) => decision?.state === "PLACE_TOKEN" && !players[ME].tokens.some(({ token }) => token === decision.token);

// Cards that are spread out over the table to choose from or to read.
function drawSpread(context) {
  const { engine, spread } = context;
  const items = spread.items;
  return h("section", { class: `spread ${items.some(({ supply }) => supply) ? "of-piles" : ""}`, "aria-label": spread.title },
    h("header", {}, h("strong", {}, spread.title), h("span", { class: "muted" }, spread.note),
      isNewToken(context.view) && drawToken(context, { pid: ME, token: context.view.decision.token }),
      h("button", { class: "quiet", type: "button", "data-close": "spread" }, "收起")),
    items.length === 0 && h("p", { class: "muted" }, "沒有牌"),
    h("div", { class: "spread-cards" }, items.map(({ key, card, aliases = [], count = 1, supply, tokens, caption }) => (supply
      ? drawSupply(context, supply, key, tokens)
      : h("div", { class: "spread-card" },
        cardFace(card ?? engine.cards[0], { tag: "button", type: "button", ...touchable(context, key, { aliases }) }),
        (count > 1 || caption) && h("span", { class: "pile-count" }, caption ?? `×${count}`))))));
}

// ---------------------------------------------------------------- the board

const drawTentacle = (context, pid, index) => h("span", touchable(context, `tentacle:${pid}:${index}`, { class: "tentacle", title: "觸手" }), icon("character-6", "觸手"));

// The opponent in the lane of the player, if there is one.
const opponentOf = ({ players }) => players.find(({ team, lane, life }) => team !== players[ME].team && lane === players[ME].lane && life > 0);

function drawBoard(context) {
  const { engine, view, names, things } = context;
  const lanes = view.players.length > 2 ? [0, 1] : [0];
  const me = view.players[ME];
  const movers = new Set([...things.values()].flat().map(({ mover }) => mover));
  const drawPiece = (player, pid) => {
    const key = `piece:${pid}`;
    const usable = things.has(key);
    return h("span", touchable(context, key, { class: `piece ${names[pid].side} ${usable || movers.has(key) ? "movable" : ""}`, role: usable && "button", tabindex: usable && 0,
      label: usable && `${names[pid].name}的棋子，可以移動`, vars: { own: CHARACTERS[player.character].color } }),
    h("span", { class: "figure" }, icon(`character-${player.character}`, names[pid].short), changed(context, pid, "life")));
  };

  // Arrows show where the instinct can move the opponent, before anything is touched.
  const pushes = new Set((things.get("instinct") ?? []).flatMap(({ to }) => to));

  const cellOf = (lane, cell) => {
    const key = `cell:${lane}:${cell}`;
    const target = things.has(key);
    const people = view.players.map((player, pid) => ({ player, pid }))
      .filter(({ player }) => player.life > 0 && player.lane === lane && player.cell === cell);
    const tentacles = view.players.flatMap((player, pid) => (player.lane === lane && player.life > 0 ? player.tentacles : [])
      .flatMap((at, index) => (at === cell ? [{ pid, index }] : [])));
    return h("div", { ...touchable(context, key, { class: "cell", role: target && "button", tabindex: target && 0, label: target && `第 ${cell + 1} 格` }) },
      h("span", { class: "cell-number" }, cell + 1),
      pushes.has(key) && h("span", { class: `push ${cell < opponentOf(view).cell ? "left" : ""}` }, icon("move")),
      tentacles.length > 0 && h("span", { class: "tentacles" }, tentacles.map(({ pid, index }) => drawTentacle(context, pid, index))),
      people.map(({ player, pid }) => drawPiece(player, pid)));
  };
  const laneRow = (lane) => h("div", { class: `lane ${lanes.length > 1 && me.lane === lane ? "mine" : ""}`, "data-zone": me.lane === lane ? "board" : null },
    Array.from({ length: view.cells }, (_, cell) => cellOf(lane, cell)));
  const relicRow = view.relics && h("div", { class: "relics" }, view.relics.map((id, cell) => {
    const card = engine.cards[id];
    return h("button", { type: "button", ...touchable(context, `relic:${cell}`, { class: `relic ${me.cell === cell ? "here" : ""}`, label: card.name ? `遺跡：${card.name}` : "沒有遺跡" }) },
      relicMark(card) || "–", card.type === CUSTOM_RELIC && h("sup", {}, "*"));
  }));

  const foe = opponentOf(view);
  return h("section", { class: "stage", "aria-label": "場地", vars: { cells: view.cells } },
    laneRow(0), relicRow, lanes.length > 1 && laneRow(1),
    h("p", { class: "distance" }, view.over ? "對戰結束" : me.life === 0 ? "你已被擊敗，隊友繼續作戰"
      : foe ? `和${view.players.length > 2 ? "同軌道的" : ""}對手相距 ${Math.abs(foe.cell - me.cell)} 格` : "同軌道沒有對手"));
}

// ---------------------------------------------------------------- the decision

// The card that the decision is about, with its text, or what threatens the player.
function readContext({ engine, session, view }) {
  const { decision, use, incoming } = view;
  if (["HOOD", "KI_GUARD"].includes(decision.state)) return { text: `即將受到 ${incoming} 點傷害` };
  if (decision.state === "PAY_BASIC") return {};
  const playing = decision.choice !== "MENU" && use.card && use.player === view.actor && (use.running || session.action === PLAYS_ULTIMATE);
  const id = decision.subject || (playing ? use.card : 0);
  if (!id) return {};
  const { name, text, type } = engine.cards[id];
  return { id, text: [h("strong", {}, name), `　${text}${!decision.subject && type < ULTIMATE ? `（O＝${use.o}）` : ""}`] };
}

// The action of the menu that plays an ultimate card.
const PLAYS_ULTIMATE = 5;
const PROGRESS = { REMOVE_BASIC: "最多還能移除", GAIN_BASIC: "還要拿", SWAP_BASIC: "最多還能棄" };

function readDetails({ engine, view: { decision } }) {
  return decision.gained ? `剛拿到的牌：${engine.cards[decision.gained].name}`
    : PROGRESS[decision.state] ? `${PROGRESS[decision.state]} ${decision.left} 張` : "";
}

const OPEN_END = "接著由對手決定，結果可能再變";

// What a way will do, below its title.
export function drawOutcome(names, way) {
  return [
    way.detail && h("span", { class: "detail" }, way.detail),
    way.ends && h("span", { class: `effect ${way.ends === "win" ? "me" : "foe"}` }, way.ends === "win" ? "這一步就會獲勝" : "這一步就會落敗"),
    readEffects(names, way).map(({ side, text }) => h("span", { class: `effect ${side}` }, text)),
    way.answered && h("span", { class: "detail" }, OPEN_END),
  ];
}

function drawAnswer({ names }, way, index) {
  return h("button", { type: "button", "data-way": way.path.join("/"), "data-does": way.path.join("/"),
    class: `answer ${way.amount ? "amount" : ""} ${way.back ? "back" : ""} ${way.last ? "last" : ""} ${way.main ? "main" : ""}` },
  h("strong", {}, way.title), drawOutcome(names, way), index < 9 && h("kbd", {}, way.last ? "E" : index + 1));
}

function drawDecision(context) {
  const { view, names, answers, session } = context;
  const { decision } = view;
  const { id, text } = readContext(context);
  const details = readDetails(context);
  const news = session.news.findLast((text) => !isHeading(text));
  // What is true of every answer is said once.
  const open = answers.length > 1 && answers.every(({ answered }) => answered);
  const ways = open ? answers.map((way) => ({ ...way, answered: false })) : answers;
  return [
    h("div", { class: "words" },
      h("h2", { class: "prompt" }, view.turn > 0 && view.turnPlayer !== ME && h("small", {}, `${names[view.turnPlayer].name}的回合，你要回應`),
        decision.choice === "MENU" ? "輪到你了" : decision.prompt),
      h("p", { class: "hint" }, hintOf(decision)),
      text && (id ? h("button", { class: "context", type: "button", "data-key": "about" }, h("span", {}, text)) : h("p", { class: "context" }, text)),
      details && h("p", { class: "context" }, h("strong", {}, details)),
      open && h("p", { class: "context" }, OPEN_END),
      news && h("button", { class: "link news", type: "button", "data-open": "log" }, `剛才：${readEvent(names, news)}`)),
    h("div", { class: "answers" }, ways.map((way, index) => drawAnswer(context, way, index))),
  ];
}

// Gives the decision the room that the piles of the player leave free. One that needs more
// gets another shape, see .long in style.css. Has to be called when the piles have moved.
export function fitDecision(table) {
  const page = table.querySelector(".dock-page");
  table.classList.remove("long");
  if (page.querySelector(".result")) return;
  const piles = [...table.querySelectorAll(".own-piles :is(.pile, .pile-count)")].map((pile) => pile.getBoundingClientRect().bottom);
  page.style.setProperty("--free", `${Math.floor(page.getBoundingClientRect().bottom - Math.max(...piles) - PILE_GAP)}px`);
  table.classList.toggle("long", page.scrollHeight > page.clientHeight);
}

function drawWaiting({ view, names, session }) {
  return [
    h("div", { class: "words" },
      h("h2", { class: "prompt waiting" }, `${names[view.actor].name}${view.turn === 0 ? "正在看起手牌" : view.actor === view.turnPlayer ? "行動中" : "回應中"}`),
      h("ol", { class: "log" }, eventList(session.news.slice(-NEWS_ROWS), names))),
    h("div", { class: "answers" }, h("button", { class: "skip", type: "button", "data-open": "skip" }, "跳到我的選擇")),
  ];
}
