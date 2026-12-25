// Small things that stay on this device. Without storage the game still works.

export function load(key) {
  try {
    return JSON.parse(localStorage.getItem(`twistedfable.${key}`));
  } catch {
    return null;
  }
}

export function save(key, value) {
  try {
    localStorage.setItem(`twistedfable.${key}`, JSON.stringify(value));
  } catch {
    // Private windows may refuse to store anything.
  }
}
