// Where things lie in the room and how the player sees them. The room is measured in pixels of
// the screen, with z towards the player, and the table in it is tilted away.
//
// A pose is one point of a thing, `u` and `v` across and down it from 0 to 1, together with
// where that point is (x, y, z), how far the thing leans back (`lean`) and is turned (`turn`),
// and how wide and high it is.

const RADIANS = Math.PI / 180;
const FAR = 1e5;        // the eye above the flat table, which shows no depth
const HEIGHT = 44;      // how far above the table a hand carries things
const REACH = 90;       // on the way to the table a card goes from upright to lying

const mix = (from, to, part) => from + (to - from) * part;
const smooth = (part) => { const at = Math.max(0, Math.min(1, part)); return at * at * (3 - 2 * at); };

export function roomOf(table) {
  const view = table.querySelector(".view");
  const style = getComputedStyle(view);
  const { left, width, bottom } = view.getBoundingClientRect();
  const solid = table.classList.contains("view-3d");
  const angle = (name) => (solid ? parseFloat(style.getPropertyValue(name)) * RADIANS : 0);
  return {
    solid,
    eye: { x: left + width / 2, y: bottom, z: solid ? parseFloat(style.perspective) : FAR },
    lean: angle("--tilt"),
    turn: angle("--yaw"),
    front: bottom - (solid ? parseFloat(getComputedStyle(view.querySelector(".plane")).bottom) : 0),
  };
}

// The directions across, down and out of a thing that leans and is turned.
function axesOf({ lean, turn }) {
  const [cosL, sinL, cosT, sinT] = [Math.cos(lean), Math.sin(lean), Math.cos(turn), Math.sin(turn)];
  return { across: [cosT, sinT * cosL, sinT * sinL], down: [-sinT, cosT * cosL, cosT * sinL], out: [0, -sinL, cosL] };
}

const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];

// The same pose, told by another point of the thing.
export function heldAt(pose, u, v) {
  const { across, down } = axesOf(pose);
  const [x, y] = [(u - pose.u) * pose.width, (v - pose.v) * pose.height];
  return { ...pose, u, v, x: pose.x + across[0] * x + down[0] * y, y: pose.y + across[1] * x + down[1] * y, z: pose.z + across[2] * x + down[2] * y };
}

// Where the player sees the point of a pose.
export function seen({ eye }, { x, y, z }) {
  const size = eye.z / (eye.z - z);
  return { x: eye.x + (x - eye.x) * size, y: eye.y + (y - eye.y) * size };
}

// The point at height z that the player sees at (x, y).
function behind({ eye }, x, y, z) {
  const size = (eye.z - z) / eye.z;
  return { x: eye.x + (x - eye.x) * size, y: eye.y + (y - eye.y) * size, z };
}

const lengthOf = (text, whole) => (text.endsWith("%") ? (parseFloat(text) / 100) * whole : parseFloat(text)) || 0;

// How an element lies on the page, told by its middle.
export function poseOf(room, element) {
  let matrix = new DOMMatrix();
  for (let node = element; node && !node.matches(".table"); node = node.offsetParent) {
    const parent = node.offsetParent;
    const style = getComputedStyle(node);
    const own = new DOMMatrix().translateSelf(node.offsetLeft + (parent?.clientLeft ?? 0), node.offsetTop + (parent?.clientTop ?? 0));
    if (style.translate !== "none") {
      const [x, y = "0"] = style.translate.split(" ");
      own.translateSelf(lengthOf(x, node.offsetWidth), lengthOf(y, node.offsetHeight));
    }
    if (style.transform !== "none") {
      const [x, y] = style.transformOrigin.split(" ").map(parseFloat);
      own.translateSelf(x, y).multiplySelf(new DOMMatrix(style.transform)).translateSelf(-x, -y);
    }
    matrix = own.multiply(matrix);
  }
  const { offsetWidth: w, offsetHeight: h } = element;
  const across = [matrix.m11, matrix.m12, matrix.m13];
  const down = [matrix.m21, matrix.m22, matrix.m23];
  const [wide, high] = [Math.hypot(...across), Math.hypot(...down)];
  const out = [across[1] * down[2] - across[2] * down[1], 0, across[0] * down[1] - across[1] * down[0]];
  out[1] = across[2] * down[0] - across[0] * down[2];
  const middle = matrix.transformPoint(new DOMPoint(w / 2, h / 2));
  const pose = { u: 0.5, v: 0.5, x: middle.x, y: middle.y, z: middle.z, width: w * wide, height: h * high,
    lean: Math.atan2(-out[1], out[2]), turn: Math.atan2(-down[0], across[0]) };

  // Offsets are whole pixels and leave out what is scrolled. The page knows the place exactly.
  const corners = [[0, 0], [1, 0], [0, 1], [1, 1]].map(([u, v]) => seen(room, heldAt(pose, u, v)));
  const [xs, ys] = [corners.map(({ x }) => x), corners.map(({ y }) => y)];
  const rect = element.getBoundingClientRect();
  const size = (room.eye.z - pose.z) / room.eye.z;
  pose.x += (rect.left + rect.width / 2 - (Math.min(...xs) + Math.max(...xs)) / 2) * size;
  pose.y += (rect.top + rect.height / 2 - (Math.min(...ys) + Math.max(...ys)) / 2) * size;
  return pose;
}

// Which point of a thing the player sees at (x, y).
export function pointAt({ eye }, pose, x, y) {
  const corner = heldAt(pose, 0, 0);
  const { across, down, out } = axesOf(pose);
  const ray = [x - eye.x, y - eye.y, -eye.z];
  const away = [corner.x - eye.x, corner.y - eye.y, corner.z - eye.z];
  const far = dot(out, away) / dot(out, ray);
  const from = ray.map((part, axis) => part * far - away[axis]);
  return { u: dot(from, across) / pose.width, v: dot(from, down) / pose.height };
}

// A thing in the hand of the player: the point where it was taken stays below the pointer at
// (x, y). It leaves its place `from` with `part` going from 0 to 1. Over the table a card lies as
// the table does, and a figure stands.
export function carriedPose(room, { from, width, height, stands }, x, y, part) {
  const over = room.solid ? smooth((room.front - y) / REACH) : 0;
  const { lean: tilt, eye } = room;
  const level = (HEIGHT + Math.sin(tilt) * (y - room.front)) / (Math.cos(tilt) + Math.sin(tilt) * (y - eye.y) / eye.z);
  const height3 = room.solid ? mix(HEIGHT, level, over) : 0;
  return { u: from.u, v: from.v, over, ...behind(room, x, y, mix(from.z, height3, part)),
    lean: mix(from.lean, stands ? 0 : tilt * over, part), turn: mix(from.turn, stands ? 0 : room.turn * over, part),
    width: mix(from.width, width, part), height: mix(from.height, height, part) };
}

// The shadow that a carried thing throws on the table.
export function shadowOf(room, pose) {
  const above = (pose.y - room.front) * -Math.sin(room.lean) + pose.z * Math.cos(room.lean);
  return { ...pose, y: pose.y + Math.sin(room.lean) * above, z: pose.z - Math.cos(room.lean) * above, lean: room.lean, turn: room.turn };
}

// Halfway between two poses, a little above the table.
export function betweenPoses(room, a, b, height) {
  const half = Object.fromEntries(Object.keys(a).map((name) => [name, (a[name] + b[name]) / 2]));
  half.y -= Math.sin(room.lean) * height;
  half.z += Math.cos(room.lean) * height;
  return half;
}

// The transform that puts an element of the given size, which lies at the corner of the page,
// into a pose. The list of functions is always the same, so that poses can be animated.
export function transformOf({ eye }, size, { u, v, x, y, z, lean, turn, width, height }) {
  return `translate(${eye.x}px, ${eye.y}px) perspective(${eye.z}px) translate3d(${x - eye.x}px, ${y - eye.y}px, ${z}px) rotateX(${lean}rad) rotateZ(${turn}rad) `
    + `scale(${width / size.width}, ${height / size.height}) translate(${-u * size.width}px, ${-v * size.height}px)`;
}
