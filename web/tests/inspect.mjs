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

  return {
    start({ characters, relics, customRelics, seed }) {
      const [a, b, c = 0, d = 0] = characters;
      return Boolean(engine.test_start(characters.length, a, b, c, d, relics, customRelics, seed));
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
