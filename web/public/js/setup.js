import { CHARACTERS } from "./characters.js";
import { fill, h, icon } from "./dom.js";
import { showCharacter, showRules } from "./pages.js";
import { newSeed } from "./session.js";
import { load, save } from "./storage.js";

const RANDOM = -1;
const LEVELS = [["簡單", "照簡單的原則出牌"], ["普通", "每個選擇都先試想一次"], ["困難", "每個選擇都多試想幾次"]];
const START = { teams: false, relics: false, customRelics: false, level: 1, characters: [0, RANDOM, RANDOM, RANDOM] };

// The page before the game. Calls start with a setup that the engine accepts.
export function drawSetup({ engine, start, resume, seed }) {
  const wanted = { ...START, ...load("setup") };
  const root = h("div", { class: "setup" });

  const change = (values) => {
    Object.assign(wanted, values);
    save("setup", wanted);
    draw();
  };

  // In a game of four everyone needs a different character.
  const seats = () => (wanted.teams ? [0, 1, 2, 3] : [0, 1]);
  const seatTaken = (character, seat) => wanted.teams && seats().some((other) => other !== seat && wanted.characters[other] === character);
  const setSeat = (seat, character) => {
    const characters = wanted.characters.map((other, at) => (at !== seat && at !== 0 && wanted.teams && other === character ? RANDOM : other));
    characters[seat] = character;
    change({ characters });
  };
  const setTeams = (teams) => {
    const characters = wanted.characters.map((character, seat) =>
      (teams && wanted.characters.indexOf(character) < seat ? RANDOM : character));
    change({ teams, characters });
  };

  // While too few relics of the printed game are known, only a deck with our own
  // can be played.
  const needsCustom = () => !engine.hasRelics(seats().length, false);
  const usesCustom = () => wanted.relics && (wanted.customRelics || needsCustom());

  // The seed also draws the random characters, so that it gives the same game again.
  const begin = () => {
    const chosen = seats().map((seat) => wanted.characters[seat]);
    const free = CHARACTERS.map((_, character) => character).filter((character) => !chosen.includes(character));
    const number = seed ?? newSeed();
    let dice = number;
    const characters = chosen.map((character) => {
      if (character !== RANDOM) return character;
      const [drawn] = free.splice(dice % free.length, 1);
      dice = Math.floor(dice / 7) + 1;
      return drawn;
    });
    start({ characters, relics: wanted.relics, customRelics: usesCustom(), level: wanted.level, seed: number });
  };

  const segment = (label, choices, current, pick, fixed = false) => h("fieldset", { class: "segment", disabled: fixed },
    h("legend", {}, label),
    choices.map(([name, title], index) => h("button", {
      type: "button", title, "aria-pressed": String(index === current), onclick: () => pick(index),
    }, name)));

  const seatChoice = (seat, label) => h("label", { class: "seat-choice" }, label,
    h("select", { onchange: (event) => setSeat(seat, Number(event.target.value)) },
      h("option", { value: RANDOM }, "隨機"),
      engine.characters.map(({ name }, character) => h("option", {
        value: character, selected: wanted.characters[seat] === character, disabled: seatTaken(character, seat),
      }, name))));

  function draw() {
    const mine = wanted.characters[0];
    const { name, life, defense, gate } = engine.characters[mine];
    fill(root,
      h("header", { class: "title" }, h("h1", {}, "扭曲寓言"),
        h("p", {}, "選一個童話角色，和電腦打一場。"),
        h("button", { class: "quiet", type: "button", onclick: showRules }, "怎麼玩")),
      resume && h("button", { class: "resume", type: "button", onclick: resume }, "繼續上一局"),
      h("div", { class: "cast", role: "radiogroup", "aria-label": "你的角色" }, engine.characters.map((character, index) => h("button", {
        type: "button", role: "radio", "aria-checked": String(index === mine), class: "actor", vars: { own: CHARACTERS[index].color },
        onclick: () => setSeat(0, index),
      }, icon(`character-${index}`), h("strong", {}, character.name)))),
      h("section", { class: "chosen", vars: { own: CHARACTERS[mine].color } },
        icon(`character-${mine}`),
        h("div", {}, h("h2", {}, name), h("p", {}, CHARACTERS[mine].note),
          h("p", { class: "muted" }, `生命 ${life}　防禦上限 ${defense}　必殺閥值 ${gate}`),
          h("button", { class: "link", type: "button", onclick: () => showCharacter(engine, mine) }, "看全部的牌"))),
      h("div", { class: "choices" },
        segment("人數", [["一對一"], ["2v2"]], Number(wanted.teams), (index) => setTeams(index === 1)),
        segment("遺跡模式", [["關"], ["開"]], Number(wanted.relics), (index) => change({ relics: index === 1 })),
        wanted.relics && segment("自訂遺跡牌", [["不使用"], ["使用"]], Number(usesCustom()), (index) => change({ customRelics: index === 1 }), needsCustom()),
        segment("電腦強度", LEVELS, wanted.level, (level) => change({ level })),
        h("div", { class: "seat-choices" },
          wanted.teams && seatChoice(2, "隊友"), seatChoice(1, wanted.teams ? "對手一" : "對手"), wanted.teams && seatChoice(3, "對手二"))),
      wanted.relics && h("p", { class: "muted relic-note" }, needsCustom()
        ? "原版遺跡牌的資料還不夠，現在的遺跡模式只能用自訂的遺跡牌。"
        : "自訂遺跡牌是我們自己設計的，選「使用」會和原版的洗在一起。"),
      h("button", { class: "start", type: "button", onclick: begin }, "開始對戰"));
  }

  draw();
  return root;
}
