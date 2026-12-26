import TwistedFables.Blocks

/-!
# 睡美人
-/

namespace TwistedFables.SleepingBeauty
open State

/-- 攻擊: 射程1 傷害X×O. 你可以同時對自己造成至多X點傷害來獲得同樣多的傷害.
防禦: 直到本回合結束之前，接下來的O＋⬖次攻擊行動每一次都會獲得傷害+X.
移動: 射程X+1 傷害O+⬖，將對手向你的方向移動O格.
精神屏障: 當你使用一個移動技能時，你可以同時獲得X點防禦，X等於這個技能的等級. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  match u.slot with
  | .attack => strike p 1 (u.level * u.o + u.bonus)
  | .defense =>
    things p fun t => { t with bursts := t.bursts ++ [{ times := u.o + u.awaken, rise := u.level }] }
  | .move =>
    if (← table).Has p .mentalBarrier then offer p .mentalBarrier u.level
    later p (.pull u.o)
    strike p (u.level + 1) (u.o + u.awaken)

/-- How much more damage an attack action does because of the defense skills of this turn. -/
def rise (bursts : List Burst) : Nat :=
  ((bursts.filter fun burst => 0 < burst.times).map Burst.rise).sum

/-- 當你使用一個技能時，如果文本含有⬖，則你可以同時花費至多三個覺醒TOKEN, only while awake. -/
def beforeUse (p : Pid) : Rule Unit := do
  let s ← table
  match s.use.kind, s.use.slot with
  | .skill, .attack => later p (.hurtSelf s.use.level)
  | .skill, _ => if (s.things p).awake then later p .spendAwaken
  | .action, .attack => use fun u => { u with bonus := u.bonus + rise (s.things p).bursts }
  | _, _ => pure ()

/-- 血祭之禮: 每回合限一次，當你對對手造成至少2/4/6點傷害時，你可以將棄牌堆中一張等級不超過Lv1/Lv2/Lv3的
攻擊牌（不能是通用牌）加入你的手牌. -/
def afterUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.kind = .action ∧ s.use.slot = .attack then
    things p fun t => { t with bursts := t.bursts.map fun burst => { burst with times := burst.times - 1 } }
  if 2 ≤ s.use.dealt ∧ ¬ (s.things p).gifted ∧ s.Has p .bloodGift then
    later p (.bloodGift (min 3 (s.use.dealt / 2)))

def turnStart (p : Pid) : Rule Unit :=
  things p fun t => { t with bled := false, gifted := false, daydream := 0, bursts := [] }

/-- 花費所有覺醒標記後，進入沉睡狀態. -/
def spendTokens (p : Pid) (count : Nat) : Rule Unit :=
  things p fun t => { t with awaken := t.awaken - count, awake := t.awake && decide (count < t.awaken) }

/-- 喚醒沉睡: 無論處於哪一種狀態，立即獲得3個覺醒TOKEN（忽略上限值6）. 如果仍然處於沉睡狀態，你可以立即進入覺醒狀態.
白日夢魘: 持續：直到下個回合開始，每當你的生命因承受傷害而減少時，抽取生命減少數量相同的牌（至多六張）.
血脈重鑄: 花費所有的覺醒TOKEN，每花費一個覺醒TOKEN恢復1點生命. -/
def ultimate (p : Pid) (number : Nat) : Rule Unit := do
  let mine := (← table).things p
  match number with
  | 1 =>
    things p fun t => { t with awaken := t.awaken + 3 }
    unless mine.awake do later p .wakeUp
  | 2 =>
    things p fun t => { t with daydream := 6 }
    makeLasting p
  | _ =>
    heal p mine.awaken
    spendTokens p mine.awaken

/-- 將對手向你的方向移動O格, 不能將他穿過你. -/
def pull (p : Pid) (cells : Nat) : Rule Unit := do
  let s ← table
  let foe := s.foe p
  place foe ((s.toward foe p).step (s.player foe).cell (min cells (s.distance p foe - 1)))

/-! ## Decisions -/

/-- X至多為 the level, and nobody defeats themselves. -/
def legalHurtSelf (s : State) (p : Pid) (most : Nat) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ most ∧ value < (s.player p).life + (s.player p).defense

def hurtSelf (p : Pid) (value : Int) : Rule Unit := do
  use fun u => { u with bonus := u.bonus + value.toNat }
  if 0 < value then damage p p value.toNat

def legalSpendAwaken (s : State) (p : Pid) (value : Int) : Bool :=
  0 ≤ value ∧ value ≤ 3 ∧ value ≤ (s.things p).awaken

def spendAwaken (p : Pid) (value : Int) : Rule Unit := do
  use fun u => { u with awaken := value.toNat }
  if 0 < value then spendTokens p value.toNat

/-- 一張等級不超過 the given level 的攻擊牌（不能是通用牌）. -/
def legalBloodGift (s : State) (p : Pid) (level : Nat) (value : Int) : Bool :=
  value = 0 ∨ (0 < value ∧ ((s.pile (.discard p))[value.toNat - 1]?).any fun card =>
    match card with
    | .basic .attack own => own ≤ level
    | _ => false)

def bloodGift (p : Pid) (value : Int) : Rule Unit := do
  if value = 0 then return
  things p fun t => { t with gifted := true }
  moveCard (.discard p) (value.toNat - 1) (.hand p)

/-- 當你擁有6個覺醒TOKEN時進入覺醒狀態, whether she wants to or not. -/
def legalWakeUp (s : State) (p : Pid) (value : Int) : Bool :=
  value = 1 ∨ (value = 0 ∧ (s.things p).awaken < 6)

def wakeUp (p : Pid) (value : Int) : Rule Unit := do
  if value = 1 then things p fun t => { t with awake := true }

end TwistedFables.SleepingBeauty
