import { load, save } from "./storage.js";

export const ME = 0;

// The last page that saved no look of the table, by the checksum of its engine. It plays
// by the same rules.
const PAGE_WITHOUT_LOOKS = 2293222315;

// What everyone sees of the players, in numbers. When the choices of a saved game lead to
// something else today, other rules have decided them.
const lookOf = ({ turn, actor, players }) => [turn, actor, ...players.flatMap((player) =>
  [player.life, player.defense, player.energy, player.lane, player.cell, player.handSize, player.deckSize, player.discard.length])].join();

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
    if (!engine.start(setup)) throw new Error("these characters cannot play together");
    this.refresh();
  }

  static hasSaved() {
    return load("game")?.finished === false;
  }

  // The unfinished game, or null when it cannot go on by the rules of this engine.
  static resume(engine) {
    const { version, setup, choices, look } = load("game");
    if (look === undefined && version !== PAGE_WITHOUT_LOOKS) return null;
    try {
      const session = new Session(engine, setup);
      for (const value of choices) session.apply(value);
      return look === undefined || look === lookOf(session.view) ? session : null;
    } catch {
      return null;
    }
  }

  apply(value) {
    const mine = this.view.actor === ME;
    if (!this.engine.choose(value)) throw new Error(`the engine rejects ${value}`);
    if (mine) this.seen = this.events.length;
    if (this.view.decision?.choice === "MENU") this.action = value;
    this.choices.push(value);
    this.refresh();
  }

  choose(value) {
    this.apply(value);
    this.store();
  }

  // Lets the computer decide for whoever has to.
  playComputer() {
    this.choose(this.engine.advise(this.setup.level, this.choices.length + 1));
  }

  refresh() {
    this.events.push(...this.engine.takeEvents());
    this.view = this.engine.view(ME);
  }

  store() {
    const { setup, choices, view } = this;
    save("game", { setup, choices, look: lookOf(view), finished: view.over });
  }

  get waitsForMe() {
    return !this.view.over && this.view.actor === ME;
  }

  get news() {
    return this.events.slice(this.seen);
  }
}
