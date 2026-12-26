import { h } from "./dom.js";
import { describe, drawLoupe } from "./loupe.js";
import { readEffects } from "./ways.js";

// Turns touching, dragging, pointing and keys into choices. A tap picks a thing up and shows
// what it can do; only a second tap, a button or dropping it on a lit place does it.

const FINGER_SLOP = 10;
const MOUSE_SLOP = 5;
const LIFT = 24;           // how far a finger pulls a card out of the hand
const HOVER_DELAY = 130;
const MARGIN = 8;
const NEAR = 14;           // a card dropped this close to a place still lands there
const CAMERA = { yaw: 0, tilt: null };
const MAX_YAW = 14;

const still = matchMedia("(prefers-reduced-motion: reduce)");

export function createTouch({ app, act, takeBack, openPile, closeSpread, openLog, skip, switchLook }) {
  const over = h("div", { class: "over" });
  document.body.append(over);
  let context = null;
  let selected = null;
  let press = null;
  let hovering = null;
  let hoverTimer = 0;
  let swallow = false;  // whether the click that ends this touch has been dealt with
  let held = false;  // while a button or a finger is down, the table must not be replaced
  let busy = false;
  let armed = false;
  const camera = { ...CAMERA };

  const find = (key) => app.querySelector(`[data-key="${CSS.escape(key)}"]`);
  const cardIn = (element) => (element.classList.contains("card") ? element : element.querySelector(".card, .figure"));

  // ---------------------------------------------------------------- what a thing can do

  function waysOf(key) {
    if (key === "played" && context.staged) return [{ path: [], title: "收回手上", to: ["hand"], effects: [], takeBack: true }];
    const aliases = context.spread?.items.find((item) => item.key === key)?.aliases ?? [];
    const name = [key, ...aliases].find((other) => context.things.has(other));
    return name ? [...context.things.get(name)].sort((a, b) => a.focus - b.focus) : [];
  }

  // Moving a piece is the same as touching the cell that it goes to.
  function dragWays(key) {
    if (!key.startsWith("piece:")) return waysOf(key).filter(({ to }) => to.length > 0);
    return [...context.things].filter(([cell]) => cell.startsWith("cell:"))
      .flatMap(([cell, ways]) => ways.filter(({ mover }) => mover === key).map((way) => ({ ...way, to: [cell] })));
  }

  // The places on the screen where the thing can be dropped.
  function zonesOf(key, ways) {
    const zones = [];
    for (const way of ways) {
      let labelled = false;
      for (const place of way.to) {
        for (const element of app.querySelectorAll(`[data-key="${place}"], [data-zone="${place}"]`)) {
          const rect = (element.matches(".pile") ? cardIn(element) : element).getBoundingClientRect();
          if (rect.width === 0 || zones.some((zone) => zone.element === element)) continue;
          zones.push({ way, element, rect, labelled: !labelled });
          labelled = true;
        }
      }
    }
    // Where it is not clear what the card is played as, the table asks.
    const table = app.querySelector("[data-zone=play]");
    const open = ways.filter(({ focus }) => !focus);
    if (key.startsWith("hand:") && open.length > 1 && !zones.some(({ element }) => element === table)) {
      zones.push({ ask: true, element: table, rect: table.getBoundingClientRect(), labelled: true });
    }
    return zones;
  }

  function drawZones(key, ways, { live }) {
    const zones = zonesOf(key, ways);
    for (const zone of zones) {
      const { way, rect, labelled } = zone;
      const words = labelled && (zone.ask ? [h("strong", {}, "放下再選")] : [h("strong", {}, way.title),
        ...readEffects(context.names, way).slice(0, 1).map(({ side, text }) => h("span", { class: `effect ${side}` }, text))]);
      const properties = { class: `zone ${way?.focus ? "faint" : ""}`, "data-path": way?.path.join("/"), vars: { x: `${rect.left}px`, y: `${rect.top}px`, w: `${rect.width}px`, h: `${rect.height}px` } };
      zone.mark = live
        ? h("div", properties, words && h("span", { class: "zone-words" }, words))
        : h("button", { ...properties, type: "button", tabindex: -1, "aria-hidden": "true", onclick: () => !zone.ask && commit(way, key) }, words && h("span", { class: "zone-words" }, words));
      if (!zone.ask || live) over.append(zone.mark);
    }
    return zones;
  }

  // ---------------------------------------------------------------- picking up and reading

  function clear() {
    over.replaceChildren();
    for (const element of app.querySelectorAll(".selected, .peek, .lifted")) element.classList.remove("selected", "peek", "lifted");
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

  const PILES = /^pile:(discard|meta|ultimate):/;

  function tap(key, byKeyboard) {
    if (key.startsWith("piece:")) key = find(key).closest(".cell").dataset.key;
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
    const open = waysOf(key).filter(({ focus }) => !focus);
    if (open.length === 1) commit(open[0], key, byKeyboard);
    else clear();
  }

  // ---------------------------------------------------------------- doing it

  function commit(way, key, byKeyboard = false, from = null) {
    if (busy) return;
    const element = find(key);
    const card = element && cardIn(element);
    const target = way.to.map((place) => app.querySelector(`[data-key="${place}"], [data-zone="${place}"]`)).find((place) => place?.getBoundingClientRect().width > 0);
    const start = from ?? card?.getBoundingClientRect();
    const finish = () => {
      busy = false;
      if (!context) return;
      clear();
      if (way.takeBack) takeBack(byKeyboard);
      else act(way.path, byKeyboard);
    };
    const flying = card && target && card.classList.contains("card") && !still.matches;
    if (!flying) {
      finish();
      return;
    }
    busy = true;
    clear();
    const ghost = makeGhost(card, start);
    element.classList.add("lifted");
    const end = target.getBoundingClientRect();
    const x = end.left + end.width / 2 - start.left - start.width / 2;
    const y = end.top + end.height / 2 - start.top - start.height / 2;
    ghost.animate([{ transform: "none" }, { transform: `translate(${x}px, ${y}px) scale(0.6)`, opacity: 0.7 }], { duration: 170, easing: "ease-in" })
      .finished.then(finish, finish);
  }

  function makeGhost(card, rect) {
    const ghost = card.cloneNode(true);
    ghost.removeAttribute("data-key");
    ghost.removeAttribute("data-does");
    ghost.setAttribute("aria-hidden", "true");
    ghost.classList.remove("selected", "peek", "lifted", "can");
    ghost.classList.add("ghost");
    for (const [name, value] of [["x", rect.left], ["y", rect.top], ["w", rect.width]]) ghost.style.setProperty(`--${name}`, `${value}px`);
    over.append(ghost);
    return ghost;
  }

  // The end of a turn cannot be taken back, so it asks once more while something can be done.
  function endTurn(button) {
    const left = [...context.things.values()].some((ways) => ways.some(({ focus }) => !focus));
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

  // ---------------------------------------------------------------- dragging

  function startDrag(key, event) {
    const ways = dragWays(key);
    const element = find(key);
    if (ways.length === 0 || !element) return false;
    clear();
    const card = cardIn(element);
    const rect = card.getBoundingClientRect();
    const size = Math.max(rect.width, card.classList.contains("figure") ? 0 : 76);
    const box = { width: size, height: size * (rect.height / rect.width) };
    const ghost = makeGhost(card, { left: 0, top: 0, width: size });
    ghost.classList.add("dragged");
    element.classList.add("lifted");
    press.drag = { key, element, ghost, box, home: rect, zones: drawZones(key, ways, { live: true }), hot: null };
    over.append(ghost);
    moveDrag(event);
    return true;
  }

  // A finger hides what is below it, so there the card is held above the finger.
  function moveDrag({ clientX, clientY }) {
    const { drag, finger } = press;
    drag.x = clientX - drag.box.width / 2;
    drag.y = clientY - (finger ? drag.box.height * 0.92 : drag.box.height / 2);
    drag.ghost.style.setProperty("--x", `${drag.x}px`);
    drag.ghost.style.setProperty("--y", `${drag.y}px`);
    const points = [[clientX, clientY], [drag.x + drag.box.width / 2, drag.y + drag.box.height / 2]];
    const holds = ({ rect }, [x, y], extra) => x >= rect.left - extra && x <= rect.right + extra && y >= rect.top - extra && y <= rect.bottom + extra;
    let hot = null;
    for (const extra of [0, NEAR]) {
      for (const point of finger ? points.reverse() : points) {
        hot ??= drag.zones.filter((zone) => holds(zone, point, extra)).sort((a, b) => a.rect.width * a.rect.height - b.rect.width * b.rect.height)[0];
      }
    }
    if (hot === drag.hot) return;
    drag.hot?.mark.classList.remove("hot");
    hot?.mark.classList.add("hot");
    drag.hot = hot ?? null;
  }

  function drop() {
    const { key, hot, x, y, box, home, ghost } = press.drag;
    if (hot?.ask) {
      select(key);
    } else if (hot) {
      commit(hot.way, key, false, { left: x, top: y, width: box.width, height: box.height });
    } else {
      const back = () => clear();
      if (still.matches) back();
      else {
        ghost.animate([{ transform: "none" }, { transform: `translate(${home.left - x}px, ${home.top - y}px)` }], { duration: 160, easing: "ease-out" }).finished.then(back, back);
      }
    }
  }

  // ---------------------------------------------------------------- the camera of the 3D table

  function turnCamera({ clientX, clientY }) {
    const view = app.querySelector(".view");
    camera.yaw = Math.max(-MAX_YAW, Math.min(MAX_YAW, press.yaw - (clientX - press.x) / 12));
    camera.tilt = Math.max(10, Math.min(52, press.tilt - (clientY - press.y) / 8));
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
    const cards = [...app.querySelectorAll(".hand .card")];
    const places = cards.map((card) => card.offsetLeft);
    const at = x - app.querySelector(".hand").getBoundingClientRect().left;
    let index = places.findLastIndex((place) => at >= place);
    if (index < 0) index = 0;
    return cards[index]?.dataset.key;
  }

  function peek(key) {
    if (press.key === key && find(key)?.classList.contains("peek")) return;
    const again = selected === key;
    clear();
    if (again) selected = key;
    press.key = key;
    find(key)?.classList.add("peek");
    showLoupe(key, true);
  }

  // A browser may hold back the click of a tap that follows a drag closely. So a finger that
  // lifts where it came down is the tap, and the click after it does not count.
  const TAPPED = "[data-key], [data-way], [data-chip], [data-close], [data-open], .zone";
  let finger = null;
  document.addEventListener("pointerdown", (event) => {
    swallow = false;
    held = true;
    finger = event.pointerType === "touch" && event.isPrimary ? { target: event.target, x: event.clientX, y: event.clientY } : null;
  }, true);

  for (const type of ["pointerup", "pointercancel"]) document.addEventListener(type, () => setTimeout(() => { held = false; }), true);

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
    start.target.dispatchEvent(new MouseEvent("click", { bubbles: true, cancelable: true, detail: 1 }));
  }

  app.addEventListener("pointerdown", (event) => {
    if (event.button !== 0 || !context || press) return;
    const element = event.target.closest("[data-key]");
    if (event.target.closest("[data-way]")) return;
    clearTimeout(hoverTimer);
    const touching = event.pointerType === "touch";
    press = { id: event.pointerId, x: event.clientX, y: event.clientY, finger: touching, key: element?.dataset.key, hand: touching && Boolean(element?.closest(".hand")),
      again: selected !== null && selected === element?.dataset.key };
    if (press.hand) peek(press.key);
    else if (!element && event.target.closest(".view-3d .room") && !event.target.closest(".spread")) {
      press.turning = true;
      press.yaw = camera.yaw;
      press.tilt = camera.tilt ?? parseFloat(getComputedStyle(app.querySelector(".view")).getPropertyValue("--tilt"));
    }
  });

  document.addEventListener("pointermove", (event) => {
    if (!press || event.pointerId !== press.id) return;
    if (press.drag) {
      moveDrag(event);
      return;
    }
    const x = event.clientX - press.x;
    const y = event.clientY - press.y;
    if (press.hand) {
      if (y < -LIFT && -y > Math.abs(x) * 0.6 && !press.stuck) press.stuck = !startDrag(press.key, event);
      else if (Math.abs(x) > FINGER_SLOP) {
        const key = handKeyAt(event.clientX);
        if (key && key !== press.key) {
          press.slid = true;
          press.stuck = false;
          press.y = event.clientY;
          peek(key);
        }
      }
      return;
    }
    if (Math.hypot(x, y) < (press.finger ? FINGER_SLOP : MOUSE_SLOP)) return;
    press.moved = true;
    if (press.turning) turnCamera(event);
    else if (press.key && !press.stuck) press.stuck = !startDrag(press.key, event);
  });

  document.addEventListener("pointerup", (event) => {
    if (!press || event.pointerId !== press.id) {
      finishTap(event);
      return;
    }
    const { drag, hand, slid, key, again, moved } = press;
    if (drag) drop();
    else if (hand) {
      if (slid || !again) select(key);
      else {
        selected = key;
        tap(key, false);
      }
    }
    press = null;
    if (drag || hand || moved) swallow = true;
    else finishTap(event);
  });

  document.addEventListener("pointercancel", (event) => {
    if (press?.id !== event.pointerId) return;
    press = null;
    clear();
  });

  app.addEventListener("dblclick", (event) => {
    if (event.target.closest("[data-key], [data-way]") || !event.target.closest(".view-3d .room")) return;
    Object.assign(camera, CAMERA);
    applyCamera();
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
      const thing = event.target.closest("[data-key]");
      if (thing) tap(thing.dataset.key, byKeyboard);
      else clear();
    }
  });

  // Pointing at something with a mouse shows it large, without picking it up.
  app.addEventListener("pointerover", (event) => {
    if (event.pointerType !== "mouse" || press || selected || !context) return;
    const key = event.target.closest("[data-key]")?.dataset.key;
    if (key === hovering) return;
    clearTimeout(hoverTimer);
    if (hovering) clear();
    hovering = key ?? null;
    if (key && !key.startsWith("piece:")) hoverTimer = setTimeout(() => hovering === key && !press && !selected && showLoupe(key, true), HOVER_DELAY);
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
      press = null;
      const back = selected && find(selected);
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

  addEventListener("resize", () => {
    press = null;
    clear();
  });

  return {
    get holding() {
      return held || busy;
    },
    // After the table was drawn anew.
    refresh(next, byKeyboard) {
      const kept = selected;
      clear();
      context = next;
      applyCamera();
      if (kept && find(kept)) select(kept);
      else if (byKeyboard) (app.querySelector(".hand .can") ?? app.querySelector(".answer"))?.focus({ preventScroll: true });
    },
    stop() {
      clear();
      context = null;
    },
    clear,
  };
}
