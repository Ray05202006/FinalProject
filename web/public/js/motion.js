import { cardFace } from "./cards.js";
import { h } from "./dom.js";
import { betweenPoses, carriedPose, heldAt, pointAt, poseOf, roomOf, seen, shadowOf, transformOf } from "./pose.js";

// Moves things over the table. What a hand takes follows it until the hand lets go, and from
// there it only sinks into its place. What nobody holds goes from its old place to the new one.

const LIFT_TIME = 130;     // until a thing that was taken has its size and lean in the hand
const SINK_TIME = 110;     // from where the hand let go into the place
const BACK_TIME = 150;
const TRIP_TIME = 200;     // a choice that was made without carrying the thing
const TRIP_HEIGHT = 26;
const GROWTH = 1.05;
// So wide are things in a hand at least that a finger does not hide them.
const BESIDE_FINGER = [[".card", 72], [".figure", 56], [".token, .tentacle, .relic", 36]];

const FRESH = { width: 84, height: 118 };  // a card that lies nowhere yet

const PILES = { discard: "pile:discard", meta: "pile:meta", deck: "pile:deck", cache: "pile:cache" };
const THINGS = ".card:not(.none), .token, .tentacle, .relic, .figure";
const COUNTED = ["hand", "ultimate", "supply", "revealed"];  // spots with a number that is no player

const still = matchMedia("(prefers-reduced-motion: reduce)");
const shows = (element) => element?.getClientRects().length > 0;

// What can be lifted of something that has a key, if anything: the top card of a pile or of
// a metamorphosis card on the table, the figure of a player. The cards that were just laid
// down go together.
export function thingIn(element) {
  if (!element || element.matches(".cell, .seat, .heap, .context, .laid")) return null;
  if (element.matches(`${THINGS}, .laid-out`)) return element.matches(".relic:not([aria-label*='：'])") ? null : element;
  if (element.matches(".ability")) return [...element.querySelectorAll(".card")].at(-1);
  return element.querySelector(element.matches(".pile") ? ".top > .card:not(.none, .below)" : THINGS);
}

// The place on the table that a spot stands for. Cards in a closed pile lie where the pile
// does, and what lies nowhere on the table is with its player.
function findSpot(table, spot) {
  const [kind, pid] = spot.split(":");
  const places = [`[data-spot~="${spot}"]`, PILES[kind] && `[data-key="${PILES[kind]}:${pid}"]`, kind === "ultimate" && '[data-key="pile:ultimate:0"]',
    kind === "out" && "[data-zone=out]", !COUNTED.includes(kind) && pid >= 0 && `[data-key="seat:${pid}"]`];
  for (const place of places.filter(Boolean)) {
    const found = [...table.querySelectorAll(place)].find(shows);
    if (found) return found;
  }
  return null;
}

// Whether the hand has carried what moves. Equal cards of a pile stand for each other.
export function isCarried(held, { from, card }) {
  const pile = (spot) => spot.replace(/:\d+$/, "");
  return held.parts.some(({ spot }) => spot === from) || held.spots.some((spot) => spot === from || (card !== undefined && card === held.card && pile(spot) === pile(from)));
}

export function createMotion() {
  const air = h("div", { class: "air" });
  document.body.append(air);
  const flights = new Set();

  // A copy that floats over the page and looks like the thing. It keeps the size that the thing
  // has there and is scaled, so that nothing in it shifts when it grows.
  function copyOf(thing, size) {
    const copy = thing.cloneNode(true);
    const style = getComputedStyle(thing);
    for (const element of [copy, ...copy.querySelectorAll("*")]) {
      for (const name of ["data-key", "data-does", "data-spot", "data-holds", "tabindex", "aria-label"]) element.removeAttribute(name);
    }
    for (const element of copy.querySelectorAll(".change, .sum")) element.remove();
    for (const name of ["--side", "--own"]) copy.style.setProperty(name, style.getPropertyValue(name));
    copy.classList.remove("selected", "can", "could", "rests", "away", "here");
    copy.classList.toggle("of-pile", Boolean(thing.closest(".pile")));
    copy.classList.add("ghost");
    copy.inert = true;
    copy.style.setProperty("--w", `${size.width}px`);
    copy.style.setProperty("--ratio", size.height / size.width);
    copy.style.width = `${size.width}px`;
    copy.style.height = `${size.height}px`;
    if (!thing.matches(".card")) copy.style.fontSize = style.fontSize;
    const cards = thing.querySelectorAll(".card");
    copy.querySelectorAll(".card").forEach((card, index) => {
      card.style.setProperty("--w", `${cards[index].offsetWidth}px`);
      card.style.margin = getComputedStyle(cards[index]).margin;
    });
    return copy;
  }

  // Moves a copy through poses. `end` leaves it where it goes to, at once.
  function fly(ghost, room, size, poses, { time, land = () => {} }) {
    air.append(ghost);
    const animation = ghost.animate(poses.map((pose) => ({ transform: transformOf(room, size, pose) })),
      { duration: still.matches ? 0 : time, easing: poses.length > 2 ? "ease-in-out" : "ease-out", fill: "both" });
    return new Promise((resolve) => {
      const flight = { ghost, end() {
        if (!flights.delete(flight)) return;
        animation.cancel();
        ghost.remove();
        land();
        resolve();
      } };
      flights.add(flight);
      animation.finished.then(flight.end, () => {});
    });
  }

  const finish = () => [...flights].forEach((flight) => flight.end());

  // ---------------------------------------------------------------- in the hand

  // Takes the thing at the point (x, y). `below` is what shows in its place meanwhile.
  function lift(thing, { x, y, finger, below }) {
    const table = thing.closest(".table");
    const room = roomOf(table);
    const home = poseOf(room, thing);
    const { u, v } = pointAt(room, home, x, y);
    const from = heldAt(home, u, v);
    const least = BESIDE_FINGER.find(([kind]) => thing.matches(kind))?.[1] ?? 0;
    const width = Math.max(from.width * GROWTH, finger ? least : 0);
    const stands = thing.matches(".figure");
    const drawn = { width: thing.offsetWidth, height: thing.offsetHeight };
    air.className = `air ${room.solid ? "view-3d" : "view-2d"}`;
    const ghost = copyOf(thing, drawn);
    ghost.classList.add("held");
    const shade = !room.solid ? null : h("div", { class: `shade ${stands ? "round" : ""}` });
    const held = { thing, table, room, ghost, shade, drawn, below, start: still.matches ? -Infinity : performance.now(),
      grip: { from, width, height: width * (from.height / from.width), stands }, card: Number(thing.dataset.card), x, y };
    held.spots = thing.closest("[data-spot]").dataset.spot.replace(/^pile:deck:/, "deck:").replace(/^pile:discard:(\d)$/, "discard:$1:0").split(" ");
    held.parts = [...thing.querySelectorAll(".card[data-spot]")].map((card) => ({ spot: card.dataset.spot, card, width: card.offsetWidth, height: card.offsetHeight,
      ...pointAt(room, home, ...Object.values(seen(room, poseOf(room, card)))) }));
    if (below) {
      below.classList.add("below");
      thing.before(below);
    }
    thing.classList.add("away");
    table.classList.add("holding");
    if (shade) air.append(shade);
    air.append(ghost);
    render(held);
    return held;
  }

  function render(held) {
    const { room, grip, drawn, x, y } = held;
    const part = Math.min(1, (performance.now() - held.start) / LIFT_TIME);
    held.pose = carriedPose(room, grip, x, y, 1 - (1 - part) ** 2);
    held.ghost.style.transform = transformOf(room, drawn, held.pose);
    if (held.shade) {
      const { width, height } = held.pose;
      const base = grip.stands ? { width, height: width * 0.5 } : { width, height };
      const pose = grip.stands ? heldAt(held.pose, held.pose.u, 1) : held.pose;
      held.shade.style.cssText = `width: ${base.width}px; height: ${base.height}px; opacity: ${held.pose.over}; transform: ${transformOf(room, base, { ...shadowOf(room, pose), ...base, v: grip.stands ? 0.5 : pose.v })}`;
    }
    cancelAnimationFrame(held.frame);
    if (part < 1) held.frame = requestAnimationFrame(() => render(held));
  }

  function follow(held, x, y) {
    held.x = x;
    held.y = y;
    render(held);
  }

  const middleOf = ({ room, pose }) => seen(room, heldAt(pose, 0.5, 0.5));

  const boundsOf = ({ ghost }) => ghost.getBoundingClientRect();

  // The hand lets go: from now on the thing is where it is.
  function letGo(held) {
    cancelAnimationFrame(held.frame);
    held.shade?.remove();
    held.ghost.classList.remove("held");
    held.table.classList.remove("holding");
  }

  function putBack(held, time = BACK_TIME) {
    letGo(held);
    const { thing, room, pose, below } = held;
    if (!thing.isConnected) {
      held.ghost.remove();
      return;
    }
    const home = heldAt(poseOf(room, thing), pose.u, pose.v);
    fly(held.ghost, room, held.drawn, [pose, home], { time, land() {
      thing.classList.remove("away");
      below?.remove();
    } });
  }

  // ---------------------------------------------------------------- from table to table

  // How a place looks as something that a card can go to: a pile, or a word like the hand of
  // an opponent, into which the card shrinks.
  function placeOf(room, element) {
    const thing = thingIn(element) ?? (element.matches(".pile") ? element.querySelector(".card") : element.matches(".out") ? element : null);
    if (thing) return { thing, pose: poseOf(room, thing) };
    const { left, top, width, height } = element.getBoundingClientRect();
    const size = Math.min(width, height, 40);
    return { thing: null, pose: { u: 0.5, v: 0.5, x: left + width / 2, y: top + height / 2, z: 0, lean: 0, turn: 0, width: size * 0.7, height: size } };
  }

  // The pose and the copy that a move begins with, when the hand has carried the thing.
  function handedOver(held, move) {
    if (!held || held.used || !isCarried(held, move)) return null;
    const part = held.parts.find(({ spot }) => spot === move.from);
    if (part) {
      const scale = held.pose.width / held.drawn.width;
      const size = { width: part.width, height: part.height };
      return { size, pose: { ...heldAt(held.pose, part.u, part.v), u: 0.5, v: 0.5, width: size.width * scale, height: size.height * scale }, ghost: copyOf(part.card, size) };
    }
    held.used = true;
    return { size: held.drawn, pose: held.pose, ghost: held.ghost };
  }

  // Lets things go from their places on the table `last` to those on the table `next`. The
  // result is fulfilled when they have arrived.
  function travel(last, next, { moves, stay }, { held, cards, time = TRIP_TIME }) {
    const [then, now] = [roomOf(last), roomOf(next)];
    air.className = `air ${now.solid ? "view-3d" : "view-2d"}`;
    const trips = [];
    const start = ({ from, to, card }, height) => {
      const target = findSpot(next, to);
      const handed = handedOver(held, { from, card });
      const source = handed ? null : findSpot(last, from);
      if (!target || (!handed && !source)) {
        handed?.ghost.remove();
        return;
      }
      const goal = placeOf(now, target);
      const origin = handed ?? placeOf(then, source);
      const shown = [goal.thing, origin.thing].find((thing) => thing?.matches(THINGS));
      const fresh = !handed && card !== undefined && !shown && cardFace(cards[card]);
      if (!handed && !shown && !fresh) return;
      const size = handed?.size ?? (fresh ? FRESH : { width: shown.offsetWidth, height: shown.offsetHeight });
      trips.push({ target, goal, origin, size, height, handed, ghost: handed?.ghost ?? copyOf(fresh || shown, size), old: cardUnder(last, target) });
    };
    for (const move of moves) start(move, TRIP_HEIGHT);
    for (const move of stay) if (move.from.startsWith("play:") && strayed(last, next, move, then, now)) start(move, 0);
    const shifts = still.matches ? [] : stay.filter(({ from, to }) => from !== to && from.startsWith("hand:")).map(({ from, to }) => [findSpot(last, from), findSpot(next, to)])
      .filter(([from, to]) => from && to).map(([from, to]) => ({ to, x: from.offsetLeft - to.offsetLeft }));

    if (held && !held.used) {
      // It went where nobody can see it, or into the place that it came from.
      const home = held.parts.length === 0 && held.thing.matches(".figure, .token, .tentacle, .instinct > .card") && next.querySelector(`[data-spot="${held.spots[0]}"]`);
      if (home) start({ from: held.spots[0], to: held.spots[0] }, 0);
      else held.ghost.remove();
    }
    for (const { goal, origin, old } of trips) {
      if (origin.thing && !origin.thing.closest(".pile")) origin.thing.classList.add("away");
      goal.thing?.classList.add("away");
      if (old) goal.thing.before(old);
    }
    const arrive = trips.map(({ goal, origin, size, height, handed, ghost, old }) => {
      const { u, v } = origin.pose;
      const to = heldAt(goal.pose, u, v);
      const poses = handed ? [origin.pose, to] : [origin.pose, betweenPoses(now, origin.pose, to, height), to];
      return fly(ghost, now, size, poses, { time: handed ? Math.min(time, SINK_TIME) : time, land() {
        goal.thing?.classList.remove("away");
        old?.remove();
      } });
    });
    const close = () => {
      for (const { to, x } of shifts) to.animate([{ translate: `${x}px 0` }, { translate: "0 0" }], { duration: TRIP_TIME, easing: "ease-out" });
    };
    return { close, arrived: Promise.all(arrive) };
  }

  // The card that a pile showed before the next one comes to lie on it.
  function cardUnder(last, target) {
    if (!target.matches(".pile")) return null;
    const old = last.querySelector(`.pile[data-key="${target.dataset.key}"] .top > .card:not(.below)`)?.cloneNode(true);
    old?.classList.add("below");
    old?.classList.remove("away");
    return old;
  }

  // Cards that were laid down join the others when they have been carried out.
  function strayed(last, next, { from, to }, then, now) {
    const [a, b] = [findSpot(last, from), findSpot(next, to)];
    if (!a?.matches(".card") || !b?.matches(".card")) return false;
    const [p, q] = [seen(then, poseOf(then, a)), seen(now, poseOf(now, b))];
    return Math.hypot(p.x - q.x, p.y - q.y) > 2;
  }

  // Which part of the area the player sees below the middle of what the hand holds.
  function restOn(held, area) {
    const { x, y } = middleOf(held);
    return pointAt(held.room, poseOf(held.room, area), x, y);
  }

  const restOf = (table, spot) => {
    const room = roomOf(table);
    const { x, y } = seen(room, poseOf(room, findSpot(table, spot)));
    return pointAt(room, poseOf(room, table.querySelector(".played")), x, y);
  };

  return { lift, follow, middleOf, boundsOf, letGo, putBack, restOn, restOf, travel, finish };
}
