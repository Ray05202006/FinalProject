import TwistedFables.Blocks

/-!
# 桃樂絲
-/

namespace TwistedFables.Dorothy
open State

/-- 完成一次連擊並獲得一個連擊TOKEN. 無所遁形: 每當你完成一次連擊，額外獲得1個連擊TOKEN（可以與其他蛻變牌效果累積）.
超越機器: 如果後一個技能的等級高於前一個，額外獲得1個連擊TOKEN. -/
def gainCombo (p : Pid) (higher : Bool) : Rule Unit := do
  let s ← table
  gain p .combo (1 + s.morphs p .nowhereToHide + if higher then s.morphs p .beyondMachine else 0)

/-- 攻擊: 射程1 傷害X+O，將對手擊退O格. 如果對手位於戰鬥軌道邊緣而無法後退，獲得傷害+Y，Y為無法後退的格子數量.
防禦: 射程X+5 傷害O. 你可以從手牌中棄掉至多X張基本牌來抽取多一張的牌（沒有棄牌就不抽牌）.
移動: 射程X+O 傷害Y+1，Y等於你與對手之間格子數量. -/
def skill (p : Pid) (u : Use) : Rule Unit := do
  let s ← table
  match u.slot with
  | .attack =>
    later p (.pushBack u.o)
    strike p 1 (u.level + u.o + (u.o - s.roomBehind p))
  | .defense =>
    later p (.swapBasic u.level 0)
    strike p (5 + u.level) u.o
  | .move => strike p (u.level + u.o) (s.distance p (s.foe p) - 1 + 1)

/-- 殺戮指令: 在你使用一個攻擊行動後，如果你立即使用另一個攻擊行動並造成傷害大於前一個，完成一次連擊.
獲准極刑: 在你使用任意一個技能之後，你可以從手牌棄掉任意數量的移動牌（或通用牌），將對手移動至多X格. -/
def afterUse (p : Pid) : Rule Unit := do
  let s ← table
  if s.use.kind = .skill then
    if s.Has p .licenseToExecute then later p (.execute 0)
  else if s.use.slot = .attack ∧ s.previous.kind = .action ∧ s.previous.slot = .attack ∧
      s.previous.dealt < s.use.dealt ∧ s.Has p .killCommand then gainCombo p false

/-- 獅子, 鐵皮人 and 稻草人 all spend combo tokens. -/
def canUseUltimate (s : State) (p : Pid) : Bool := 0 < (s.player p).combo

/-! ## Decisions -/

/-- 在遊戲設置時從三張必殺牌中選擇一張洗入牌庫中. -/
def legalPack (s : State) (p : Pid) (value : Int) : Bool :=
  1 ≤ value ∧ value ≤ (s.pile (.ultimates p)).length

def pack (p : Pid) (value : Int) : Rule Unit := moveCard (.ultimates p) (value.toNat - 1) (.deck p)

def legalSwap (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any Card.isBasic

def swap (p : Pid) (count gone : Nat) (value : Int) : Rule Unit := do
  if 0 < value then discard p (.hand p) (value.toNat - 1)
  let gone := if 0 < value then gone + 1 else gone
  if 0 < value ∧ 1 < count then later p (.swapBasic (count - 1) gone)
  else if 0 < gone then draw p (gone + 1)

def legalExecute (s : State) (p : Pid) (value : Int) : Bool :=
  value = 0 ∨ (s.handCard p value).any fun card => s.Fits card .move

/-- X為你棄掉的所有卡牌O之和. -/
def execute (p : Pid) (cells : Nat) (value : Int) : Rule Unit := do
  if value = 0 then
    if 0 < cells then later p (.moveEnemy cells)
  else
    let level := (((← table).handCard p value).map Card.level).getD 0
    discard p (.hand p) (value.toNat - 1)
    later p (.execute (cells + level))

def legalSpend (s : State) (p : Pid) (value : Int) : Bool := 0 ≤ value ∧ value ≤ (s.player p).combo

/-- 獅子: 射程1，花費X個連擊TOKEN，獲得傷害X並獲得X點能量. 鐵皮人: 恢復X點生命. 稻草人: 抽取X/2張牌（向上取整）. -/
def spendCombo (p : Pid) (card : Card) (value : Int) : Rule Unit := do
  let count := value.toNat
  spend p .combo count
  match card with
  | .ultimate _ 1 =>
    strike p 1 count
    gain p .energy count
  | .ultimate _ 2 => heal p count
  | _ => draw p ((count + 1) / 2)

end TwistedFables.Dorothy
