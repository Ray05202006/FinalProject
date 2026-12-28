import { h } from "./dom.js";
import { describe, drawLoupe } from "./loupe.js";
import { thingIn } from "./motion.js";
import { drawBelow } from "./table.js";
import { readEffects } from "./ways.js";

// Turns touching, dragging, pointing and keys into choices. Whatever is touched is in the hand
// at once and follows it, whether it can be used or not. What the touch meant is told when it
// ends: hardly moved, it was a tap, which shows what the thing can do. A second tap, a button
// or letting go over a lit place does it, and letting go anywhere else puts the thing back.

const FINGER_SLOP = 10;    // a tap does not move farther
const MOUSE_SLOP = 5;
const PULL = 24;           // so far a finger draws a card out of a row that it slides along
const STICK = 6;           // a finger between two cards keeps the one that it has
const HOVER_DELAY = 130;
const GLIDE = 180;         // milliseconds for which a row of cards glides on
const MARGIN = 8;
const NEAR = 14;           // a card dropped this close to a place still lands there
const CAMERA = { yaw: 0, tilt: null };
const MAX_YAW = 14;
const MIN_ARM = 140;       // how near to its middle the table can be taken to turn it

const still = matchMedia("(prefers-reduced-motion: reduce)");

export function createTouch({ app, motion, act, takeBack, openPile, closeSpread, openLog, skip, switchLook, turned }) {
  const over = h("div", { class: "over" });
  document.body.append(over);
  let context = null;
  let selected = null;
  let press = null;
  let hovering = null;
  let hoverTimer = 0;
  let swallow = false;  // whether the click that ends this touch has been dealt with
  let down = false;  // while a button or a finger is down, the table must not be replaced
  let armed = false;
  const camera = { ...CAMERA };

  const find = (key) => app.querySelector(`[data-key="${CSS.escape(key)}"]`);
  const cardIn = (element) => (element.classList.contains("card") ? element : element.querySelector(".card, .figure"));

  // ---------------------------------------------------------------- what a thing can do

  function waysOf(key) {
    if (key === "played" && context.staged) return [{ path: [], title: "收回手上", to: ["hand"], effects: [], takeBack: true }];
    const aliases = context.spread?.items.find((item) => item.key === key)?.aliases ?? [];
    const name = [key, ...aliases].find((other) => context.things.has(other));
    return name ? [...context.things.get(name)].sort((a, b) => a.quiet - b.quiet) : [];
  }

  // Moving a piece is the same as touching the cell that it goes to, and the top card of the
  // discard pile is also one of its cards.
  function dragWays(key) {
    const top = key === "pile:discard:0" ? waysOf(`discard:0:${context.view.players[0].discard.length - 1}`) : [];
    return [...waysOf(key), ...top].filter(({ to }) => to.length > 0).concat([...context.things].filter(([cell]) => cell.startsWith("cell:"))
      .flatMap(([cell, ways]) => ways.filter(({ mover }) => mover === key).map((way) => ({ ...way, to: [cell] }))));
  }

  // The places on the screen where the thing can be dropped.
  function zonesOf(key, ways) {
    const zones = [];
    for (const way of ways) {
      for (const place of way.to) {
        for (const element of app.querySelectorAll(`[data-key="${place}"], [data-zone="${place}"]`)) {
          const rect = (element.matches(".pile") ? cardIn(element) : element).getBoundingClientRect();
          if (rect.width === 0 || zones.some((zone) => zone.element === element)) continue;
          zones.push({ way, element, rect });
        }
      }
    }
    // Where it is not clear what the card is played as, the table asks. The instinct asks when it
    // is put on the piece that it moves.
    const table = app.querySelector(key === "instinct" ? ".piece.can" : "[data-zone=play]");
    const open = ways.filter(({ quiet }) => !quiet);
    if (table && (key === "instinct" || (key.startsWith("hand:") && open.length > 1)) && !zones.some(({ element }) => element === table)) {
      zones.push({ ask: true, element: table, rect: table.getBoundingClientRect() });
    }
    return zones;
  }

  const nameZone = ({ ask, way }) => h("span", { class: "zone-words" }, ask ? h("strong", {}, "放下再選") : [h("strong", {}, way.title),
    readEffects(context.names, way).slice(0, 1).map(({ side, text }) => h("span", { class: `effect ${side}` }, text))]);

  function drawZones(key, ways, { live }) {
    const zones = zonesOf(key, ways);
    const named = new Set();
    for (const zone of zones) {
      const { way, rect } = zone;
      const properties = { class: `zone ${way?.quiet ? "faint" : ""}`, "data-path": way?.path.join("/"), vars: { x: `${rect.left}px`, y: `${rect.top}px`, w: `${rect.width}px`, h: `${rect.height}px` } };
      zone.mark = live
        ? h("div", properties)
        : h("button", { ...properties, type: "button", tabindex: -1, "aria-hidden": "true", onclick: () => !zone.ask && commit(way, key) });
      if (zone.ask && !live) continue;
      over.append(zone.mark);
      // The first place that has room for the words names the way.
      if (named.has(way)) continue;
      const words = nameZone(zone);
      zone.mark.append(words);
      if (words.offsetWidth <= zone.mark.clientWidth && words.offsetHeight <= zone.mark.clientHeight) named.add(way);
      else words.remove();
    }
    return zones;
  }

  // ---------------------------------------------------------------- picking up and reading

  function clear() {
    over.replaceChildren();
    for (const element of app.querySelectorAll(".selected")) element.classList.remove("selected");
    selected = null;
    hovering = null;
    if (armed) disarm();
  }

  function placeLoupe(loupe, element) {
    const anchor = (cardIn(element) ?? element).getBoundingClientRect();
    const { width, height } = loupe.getBoundingClientRect();
    const middle = anchor.left + anchor.width / 2;
    const left = Math.max(MARGIN, Math.min(innerWidth - width - MARGIN, middle - width / 2));
    const above = anchor.top - height - MARGIN;
    const below = anchor.bottom + MARGIN;
    let top = above >= MARGIN ? above : below + height <= innerHeight - MARGIN ? below : null;
    let side = left;
    if (top === null) {
      top = Math.max(MARGIN, Math.min(innerHeight - height - MARGIN, anchor.top));
      if (anchor.right + width + 2 * MARGIN <= innerWidth) side = anchor.right + MARGIN;
      else if (anchor.left - width - 2 * MARGIN >= 0) side = anchor.left - width - MARGIN;
    }
    loupe.style.setProperty("--x", `${Math.round(side)}px`);
    loupe.style.setProperty("--y", `${Math.round(top)}px`);
  }

  function showLoupe(key, passive) {
    const element = find(key);
    const about = describe(context, key);
    if (!element || !about) return null;
    const ways = waysOf(key);
    if (key.startsWith("cell:") && ways.length === 0) return null;
    const loupe = drawLoupe(context, about, ways, passive);
    loupe.addEventListener("click", (event) => {
      const chip = event.target.closest("[data-chip]");
      if (chip) commit(ways[chip.dataset.chip], key, event.detail === 0);
    });
    over.append(loupe);
    placeLoupe(loupe, element);
    return loupe;
  }

  function select(key, byKeyboard = false) {
    clear();
    const element = find(key);
    if (!element) return;
    selected = key;
    element.classList.add("selected");
    drawZones(key, waysOf(key), { live: false });
    const loupe = showLoupe(key, false);
    if (byKeyboard) loupe?.querySelector(".chip")?.focus();
  }

  const PILES = /^pile:(discard|meta|ultimate|cache):/;

  function tap(key, byKeyboard) {
    const usable = key.startsWith("piece:") && waysOf(key).length > 0;
    if (/^(piece|token|tentacle):/.test(key) && !usable) key = find(key).closest(".cell, .pile")?.dataset.key ?? key;
    // A cell with nothing to do there tells about whoever stands on it.
    if (key.startsWith("cell:") && waysOf(key).length === 0) key = find(key).querySelector(".piece")?.dataset.key.replace("piece", "seat") ?? key;
    if (PILES.test(key) && waysOf(key).length === 0) {
      clear();
      openPile(key);
      return;
    }
    if (selected !== key) {
      select(key, byKeyboard);
      return;
    }
    const open = waysOf(key).filter(({ quiet }) => !quiet);
    if (open.length === 1) commit(open[0], key, byKeyboard);
    else clear();
  }

  // ---------------------------------------------------------------- doing it

  // `held` is the thing when it was carried to where it goes.
  function commit(way, key, byKeyboard = false, held = null) {
    clear();
    if (way.takeBack) takeBack(byKeyboard, held);
    else act(way.path, byKeyboard, held);
  }

  // The end of a turn cannot be taken back, so it asks once more while something can be done.
  function endTurn(button) {
    const left = [...context.things.values()].some((ways) => ways.some(({ quiet }) => !quiet));
    if (!left || armed) return true;
    armed = true;
    button.classList.add("armed");
    button.querySelector("strong").textContent = "還能行動，確定結束？";
    return false;
  }

  function disarm() {
    armed = false;
    const button = app.querySelector(".answer.armed");
    if (!button) return;
    button.classList.remove("armed");
    button.querySelector("strong").textContent = "結束回合";
  }

  // ---------------------------------------------------------------- in the hand

  function pickUp(key, { clientX, clientY }) {
    const element = find(key);
    const thing = thingIn(element);
    if (!thing) return null;
    const below = element.matches(".pile") ? drawBelow(context, key) : null;
    return motion.lift(thing, { x: clientX, y: clientY, finger: press.finger, below });
  }

  // From here on the thing is on its way to somewhere.
  function takeOut() {
    clear();
    press.out = true;
    press.home = find(press.key).closest(".cell")?.getBoundingClientRect();
    press.zones = drawZones(press.key, dragWays(press.key), { live: true });
  }

  // The place below the hand, or else below the middle of what it holds. A piece that has not
  // left its cell goes nowhere yet, however near the next cell is.
  function aim({ clientX, clientY }) {
    const middle = motion.middleOf(press.held);
    const holds = ({ rect }, { x, y }, extra) => x >= rect.left - extra && x <= rect.right + extra && y >= rect.top - extra && y <= rect.bottom + extra;
    let hot = null;
    const stays = press.home && holds({ rect: press.home }, { x: clientX, y: clientY }, 0);
    for (const extra of stays ? [0] : [0, NEAR]) {
      for (const point of [{ x: clientX, y: clientY }, middle]) {
        hot ??= press.zones.filter((zone) => holds(zone, point, extra)).sort((a, b) => a.rect.width * a.rect.height - b.rect.width * b.rect.height)[0];
      }
    }
    if (hot !== press.hot) {
      press.hot?.mark.classList.remove("hot");
      press.caption?.remove();
      press.hot = hot;
      hot?.mark.classList.add("hot");
      press.caption = hot && nameZone(hot);
      if (hot) {
        press.caption.classList.add("caption");
        over.append(press.caption);
      }
    }
    if (hot) placeCaption(press.caption, motion.boundsOf(press.held));
  }

  // What letting go would do stands above the thing in the hand, where no finger hides it, and
  // never leaves the screen.
  function placeCaption(caption, { left, right, top, bottom }) {
    const [width, height] = [caption.offsetWidth, caption.offsetHeight];
    const x = Math.max(MARGIN, Math.min(innerWidth - width - MARGIN, (left + right - width) / 2));
    const y = top - height - MARGIN;
    caption.style.translate = `${x}px ${y >= MARGIN ? y : Math.min(innerHeight - height - MARGIN, bottom + MARGIN)}px`;
  }

  // A finger slides along the cards of the hand and has the one below it, or it draws a long
  // row of cards along, until it pulls one out.
  function slide({ clientX, clientY, timeStamp }) {
    const [x, y] = [clientX - press.x, clientY - press.y];
    if (press.row) {
      press.speed = (clientX - press.last.x) / Math.max(1, timeStamp - press.last.time);
      press.last = { x: clientX, time: timeStamp };
      press.row.scrollLeft = press.scrolled - x;
      return Math.abs(y) > PULL;
    }
    if (y < -PULL && -y > Math.abs(x) * 0.6) return true;
    const key = handKeyAt(clientX);
    if (key && key !== press.key) {
      clear();
      motion.putBack(press.held, 90);
      Object.assign(press, { x: clientX, y: clientY, key });
      press.held = pickUp(key, { clientX, clientY });
      showLoupe(key, true);
    }
    return false;
  }

  function putDown({ held, hot, key }) {
    if (hot && !hot.ask) {
      if (hot.element.dataset.zone === "play") held.rest = motion.restOn(held, hot.element);
      motion.letGo(held);
      commit(hot.way, key, false, held);
      return;
    }
    clear();
    if (hot) select(key);
    motion.putBack(held);
  }

  // The touch ends without having meant anything.
  function giveUp() {
    const held = press?.held;
    press?.turning?.view.classList.remove("turning");
    press = null;
    clear();
    if (held) motion.putBack(held);
  }

  // ---------------------------------------------------------------- the camera of the 3D table

  // The table turns with the side of it that the hand has.
  function turnCamera({ clientX, clientY }) {
    const { view, middle } = press.turning;
    const arm = press.y - middle;
    const turn = (clientX - press.x) / Math.max(Math.abs(arm), MIN_ARM) * (180 / Math.PI) * (arm < 0 ? -1 : 1);
    camera.yaw = Math.max(-MAX_YAW, Math.min(MAX_YAW, press.turning.yaw - turn));
    camera.tilt = Math.max(10, Math.min(52, press.turning.tilt - (clientY - press.y) / 8));
    applyCamera(view);
  }

  function applyCamera(view = app.querySelector(".view")) {
    if (!view) return;
    view.style.setProperty("--yaw", `${camera.yaw}deg`);
    if (camera.tilt === null) view.style.removeProperty("--tilt");
    else view.style.setProperty("--tilt", `${camera.tilt}deg`);
    view.classList.toggle("from-left", camera.yaw > 0);
  }

  // ---------------------------------------------------------------- pointers

  // The card of the hand below a finger that slides along it.
  function handKeyAt(x) {
    const cards = [...app.querySelectorAll(".hand .card:not(.laid)")];
    const at = x - app.querySelector(".hand").getBoundingClientRect().left;
    const indexAt = (place) => Math.max(0, cards.findLastIndex((card) => place >= card.offsetLeft));
    const now = cards.findIndex((card) => card.dataset.key === press.key);
    return now >= indexAt(at - STICK) && now <= indexAt(at + STICK) ? press.key : cards[indexAt(at)]?.dataset.key;
  }

  // What lies below the pointer. A tap goes through a figure that nobody can move now, because
  // it stands in front of cells and relics.
  function thingAt({ clientX, clientY, target }) {
    if (!target.closest(".piece:not(.movable)") || !(clientX || clientY)) return target.closest("[data-key]");
    return document.elementsFromPoint(clientX, clientY).find((element) => app.contains(element) && !element.closest(".piece:not(.movable)"))?.closest("[data-key]");
  }

  // A browser may hold back the click of a tap that follows a drag closely. So a finger that
  // lifts where it came down is the tap, and the click after it does not count.
  const TAPPED = "[data-key], [data-way], [data-chip], [data-close], [data-open], .zone";
  let finger = null;
  document.addEventListener("pointerdown", (event) => {
    swallow = false;
    down = true;
    finger = event.pointerType !== "mouse" && event.isPrimary ? { target: event.target, x: event.clientX, y: event.clientY } : null;
  }, true);

  for (const type of ["pointerup", "pointercancel"]) document.addEventListener(type, () => setTimeout(() => { down = false; }), true);

  document.addEventListener("click", (event) => {
    if (!swallow || !event.isTrusted || event.detail === 0) return;
    swallow = false;
    event.stopImmediatePropagation();
    event.preventDefault();
  }, true);

  function finishTap({ clientX, clientY }) {
    const start = finger;
    finger = null;
    if (!start || Math.hypot(clientX - start.x, clientY - start.y) >= FINGER_SLOP || !start.target.closest(TAPPED)) return;
    swallow = true;
    start.target.dispatchEvent(new MouseEvent("click", { bubbles: true, cancelable: true, detail: 1, clientX, clientY }));
  }

  app.addEventListener("pointerdown", (event) => {
    if (event.button !== 0 || !context || press || event.target.closest("[data-way]")) return;
    clearTimeout(hoverTimer);
    const element = event.target.closest("[data-key]");
    const key = element?.dataset.key;
    const { pointerId: id, clientX: x, clientY: y } = event;
    press = { id, x, y, key, finger: event.pointerType !== "mouse", again: selected !== null && selected === key };
    if (!key) {
      const view = app.querySelector(".view");
      if (!event.target.closest(".view-3d .room") || event.target.closest(".spread")) return;
      const { top, height } = view.querySelector(".plane").getBoundingClientRect();
      press.turning = { view, middle: top + height / 2, yaw: camera.yaw, tilt: camera.tilt ?? parseFloat(getComputedStyle(view).getPropertyValue("--tilt")) };
      view.classList.add("turning");
      return;
    }
    const row = press.finger ? element.closest(".spread-cards") : null;
    if (row && row.scrollWidth > row.clientWidth) Object.assign(press, { row, scrolled: row.scrollLeft, last: { x, time: event.timeStamp } });
    press.hand = press.finger && Boolean(element.closest(".hand"));
    press.held = pickUp(key, event);
    if (press.hand) {
      clear();
      showLoupe(key, true);
    }
  });

  // Without this a browser keeps the first movements of a finger to itself, until it is sure
  // that they are no tap.
  app.addEventListener("touchstart", (event) => {
    if ((press?.held || press?.turning) && event.cancelable) event.preventDefault();
  }, { passive: false });

  document.addEventListener("pointermove", (event) => {
    if (!press || event.pointerId !== press.id) return;
    if (event.buttons === 0) {  // let go where the page could not see it
      giveUp();
      return;
    }
    const { clientX, clientY } = event;
    press.far ||= Math.hypot(clientX - press.x, clientY - press.y) >= (press.finger ? FINGER_SLOP : MOUSE_SLOP);
    if (press.turning) turnCamera(event);
    if (!press.held) return;
    motion.follow(press.held, clientX, clientY);
    if (!press.out && (press.hand || press.row ? slide(event) : press.far)) takeOut();
    if (press.out) aim(event);
  });

  document.addEventListener("pointerup", (event) => {
    if (!press || event.pointerId !== press.id) {
      finishTap(event);
      return;
    }
    const touch = press;
    const { held, hand, key, again, far, out, turning, row, speed } = touch;
    press = null;
    if (turning) {
      turning.view.classList.remove("turning");
      turned();
    }
    if (out) putDown(touch);
    else if (hand) {
      if (far || !again) select(key);
      else {
        selected = key;
        tap(key, false);
      }
    } else if (row && far) row.scrollBy({ left: -speed * GLIDE, behavior: still.matches ? "auto" : "smooth" });
    if (out || hand || far) swallow = true;
    else finishTap(event);
    if (held && !out) motion.putBack(held, 90);
  });

  document.addEventListener("pointercancel", (event) => {
    if (press?.id === event.pointerId) giveUp();
  });

  app.addEventListener("dblclick", (event) => {
    if (event.target.closest("[data-key], [data-way]") || !event.target.closest(".view-3d .room")) return;
    Object.assign(camera, CAMERA);
    applyCamera();
    turned();
  });

  app.addEventListener("click", (event) => {
    if (!context) return;
    const byKeyboard = event.detail === 0;
    const direct = event.target.closest("[data-way]");
    if (direct) {
      if (direct.classList.contains("last") && !endTurn(direct)) return;
      act(direct.dataset.way.split("/").map(Number), byKeyboard);
      return;
    }
    if (event.target.closest("[data-close=spread]")) closeSpread();
    else if (event.target.closest("[data-open=log]")) openLog();
    else if (event.target.closest("[data-open=skip]")) skip();
    else {
      const thing = thingAt(event);
      if (thing) tap(thing.dataset.key, byKeyboard);
      else clear();
    }
  });

  // Pointing at something with a mouse shows it large, without picking it up.
  app.addEventListener("pointerover", (event) => {
    if (event.pointerType !== "mouse" || press || selected || !context) return;
    const key = thingAt(event)?.dataset.key;
    if (key === hovering) return;
    clearTimeout(hoverTimer);
    if (hovering) over.replaceChildren();  // only what the pointer has shown, a button may still wait for its second tap
    hovering = key ?? null;
    if (key && (!key.startsWith("piece:") || waysOf(key).length > 0)) hoverTimer = setTimeout(() => hovering === key && !press && !selected && showLoupe(key, true), HOVER_DELAY);
  });

  // ---------------------------------------------------------------- keys

  // The nearest thing in the direction of the arrow.
  function step(x, y) {
    const all = [...document.querySelectorAll(".over .chip, .table .answer, .table [data-key], .table [data-close]")]
      .filter((element) => element.tabIndex >= 0 || element.matches(".seat")).map((element) => (element.matches(".seat") ? element.querySelector(".seat-main") : element));
    const from = all.includes(document.activeElement) ? document.activeElement : null;
    if (!from) {
      (app.querySelector(".hand .can") ?? app.querySelector(".answer") ?? all[0])?.focus();
      return;
    }
    const centre = (element) => {
      const { left, top, width, height } = element.getBoundingClientRect();
      return element.closest(".hand") ? [left + 10, top + height / 2] : [left + width / 2, top + height / 2];
    };
    const [fromX, fromY] = centre(from);
    let best = null;
    let least = Infinity;
    for (const element of all) {
      const [toX, toY] = centre(element);
      const along = (toX - fromX) * x + (toY - fromY) * y;
      const aside = Math.abs((toX - fromX) * y) + Math.abs((toY - fromY) * x);
      if (element === from || along <= 2 || aside > along * 3) continue;
      if (along + aside * 2 < least) {
        least = along + aside * 2;
        best = element;
      }
    }
    best?.focus();
  }

  const ARROWS = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] };

  document.addEventListener("keydown", (event) => {
    if (!context || event.ctrlKey || event.metaKey || event.altKey || document.querySelector("dialog") || event.target.closest?.("select")) return;
    const { key } = event;
    if (ARROWS[key]) {
      event.preventDefault();
      step(...ARROWS[key]);
    } else if (key === "Escape") {
      const back = selected && find(selected);
      if (press) giveUp();
      if (selected) clear();
      else closeSpread();
      (back?.matches(".seat") ? back.querySelector(".seat-main") : back)?.focus();
    } else if (/^[1-9]$/.test(key)) {
      (selected ? over.querySelectorAll(".chip") : app.querySelectorAll(".answer"))[key - 1]?.click();
    } else if (key === "e" || key === "E") {
      app.querySelector(".answer.last")?.click();
    } else if (key === "v" || key === "V") {
      switchLook();
    } else if ((key === "Enter" || key === " ") && event.target.matches?.("[role=button]")) {
      event.preventDefault();
      event.target.click();
    }
  });

  addEventListener("resize", giveUp);

  return {
    get holding() {
      return down;
    },
    applyCamera,
    // After the table was drawn anew.
    refresh(next, byKeyboard) {
      const kept = selected;
      if (press?.held && !press.held.thing.isConnected) giveUp();
      clear();
      context = next;
      if (kept && find(kept)) select(kept);
      else if (byKeyboard) (app.querySelector(".hand .can") ?? app.querySelector(".answer"))?.focus({ preventScroll: true });
    },
    stop() {
      giveUp();
      context = null;
    },
    clear: giveUp,
  };
}
