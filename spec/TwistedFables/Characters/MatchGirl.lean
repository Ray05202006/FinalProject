import TwistedFables.Blocks

/-!
# 火柴女孩
-/

namespace TwistedFables.MatchGirl
open State

/-- The matches in the enemy's discard pile. -/
def matchesOf (s : State) (p : Pid) : Nat := (s.pile (.discard (s.foe p))).count .fire

/-- 從對手棄牌堆將火柴放回火柴牌庫, the topmost first. Returns how many. -/
def takeBack (p : Pid) (count : Nat) : Rule Nat := do
  let s ← table
  let cards := s.pile (.discard (s.foe p))
  let places := ((List.range cards.length).reverse.filter fun i => cards[i]? = some .fire).take count
  places.forM fun i => moveCard (.discard (s.foe p)) i (.box p)
  return places.length

/-- 將火柴牌從火柴牌庫放置到對手牌庫頂. -/
def plant (p : Pid) (count : Nat) : Rule Unit := do
  let foe := (← table).foe p
  (List.range count).forM fun _ => takeTop (.box p) (.deck foe)

/-- 攻擊: 射程1 傷害X+O, 你可以花費能量強化此傷害，每花費三點能量傷害+1.
防禦: 防禦1，可以失去至多X點生命來抽取同樣多的牌.
移動: 射程X 傷害X，你可以從對手棄牌堆中將至多O張火柴放回到火柴牌庫，每以此放回一張，獲得X點能量，恢復X-1點生命.
放縱的渴望: 當你使用一個防禦技能時，可以從對手棄牌堆將至多1張火柴放回火柴牌庫來額外抽一張牌. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack => strike p 1 (u.level + u.o + u.bonus)
  | .defense =>
    gainDefense p 1
    later p (.tradeLife u.level)
    if (← table).Has p .indulgentDesire then offer p .indulgentDesire
  | .move =>
    later p (.recycleMatches u.o u.level)
    strike p u.level u.level

/-- 痛苦的儀式: 當你使用攻擊行動或是攻擊技能時，可以從對手棄牌堆將至多一張火柴放回火柴牌庫，該次傷害+2. -/
def beforeUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.slot = .attack then
    if s.Has p .painfulRitual then offer p .painfulRitual
    if s.use.kind = .skill then later p .boost

/-- 地獄烈焰: 射程1 傷害X，X為你當前擁有的能量數的一半（向上取整）.
厄運降臨: 射程3，棄掉對手牌庫頂部6張牌，每有一張火柴造成一點傷害.
貪婪詛咒: 將火柴牌庫至多三張火柴放至對手牌庫頂. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  let s ← table
  match number with
  | 1 => strike p 1 (((s.player p).energy + 1) / 2)
  | 2 =>
    mill (s.foe p) 6
    strike p 3 (matchesOf (← table) p - matchesOf s p)
  | _ => later p .curse

/-! ## The metamorphosis cards that ask -/

/-- All three take one match back; two of them give something for it. -/
def applyCard (p : Pid) (card : Card) : Rule Unit := do
  let _ ← takeBack p 1
  if card = .painfulRitual then use fun u => { u with bonus := u.bonus + 2 }
  if card = .indulgentDesire then draw p 1

/-! ## Her own action -/

/-- 每次自己行動回合限一次，如果對手位於相鄰的格子，可以將火柴牌從火柴牌庫放置到對手牌庫頂. -/
def canAct (s : State) (p : Pid) : Bool :=
  ¬ (s.things p).planted ∧ s.pile (.box p) ≠ [] ∧ s.InRange p 1

def act (p : Pid) : Rule Unit := do
  things p fun t => { t with planted := true }
  plant p 1

/-! ## Decisions -/

def legalBoost (s : State) (p : Pid) (value : Int) : Bool := 0 ≤ value ∧ 3 * value ≤ (s.player p).energy

def boost (p : Pid) (value : Int) : Rule Unit := do
  spend p .energy (3 * value.toNat)
  use fun u => { u with bonus := u.bonus + value.toNat }

def legalTrade (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ most ∧ value < (s.player p).life

def trade (p : Pid) (value : Int) : Rule Unit := do
  let _ ← loseLife p value.toNat
  later p (.draw value.toNat)

def legalRecycle (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ most ∧ value ≤ matchesOf s p

def recycle (p : Pid) (level : Nat) (value : Int) : Rule Unit := do
  let taken ← takeBack p value.toNat
  gain p .energy (taken * level)
  heal p (taken * (level - 1))

/-- 魔鬼的凝視: 向任意方向移動一格（並非移動行動）. -/
def legalDrift (s : State) (p : Pid) (value : Int) : Bool :=
  value.natAbs ≤ 1 ∧ s.CanStand p (s.player p).lane ((s.player p).cell + value)

def drift (p : Pid) (value : Int) : Rule Unit := do place p (((← table).player p).cell + value)

def legalCurse (s : State) (p : Pid) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ 3 ∧ value ≤ (s.pile (.box p)).length

end TwistedFables.MatchGirl
