// Wraps the test build of the engine, which also tells what no player may see.
import { readFile } from "node:fs/promises";

export async function openEngine(path) {
  const { instance } = await WebAssembly.instantiate(await readFile(path), {});
  const engine = instance.exports;
  engine._initialize();
  const decoder = new TextDecoder();

  function bytes(address) {
    const memory = new Uint8Array(engine.memory.buffer);
    return memory.subarray(address, memory.indexOf(0, address));
  }

  const four = ([a, b, c = 0, d = 0]) => [a, b, c, d];
  return {
    rules: JSON.parse(decoder.decode(bytes(engine.web_catalog()))).rules,
    // What the page itself is told, for one player.
    startPage: ({ characters, relics, customRelics, seed }, rules = 0) =>
      Boolean(engine.web_start(characters.length, ...four(characters), relics, customRelics, seed, rules)),
    chooseOnPage: (value) => Boolean(engine.web_choose(value)),
    adviseOnPage: (level, seed) => engine.web_advise(level, seed),
    view: (viewer) => JSON.parse(decoder.decode(bytes(engine.web_view(viewer)))),
    // rules: 0 for the present ones
    start({ characters, relics, customRelics, seed }, rules = 0) {
      return Boolean(engine.test_start(characters.length, ...four(characters), relics, customRelics, seed, rules));
    },
    choose: (value) => Boolean(engine.test_choose(value)),
    advise: (level, seed) => engine.test_advise(level, seed),
    legal() {
      const count = engine.test_count();
      return Array.from(new Int32Array(engine.memory.buffer, engine.test_values(), count));
    },
    isMenu: () => Boolean(engine.test_is_menu()),
    state: () => decoder.decode(bytes(engine.test_state())),
    turn: () => engine.test_turn(),
    winner: () => engine.test_winner(),
    actor: () => engine.test_actor(),
    dumpBytes: () => bytes(engine.test_dump()),
    dump: () => decoder.decode(bytes(engine.test_dump())),
  };
}
