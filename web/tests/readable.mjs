// Looks for numbers on the table that a player cannot read: covered by something, cut off
// or drawn too small. What lies on top is asked from the page, what was drawn is read from a
// picture of it, since a browser can cut off a part of a turned surface that it believes to
// show.
const SMALLEST = 9;  // height of a line of text on the screen, in CSS pixels

const NUMBERS = {
  ".price": { covered: true },
  ".plane .pile-count b": { covered: true },
  ".cell-number": { covered: false },  // a figure may stand in front of it
  ".life .number": { covered: true },
  ".ability-words": { covered: true },
};

// Where every number lies, and which of them something else covers.
function findNumbers(kinds) {
  const reaches = (element, x, y) => {
    const hit = document.elementFromPoint(x, y);
    return hit && (element.contains(hit) || element.closest(".pile-count, .life")?.contains(hit));
  };
  const middle = [0.22, 0.5, 0.78];
  const numbers = Object.entries(kinds).flatMap(([kind, { covered }]) => [...document.querySelectorAll(kind)]
    .filter((element) => element.getClientRects().length > 0 && element.offsetHeight > 0)
    .map((element) => {
      const { left, top, width, height } = element.getBoundingClientRect();
      const under = element.closest("[data-key]")?.dataset.key;
      const font = parseFloat(getComputedStyle(element).fontSize) * height / element.offsetHeight;
      const hidden = covered && middle.some((part) => middle.some((down) => !reaches(element, left + width * part, top + height * down)));
      return { name: `${kind} "${element.textContent}" of ${under}`, left, top, width, height, font, hidden, drawn: covered || !element.parentElement.querySelector(".piece") };
    }));
  // A card of the fan can be told by its corner and by its name.
  const cards = [...document.querySelectorAll(".hand .card")].flatMap((card) => [".card-corner", ".card-name"].map((part) => {
    const { left, top, width, height } = card.querySelector(part).getBoundingClientRect();
    const hidden = middle.some((down) => !card.contains(document.elementFromPoint(left + width / 2, Math.min(top + height * down, innerHeight - 2))));
    return { name: `${part} of ${card.dataset.key} "${card.textContent}"`, font: Infinity, hidden };
  }));
  return [...numbers, ...cards];
}

// Digits reach from the top of a line to its bottom, so there is ink in both halves. Tells for
// each number the least contrast found in the upper and in the lower part.
async function readInk([picture, numbers]) {
  const image = await createImageBitmap(await (await fetch(picture)).blob());
  const canvas = new OffscreenCanvas(image.width, image.height);
  const context = canvas.getContext("2d", { willReadFrequently: true });
  context.drawImage(image, 0, 0);
  return numbers.map(({ left, top, width, height, font }) => {
    const contrast = (from, to) => {
      const start = Math.round(top + height / 2 + from * font);
      const rows = Math.max(1, Math.round((to - from) * font));
      const { data } = context.getImageData(Math.round(left), start, Math.max(1, Math.round(width)), rows, {});
      const light = [];
      for (let at = 0; at < data.length; at += 4) light.push(0.3 * data[at] + 0.59 * data[at + 1] + 0.11 * data[at + 2]);
      return Math.max(...light) - Math.min(...light);
    };
    return Math.min(contrast(-0.38, -0.12), contrast(0.12, 0.38));
  });
}

export async function findUnreadable(page) {
  const found = await page.evaluate(findNumbers, NUMBERS);
  const drawn = found.filter((number) => number.drawn && !number.hidden);
  const picture = `data:image/png;base64,${(await page.screenshot({ type: "png" })).toString("base64")}`;
  const reader = await page.context().newPage();
  const ink = await reader.evaluate(readInk, [picture, drawn]);
  await reader.close();
  return [
    ...found.filter(({ hidden }) => hidden).map(({ name }) => `${name} is covered`),
    ...found.filter(({ font }) => font < SMALLEST).map(({ name, font }) => `${name} is ${font.toFixed(1)} pixels high`),
    ...drawn.flatMap(({ name }, index) => (ink[index] < 60 ? [`${name} is cut off (${ink[index].toFixed(0)})`] : [])),
  ];
}
