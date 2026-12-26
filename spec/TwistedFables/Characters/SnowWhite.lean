import TwistedFables.Blocks

/-!
# 白雪公主
-/

namespace TwistedFables.SnowWhite
open State

/-- 將中毒牌庫頂部的牌放入對手的棄牌堆中. -/
def poisonEnemy (p : Pid) (count : Nat) : Rule Unit := do
  let foe := (← table).foe p
  (List.range count).forM fun _ => discardTop foe (.box p)

/-- 攻擊: 射程1 傷害X+O，將對手牌庫頂X張牌棄入棄牌堆.
防禦: 射程1 傷害X，將中毒牌庫頂部至多O張牌放入對手的棄牌堆中.
移動: 射程X-1+O 傷害X，將你放置到與對手相鄰的格子. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack =>
    mill ((← table).foe p) u.level
    strike p 1 (u.level + u.o)
  | .defense =>
    later p (.handOutPoison u.o)
    strike p 1 u.level
  | .move =>
    later p .stepBeside
    strike p (u.level - 1 + u.o) u.level

/-- 水晶之棺: 當你透過一個攻擊行動或是一個攻擊技能對對手造成至少兩點傷害時，可以將中毒牌庫頂部1張牌放入他的
棄牌堆. -/
def afterUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.slot = .attack ∧ 2 ≤ s.use.dealt ∧ s.Has p .crystalCoffin then offer p .crystalCoffin

/-- Whether 水晶之棺 or 劇毒之蝕 would do anything. -/
def canPoison (s : State) (p : Pid) : Bool := s.pile (.box p) ≠ [] ∧ s.Alive (s.foe p)

/-- 七蛇之怒: 射程1 對手失去X點生命，X等於他棄牌堆中中毒牌的數量.
魔鏡之雨: 射程1 傷害3，對手必須棄掉他的全部手牌之後抽取4張牌.
醞釀之災: 射程3 傷害3，你可以選擇將對手棄牌堆中至多3張牌洗入他的牌庫. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  let s ← table
  let foe := s.foe p
  match number with
  | 1 => let _ ← loseLife foe ((s.pile (.discard foe)).countP Card.isPoison)
  | 2 =>
    discardAll foe (.hand foe)
    draw foe 4
    strike p 1 3
  | _ =>
    later p (.brew 3)
    strike p 3 3

/-! ## 玷污的恩惠, 玷污的盛筵, 玷污的狂歡 -/

def legalHandOut (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ most ∧ value ≤ (s.pile (.box p)).length

/-- 墮落之劫: 可以選擇將其中1張中毒牌洗入他的牌庫來代替放入棄牌堆. -/
def handOut (p : Pid) (value : Int) : Rule Unit := do
  if 0 < value ∧ (← table).Has p .fallenCalamity then later p (.buryPoison value.toNat)
  else poisonEnemy p value.toNat

/-- One of the cards that the skill hands out, counted from the top of the pile. -/
def legalBury (count : Nat) (value : Int) : Bool := 0 ≤ value ∧ value ≤ count

def bury (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  let s ← table
  if 0 < value then
    moveCard (.box p) ((s.pile (.box p)).length - value.toNat) (.deck (s.foe p))
    shuffle (.deck (s.foe p))
    poisonEnemy p (count - 1)
  else poisonEnemy p count

/-! ## 醞釀之災 -/

def legalBrew (s : State) (p : Pid) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ (s.pile (.discard (s.foe p))).length

def brew (p : Pid) (count : Nat) (value : Int) : Rule Unit := do
  if value = 0 then return
  let foe := (← table).foe p
  moveCard (.discard foe) (value.toNat - 1) (.deck foe)
  shuffle (.deck foe)
  if 1 < count then later p (.brew (count - 1))

end TwistedFables.SnowWhite
