import { ME } from "./session.js";
import { tokensOn } from "./table.js";
import { enemyOf, metasOnTable } from "./ways.js";

// Which cards lie spread out over the table: those of the decision, or those of a pile that
// the player has opened. Equal cards lie on each other; `aliases` are the keys of the others.

const IDENTITIES = [
  { name: "紅心皇后", type: 1, text: "擅長攻擊" },
  { name: "瘋帽子", type: 2, text: "擅長防禦" },
  { name: "柴郡貓", type: 3, text: "擅長移動" },
];
const ALICE = 3;

function pileItems({ cards }, pile, keyOf, group = true) {
  const found = new Map();
  pile.forEach((id, index) => {
    const same = group ? id : index;
    if (!found.has(same)) found.set(same, { keys: [], id });
    found.get(same).keys.unshift(keyOf(index));
  });
  return [...found.values()].reverse().map(({ keys: [key, ...aliases], id }) => ({ key, aliases, count: aliases.length + 1, card: cards[id] }));
}

function skillPiles(view) {
  return view.players.flatMap((player, pid) => (player.team === view.players[ME].team || player.life === 0 ? []
    : player.skills.map((supply) => ({ key: `foeskill:${pid}:${supply.supply}`, supply,
      tokens: tokensOn(view, supply.supply, pid) }))));
}

export function pileSpread({ engine, view, names }, key) {
  const [, kind, number] = key.split(":");
  const pid = Number(number);
  const player = view.players[pid];
  const of = pid === ME ? "你的" : `${names[pid].name}的`;
  if (kind === "discard") return { title: `${of}棄牌堆`, note: `${player.discard.length} 張，新的在前面`, items: pileItems(engine, player.discard, (index) => `discard:${pid}:${index}`) };
  if (kind === "meta") {
    const onTable = new Set(pid === ME ? metasOnTable(player).map((meta) => `meta:${meta}`) : []);
    return { title: `${of}蛻變牌`, note: "持續有效", items: pileItems(engine, player.metamorphosis, (index) => (pid === ME ? `meta:${index}` : `foemeta:${pid}:${index}`), false).filter(({ key }) => !onTable.has(key)) };
  }
  if (kind === "cache") {
    const stored = player.caches.flatMap(({ card }) => (card ? [card] : []));
    return { title: `${of}板載緩存`, note: `${player.caches.length} 格，存了 ${stored.length} 張`, items: pileItems(engine, stored, (index) => `foecache:${pid}:${index}`, false) };
  }
  return { title: player.ultimateTaken ? "沒有選的必殺牌" : "你的必殺牌", note: player.ultimateTaken ? "" : `生命降到 ${player.gate} 時選一張`, items: pileItems(engine, player.ultimates, (index) => `ultimate:${index}`, false) };
}

// null when the decision has everything on the table already.
export function decisionSpread(context) {
  const { engine, view, things } = context;
  const { decision, revealed, shown } = view;
  if (!decision || decision.choice === "MENU") return null;
  const uses = (start) => [...things.keys()].some((key) => key.startsWith(start));
  const chosen = (keyOf) => decision.options.filter(({ value }) => value > 0).map(({ value, card }) => ({ key: keyOf(value), card: engine.cards[card] }));
  if (revealed.length > 0) return { title: "展示的牌", note: decision.state === "KEEP_REVEALED" ? "決定最後一張" : "", items: pileItems(engine, revealed, (index) => `revealed:${index}`, false) };
  if (uses(`discard:${ME}:`)) return pileSpread(context, `pile:discard:${ME}`);
  if (decision.choice === "ENEMY_DISCARD") return pileSpread(context, `pile:discard:${enemyOf(view)}`);
  if (uses("ultimate:")) return pileSpread(context, `pile:ultimate:${ME}`);
  if (uses("meta:")) return pileSpread(context, `pile:meta:${ME}`);
  if (uses("poison:")) return { title: "要放進對手棄牌堆的中毒牌", note: "", items: chosen((value) => `poison:${value - 1}`) };
  if (uses("kind:")) return { title: "你牌庫裡的牌", note: "找一張", items: chosen((value) => `kind:${value}`) };
  if (uses("identity:")) return { title: "愛麗絲的身份", note: "", items: decision.options.filter(({ value }) => value > 0)
    .map(({ value }) => ({ key: `identity:${value}`, card: { ...IDENTITIES[value - 1], level: 0, owner: ALICE } })) };
  if (uses("foeskill:")) return { title: "對手的技能牌庫", note: "", items: skillPiles(view) };
  if (shown.length > 0) return { title: "展示的牌", note: "", items: pileItems(engine, shown, (index) => `shown:${index}`, false) };
  return null;
}
