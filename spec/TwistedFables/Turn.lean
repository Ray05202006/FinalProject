import TwistedFables.Relics

/-!
# 回合進行

回合開始階段, 清理階段, 行動階段, 結束階段, and who comes next.
-/

namespace TwistedFables
open State

/-- 將起手牌抽出. -/
def openingHand (p : Pid) (cards : Nat) : Rule Unit := do
  shuffle (.deck p)
  draw p cards

/-- 每位玩家可以將手牌全部洗回牌庫重抽一次，必須留下第二次抽到的手牌. -/
def mulligan (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let cards := (← table).hand p
  cards.forM fun _ => takeTop (.hand p) (.deck p)
  shuffle (.deck p)
  draw p cards.length

/-- 回合開始階段: 結算持續效果. What lasts from the last turn works before the clean-up takes the
defense away. -/
def lastingEffects (p : Pid) : Rule Unit := do
  let s ← table
  (s.things p).effects.forM fun effect =>
    match (s.player p).character with
    | .redHood => RedHood.lasting p effect
    | .kaguya => Kaguya.lasting p effect
    | _ => pure ()
  match (s.player p).character with
  | .redHood => things p fun t => { t with stored := [] }
  | .sleepingBeauty => SleepingBeauty.turnStart p
  | .alice => Alice.turnStart p
  | .mulan => Mulan.turnStart p
  | .kaguya => Kaguya.turnStart p
  | .matchGirl => things p fun t => { t with planted := false }
  | .scheherazade => Scheherazade.turnStart p
  | _ => pure ()

/-- 回合開始階段, 清理階段, 行動階段. -/
def startTurn (p : Pid) : Rule Unit := do
  Op.startTurn p
  lastingEffects p
  later p .cleanUp
  later p .menu

/-- 清理階段: 棄掉所有出牌區域內的所有牌, 防禦值重置為0. -/
def cleanUp (p : Pid) : Rule Unit := do
  discardAll p (.play p)
  ((← table).pile (.lasting p)).forM fun _ => discardTop p (.lasting p)
  things p fun t => { t with effects := [] }
  if ((← table).player p).character = .kaguya then Kaguya.cleanUp p
  Op.defense p 0

/-- 能量重置為0, 棄掉所有手牌, 棄掉所有出牌區域內除了有持續效果的牌. -/
def putAway (p : Pid) : Rule Unit := do
  setCount p .energy 0
  discardAll p (.hand p)
  discardAll p (.play p)
  if ((← table).player p).character = .mulan then Mulan.beforeDraw p
  pids.forM fun q => do
    let s ← table
    if s.Opposes q p ∧ (s.player q).character = .scheherazade then Scheherazade.beforeEnemyDraws q p

/-- 結束階段. -/
def endTurn (p : Pid) : Rule Unit := do
  putAway p
  later p .drawPhase
  later p .afterDraw
  later p .nextTurn

/-- 抽出六張牌. 開始我的表演: 額外抽取一張牌. 氣沖雲霄: 額外抽取4張牌. -/
def drawPhase (p : Pid) : Rule Unit := do
  let s ← table
  draw p (6 + s.morphs p .showBegins + if (s.things p).soaring then 4 else 0)

/-- 結算回合結束時的遊戲效果. -/
def afterDraw (p : Pid) : Rule Unit := do
  match ((← table).player p).character with
  | .alice => Alice.afterDraw p
  | .mulan => Mulan.afterDraw p
  | .kaguya => Kaguya.turnEnd p
  | .mermaid => Mermaid.turnEnd p
  | _ => pure ()

/-- 無休止的派對 gives Alice another turn. Otherwise the next seat comes, and
只剩一個玩家的隊伍其僅剩的玩家代替被戰敗的玩家進行回合. -/
def nextTurn (p : Pid) : Rule Unit := do
  Relics.refill
  let s ← table
  if s.Alive p ∧ (s.things p).party then
    things p fun t => { t with party := false }
    later p .startTurn
  else
    if s.Alive p then things p fun t => { t with parties := 0 }
    Op.nextSeat
    later (s.playerFor ((s.seat + 1) % s.seats)) .startTurn

end TwistedFables
