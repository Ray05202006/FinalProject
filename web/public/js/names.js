import { ME } from "./session.js";

// What the player calls everyone at the table.
export function seatNames(engine, view) {
  const me = view.players[ME];
  return view.players.map((player, pid) => {
    const name = engine.characters[player.character].name;
    const side = pid === ME ? "me" : player.team === me.team ? "ally" : "foe";
    const role = { me: "你", ally: "隊友", foe: "對手" }[side];
    return { name, side, role, short: pid === ME ? "你" : view.players.length > 2 ? name : "對手" };
  });
}

// The engine counts the players from 1.
export function readEvent(names, text) {
  return text.replace(/玩家 (\d)(（[^）]*）)? ?/g, (_, number) => names[number - 1].short + (number - 1 === ME ? "" : " "))
    .replace(/ (?=的|──)/g, "");
}

export const isHeading = (text) => text.startsWith("──");
