import TwistedFables.Blocks

/-!
# 美人魚
-/

namespace TwistedFables.Mermaid
open State

/-- 觸手可以與任何角色位置相同. 淨化之潮: 當一個觸手因任何原因進入到對手的格子時，對手失去1點生命. -/
def putTentacle (p : Pid) (which cell : Nat) : Rule Unit := do
  let s ← table
  let foe := s.foe p
  Op.tentacle p which cell
  if (s.player p).tentacles[which]? ≠ some cell ∧ s.SameLane p foe ∧ (s.player foe).cell = cell ∧
      s.Has p .purifyingTide then
    let _ ← loseLife foe 1

/-- 攻擊: 射程X 傷害X+O. 如果對手位於一個觸手所在的格子，傷害+X. 如果你位於一個觸手所在的格子，能量+X.
防禦: 如果對手位於一個觸手所在的格子，對他造成O點傷害. 你可以將自己放置到一個觸手所在的格子並獲得防禦X.
移動: 選擇一個觸手並將他移動至多O格（至少移動1格）. 之後如果你位於一個觸手所在的格子則抽取X張牌. 如果對手位於一個觸手所在的
格子，則他必須捨棄X-1張手牌. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  let s ← table
  match u.slot with
  | .attack =>
    strike p u.level (u.level + u.o + if s.OnTentacle p (s.foe p) then u.level else 0)
    if s.OnTentacle p p then gain p .energy u.level
  | .defense =>
    later p (.rideTentacle u.level)
    if s.OnTentacle p (s.foe p) then damage p (s.foe p) u.o
  | .move =>
    if 0 < u.o then later p (.pickTentacle u.o false)
    later p (.tide u.level)

/-- The second half of the move skills. -/
def tide (p : Pid) (level : Nat) : Rule Unit := do
  let s ← table
  if s.OnTentacle p p then draw p level
  if s.OnTentacle p (s.foe p) ∧ 1 < level then later (s.foe p) (.discard (level - 1))

/-- 海的女兒: 在使用一個移動行動之後，你可以選擇一個觸手將他移動至多X格，X為該次移動行動的O的一半（向下取整）. -/
def afterUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.kind = .action ∧ s.use.slot = .move ∧ 0 < s.use.o / 2 ∧ s.Has p .daughterOfTheSea then
    later p (.pickTentacle (s.use.o / 2) true)

/-- 在你選擇必殺牌後，它將作為一張新的蛻變牌放到蛻變牌區來代替加入你的手牌.
人魚復興: 你的生命值上限減少至18. 遠古甦醒: 將戰鬥軌道上當前所有觸手移到你的角色卡上. -/
def takeUltimate (p : Pid) (index : Nat) : Rule Unit := do
  let card := ((← table).pile (.ultimates p))[index]?
  moveCard (.ultimates p) index (.morphs p)
  if card = some .revival then Op.limitLife p 18
  if card = some .ancientAwakening then
    let count := ((← table).player p).tentacles.length
    things p fun t => { t with carried := count }
    Op.liftTentacles p

/-- 人魚復興: 在你的回合結束時，恢復2點生命. 遠古甦醒: 在你回合結束時你必須失去1點生命. -/
def turnEnd (p : Pid) : Rule Unit := do
  if (← table).Has p .revival then heal p 2
  if (← table).Awakened p then
    let _ ← loseLife p 1

/-! ## Decisions -/

/-- 將他放置到你所在的戰鬥軌道的任意格子. -/
def legalPlace (s : State) (p : Pid) (value : Int) : Bool :=
  1 ≤ value ∧ value ≤ s.cells ∧ (s.player p).tentacles.length < tentacleLimit

def placeNew (p : Pid) (value : Int) : Rule Unit := do
  putTentacle p ((← table).player p).tentacles.length (value.toNat - 1)

def tentacleAt (s : State) (p : Pid) (value : Int) : Option Nat :=
  if 0 < value then (s.player p).tentacles[value.toNat - 1]? else none

/-- 不能與對手在同一個格子. -/
def legalRide (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (tentacleAt s p value).any fun cell => s.CanStand p (s.player p).lane cell

def ride (p : Pid) (defense : Nat) (value : Int) : Rule Unit := do
  if let some cell := tentacleAt (← table) p value then
    place p cell
    gainDefense p defense

def legalPick (s : State) (p : Pid) (optional : Bool) (value : Int) : Bool :=
  (value = 0 ∧ optional) ∨ (tentacleAt s p value).isSome

def pick (p : Pid) (distance : Nat) (value : Int) : Rule Unit := do
  if 0 < value then later p (.moveTentacle distance (value.toNat - 1))

/-- 至少移動1格. -/
def legalMove (s : State) (p : Pid) (distance which : Nat) (value : Int) : Bool :=
  value ≠ 0 ∧ value.natAbs ≤ distance ∧
    ((s.player p).tentacles[which]?).any fun cell => s.OnBoard (cell + value)

def move (p : Pid) (which : Nat) (value : Int) : Rule Unit := do
  if let some cell := ((← table).player p).tentacles[which]? then putTentacle p which (cell + value).toNat

/-! ## Her own action -/

/-- 從手牌棄掉一張移動牌或是通用牌，將一個觸手移動至多O格. -/
def canAct (s : State) (p : Pid) : Bool :=
  (s.player p).tentacles ≠ [] ∧ (s.hand p).any fun card => s.Fits card .move

def legalFuel (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any fun card => s.Fits card .move

def fuel (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let level := (((← table).handCard p value).map Card.level).getD 0
  discard p (.hand p) (value.toNat - 1)
  later p (.pickTentacle level false)

end TwistedFables.Mermaid
