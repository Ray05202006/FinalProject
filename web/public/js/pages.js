import { cardList, CUSTOM_RELIC, cardText, cardType } from "./cards.js";
import { h, openDialog } from "./dom.js";
import { isHeading, readEvent } from "./names.js";

const HANDLING = [
  ["拿起來", "桌上的牌、棋子、牌堆最上面那張、命運和觸手，碰到就拿在手上，會一路跟著手走。現在用不到的也可以拿起來看看，放開就回到原位。"],
  ["放下去", "放在發亮的地方就是使用它：放到對手身上攻擊、放到自己身上防禦、放到場地上移動。放在桌子中間的牌會留在你放的地方。"],
  ["板載緩存", "小紅帽解鎖的板載緩存會放在桌上。把手牌放上去就是存起來，把上面的牌拿回手牌就是取回。這回合存的牌，下個回合才能取回。"],
  ["靈性本能", "輝夜姬解鎖的靈性本能也放在桌上，寫著現在能不能用。能用的時候對手的棋子會發亮，拿到旁邊的格子就會移動他。"],
  ["碰一下", "牌會放大，列出現在能拿它做什麼和結果的預測。只能做一件事的時候，再碰一下就會做。"],
  ["手機和平板", "手指在手牌上左右滑可以一張一張看，往上拉就把牌抽出來。"],
  ["滑鼠", "指著任何東西就會放大。"],
  ["鍵盤", "方向鍵選東西，Enter 拿起來和確定，Esc 放回去，數字鍵選按鈕，E 結束回合，V 切換 2D 和 3D。"],
  ["3D 牌桌", "拖動桌面空白的地方可以轉動，點兩下回到原來的角度。"],
  ["收回", "一次攻擊、防禦或移動還沒打出去之前，碰桌上的牌可以收回手上。"],
];

const RULES = [
  ["目標", "把對手的生命降到 0。生命第一次降到必殺閥值或更低時，可以拿一張必殺牌到手上。"],
  ["開局", "先手抽 4 張牌，其他人抽 6 張。每個人可以把整手牌洗回牌庫重抽一次，重抽到的一定要留下。"],
  ["回合", "回合開始時防禦歸零。接著可以用任意順序做任意次行動。結束回合時能量歸零，棄掉手牌，抽 6 張新的手牌。"],
  ["攻擊、防禦、移動", "打出同類的基本牌，等級總和就是效果的強度，並得到同樣多的能量。通用牌可以當成任何一種，等級 1。移動可以越過對手，但不能停在同一格。"],
  ["技能", "打出一張技能牌，再搭配一張同類的基本牌。技能文字裡的 O 就是那張基本牌的等級，⬖ 是花費的覺醒 TOKEN 數量。"],
  ["可以和至多", "牌上寫「可以」的效果會先問你要不要用，寫「至多」的由你決定數量，也能選 0。用了不會有作用時就不會問。"],
  ["射程", "攻擊的射程是 1 格。對手不在射程內時，不能攻擊，也不能使用寫了射程的技能和必殺，所以牌上不會有這個選擇。射程寫著 O 的技能，只能搭配等級夠高的基本牌。沒有寫射程的牌不受這個限制。"],
  ["傷害和失去生命", "傷害先扣防禦，再扣生命。「失去生命」直接扣生命。受傷的一方要等整張牌的效果都做完，才能用自己的能力回應。"],
  ["購買", "用能量從供應牌庫買牌，買來的牌進入棄牌堆，牌庫抽完時才會洗回來。基本牌每種每級在一對一時共 12 張，2v2 時共 18 張。技能牌庫裡藏有蛻變牌，翻到時就會解鎖，並持續有效。"],
  ["中毒牌和火柴", "中毒牌每次進入你的棄牌堆，都會讓你失去 0、1 或 2 點生命（等級 1、2、3），回合結束棄掉手牌時也算。火柴可以當作通用牌打出，也能代替通用牌棄掉，但是不會得到能量，也不能從遊戲中移除。"],
  ["2v2", "你和電腦隊友對抗兩個電腦對手，兩條軌道各有一對對手。打不到另一條軌道的對手，也看不到隊友的手牌。棄一張移動牌、通用牌或火柴可以和隊友交換軌道。"],
  ["遺跡模式", "每一格有一張遺跡牌。每回合一次，棄一張技能牌來觸發你那一格的遺跡，技能牌的等級就是效果裡的 X。"],
];

export function showRules() {
  const list = (rows) => h("dl", { class: "rules" }, rows.map(([name, text]) => [h("dt", {}, name), h("dd", {}, text)]));
  openDialog("怎麼玩", h("section", {}, h("h3", {}, "操作"), list(HANDLING)), h("section", {}, h("h3", {}, "規則"), list(RULES)));
}

export function showCharacter(engine, character) {
  const { name, life, defense, gate } = engine.characters[character];
  const own = engine.cards.map((card, id) => ({ ...card, id })).filter((card) => card.owner === character);
  const kinds = [...new Set(own.map((card) => card.type))];
  openDialog(name,
    h("p", { class: "muted" }, `生命 ${life}　防禦上限 ${defense}　必殺閥值 ${gate}`),
    kinds.map((type) => {
      const cards = own.filter((card) => card.type === type);
      return h("section", {}, h("h3", {}, cardType(cards[0]).label), cardList(engine.cards, cards.map((card) => card.id).reverse()));
    }));
}

export function showRelics(engine, view) {
  const custom = view.relics.some((id) => engine.cards[id].type === CUSTOM_RELIC);
  openDialog("場上的遺跡",
    custom && h("p", { class: "muted relic-note" }, "標明「自訂」的遺跡是我們自己設計的，不是原版的牌，場地上用星號表示。"),
    h("ol", { class: "card-list" }, view.relics.map((id, cell) => {
    const card = engine.cards[id];
    return h("li", { class: "card-row" }, h("span", { class: "cell-number" }, cell + 1),
      h("div", {}, h("strong", {}, card.name || "空"), h("p", {}, id ? cardText(card) : "回合結束時補上")));
  })));
}

export function eventList(events, names) {
  return events.map((text) => h("li", { class: isHeading(text) && "heading" }, readEvent(names, text)));
}

export function showLog(events, names) {
  const dialog = openDialog("對局紀錄", h("ol", { class: "log" }, eventList(events, names)));
  const page = dialog.querySelector(".dialog-content");
  page.scrollTop = page.scrollHeight;
}
