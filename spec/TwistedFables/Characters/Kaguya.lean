import TwistedFables.Blocks

/-!
# 輝夜姬
-/

namespace TwistedFables.Kaguya
open State

def isDefense : Card → Bool
  | .basic .defense _ => true
  | _ => false

/-- 展示你牌庫頂部的牌. 如果是一張防禦牌（不能是通用牌）則將他加入手牌, 否則 she decides about it. -/
def reveal (p : Pid) (count : Nat) : Rule Unit := do
  (List.range count).forM fun _ => do
    if ← readyDeck p then
      let card := ((← table).pile (.deck p)).getLast?
      takeTop (.deck p) (if card.any isDefense then .hand p else .revealed)
  later p (.stackRevealed ((← table).pile .revealed).length)

/-- 攻擊: 射程1 傷害X+O，當前每擁有3點防禦獲得傷害+1.
防禦: 防禦X+O，展示你牌庫頂部的X張牌.
移動: 射程O 傷害X，你可以失去1點生命來移除你手牌或棄牌堆中的一張牌. 持續：在你下個回合開始階段，如果對手超出射程4-O，
對他造成2X點傷害. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack => strike p 1 (u.level + u.o + ((← table).player p).defense / 3)
  | .defense =>
    gainDefense p (u.level + u.o)
    reveal p u.level
  | .move =>
    later p .purge
    strike p u.o u.level
    makeLasting p

/-- The 持續 of her cards. All of them mean an enemy in her own lane.
注定的審判: 如果對手的防禦低於你的防禦，他失去X點生命，X等於你的防禦與他的防禦之間的差值.
躁動的血性: 你可以將對手放置到一個與你相鄰的格子並對他造成3點傷害. -/
def lasting (p : Pid) (effect : Effect) : Rule Unit := do
  let s ← table
  let foe := s.foe p
  if s.SameLane p foe then
    match effect.card with
    | .ultimate _ 1 => pure ()
    | .ultimate _ 2 => let _ ← loseLife foe ((s.player p).defense - (s.player foe).defense)
    | .ultimate _ _ => later p (.pullBeside true)
    | card => if 4 - effect.o < s.distance p foe then damage p foe (2 * card.level)

/-- 炙熱的竹刀: 持續：直到你下個回合開始時，你不會承受傷害也不會失去生命.
注定的審判: 防禦6. 躁動的血性: 將對手放置到一個與你相鄰的格子並造成3點傷害. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  match number with
  | 1 => things p fun t => { t with untouchable := true }
  | 2 => gainDefense p 6
  | _ => later p (.pullBeside false)
  makeLasting p

def turnStart (p : Pid) : Rule Unit :=
  things p fun t => { t with untouchable := false, judged := false, instinct := false }

/-- 血色月光: 在你的回合的清理階段，每重置3點防禦即抽取1張牌. -/
def cleanUp (p : Pid) : Rule Unit := do
  let s ← table
  if s.Has p .bloodMoon then draw p ((s.player p).defense / 3)

/-- 月下沉思: 在你回合結束時，獲得防禦2. -/
def turnEnd (p : Pid) : Rule Unit := do gainDefense p (2 * (← table).morphs p .moonlitMeditation)

/-! ## 靈性本能 -/

/-- 每個自己的行動回合限一次：如果對手防禦低於你的防禦，你可以將他向任意方向移動一格. -/
def canUseInstinct (s : State) (p : Pid) (index : Nat) : Bool :=
  (s.pile (.morphs p))[index]? = some .spiritualInstinct ∧ ¬ (s.things p).instinct ∧
    s.SameLane p (s.foe p) ∧ (s.player (s.foe p)).defense < (s.player p).defense

def useInstinct (p : Pid) : Rule Unit := do
  things p fun t => { t with instinct := true }
  later p (.moveEnemy 1)

/-! ## Decisions -/

/-- 將他棄掉或是以任意順序放回牌庫頂: one card after the other goes back, until she discards the rest. -/
def legalStack (s : State) (value : Int) : Bool := 0 ≤ value ∧ value ≤ (s.pile .revealed).length

def stack (p : Pid) (left : Nat) (value : Int) : Rule Unit := do
  if value = 0 then discardAll p .revealed
  else
    moveCard .revealed (value.toNat - 1) (.deck p)
    if 1 < left then later p (.stackRevealed (left - 1))

def legalPurge (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (1 < (s.player p).life ∧ s.CanRemove p value)

def purge (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  remove p value
  let _ ← loseLife p 1

/-- 你可以從手牌捨棄至多1張攻擊牌（或是通用牌）. -/
def legalRetaliate (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any fun card => s.Fits card .attack

/-- 來對對手造成X點傷害，之後抽取1張牌，X等於這張棄掉的牌的等級. -/
def retaliate (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let level := (((← table).handCard p value).map Card.level).getD 0
  discard p (.hand p) (value.toNat - 1)
  damage p ((← table).foe p) level
  later p (.draw 1)

def legalPullBeside (s : State) (p : Pid) (optional : Bool) (value : Int) : Bool :=
  (value = 0 ∧ optional) ∨ ((value = -1 ∨ value = 1) ∧ s.CanStandBeside (s.foe p) p (sideOf value))

def pullBeside (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  let s ← table
  place (s.foe p) ((sideOf value).step (s.player p).cell 1)
  damage p (s.foe p) 3

end TwistedFables.Kaguya
