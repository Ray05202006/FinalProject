import TwistedFables.Blocks

/-!
# 花木蘭
-/

namespace TwistedFables.Mulan
open State

/-- 攻擊: 射程1 傷害X+O. 你可以將對手放置到你的另一個相鄰的格子. 如果對手位於戰鬥軌道邊緣的格子，你可以從他手牌中
隨機棄掉一張牌.
防禦: 防禦O. 當你在本回合結束階段抽取卡牌時，可以花費至多X點氣來額外抽取同樣多的牌.
移動: 射程1 傷害X，將對手擊退O格，之後將你放置到一個與對手相鄰的格子. 如果對手位於邊緣，你可以從他的手牌中隨機捨棄一張牌. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack =>
    later p .switchSide
    later p .discardAtEdge
    strike p 1 (u.level + u.o + u.bonus)
  | .defense =>
    gainDefense p u.o
    things p fun t => { t with kiDraw := t.kiDraw + u.level }
  | .move =>
    later p (.pushBack u.o)
    later p .stepBeside
    later p .discardAtEdge
    strike p 1 u.level

/-- 氣慣全身: 當你使用一個攻擊行動或是攻擊技能時，你可以花費X點氣來獲得傷害+X，X至多為3.
長驅直入: 當你使用一個移動行動時，你可以花費X點氣，向相同方向額外移動X格，X至多為3. -/
def beforeUse (p : Pid) : Rule Unit := do
  let s ← table
  if (s.use.slot = .attack ∧ s.Has p .kiThroughBody) ∨
      (s.use.kind = .action ∧ s.use.slot = .move ∧ s.Has p .straightAhead) then later p .spendKi

/-- 暴風前夕: 在你的回合開始階段，獲得1點氣. 這張蛻變牌的效果可以累積. -/
def turnStart (p : Pid) : Rule Unit := do gain p .ki ((← table).morphs p .calmBeforeStorm)

/-- 氣沖雲霄: 當你在本回合結束階段抽取卡牌時，額外抽取4張牌.
直面混沌: 將你放置到一個與對手相鄰的格子並立即獲得3點氣.
雷霆一擊: 射程1，立即花費你所有的氣來獲得傷害X，X等於你花費的氣的量. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  match number with
  | 1 => things p fun t => { t with soaring := true }
  | 2 =>
    later p .stepBeside
    gain p .ki 3
  | _ =>
    let ki := ((← table).player p).ki
    strike p 1 ki
    spend p .ki ki

def beforeDraw (p : Pid) : Rule Unit := do
  let most := ((← table).things p).kiDraw
  if 0 < most then later p (.kiDraw most)
  things p fun t => { t with kiDraw := 0 }

/-- 主宰命運: 在你回合結束階段抽取卡牌之後，你可以棄掉1張手牌，之後再抽取1張牌. -/
def afterDraw (p : Pid) : Rule Unit := do
  things p fun t => { t with soaring := false }
  if (← table).Has p .masterOfFate then later p .redraw

/-! ## Decisions -/

def legalDiscardAtEdge (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (value = 1 ∧ s.AtEdge (s.foe p) ∧ s.hand (s.foe p) ≠ [])

/-- 隨機棄掉一張牌. -/
def discardAtEdge (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let foe := (← table).foe p
  let index ← random ((← table).hand foe).length
  discard foe (.hand foe) index

def legalSpendKi (s : State) (p : Pid) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ 3 ∧ value ≤ (s.player p).ki

def spendKi (p : Pid) (value : Int) : Rule Unit := do
  spend p .ki value.toNat
  use fun u => { u with bonus := u.bonus + value.toNat }

def legalKiDraw (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ most ∧ value ≤ (s.player p).ki

def kiDraw (p : Pid) (value : Int) : Rule Unit := do
  spend p .ki value.toNat
  later p (.draw value.toNat)

/-- The side of Mulan on which the enemy does not stand. -/
def _root_.TwistedFables.State.otherSide (s : State) (p : Pid) : Side := s.toward (s.foe p) p

def legalSwitchSide (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (value = 1 ∧ s.CanStandBeside (s.foe p) p (s.otherSide p))

def switchSide (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let s ← table
  place (s.foe p) ((s.otherSide p).step (s.player p).cell 1)

def legalRedraw (s : State) (p : Pid) (value : Int) : Bool := value = 0 ∨ (s.handCard p value).isSome

def redraw (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  discard p (.hand p) (value.toNat - 1)
  draw p 1

/-- 你可以從手牌中捨棄至多一張防禦牌（或通用牌）. -/
def legalKiGuard (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any fun card => s.Fits card .defense

/-- 來將傷害減少X並獲得X點氣，X等於這張棄掉的牌的等級. -/
def kiGuard (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let s ← table
  let level := ((s.handCard p value).map Card.level).getD 0
  discard p (.hand p) (value.toNat - 1)
  Op.incoming (s.incoming - level)
  gain p .ki level

end TwistedFables.Mulan
