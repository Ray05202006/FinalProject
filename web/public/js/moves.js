import { ME } from "./session.js";

// What went from one place to another between two states of the table, as far as the player can
// see it. Every place for one thing has a name, its spot: hand:2, play:1:0, discard:0:14,
// supply:-1, piece:1. Where cards are only counted, the spot stands for all of them: deck:0,
// foehand:1. `laid` is the skill card that waits for a basic card.

const MOST_TOGETHER = 6;  // cards of a pile that are seen to go the same way

function cardsOf({ view, laid }) {
  const zones = new Map();
  const add = (zone, cards) => zones.set(zone, cards.map((card, index) => ({ spot: `${zone}:${index}`, zone, card })));
  add("hand", view.players[ME].hand);
  zones.set("laid", zones.get("hand").splice(laid, laid < 0 ? 0 : 1).map(({ card }) => ({ spot: "laid", zone: "laid", card })));
  add("ultimate", view.players[ME].ultimates);
  add("revealed", view.revealed);
  view.players.forEach((player, pid) => {
    add(`play:${pid}`, player.play);
    add(`meta:${pid}`, player.metamorphosis);
    add(`discard:${pid}`, player.discard);
    add(`lasting:${pid}`, player.lasting);
    player.caches.forEach(({ card }, slot) => zones.set(`cache:${pid}:${slot}`, card ? [{ spot: `cache:${pid}:${slot}`, zone: `cache:${pid}:${slot}`, card }] : []));
  });
  return zones;
}

// Cards keep their order in a pile, so those that stayed are found from front to back.
function compare(old, now) {
  const [left, come, stay] = [[], [], []];
  for (const [zone, cards] of now) {
    const was = old.get(zone) ?? [];
    let at = 0;
    for (const card of cards) {
      const found = was.findIndex((other, index) => index >= at && other.card === card.card);
      if (found < 0) come.push(card);
      else {
        left.push(...was.slice(at, found));
        stay.push({ from: was[found].spot, to: card.spot, card: card.card });
        at = found + 1;
      }
    }
    left.push(...was.slice(at));
  }
  return { left, come, stay };
}

function suppliesOf(view) {
  const own = (owner, start) => ({ supply, left, card }) => ({ spot: `${start}${supply}`, owner, left, card });
  return [...view.basics.map(own(-1, "supply:")), ...view.players.flatMap(({ skills }, pid) => skills.map(own(pid, pid === ME ? "supply:" : `foeskill:${pid}:`)))];
}

// The things that go somewhere, as { from, to, card }, and the cards that only move up in
// their pile.
export function movesBetween(before, after) {
  const { left, come, stay } = compare(cardsOf(before), cardsOf(after));
  const players = after.view.players.map((now, pid) => ({ pid, now, was: before.view.players[pid] }));
  const drawn = players.filter(({ now, was }) => now.deckSize < was.deckSize).map(({ pid }) => pid);
  const filled = players.filter(({ now, was }) => now.deckSize > was.deckSize).map(({ pid }) => pid);
  const then = suppliesOf(before.view);
  const sold = suppliesOf(after.view).map((now, index) => ({ ...then[index], gone: then[index].left - now.left }));
  // Cards come to the hand from the deck when it has changed, even if an equal card was
  // discarded and shuffled into it at the same moment.
  const drew = drawn.includes(ME) || filled.includes(ME);

  const originOf = ({ zone, card }) => {
    const known = drew && zone === "hand" ? -1 : left.findIndex((other) => other.card === card);
    if (known >= 0) return left.splice(known, 1)[0].spot;
    const supply = sold.find((pile) => pile.gone > 0 && pile.card === card);
    if (supply) {
      supply.gone--;
      return supply.spot;
    }
    const pid = Number(zone.split(":")[1] ?? ME);
    if (pid !== ME && players[pid].was.handSize > 0) return `foehand:${pid}`;
    if (drew && zone === "hand") return `deck:${ME}`;
    return drawn.length > 0 ? `deck:${drawn.includes(pid) ? pid : drawn[0]}` : null;
  };
  const moves = come.map((card) => ({ from: originOf(card), to: card.spot, card: card.card })).filter(({ from }) => from);
  const goalOf = (zone) => {
    const [kind, pid] = zone.split(":");
    if (kind === "cache" && players[pid].now.handSize > players[pid].was.handSize) return `foehand:${pid}`;
    return filled.length > 0 ? `deck:${filled[0]}` : "out";
  };
  moves.push(...left.map(({ spot, zone, card }) => ({ from: spot, to: goalOf(zone), card })));

  for (const { pid, now, was } of players) {
    if (now.life > 0 && (now.cell !== was.cell || now.lane !== was.lane)) moves.push({ from: `piece:${pid}`, to: `piece:${pid}` });
    now.tentacles.forEach((cell, index) => cell !== was.tentacles[index] && moves.push({ from: `tentacle:${pid}:${index}`, to: `tentacle:${pid}:${index}` }));
    for (const { token, owner, supply } of now.tokens) {
      const old = was.tokens.find((other) => other.token === token);
      if (old?.owner !== owner || old.supply !== supply) moves.push({ from: `token:${pid}:${token}`, to: `token:${pid}:${token}` });
    }
  }
  const ways = new Map();
  const pile = (spot) => spot.replace(/:\d+$/, "");
  return { moves: moves.filter(({ from, to }) => {
    const way = `${pile(from)} ${pile(to)}`;
    ways.set(way, (ways.get(way) ?? 0) + 1);
    return ways.get(way) <= MOST_TOGETHER;
  }), stay };
}
