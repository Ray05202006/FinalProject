import TwistedFables.Blocks

/-!
# 小紅帽
-/

namespace TwistedFables.RedHood
open State

/-- 攻擊: 射程X 傷害X+O.
防禦: 射程X 傷害X 防禦O. 持續：在你下個回合的開始階段，如果防禦不為0，對射程X內的對手造成2X點傷害.
移動: 射程X 傷害X，將對手擊退至多O格.
X is the level, and 過載燃燒 and 變異感應 add to damage and range of attack and move skills. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack => strike p (u.level + u.rangeBonus) (u.level + u.o + u.bonus)
  | .defense =>
    strike p u.level u.level
    gainDefense p u.o
    makeLasting p
  | .move =>
    later p (.knockBack u.o)
    strike p (u.level + u.rangeBonus) (u.level + u.bonus)

/-- The 持續 of the shields. -/
def lasting (p : Pid) (effect : Effect) : Rule Unit := do
  if 0 < ((← table).player p).defense then strike p effect.card.level (2 * effect.card.level)

/-- 餓狼吞噬: 將任意技能供應牌庫頂部兩張加入手牌. This is no purchase.
系統入侵: 重複你在本回合內剛使用過的一個行動或是一個攻擊技能、移動技能的效果（包含蛻變牌的效果）.
復仇之雨: 射程3 傷害3，將對手擊退至多三格，之後對手必須捨棄三張手牌. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  let s ← table
  match number with
  | 1 => later p (.devour 2)
  | 2 =>
    use fun _ => s.previous
    later p .useAgain
  | _ =>
    later p (.knockBack 3)
    later (s.foe p) (.discard 3)
    strike p 3 3

/-- 餓狼吞噬 brings two skill cards. -/
def skillsAtHand (s : State) (p : Pid) : Nat :=
  let cached := (List.finRange 3).filter (· ∉ (s.things p).stored) |>.flatMap fun copy => s.pile (.cache p copy)
  (s.hand p ++ cached).countP Card.isSkill + if .ultimate .redHood 1 ∈ s.hand p then 2 else 0

/-- A skill card in the discard pile can be worth more than one in the hand, which is discarded at the
end of the turn anyway: a relic may bring it back into the deck. That takes a second one. -/
def GainsByDiscarding (s : State) (p : Pid) : Prop := 1 < skillsAtHand s p ∧ s.MayRecycle p

instance (s : State) (p : Pid) : Decidable (GainsByDiscarding s p) := inferInstanceAs (Decidable (_ ∧ _))

/-- When an attack or move skill is used: first the range, because without it the skill
may not reach the enemy at all. An enemy who is in range already is no reason to ask. -/
def beforeUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.kind = .skill ∧ s.use.slot ≠ .defense then
    let reaches := s.InRange p ((s.use.card.range s.use.o).getD 0)
    if s.Has p .mutantSense ∧ (¬ reaches ∨ GainsByDiscarding s p) then later p .sense
    if s.Has p .overloadBurn then later p .overload

/-! ## 過載燃燒, 變異感應, 兜帽系統 -/

/-- 捨棄至多一張技能牌, of any character. -/
def legalSkillCard (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any Card.isSkill

/-- X為你捨棄的技能牌等級. -/
def levelOf (s : State) (p : Pid) (value : Int) : Nat := ((s.handCard p value).map Card.level).getD 0

def discardSkill (p : Pid) (value : Int) : Rule Nat := do
  let level := levelOf (← table) p value
  if value ≠ 0 then discard p (.hand p) (value.toNat - 1)
  return level

def overload (p : Pid) (value : Int) : Rule Unit := do
  let level ← discardSkill p value
  use fun u => { u with bonus := u.bonus + level }

/-- In the end the enemy has to be in range. -/
def legalSense (s : State) (p : Pid) (value : Int) : Bool :=
  legalSkillCard s p value ∧ s.InRange p ((s.use.card.range s.use.o).getD 0 + levelOf s p value)

def sense (p : Pid) (value : Int) : Rule Unit := do
  let level ← discardSkill p value
  use fun u => { u with rangeBonus := u.rangeBonus + level }

def hood (p : Pid) (value : Int) : Rule Unit := do
  let level ← discardSkill p value
  Op.incoming ((← table).incoming - level)

/-! ## 板載緩存 -/

/-- The copy of 板載緩存 that lies at an index of the metamorphosis cards. -/
def copyAt (s : State) (p : Pid) (index : Nat) : Option (Fin 3) :=
  let cards := s.pile (.morphs p)
  if cards[index]? = some .onboardCache then some (Fin.ofNat 3 ((cards.take index).count .onboardCache)) else none

/-- 行動回合時可以將一張手牌存放到此牌上（此牌只能存放至多一張）, or take the card on it back, but not
in the turn in which it was stored. -/
def canUseCache (s : State) (p : Pid) (index : Nat) : Bool :=
  match copyAt s p index with
  | none => false
  | some copy =>
    if s.pile (.cache p copy) = [] then s.hand p ≠ [] else copy ∉ (s.things p).stored

def useCache (p : Pid) (index : Nat) : Rule Unit := do
  let s ← table
  match copyAt s p index with
  | none => return
  | some copy =>
    if s.pile (.cache p copy) = [] then later p (.storeCard copy)
    else moveCard (.cache p copy) 0 (.hand p)

def store (p : Pid) (copy : Fin 3) (value : Int) : Rule Unit := do
  things p fun t => { t with stored := copy :: t.stored }
  moveCard (.hand p) (value.toNat - 1) (.cache p copy)

/-! ## 餓狼吞噬 -/

def slotOf (value : Int) : Option Slot :=
  if value = 1 then some .attack else if value = 2 then some .defense
  else if value = 3 then some .move else none

def legalDevour (s : State) (p : Pid) (value : Int) : Bool :=
  (slotOf value).any fun slot => s.pile (.skills p slot) ≠ []

def devour (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if let some slot := slotOf value then takeSkill p slot (.hand p)
  if 1 < count then later p (.devour (count - 1))

end TwistedFables.RedHood
