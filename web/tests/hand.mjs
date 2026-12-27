// The hand of a player on the page: a mouse, or a finger on the screens that have touch.

export async function openHand(page, touch) {
  if (!touch) return { down: async ({ x, y }) => { await page.mouse.move(x, y); await page.mouse.down(); }, move: ({ x, y }) => page.mouse.move(x, y), up: () => page.mouse.up() };
  const session = await page.context().newCDPSession(page);
  const send = (type, points) => session.send("Input.dispatchTouchEvent", { type, touchPoints: points });
  return { down: (point) => send("touchStart", [point]), move: (point) => send("touchMove", [point]), up: () => send("touchEnd", []), cancel: () => send("touchCancel", []) };
}

// Moves in small steps, slowly enough that every step is drawn.
export async function walk(page, hand, from, to, steps, film) {
  for (let step = 1; step <= steps; step++) {
    await hand.move({ x: from.x + (to.x - from.x) * step / steps, y: from.y + (to.y - from.y) * step / steps });
    await page.waitForTimeout(10);
    if (film && step % 4 === 0) await film();
  }
}
