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

  return {
    ...JSON.parse(read(wasm.web_catalog())),  // cards and characters
    version: checksum(new Uint8Array(code)),
    hasRelics: (players, custom) => Boolean(wasm.web_has_relics(players, custom)),
    start({ characters, relics, customRelics, seed }) {
      const [a, b, c = 0, d = 0] = characters;
      return Boolean(wasm.web_start(characters.length, a, b, c, d, relics, customRelics, seed));
    },
    choose: (value) => Boolean(wasm.web_choose(value)),
    advise: (level, seed) => wasm.web_advise(level, seed),
    view: (viewer) => JSON.parse(read(wasm.web_view(viewer))),
    takeEvents: () => read(wasm.web_events()).split("\n").filter(Boolean),
  };
}

// Tells apart two builds of the engine, so that a saved game is only continued
// by the build that played it.
function checksum(bytes) {
  let sum = 0x811c9dc5;
  for (const byte of bytes) sum = Math.imul(sum ^ byte, 0x01000193) >>> 0;
  return sum;
}
