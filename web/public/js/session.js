import { isSkill } from "./cards.js";
import { load, save } from "./storage.js";

export const ME = 0;

// The last page that saved no look of the table, by the checksum of its engine. It plays
// by the first of the rules below.
const PAGE_WITHOUT_LOOKS = 2293222315;

// Goes up when the engine asks for other choices than before. Games that were saved without
// a number come from before the second change:
// 2: Little Red Hood is not asked to discard a skill card against damage of 0.
const RULES = 2;

// What everyone sees of the players, in numbers. When the choices of a saved game lead to
// something else today, other rules have decided them.
const lookOf = ({ turn, actor, players }) => [turn, actor, ...players.flatMap((player) =>
  [player.life, player.defense, player.energy, player.lane, player.cell, player.handSize, player.deckSize, player.discard.length])].join();

// Who had to answer damage of 0 by the first rules, right after the choice of `actor` that
// did it. Whoever answered more than 0 has already been asked.
function askedInVain({ engine, view }, actor, news) {
  const holds = (pile, fits) => pile.some((id) => fits(engine.cards[id]));
  return news.map((event) => event.match(/^玩家 (\d) 受到 0 點傷害/)).filter(Boolean).map(([, number]) => number - 1)
    .find((pid) => pid !== actor && holds(view.players[pid].metamorphosis, ({ name }) => name === "兜帽系統") &&
      holds(engine.view(pid).players[pid].hand, isSkill));
}

export const newSeed = () => Math.floor(Math.random() * 2 ** 31);

// One game: what was set up, every choice so far and what the engine told. The
// same setup and choices always lead to the same game, so this is all that has
// to be saved.
export class Session {
  constructor(engine, setup) {
    this.engine = engine;
    this.setup = setup;
    this.choices = [];
    this.events = [];
    this.seen = 0;  // events before the player's last choice
    this.action = null;  // what the player last chose from the menu
    this.begun = null;  // where the last action began: the choice before it and the table then
    if (!engine.start(setup)) throw new Error("these characters cannot play together");
    this.refresh();
  }

  static hasSaved() {
    return load("game")?.finished === false;
  }

  // The unfinished game, or null when it cannot go on by the rules of this engine. An answer
  // that is no longer asked for is left out, unless it did something.
  static resume(engine) {
    const { version, setup, choices, look, rules } = load("game");
    if (look === undefined && version !== PAGE_WITHOUT_LOOKS) return null;
    try {
      const session = new Session(engine, setup);
      let asked;
      for (const value of choices) {
        if (asked !== undefined) {
          if (value !== 0) return null;
          asked = undefined;
          continue;
        }
        const { view: { actor }, events: { length } } = session;
        session.apply(value);
        if (rules !== RULES) asked = askedInVain(session, actor, session.events.slice(length));
      }
      const view = { ...session.view, actor: asked ?? session.view.actor };
      return look === undefined || look === lookOf(view) ? session : null;
    } catch {
      return null;
    }
  }

  apply(value) {
    const mine = this.view.actor === ME;
    if (!this.engine.choose(value)) throw new Error(`the engine rejects ${value}`);
    if (mine) this.seen = this.events.length;
    if (this.view.decision?.choice === "MENU") {
      this.action = value;
      this.begun = { at: this.choices.length, view: this.view };
    }
    this.choices.push(value);
    this.refresh();
  }

  choose(path) {
    for (const value of path) this.apply(value);
    this.store();
  }

  // How many cards lie on the table for an attack, a defense or a move that has not been
  // carried out. Nothing hidden has come up, so they can go back to the hand.
  get staged() {
    const { view, begun } = this;
    if (view.decision?.state !== "PLAY_BASIC" || !view.decision.started || !begun) return 0;
    const [now, then] = [view.players[ME], begun.view.players[ME]];
    const count = now.play.length - then.play.length;
    return count > 0 && now.deckSize === then.deckSize && now.life === then.life && now.hand.length + count === then.hand.length ? count : 0;
  }

  // The place in the hand of the skill card that waits for a basic card.
  get laid() {
    return this.view.decision?.state === "PAY_BASIC" ? this.choices.at(-1) - 1 : -1;
  }

  // The engine has no way back from a card that was played, so the game is played again up
  // to the choice before it.
  takeBack() {
    if (!this.staged) return;
    const before = new Session(this.engine, this.setup);
    for (const value of this.choices.slice(0, this.begun.at)) before.apply(value);
    Object.assign(this, before);
    this.store();
  }

  // Lets the computer decide for whoever has to.
  playComputer() {
    this.choose([this.engine.advise(this.setup.level, this.choices.length + 1)]);
  }

  refresh() {
    this.events.push(...this.engine.takeEvents());
    this.view = this.engine.view(ME);
  }

  store() {
    const { setup, choices, view } = this;
    save("game", { setup, choices, look: lookOf(view), rules: RULES, finished: view.over });
  }

  get waitsForMe() {
    return !this.view.over && this.view.actor === ME;
  }

  get news() {
    return this.events.slice(this.seen);
  }
}
