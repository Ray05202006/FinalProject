// The C engine, compiled to WebAssembly. See web/bridge/bridge.c.

export async function loadEngine() {
  const response = await fetch("engine.wasm");
  if (!response.ok) throw new Error(`engine.wasm: ${response.status}`);
  const code = await response.arrayBuffer();
  const { instance } = await WebAssembly.instantiate(code, {});
  const wasm = instance.exports;
  wasm._initialize();
  const decoder = new TextDecoder();

  function read(address) {
    const memory = new Uint8Array(wasm.memory.buffer);
    return decoder.decode(memory.subarray(address, memory.indexOf(0, address)));
  }

  const { cards, characters, rules } = JSON.parse(read(wasm.web_catalog()));
  return {
    cards: cards.map((card, id) => ({ ...card, id })),
    characters,
    rules,
    start({ characters, relics, customRelics, seed }, rules) {
      const [a, b, c = 0, d = 0] = characters;
      return Boolean(wasm.web_start(characters.length, a, b, c, d, relics, customRelics, seed, rules));
    },
    choose: (value) => Boolean(wasm.web_choose(value)),
    advise: (level, seed) => wasm.web_advise(level, seed),
    view: (viewer) => JSON.parse(read(wasm.web_view(viewer))),
    takeEvents: () => read(wasm.web_events()).split("\n").filter(Boolean),
  };
}
