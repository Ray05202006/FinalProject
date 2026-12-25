// Creates elements. Text always goes in as text, never as HTML.
const SVG = "http://www.w3.org/2000/svg";

export function h(tag, properties = {}, ...children) {
  const element = document.createElement(tag);
  for (const [name, value] of Object.entries(properties)) {
    if (value === undefined || value === null || value === false) continue;
    if (name.startsWith("on")) element.addEventListener(name.slice(2), value);
    else if (name === "vars") for (const [key, v] of Object.entries(value)) element.style.setProperty(`--${key}`, v);
    else if (name === "class") element.className = value;
    else element.setAttribute(name, value === true ? "" : value);
  }
  element.append(...present(children));
  return element;
}

// Conditions in lists of children leave null or false behind.
const present = (children) => children.flat(Infinity).filter((child) => child !== undefined && child !== null && child !== false);

export const fill = (element, ...children) => element.replaceChildren(...present(children));

export function icon(id, label) {
  const svg = document.createElementNS(SVG, "svg");
  svg.setAttribute("class", "icon");
  if (label) {
    svg.setAttribute("role", "img");
    svg.setAttribute("aria-label", label);
  } else {
    svg.setAttribute("aria-hidden", "true");
  }
  const use = document.createElementNS(SVG, "use");
  use.setAttribute("href", `#${id}`);
  svg.append(use);
  return svg;
}

// A modal page over the game. Closes with its button, Escape or a click beside it.
export function openDialog(title, ...content) {
  const dialog = h("dialog", { "aria-label": title, onclose: () => dialog.remove() },
    h("div", { class: "dialog-page" },
      h("header", {}, h("h2", {}, title), h("button", { class: "quiet", type: "button", onclick: () => dialog.close() }, "關閉")),
      h("div", { class: "dialog-content" }, ...content)));
  dialog.addEventListener("click", (event) => event.target === dialog && dialog.close());
  document.body.append(dialog);
  dialog.showModal();
  return dialog;
}
