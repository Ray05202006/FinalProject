import { load, save } from "./storage.js";

export const ME = 0;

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

  static resume(engine) {
    const saved = load("game");
    if (!saved || saved.version !== engine.version) return null;
    const session = new Session(engine, saved.setup);
    for (const value of saved.choices) session.apply(value);
    session.refresh();
    return session;
  }

  static hasSaved(engine) {
    const saved = load("game");
    return saved?.version === engine.version && !saved.finished;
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
    save("game", { version: this.engine.version, setup, choices, finished: view.over });
  }

  get waitsForMe() {
    return !this.view.over && this.view.actor === ME;
  }

  get news() {
    return this.events.slice(this.seen);
  }
}
